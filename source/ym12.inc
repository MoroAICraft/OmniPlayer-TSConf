rt_pcm12:
    ld hl,(#4b88)
    ld de,#6d74
    or a
    sbc hl,de
    jr nz,.mix
    ld hl,(#c004)
    ld de,#c08c
    or a
    sbc hl,de
    jp nz,rt_abort
    ld hl,(#c00c)
    ld de,#3262
    or a
    sbc hl,de
    jp nz,rt_abort
    ; Read the version from the decompressed score. Keep the two
    ; variants distinct even if the filename gives no indication.
    ld a,(#7400)
    call rt_safe2
    ld a,(#8003)
    cp '1'
    jr z,.version
    cp '2'
    jp nz,rt_abort
.version:
    ld (rt_pcm_label12.ymt+3),a
    ld (rt_pcm_info12.ymt+3),a
    ld hl,#c133
    ld (rt_live5+1),hl
    ld hl,#c284
    ld (rt_exit5+1),hl
    ld a,3
    jr .ready
.mix:
    ld hl,(#4b88)
    ld de,#6d70
    or a
    sbc hl,de
    jp nz,rt_fx_begin5.classic
    ld hl,(#c004)
    ld de,#c0a3
    or a
    sbc hl,de
    jp nz,rt_abort
    ld hl,(#c00c)
    ld de,#3bd7
    or a
    sbc hl,de
    jp nz,rt_abort
    ld hl,#c14a
    ld (rt_live5+1),hl
    ld hl,#c29e
    ld (rt_exit5+1),hl
    ld a,4
.ready:
    ld (rt_fx5),a
    jp rt_fx_begin5.init
; The validated MIX1 compiler reports type 0, not the register dump tag 2.
rt_kind12:
    ld a,(rt_format)
    cp 25
    jr nz,.normal
    ld a,(#4b76)
    or a
    jr z,.normal
    ld hl,(#4b88)
    ld de,#6d70
    or a
    sbc hl,de
    jr nz,.other
    ld a,(#7512)
    or a
    jp nz,rt_abort
    ld a,2
    ret
.other:
    ld a,(#7512)
    cp 2
    jp nz,rt_abort
    ret
.normal:
    ld a,(#7512)
    ret

