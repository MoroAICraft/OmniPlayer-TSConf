; The screen and UI are mapped again here. Refresh three fixed
; fields once, leaving the progress bar and song counter in place.
ay_status12:
    ld a,(rt_dual)
    or a
    ret z
    ld hl,dual4
    cp (hl)
    ret z
    ld (hl),a
    labelat 19,17,15,rt_two
    labelat 62,17,15,rt_pair
    labelat 17,21,7,ay_six12
    ret
ay_six12: db "6 ch/2 PSG",0
; Entry #75b1 shares the native pause bit, with HL pointing to
; independently saved volumes. Leave the main PSG selected.
ay_pause12:
    ld a,(rt_format)
    cp 12
    ret nz
    ld a,(rt_dual)
    or a
    ret z
    ld bc,#fffd
    ld a,#fe
    out (c),a
    ld hl,ay_vol12
    call #75b1
    ld a,#ff
    out (c),a
    ret
ay_match12:
    ld hl,#8201
    ld de,ay_sig12
    ld b,12
    call .cmp
    ret nz
    ld hl,#834b
    ld b,13
    call .cmp
    ret nz
    ld a,2
    ld (#53a4),a
    ret
.cmp:
    ld a,(de)
    cp (hl)
    ret nz
    inc de
    inc hl
    djnz .cmp
    ret
