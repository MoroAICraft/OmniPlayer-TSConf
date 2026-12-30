    ; Only the SEVEN page. All of these formats were already decoded
    ; by MoonSound. Reuse its signature table, not a decimal suffix guess.
native13a: db 0
width13a:
    cp 9
    jp nz,width12e.no
    ld hl,modtypes10+8*7
    ld b,8
    jp width12e.test

    ; The native OPL4 validator, sample loader, channel parameters and
    ; GS fallback must never see a wide 6/8-channel overlay request.
finish13a:
    ld a,(mode10)
    cp 9
    jp c,checkPan12e
    ld hl,(length10)
    ld a,(length10+2)
    or h
    or l
    ld (native13a),a
    xor a
    ld (mode10),a
    ld (pan12e),a
    ret

measure13a:
    ld a,(native13a)
    or a
    ret nz
    ld (preview14),a
    jp measure7
; Both callers provide a private working copy, never the staged input.
mapOrders14:
    ld a,(rt_pg2)
    push af
    ld a,#0a
    call rt_map2
    call #b800
    pop af
    call rt_map2
    ld hl,(#c02c)
    ret
preview14: db 0

clock13a:
    ld a,(native13a)
    or a
    jp z,start13
    ld a,(rt_slot)
    cp 9
    ret nz
    ld hl,(length10)
    ld (rt_length),hl
    ld a,(length10+2)
    ld (rt_hi),a
    ; Follow Fxx through the existing MOD phase accumulator. The native
    ; routine reports the end. Never stop just because the estimate ran out.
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
    ld hl,tick13a
    ld (#400d),hl
    ret
tick13a:
    ld hl,(phase10)
    jp tick10.loop
    assert $ <= #ffc
