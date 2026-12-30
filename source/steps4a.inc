step_time4:
    ld a,(fmt4)
    cp 40
    jp nc,step7
    cp 37
    jr nz,.dump
    ld a,(batch4)
    bit 7,a
    jr z,.one
    and 127
    ret z
    ld (batch4),a
    jr .batch
.dump:
    cp 27
    jr nz,.std
    ld a,(batch4)
    or a
    jr nz,.batch
.std:
    ld a,(digital4)
    or a
    jr z,.one
.batch:
    call .one
    ld hl,batch4
    dec (hl)
    jr nz,.batch
    ret
.one:
    ld hl,(played)
    inc hl
    ld (played),hl
    ld a,h
    or l
    jr nz,advance
    ld hl,play_hi4
    inc (hl)
advance:
    ld hl,(ticks)
    ld a,(tick_hi4)
    cp 44
    jr nc,.clock
    or h
    or l
    jr z,.clock
    ld hl,(barptr)
    ld a,l
    cp 80
    jr nc,.clock
    ld hl,(barrem)
    ld de,70
    ld a,(bar_hi4)
    add hl,de
    adc a,0
    ld de,(ticks)
.sub:
    ld b,a
    or a
    sbc hl,de
    push hl
    ld hl,tick_hi4
    sbc a,(hl)
    pop hl
    jr c,.rest
    push af
    push hl
    ld hl,(barptr)
    ld a,l
    cp 80
    jr nc,.clamped
    ld c,11
    xor a
    call put
    ld (barptr),hl
.clamped:
    pop hl
    pop af
    jr .sub
.rest:
    add hl,de
    ld (barrem),hl
    ld a,b
    ld (bar_hi4),a
.clock:
    ld hl,(fraction)
    ld de,64
    add hl,de
    ld de,(denom4)
    jr c,.wrap
    or a
    sbc hl,de
    jr nc,.second
    add hl,de
    ld (fraction),hl
    ret
.wrap:
    or a
    sbc hl,de
.second:
    ld (fraction),hl
    ld hl,(elapsed)
    ld de,59999
    or a
    sbc hl,de
    ret nc
    add hl,de
    inc hl
    ld (elapsed),hl
    ld de,#4b46
    ld c,9
    jp minutes

