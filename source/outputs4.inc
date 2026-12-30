;; Same host policy as 209. Sparse writers do not necessarily resend a
;; held tone on the next tick. Swap the physical state without R13.
rt_switch:
    ld a,(rt_slot)
    cp #cb
    jp nc,rt_switch5
    cp #bd
    jp z,#6b18
    cp #bf
    jp z,#61bb
    cp #c3
    jp z,#762e
    cp #c5
    jp z,#49bd
    cp #c7
    jp z,#5052
    cp #c8
    jp z,#5843
    cp #c6
    jr z,.sng
    cp #be
    jr nz,.legacy
    call #6315
    ld hl,#6499
    jr .save
.legacy:
    call #7c15
    ld hl,#7d6c
    jr .save
.sng:
    call #4542
    ld hl,0
.save:
    push hl
    ld hl,rt_phys
    ld e,0
.read:
    out (c),e
    in a,(c)
    ld (hl),a
    inc hl
    inc e
    ld a,e
    cp 13
    jr c,.read
    ld hl,(rt_phys+2)
    ld de,(rt_phys+4)
    ld (rt_phys+2),de
    ld (rt_phys+4),hl
    ld hl,rt_phys+9
    call .pair
    ld hl,rt_phys+7
    ld a,(hl)
    rrca
    xor (hl)
    and #12
    ld e,a
    add a,a
    or e
    xor (hl)
    ld (hl),a
    ld hl,rt_phys
    ld e,0
.write:
    ld a,e
    cp 2
    jr c,.unchanged
    cp 6
    jr z,.unchanged
    cp 8
    jr z,.unchanged
    cp 11
    jr nc,.unchanged
    out (c),e
    ld a,(hl)
    ld b,#bf
    out (c),a
    ld b,#ff
.unchanged:
    inc hl
    inc e
    ld a,e
    cp 13
    jr c,.write
    pop hl
    ld a,h
    or l
    jp z,rt_set
    ld a,(#401f)
    or a
    call nz,.pair
    jp rt_set
.pair:
    ld a,(hl)
    inc hl
    ld d,(hl)
    ld (hl),a
    dec hl
    ld (hl),d
    ret
rt_phys: ds 13,0

;; The native TS-Conf interrupt already clocks us. Keep the 221 FUR
;; fixed-point frame converter. Do not select or probe an OPN timer.
rt_fur_init:
    ld hl,(#6305)
    ld de,#59cd
    or a
    sbc hl,de
    jp nz,rt_abort
    ld a,(#6307)
    cp #63
    jp nz,rt_abort
    ld a,#c3
    ld (#6305),a
    ld hl,#6341
    ld (#6306),hl
    ret
rt_fur_tick:
    ; #63F3 adds 64 * song Hz once per TS frame. #6423 consumes
    ; 3125 units per update. Drain the residual whole frames only.
    call #400c
    ret z
    ld hl,(#7bd4)
    ld de,3125
    or a
    sbc hl,de
    jr nc,rt_fur_tick
    ld a,1
    or a
    ret
rt_fur_info:
    labelat 17,21,7,rt_fur_text
    ld hl,(rt_rate)
    ld de,100
    ld b,'0'-1
.hundreds:
    inc b
    or a
    sbc hl,de
    jr nc,.hundreds
    add hl,de
    ld a,l
    push af
    ld a,b
    cp '0'
    jr nz,.write
    ld a,32
.write:
    ld hl,#5527
    ld c,15
    call put
    pop af
    jp two
rt_fur_text: db "3 ch / 1 PSG  |  Tick   0 Hz  |  PSG 1.75 MHz",0
