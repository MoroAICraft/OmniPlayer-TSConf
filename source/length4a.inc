;; Staging is complete. These routines never call OPEN and never run a
;; second PSG decoder. No OS, writes to SD, or changes to the engine images.
rt_hi: db 0
rt_hz: db 0
rt_store_length:
    ld a,d
    or a
    ret nz
    ; Keep the displayed minutes representable, including slow tunes.
    ld a,e
    cp 44
    ret nc
    ld (rt_hi),a
    ld (rt_length),hl
    ret
rt_fur_length:
    ld hl,(rt_rate)
    ld a,h
    or a
    ret nz
    ld a,l
    cp 50
    jr z,.sync
    cp 60
    ret nz
.sync:
    ; Locked slot 15, private running copy only. At this point #5FC2 has
    ; prepared the new values. The unmodified loop starts at #41E5.
    ld (rt_hz),a
    ld hl,(#41e2)
    ld de,#fd01
    or a
    sbc hl,de
    jp nz,rt_abort
    ld a,(#41e4)
    inc a
    jp nz,rt_abort
    ld a,#c3
    ld (#41e2),a
    ld hl,rt_fur_write4
    ld (#41e3),hl
    call rt_reset_position
    ; FDL1 publishes both native ticks (+8) and rounded 50 Hz ticks (+12).
    ; Use only native ticks when advancing on the native music clock.
    ld hl,(#72d0)
    ld de,#4446
    or a
    sbc hl,de
    ret nz
    ld hl,(#72d2)
    ld de,#314c
    or a
    sbc hl,de
    ret nz
    ld a,(#72d4)
    dec a
    cp 2
    ret nc
    ld hl,(#72d6)
    ld de,(rt_rate)
    or a
    sbc hl,de
    ret nz
    ld hl,(#72d8)
    ld de,(#72da)
    jp rt_store_length
rt_asc_duration:
    ld hl,(#4178)
    ld de,#70b9
    or a
    sbc hl,de
    ret nz
    ld hl,(rt_size)
    ld de,#4001
    or a
    sbc hl,de
    ret nc
    ld hl,(rt_pg2)
    push hl
    ld a,#e0
    call rt_map2
    call asc_scan4a
    pop hl
    jp rt_map
rt_pt_duration:
    ld hl,(rt_pg2)
    push hl
    ld a,(#51e0)            ; 0: #41bc tests bit 7, big: #6958 tests both
    ld (pair_all4),a
    ld hl,#e1e0
    call rt_map
    call .scan
    pop hl
    jp rt_map
.scan:
    ld bc,(rt_size)
    ld hl,202
    or a
    sbc hl,bc
    ret nc
    ld a,(rt_dual)
    or a
    jp z,pt_member4
    ; Only the independent 02TS format has this footer. AlCo's shared
    ; tempo is a different contract and must not be inferred from stream 1.
    ld hl,(rt_size)
    ld de,-16
    add hl,de
    ld de,pt_footer4
    ld b,16
.copy:
    ld a,h
    rlca
    rlca
    and 3
    add a,#e0
    call rt_map3
    push hl
    set 6,h
    set 7,h
    ld a,(hl)
    pop hl
    ld (de),a
    inc hl
    inc de
    djnz .copy
    ld hl,pt_footer4
    ld de,pt_sig4
    call .signature
    ret nz
    ld hl,pt_footer4+6
    ld de,pt_sig4
    call .signature
    ret nz
    ld hl,pt_footer4+12
    call .signature
    ret nz
    ld hl,(pt_footer4+4)
    ld de,(pt_footer4+10)
    add hl,de
    ret c
    ld de,16
    add hl,de
    ret c
    ld de,(rt_size)
    sbc hl,de
    ret nz
    ld hl,#e1e0
    call rt_map
    ld bc,(pt_footer4+4)
    call pt_member4
    ld a,(pair_all4)
    or a
    ret z
    ld hl,(rt_length)
    ld a,(rt_hi)
    or h
    or l
    ret z
    ld (pair_first4),hl
    ld a,(rt_hi)
    ld (pair_first4+2),a
    xor a
    ld (rt_hi),a
    ld hl,0
    ld (rt_length),hl
    ; The second member may start on a non-page-aligned boundary.
    ; Remap read-only staging windows from its absolute position.
    ld hl,(pt_footer4+4)
    ld a,h
    rlca
    rlca
    and 3
    add a,#e0
    call rt_map2
    inc a
    call rt_map3
    res 6,h
    set 7,h
    ld bc,(pt_footer4+10)
    call pt_at4
    ld hl,(rt_length)
    ld a,(rt_hi)
    or h
    or l
    ret z
    ld de,(pair_first4)
    or a
    sbc hl,de
    ld a,(pair_first4+2)
    ld b,a
    ld a,(rt_hi)
    sbc a,b
    ret nc
    ld a,b
    ld (rt_hi),a
    ld (rt_length),de
    ret
.signature:
    ld b,4
.compare:
    ld a,(de)
    cp (hl)
    ret nz
    inc hl
    inc de
    djnz .compare
    ret
pt_sig4: db "PT3!02TS"
pair_all4: db 0
pair_first4: ds 3
pt_footer4: ds 16
pt_member4:
    ld hl,#8000
pt_at4:
    ld (tsReturnSP),sp
    ld (tsReadBase+1),hl
    ; Absolute length check via last byte, so 8000..ffff is legal.
    push hl
    dec bc
    add hl,bc
    inc bc
    pop hl
    ret c
    ld a,b
    or a
    jr nz,.head
    ld a,c
    cp 203
    ret c
.head:
    ld a,(hl)
    cp 'V'
    jr z,.ok
    cp 'P'
    ret nz
    ld de,13
    add hl,de
    ld a,(hl)
    cp '7'
    jr c,.ok
    ld de,85
    add hl,de
    ld a,(hl)
    cp ' '
    ret nz
.ok:
    jp tsMember
