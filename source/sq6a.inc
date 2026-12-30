;; SQT on the classic runtime page only. Input is a private copy.
;; Accept a 02TS pair of independently relocatable trackers.
sq_open:
    ld hl,#e1e0
    call rt_map
    ld hl,(rt_size)
    ld de,#8001
    or a
    sbc hl,de
    jp nc,rt_abort
    ld hl,(rt_size)
    ld de,#7ff0
    add hl,de
    push hl
    pop ix
    ld de,12
    add hl,de
    ld de,sq_end
    call sq_match
    jp nz,sq_plain
    push ix
    pop hl
    ld de,sq_sig
    call sq_match
    jp nz,rt_abort
    inc hl
    inc hl
    ld de,sq_sig
    call sq_match
    jp nz,rt_abort
    ld e,(ix+4)
    ld d,(ix+5)
    ld (sq_first),de
    ld hl,(rt_size)
    ld bc,16
    or a
    sbc hl,bc
    sbc hl,de
    jp c,rt_abort
    ld (sq_second),hl
    ld c,(ix+10)
    ld b,(ix+11)
    or a
    sbc hl,bc
    jr z,.sizes
    ; Some writers store last index in the second footer field.
    ; Accept only -1 with BOTH internal sizes and actual bounds exact.
    dec hl
    ld a,h
    or l
    jp nz,rt_abort
.sizes:
    ld ix,#8000
    ld bc,(sq_first)
    call sq_check
    ld bc,(sq_first)
    add ix,bc
    ld bc,(sq_second)
    call sq_check
    ; Move the second part backward into E1, without touching E0 part 1.
    ld bc,(sq_second)
    ld hl,(rt_size)
    ld de,#7fef
    add hl,de
    ld de,#bfff
    ex de,hl
    add hl,bc
    ex de,hl
    lddr
    call sq_probe
    ld hl,(sq_second)
    ld (rt_size),hl
    ld a,#e1
    ld (rt_read.sq_source),a
    call sq_load
    ld a,#e0
    ld (rt_read.sq_source),a
    ld hl,(rt_length)
    ld (sq_other_len),hl
    ; Only the live private instance is patched, never page BE.
    ld a,#fe
    ld (#63c3),a
    ld (#645f),a
    ld a,#d4
    call rt_map3
    ld hl,#4000
    call sq_copy
    ld hl,#d5d1
    call rt_map
    ld hl,#8000
    call sq_copy
    ld hl,#d6d2
    call rt_map
    ld hl,#8000
    call sq_copy
    ld hl,(sq_first)
    ld (rt_size),hl
    ld hl,0
    ld (rt_length),hl
    ld (sq_done),hl
    ld (rt_irq),hl
    call sq_load
    ld a,1
    ld (rt_dual),a
    ld (sq_pair),a
    ld hl,(sq_other_len)
    ld de,(rt_length)
    or a
    sbc hl,de
    jr c,.ready
    add hl,de
    ld (rt_length),hl
.ready:
    xor a
    ret
sq_copy:
    ld de,#c000
    ld bc,#4000
    ldir
    ret
sq_load:
    ld hl,#d2d1
    call rt_map
    call rt_single
    jp nz,rt_abort
    ld a,(rt_alloc)
    cp #d4
    jp nz,rt_abort
    ld hl,(rt_irq)
    ld de,#7d95
    or a
    sbc hl,de
    jp nz,rt_abort
    ld hl,(rt_irqpages)
    ld de,#d2d1
    or a
    sbc hl,de
    jp nz,rt_abort
    xor a
    ld (#6497),a           ; one pause buffer per instance
    ret
sq_match:
    ld b,4
.loop:
    ld a,(de)
    cp (hl)
    ret nz
    inc hl
    inc de
    djnz .loop
    ret
sq_sig: db "SQT!"
sq_end: db "02TS"
sq_first: dw 0
sq_second: dw 0
sq_other_len: dw 0
sq_done: dw 0
sq_pair: db 0

; IX = member, BC = bounded physical length. Verify table boundaries,
; relocatable pointers, position loop, terminator and pattern indices.
sq_check:
    ld hl,-32
    add hl,bc
    jp nc,rt_abort
    ld hl,#4000
    or a
    sbc hl,bc
    jp c,rt_abort
    ld a,(ix+0)
    cp c
    jp nz,rt_abort
    ld a,(ix+1)
    cp b
    jp nz,rt_abort
    push ix
    pop hl
    add hl,bc
    dec hl
    ld (sq_limit),hl
    ld e,(ix+2)
    ld d,(ix+3)
    push ix
    pop hl
    ld bc,10
    add hl,bc
    ld (sq_start),hl
    or a
    sbc hl,de
    ld (sq_delta),hl
    push ix
    pop hl
    ld bc,4
    add hl,bc
    ; Header pointers are ordered: samples, ornaments, patterns,
    ; first position, loop. Table addresses may be equal.
    ld b,4
.ordered:
    push bc
    ld c,(hl)
    inc hl
    ld b,(hl)
    inc hl
    push hl
    ld h,b
    ld l,c
    or a
    sbc hl,de
    jp c,rt_abort
    ld d,b
    ld e,c
    ld hl,(sq_delta)
    add hl,de
    call sq_in
    pop hl
    pop bc
    djnz .ordered
    ld hl,(sq_delta)
    add hl,de
    ld (sq_loop),hl
    ld e,(ix+12)
    ld d,(ix+13)
    ld hl,(sq_delta)
    add hl,de
    call sq_in
    ld (sq_data),hl
    ld e,(ix+6)
    ld d,(ix+7)
    ld hl,(sq_delta)
    add hl,de
    ld (sq_patterns),hl
    ld e,(ix+8)
    ld d,(ix+9)
    ld hl,(sq_delta)
    add hl,de
    ld (sq_pos),hl
    push ix
    pop hl
    ld bc,12
    add hl,bc
.pointers:
    ld de,(sq_data)
    or a
    sbc hl,de
    jr z,.positions
    jp nc,rt_abort
    add hl,de
    ld c,(hl)
    inc hl
    ld b,(hl)
    inc hl
    push hl
    ld hl,(sq_delta)
    add hl,bc
    call sq_in
    or a
    sbc hl,de
    jp c,rt_abort
    pop hl
    jr .pointers
.positions:
    ld hl,(sq_pos)
    ld de,(sq_data)
    or a
    sbc hl,de
    jp c,rt_abort
    add hl,de
    ld a,(hl)
    or a
    jp z,rt_abort
    ld c,0
.pos:
    ld de,(sq_loop)
    or a
    sbc hl,de
    jr nz,.notloop
    inc c
.notloop:
    add hl,de
    ld a,(hl)
    or a
    jr z,.end
    ld de,6
    add hl,de
    call sq_in
    ld a,(hl)
    or a
    jp z,rt_abort
    ld de,-6
    add hl,de
    ld b,3
.channel:
    ld a,(hl)
    and 127
    jp z,rt_abort
    add a,a
    ld e,a
    ld d,0
    push hl
    ld hl,(sq_patterns)
    add hl,de
    jp c,rt_abort
    ld de,(sq_data)
    inc hl
    or a
    sbc hl,de
    jp nc,rt_abort
    pop hl
    inc hl
    inc hl
    djnz .channel
    inc hl
    jr .pos
.end:
    dec c
    jp nz,rt_abort
    ret
sq_in:
    push hl
    push de
    ld de,(sq_start)
    or a
    sbc hl,de
    jp c,rt_abort
    add hl,de
    ld de,(sq_limit)
    or a
    sbc hl,de
    jp nc,rt_abort
    pop de
    pop hl
    ret
sq_delta: dw 0
sq_data: dw 0
sq_pos: dw 0
sq_start: dw 0
sq_limit: dw 0
sq_loop: dw 0
sq_patterns: dw 0

; Recognize relocatable SQ-Tracker player exports by their prologue and
; pointer to the loop field. Never execute instructions from the file.
sq_plain:
    ld hl,(#8000)
    ld de,#083e
    or a
    sbc hl,de
    jp nz,sq_single
    ld a,(#8002)
    cp #32
    jp nz,sq_single
    ld hl,(rt_size)
    ld de,65
    or a
    sbc hl,de
    jp c,sq_single
    ld a,(#8011)
    cp #2a
    jp nz,sq_single
    ld hl,(#8012)
    inc hl
    inc hl
    ld (sq_addr),hl
    ld hl,(rt_size)
    ld bc,32
    or a
    sbc hl,bc
    ld ix,#8020
.find:
    ld a,h
    or a
    jr nz,.room
    ld a,l
    cp 32
    jp c,rt_abort
.room:
    ld e,(ix+2)
    ld d,(ix+3)
    push hl
    ld hl,(sq_addr)
    or a
    sbc hl,de
    pop hl
    jr nz,.advance
    ld c,(ix+0)
    ld b,(ix+1)
    push hl
    or a
    sbc hl,bc
    jr z,.extract
    dec hl
    dec hl
    ld a,h
    or l
    jr z,.extract
    pop hl
.advance:
    inc ix
    dec hl
    jr .find
.extract:
    pop hl
    ld (rt_size),bc
    call sq_check
    push ix
    pop hl
    ld de,#8000
    ld bc,(rt_size)
    ldir
sq_single:
    ld hl,#d2d1
    call rt_map
    jp rt_single
sq_addr: dw 0
