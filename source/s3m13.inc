; Only the SEVEN page has this layout. No change to AY or FM overlays.
; The error hooks do not consume stack space and return via the native unwinds.
    ; Shared only with the mutually exclusive wide MOD path.
    ; 50 IRQ/s * BPM / 125 = BPM / 2.5 tracker ticks per second.
    ; The remainder is always 0..124. Even TFF needs at most 3
    ; updates in one IRQ interval. Respect native end, not the estimate.
tick13:
    ld hl,(phase10)
    ld a,(unit10)
    ld e,a
    ld d,0
    add hl,de
.next:
    ld de,125
    or a
    sbc hl,de
    jr c,.save
    push hl
    call #4222
    pop hl
    ret z
    jr .next
.save:
    add hl,de
    ld (phase10),hl
    ld a,1
    or a
    ret

start13:
    ld a,(rt_format)
    cp 42
    ret nz
    ; The S3M loader has already set unit10 from initialtempo.
    ; Start on the first interrupt, also below 125 BPM.
    ld hl,124
    ld (phase10),hl
    ld hl,tick13
    ld (#400d),hl
    ret
bpm13:
    ld (unit10),a
    ret

    ; These two paths are taken only after the S3M validation failed.
    ; Resume each original error path with flags and stack intact.
no_order13:
    ld a,20
    ld (err7),a
    jp #67d5
bad_pattern13:
    ld a,21
    ld (err7),a
    jp #6bb9

    ; An order index of zero followed by zero is not a decrease. Mark
    ; a real sequence wrap so the native comparison also ends one-order
    ; songs. SBx row loops never enter the order-wrap branch.
wrap13:
    ld a,#ff
    ld (#6fae),a
    xor a
    ld hl,#c060
    jp #5b7e

quantum13:
    ; TS-13. A normal sequence can visit 255 * 64 rows. Keep a
    ; finite guard even for a broken order list or an unhandled loop.
    ld a,64
    ld (#9a11),a
    ; Match tempo166 on this card: T01..T1F update memory only.
    ; T00 can recall that value. Keep the existing >=32 branch.
    ld a,#c9
    ld (#a06a),a
    ; Extend just the S3M scratch scanner to Q24. The 16 high
    ; fractional bits, seconds and MOD scanner keep their original ABI.
    ld hl,precision13
    ld (#9d4e),hl
    ld a,#c3
    ld (#9d4d),a
    xor a
    ld (fine13),a
    ld a,42
    ret

excess_pcm13:
    ld a,22
    ld (err7),a
    jp #67e1
short_sample13:
    ; Preserve NZ from tracker_check_required for the POP/RET path.
    ld a,23
    ld (err7),a
    jp #674e
fine13: db 0
precision13:
    ; The original divide leaves HL = 163840 mod BPM, BC = BPM
    ; and DE = floor(163840 / BPM). Append 8 more quotient bits.
    ld (#9e40),de
    push de
    ld d,8
    xor a
.bit:
    add hl,hl
    sbc hl,bc
    jr nc,.keep
    add hl,bc             ; restores negative remainder and sets carry
.keep:
    ccf
    rla
    dec d
    jr nz,.bit
    ld (clock12d.tick+1),a
    pop de
    ret

; Add round(fraction * 50) before converting seconds to 24-bit UI ticks.
; A result of 50 carries into the next second. 384 tracker ticks
; at 192 BPM must give exactly 250 UI updates, or five seconds.
tail13: dw 0
measured13:
    ld (duration7),hl
    ld a,(rt_format)
    cp 42
    ret nz
    ld de,(#9e42)
    ld hl,32768
    ld b,50
    xor a
.loop:
    add hl,de
    adc a,0
    djnz .loop
    ld (tail13),a
    ret
    assert $ <= #c00
