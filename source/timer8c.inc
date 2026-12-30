; Only the private TFE copy uses the same TS register settling time as
; the board probe. Keep the driver's #6a69 selector store and carry ABI.
; Verify each reset/start/overflow/reset. Never infer a second chip from #1.
tfe_timer8:
    ld a,(rt_format)
    cp 33
    ret nz
    ld a,#c3
    ld (#7dd4),a
    ld hl,ts_ym8
    ld (#7dd5),hl
    ret
ts_ym8:
    ld bc,#fffd
    out (c),a
    ld de,#3027
    call ymput6
    call .clear
    jr nz,.failed
    ld de,#ff24
    call ymput6
    ld de,#0325
    call ymput6
    ld de,#0527
    call ymput6
    ld b,0
.loop:
    push bc
    call .clear
    pop bc
    cp 1
    jr z,.overflow
    djnz .loop
.failed:
    ld de,#3027
    call ymput6
    scf
    ret
.overflow:
    ld de,#3027
    call ymput6
    call .clear
    ret z
    scf
    ret
.clear:
    ld b,#ff
    in a,(c)
    ld (#7ea9),a
    and 3
    ret
reject8:
    ld a,(rt_format)
    cp 33
    jp nz,rt_abort
    ; The pinned TFE driver returns HL=1 for its own cancel result.
    ; Only an actual cancel may bypass the ordinary error path.
    ld a,h
    or a
    jr nz,.reason8
    ld a,l
    cp 1
    jp z,rt_poll5.cancel
.reason8:
    push hl
    ld de,#7eaa
    or a
    sbc hl,de
    ld a,15
    jr z,.reason
    pop hl
    push hl
    ld de,#7328
    or a
    sbc hl,de
    ld a,16
    jr z,.reason
    pop hl
    push hl
    ld de,#734c
    or a
    sbc hl,de
    ld a,10
    jr z,.reason
    ld a,14
.reason:
    pop hl
    ld (rt_error),a
    jp rt_abort
