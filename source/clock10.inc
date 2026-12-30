 ; This section is outside the disk stack (#39F0) and below the player stack.
    ds #3a00-$,0
mode10: db 0
phase10: dw 0
unit10: dw 256
length10: ds 3
check10:
    xor a
    ld (mode10),a
    ld (native13a),a
    ld a,(rt_format)
    cp 41
    ret nz
    ld a,(prefs6+6)
    ld hl,prefs6+7
    cp (hl)
    ret z
    call rt_map3
    call width12e
    ret z
    ld (mode10),a
    call busy_arm
    ld a,#16
    call rt_map3
    ld a,#d3
    call rt_map2
    ld hl,#e100
    ld de,#a100
    ld bc,#600
    ldir
    ld bc,(rt_files5+3)
    ld a,(rt_files5+5)
    ld e,a
    ld a,(prefs6+6)
    call #a100
    ld (length10),hl
    ld (length10+2),a
    ld a,#d1
    call rt_map2
    ld a,#d2
    call rt_map3
    call busy_stop
    jp finish13a
set10:
    ld a,(mode10)
    or a
    jp z,clock13a
    ; Per-channel 9xx memory is discarded on every new song.
    xor a
    ld hl,#7500
    ld b,8
.zero:
    ld (hl),a
    inc hl
    djnz .zero
    ld a,#c3
    ld (#4a92),a
    ld hl,remember9
    ld (#4a93),hl
    ld hl,(length10)
    ld (rt_length),hl
    ld a,(length10+2)
    ld (rt_hi),a
    ; A 50 Hz interrupt schedules whole and fractional tracker ticks.
    ; Avoid double waiting on both an OPL timer and a TS interrupt.
    ld hl,0
    ld (phase10),hl
    inc h
    ld (unit10),hl
    ld a,#c9
    ld (#4fae),a
    ld a,#c3
    ld (#4f80),a
    ld hl,bpm10
    ld (#4f81),hl
    ld (#4cd0),a
    ld hl,loop10
    ld (#4cd1),hl
    ld hl,tick10
    ld (#400d),hl
    ret
loop10:
    ld a,(#71ba)
    ld (iy+16),a
    ld a,(iy)
    cp 7
    ret nc
    ld a,(ix+9)
    cp 14
    ret nz
    ld a,(ix+11)
    cp 6
    ret nz
    ld a,(#71ba)
    ld (iy+37),a
    ret
bpm10:
    ld e,a
    ld d,0
    srl a
    ld l,a
    ld h,125
    ld bc,0
.div:
    or a
    sbc hl,de
    jr c,.out
    inc bc
    jr .div
.out:
    ld (unit10),bc
    ret
tick10:
    ld hl,(rt_left5)
    ld a,(rt_left5+2)
    or h
    or l
    ret z
    ld a,h
    or l
    jr nz,.dec
    ld hl,rt_left5+2
    dec (hl)
    ld hl,0
.dec:
    dec hl
    ld (rt_left5),hl
    ld hl,(phase10)
.loop:
    ld a,h
    or a
    jr nz,.finished
    push hl
    call #4222
    pop hl
    ret z
    ld de,(unit10)
    add hl,de
    jr .loop
.finished:
    dec h
    ld (phase10),hl
    ld a,1
    or a
    ret
run11:
    ld a,#0b
    call rt_map3
    ld a,#d1
    call rt_map2
    ld hl,#e500
    ld de,#a500
    ld bc,#1b00
    ldir
    ld a,9
    call rt_map3
    ld hl,#c000
    ld de,#4000
    ld bc,#4000
    ldir
    jp begin11
cancel11:
    ld a,(mode10)
    or a
    jp z,cancel_upload7
    ld a,(rt_slot)
    cp 11
    jp nz,cancel_upload7
    ld a,(rt_pg2)
    cp #d1
    ret nz
    ld hl,(#a500)
    ld de,#32af
    or a
    sbc hl,de
    ret nz
    ld a,(up11)
    or a
    jp nz,exit11
    ret
chip12: db "GS / 4 DAC",0
device12: db "MultiSound GS",0
chip11: db "NeoGS / 8 DAC",0
device11: db "NeoGS",0
; T0 remembers 9xx even without a new note. 900 recalls it only on this lane.
remember9:
    ld a,(ix+4)
    or a
    ret z
    ld l,(iy)
    ld h,#75
    ld (hl),a
    ret
offset9:
    ld a,(ix+3)
    cp 9
    ld a,0
    ret nz
    ld l,(iy)
    ld h,#75
    ld a,(hl)
    ret
; The original replay and validator reside at #7600 and #7640..#7895.
wide_opl12a:
    ld a,(mode10)
    or a
    ret z
    ld a,(rt_slot)
    cp 9
    ret nz
    ld a,(rt_pg3)
    push af
    ld a,#16
    call rt_map3
    ld hl,#f700
    ld de,#7900
    ld bc,#600
    ldir
    pop af
    call rt_map3
    ld a,(ramlimit7)
    ld b,a
    ld a,(rt_files5+5)
    ld c,a
    ld a,(prefs6+6)
    jp #7900
    assert $ <= #3bff
pan12e equ #3bff
