;; Same #BC tick for both decoders, each with a private player and data.
sq_alt:
    ld bc,#11af
    ld a,#d4
    out (c),a
    ld hl,#d6d5
    jp rt_map
sq_home:
    ld bc,#11af
    ld a,#d0
    out (c),a
    ld hl,#d2d1
    jp rt_map
sq_tick:
    ld hl,sq_done
    call sq_step
    call sq_alt
    ld hl,sq_done+1
    call sq_step
    call sq_home
    call #6315
    ld hl,(sq_done)
    ld a,h
    and l
    xor 1
    ret
sq_step:
    ld a,(hl)
    or a
    ret nz
    push hl
    ld de,0
    call #7d95
    call #400c
    pop hl
    ret nz
    inc (hl)
    call #6315
    jp #4170
sq_pause:
    call #401c
    call sq_alt
    call #401c
    call sq_home
    jp #6315
sq_switch:
    call rt_switch
    call sq_alt
    call rt_switch
    call sq_home
    jp #6315
sq_stop:
    call sq_alt
    call #4009
    call #4003
    call sq_home
    jp rt_release
; With both chips quiet, make sure R0 is actually independent. Restore
; both bytes even on the failure path. Do not write R13 during the probe.
sq_probe:
    call sq_detect12
    ret z
    ld a,err_pair
    ld (sq_missing),a
    jp rt_abort
sq_detect12:
    ld a,#ff
    call .read
    push af
    ld a,#fe
    call .read
    push af
    ld a,#ff
    ld e,#55
    call .write
    ld a,#fe
    ld e,#aa
    call .write
    ld a,#ff
    call .read
    xor #55
    ld d,a
    ld a,#fe
    call .read
    xor #aa
    or d
    ld d,a
    pop af
    ld e,a
    ld a,#fe
    call .write
    pop af
    ld e,a
    ld a,#ff
    call .write
    ld a,d
    or a
    ret
.read:
    call .select
    in a,(c)
    ret
.write:
    call .select
    ld b,#bf
    out (c),e
    ret
.select:
    ld bc,#fffd
    out (c),a
    xor a
    out (c),a
    ret
sq_missing: db 0
