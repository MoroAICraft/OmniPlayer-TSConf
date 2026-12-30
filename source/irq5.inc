;; 1000 Hz VT2. One producer on verified private VT fast cores, one
;; consumer. Only the producer advances qwrite and only after 28 bytes.
;; IRQ restores the requested mapping even between storing it and OUT.
;; No borrowed SP. The only interlock during production clears rt_batch.
rt_1000:
    ld hl,(rt_left5)
    ld a,(rt_left5+2)
    or h
    or l
    ret z
    call #50cb
    xor a
    ld (rt_batch),a
    ld (rt_done5),a
    ld (rt_front5),a
    ld a,#36
    ld i,a
    ld a,1
    ld bc,#2aaf
    out (c),a
    ei
.loop:
    ld a,(rt_done5)
    or a
    jr nz,.view
    ld a,(#4bfc)
    cp 12
    jr nc,.full
    ld b,a
    ld hl,(rt_left5)
    ld a,(rt_left5+2)
    or h
    jr nz,.add
    ld a,b
    cp l
    jr nc,.full
.add:
    call #48d3
    ld a,(#54fb)
    or a
    jr z,.loop
    di
    xor a
    ret
.full:
    ld a,(rt_batch)
    cp 16
    jr c,.loop
.view:
    ld hl,rt_batch
    di
    ld a,(hl)
    ld (hl),0
    ei
    or a
    jr nz,.run
    di
    ret
.run:
    ld e,a
    ld a,#20
    ld (rt_front5),a
    ld bc,#11af
    out (c),a
    inc b
    ld a,2
    out (c),a
    ld a,e
    ld (batch4),a
    ei
    call step_time4
    call readkey
    ld (rt_ui5),a
    ld bc,#12af
    ld a,(rt_pg2)
    out (c),a
    dec b
    ld a,#d0
    ld (rt_front5),a
    out (c),a
    xor a
    ld (rt_front5),a
    ld a,(rt_done5)
    or a
    jr nz,.finish
    ld a,(rt_ui5)
    or a
    jr z,.loop
    di
    ret
.finish:
    di
    ld a,(rt_batch)
    or a
    jr nz,.view
    ret
rt_front5: db 0
rt_done5: db 0
rt_missed5: dw 0
rt_consume5:
    push af
    push bc
    push de
    push hl
    ld hl,(rt_line)
    ld de,15
    add hl,de
    ld a,140
    call rt_schedule.join
    ld b,#2a
    ld a,1
    out (c),a
    ld a,(rt_front5)
    or a
    jr z,.ready
    ld bc,#11af
    ld a,#d0
    out (c),a
.ready:
    ld a,(#4bfc)
    or a
    jr nz,.output
    ld hl,(rt_missed5)
    inc hl
    ld (rt_missed5),hl
    jr .schedule
.output:
    ld a,(#4bfa)
    call #4911
    ld de,#4865
    call #4aa8
    ld a,(#4bfa)
    inc a
    and 15
    ld (#4bfa),a
    ld hl,#4bfc
    dec (hl)
    ld hl,rt_batch
    inc (hl)
    ld hl,(rt_left5)
    ld a,h
    or l
    jr nz,.advance
    ld hl,rt_left5+2
    dec (hl)
    ld hl,0
.advance:
    dec hl
    ld (rt_left5),hl
    ld a,(rt_left5+2)
    or h
    or l
    jr nz,.schedule
.last:
    ld a,1
    ld (rt_done5),a
    ld bc,#2aaf
    xor a
    out (c),a
.schedule:
.out:
    ld a,(rt_front5)
    or a
    jr z,.restored
    ld bc,#11af
    out (c),a
.restored:
    pop hl
    pop de
    pop bc
    pop af
    ei
    ret
