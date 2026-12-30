;; 224 positions on 320 lines. Native 3.5 MHz position clock.
;; 50 Hz = 312 lines + 112 positions. 60 Hz = 260 lines + 93 1/3.
;; Never arm an intermediate comparator match while writing a position.
rt_arm4:
    di
    ld a,#08
    ld i,a
    ld bc,#2aaf
    ld a,1
    out (c),a
    ret
rt_fur_write4:
    call rt_arm4
    ei
    halt
    di
    call rt_schedule
    ld bc,#fffd
    jp #41e5
rt_reset_position:
    xor a
    ld (rt_thirds),a
    ld hl,0
    call rt_position
    ld b,#2a
    ld a,1
    out (c),a
    ret
rt_schedule:
    ld hl,(rt_line)
    ld a,(rt_hz)
    cp 60
    jr z,.sixty
    ld de,312
    add hl,de
    ld a,112
    jr .join
.sixty:
    ld de,260
    add hl,de
    ld a,(rt_thirds)
    inc a
    cp 3
    jr c,.keep
    xor a
.keep:
    ld (rt_thirds),a
    cp 1
    ld a,93
    adc a,0
.join:
    ld e,a
    ld a,(rt_column)
    add a,e
    jr c,.wrap
    cp 224
    jr c,.store
.wrap:
    sub 224
    inc hl
.store:
    ld de,320
    or a
    sbc hl,de
    jr nc,rt_position
    add hl,de
rt_position:
    ld (rt_column),a
    ld (rt_line),hl
    ld bc,#2aaf
    xor a
    out (c),a
    ld b,#22
    ld a,(rt_column)
    out (c),a
    inc b
    out (c),l
    inc b
    out (c),h
    ret
rt_line: dw 0
rt_column: db 0
rt_thirds: db 0
