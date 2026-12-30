    DEVICE ZXSPECTRUM128
; TS slot CB. Only the VTX / YM loader with a validated 500000..4000000 Hz
; header reaches this call. IX is the live parser frame, SP is unchanged.
; Produce a 40-bit fraction once, never change the interrupt/tick divisor.
    ORG #6984
load19c:
    call ratio19c
    jp #699a
    ASSERT $<=#699a
    ds #699a-$,0
    SAVEBIN "init19c.bin",load19c,$-load19c

; Q40 is used for the standard AY register output only. No PCM/SID clock changes.
; Four zero bytes below Q8 mean an exactly representable Q8 value.
; Use the old handler for them, in particular on the 1 MHz clock route.
    ORG #6f75
ratio19c:
    ld hl,0
    ld (fraction),hl
    ld (fraction+2),hl
    ld (fraction+4),hl
    ld e,(ix-11)
    ld d,(ix-10)
    ld c,(ix-9)
    ; Remainder A:HL starts at 1750000/4 < every admitted clock.
    ; 42 steps include two bits for the integer part of the ratio.
    ld a,6
    ld hl,#acfc
    ld b,42
.loop:
    add hl,hl
    rla
    or a
    sbc hl,de
    sbc a,c
    jr nc,.take
    add hl,de
    adc a,c
    or a
    jr .shift
.take:
    scf
.shift:
    push hl
    ld hl,fraction
    DUP 5
    rl (hl)
    inc hl
    EDUP
    rl (hl)
    pop hl
    djnz .loop
    ld de,(fraction+4)
    ld hl,(fraction)
    ld a,h
    or l
    ld hl,(fraction+2)
    or h
    or l
    ld bc,#5d4a
    ld a,#2a
    jr z,.bind
    ; Bias by one unit in Q40. Exact half ties must round up.
    ; Non-ties are >= 1/(2*4000000) away. 65535/2^40 is smaller.
    ; A non-Q8 value is at least 1/(256*4000000) from the next Q8.
    ld hl,fraction
.bump:
    inc (hl)
    inc hl
    jr z,.bump
    ld bc,scale19c
    ld a,#21
.bind:
    ; Restore every site on reload. With a fraction, bypass only the
    ; unity short cut (HL is overwritten before the first tone read).
    ld (#6c51),a
    ld (#6c6d),bc
    ld (#6c83),bc
    ld (#6c95),bc
    jp #4a41
fraction:
    ds 6,0
ratioEnd:
    ASSERT $<=#7000
    SAVEBIN "ratio19c.bin",ratio19c,$-ratio19c

    ORG #682a
scale19c:
    ; HL: period, DE: clamp. Keep the existing 16-bit saturating tail.
    push de
    push hl
    ex de,hl
    ld hl,0
    ld a,d
    or e
    jp z,#5d71
    ld bc,fraction
    jp product19c
rounded19c:
    jr nc,.noRound
    inc hl
.noRound:
    jp #5d71
scaleEnd:
    ASSERT $<=#685a
    SAVEBIN "entry19c.bin",scale19c,$-scale19c

    ORG #6ce5
product19c:
    ; Each byte contributes its bits LSB first. Zero bit clears carry.
    ; RR H includes bit 16 when the addition rolls over. Final carry is
    ; the rounding bit of P*fraction, including all previous carries.
    ld a,(bc)
    inc bc
    DUP 8
    rra
    jr nc,$+3
    add hl,de
    rr h
    rr l
    EDUP
    push af
    ld a,c
    cp low (fraction+5)
    jr z,.last
    pop af
    jr product19c
.last:
    pop af
    jp rounded19c
productEnd:
    ASSERT $<=#6d37
    SAVEBIN "product19c.bin",product19c,$-product19c

