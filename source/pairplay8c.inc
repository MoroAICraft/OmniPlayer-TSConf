 ; #FF starts a frame on chip 1, #FE switches within the frame.
; A preflight pass has validated every address and bounded each frame.
pair_step:
    ld a,(pair_live)
    or a
    jr nz,.ts
    call #41a5
    jp #6e4e
.ts:
    ld a,(pair_page)
    call rt_map3
    ld hl,(pair_pos)
    ld bc,#fffd
    ld a,#ff
    out (c),a
    ld ix,pair_vol-8
.next:
    call pair_get
    cp #fe
    jr z,.second
    jr nc,.end
    cp #fd
    jr z,.end
    ld b,#ff
    out (c),a
    ld e,a
    call pair_get
    ld b,#bf
    out (c),a
    ld d,a
    ld a,e
    sub 8
    cp 3
    jr nc,.next
    ld a,d
    ld d,0
    push ix
    add ix,de
    ld (ix),a
    pop ix
    jr .next
.second:
    ld b,#ff
    out (c),a
    ld ix,pair_vol+3-8
    jr .next
.end:
    ld (pair_pos),hl
    ld bc,#fffd
    ld a,#ff
    out (c),a
    ret
pair_get:
    ld a,(hl)
    inc hl
    bit 7,h
    ret nz
    push af
    ld a,(pair_page)
    inc a
    ld (pair_page),a
    call rt_map3
    ld hl,#c000
    pop af
    ret
pair_pause:
    ld a,(pair_live)
    or a
    jp z,#401c
    ld a,(pair_quiet)
    xor 1
    ld (pair_quiet),a
    ld d,a
    ld hl,pair_vol
    ld bc,#fffd
    ld a,#ff
    call .vols
    ld a,(rt_dual)
    or a
    ret z
    ld a,#fe
    call .vols
    ld a,#ff
    out (c),a
    ret
.vols:
    out (c),a
    ld e,8
.reg:
    out (c),e
    ld b,#bf
    ld a,d
    or a
    ld a,(hl)
    jr z,.write
    xor a
.write:
    out (c),a
    ld b,#ff
    inc hl
    inc e
    ld a,e
    cp 11
    jr nz,.reg
    ret
