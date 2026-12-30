 ; The layout is exported to the #16 scanner via the PLUS assembly.
pair_frames: ds 3
pair_pt: db 0
pair_base: db 0
pair_live: db 0
pair_page: db 0
pair_pos: dw 0
pair_quiet: db 0
pair_vol: ds 6
probe_pt8:
    ld a,(pair_pt)
    or a
    call nz,sq_probe
    jp rt_pt
pair_init:
    ld (rt_model5),a
    ld (pair_live),a
    ld hl,(pair_frames)
    ld a,(pair_frames+2)
    or h
    or l
    jp z,unpaired5
    ld a,(pair_base)
    cp #d4
    jr nz,.mono
    call sq_probe
    ld a,1
    ld (rt_dual),a
.mono:
    ld hl,(pair_frames)
    ld (rt_length),hl
    ld a,(pair_frames+2)
    ld (rt_hi),a
    ld hl,50
    ld (rt_rate),hl
    ld hl,#c011
    ld (pair_pos),hl
    ld a,(pair_base)
    ld (pair_page),a
    xor a
    ld (pair_quiet),a
    ld hl,pair_vol
    ld de,pair_vol+1
    ld bc,5
    ld (hl),a
    ldir
    inc a
    ld (pair_live),a
    jp rt_setup5
