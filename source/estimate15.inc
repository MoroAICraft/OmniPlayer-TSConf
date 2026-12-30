; A forecast made from the first 16 equal rates may become stale.
; Update only approximate tracks once an actual change is observed.
; Use the decoder's existing tally. No extra reads or seeks. The final
; completed-frame count in refine8 remains authoritative.
update15:
    call makeInfo8
    call rt_info
    ld a,(exact8)
    or a
    ret nz
    ld a,(approx8)
    or a
    ret z
    ld a,(variable8)
    or a
    ret z
    ld a,(broken8)
    or a
    ret nz
    ld hl,(frameCount8+1)
    ld a,h
    or l
    ret z
    call avg8
    call seconds15
    ret c
    ; A very early estimate must never move behind the play head.
    ld a,(play_hi4)
    cp e
    jr c,.save
    ret nz
    push hl
    ld bc,(played)
    or a
    sbc hl,bc
    pop hl
    ret c
    ret z
.save:
    ld a,(tick_hi4)
    cp e
    jr nz,.apply
    ld bc,(ticks)
    ld a,b
    cp h
    jr nz,.apply
    ld a,c
    cp l
    ret z
.apply:
    ld (ticks),hl
    ld a,e
    ld (tick_hi4),a
    jp refine8.repaint

; HL = mean kbps. Divide payload by HL*125 with a bounded 32/16
; division, then convert whole seconds to 50 Hz display units.
seconds15:
    ld a,h
    or l
    scf
    ret z
    ld b,h
    ld c,l
    add hl,hl
    add hl,bc
    ex de,hl
    ld h,b
    ld l,c
    dup 7
    add hl,hl
    edup
    or a
    sbc hl,de
    ld b,h
    ld c,l
    ld hl,(payload8+2)
    or a
    sbc hl,bc
    jr nc,.bad
    add hl,bc
    ld de,(payload8)
    ld a,16
.bit:
    sla e
    rl d
    adc hl,hl
    jr c,.wrap
    or a
    sbc hl,bc
    jr nc,.set
    add hl,bc
    jr .next
.wrap:
    or a
    sbc hl,bc
.set:
    inc e
.next:
    dec a
    jr nz,.bit
    ld a,d
    cp #18
    jr nc,.bad
    or e
    jr z,.bad
    ld hl,0
    xor a
    ld b,50
.mult:
    add hl,de
    adc a,0
    djnz .mult
    ld e,a
    or a
    ret
.bad:
    scf
    ret
