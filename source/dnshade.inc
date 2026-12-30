shade_row18:
    push hl
    ld b,e
.col:
    ld a,(hl)
    and #f0
    jr nz,.keep
    ld a,(hl)
    or c
    ld (hl),a
.keep:
    inc l
    djnz .col
    pop hl
    inc h
    dec d
    jr nz,shade_row18
    ret
