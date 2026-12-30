;; Read-only structural timing routines of 221. Run the exact provider
;; in a private page. Nothing from the UI or from an OS is called here.
rt_scan:
    ld a,(rt_format)
    cp 14
    ret nc
    cp 2
    jp z,rt_pt_duration
    cp 3
    jr nz,.eligible
    ld hl,(#4178)
    ld de,#6a62
    or a
    sbc hl,de
    jp nz,rt_asc_duration
.eligible:
    ld hl,(rt_size)
    ld de,#4001
    or a
    sbc hl,de
    ret nc
    ld hl,(rt_pg2)
    push hl
    ld a,#ca
    call rt_map2
    ld a,#e4
    call rt_map3
    ld hl,#8000
    ld de,#c000
    ld bc,#4000
    ldir
    ld a,(rt_read.sq_source)
    call rt_map2
    ld a,(rt_format)
    ld e,a
    ld d,0
    ld hl,.kinds
    add hl,de
    ld a,(hl)
    ld (#c1dc),a
    ld bc,(rt_size)
    ld (#c1d9),bc
    ld hl,#8000
    call #c125
    jr c,.done
    ; DUR1 includes the last stop test. The browser moves on before
    ; incrementing played on that callback. Subtract it in 32 bits.
    ld a,h
    or l
    jr nz,.dec
    ld a,d
    or e
    jr z,.done
    dec de
.dec:
    dec hl
    call rt_store_length
.done:
    pop hl
    jp rt_map
.kinds:
    db 0,1,15,20,2,3,4,0,5,6,7,8,0,9
rt_classic:
    ; The four classic trackers share one slot. Validate its selected core.
    ld a,(#4271)
    cp 4
    jp nc,rt_abort
    cp 3
    jr z,.asc
    add a,4
.asc:
    ld hl,rt_format
    cp (hl)
    jp nz,rt_abort
    ret
rt_pt:
    ld a,(#6477)
    or a
    jp nz,rt_abort
    ld a,(rt_format)
    cp 1
    ld a,(#425c)
    jr nz,.three
    and 2
    jp z,rt_abort
    jr .pair
.three:
    and 2
    jp nz,rt_abort
.pair:
    ld a,(#4b8e)
    or a
    jr nz,.dual
    ld a,(rt_format)
    cp 2
    jp z,rt_abort
    ld a,(#51de)
    or a
    ret nz
    jr .none
.dual:
    ld a,1
    ld (rt_dual),a
.none:
    ld hl,0
    ld (rt_allowed),hl
    ret
rt_dual: db 0
