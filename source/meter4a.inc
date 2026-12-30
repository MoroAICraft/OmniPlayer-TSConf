;; UI state independent of the private player and disk pages.
tick_hi4: db 0
play_hi4: db 0
bar_hi4: db 0
rate4: db 0
denom5: dw 0
denom4: dw 3125
debt4: db 0
sync4:
    ld a,(rate4)
    or a
    ret nz                 ; FUR waits at the port writer after rendering
    ld a,(debt4)
    or a
    jp z,wait_frame
    xor a
    ld (debt4),a
    ret
; Floor(24-bit updates * 64 / denom). Six fractional bits in addition
; to the whole quotient. No per-frame divide. Use the same units for
; elapsed and total. 3125/64 for frame, 48 for FA and exact rate for FUR.
set_clock4:
    xor a
    ld (debt4),a
    ld hl,3125
    ld a,(digital4)
    or a
    jr z,.frame
    ld hl,3072
.frame:
    ld a,(rate4)
    or a
    jr z,.store
    ld hl,(denom5)
    ld a,(fmt4)
    cp 21
    jr nc,.store
    ld a,(rate4)
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
.store:
    ld (denom4),hl
    ret
total_time:
    ld hl,(ticks)
    ld a,(tick_hi4)
total_units6:
    ld de,(denom4)
    ld bc,0
.loop:
    or a
    sbc hl,de
    sbc a,0
    jr c,.done
    inc bc
    jr .loop
.done:
    add hl,de
    ld a,6
.bit:
    sla c
    rl b
    add hl,hl
    jr c,.wrap
    sbc hl,de
    jr nc,.set
    add hl,de
    jr .again
.wrap:
    or a
    sbc hl,de
.set:
    inc c
.again:
    dec a
    jr nz,.bit
    ex de,hl                 ; DE = partial second in units of 1/64 tick
    ld h,b
    ld l,c
    ret
minute_digits4:
    ld a,b
    or a
    jr nz,.long
    ld a,c
    cp 100
    jr c,.short
.long:
    ld a,'0'-1
    ld de,100
.digit:
    inc a
    push hl
    ld h,b
    ld l,c
    or a
    sbc hl,de
    jr c,.digit_end
    ld b,h
    ld c,l
    pop hl
    jr .digit
.digit_end:
    pop hl
    push bc
    ld b,a
    ld a,(minute_colour4)
    ld c,a
    ld a,b
    call put
    pop bc
.short:
    ld a,c
    ld b,a
    ld a,(minute_colour4)
    ld c,a
    ld a,b
    call two
    ld a,':'
    call put
    ret
minute_colour4: db 15
