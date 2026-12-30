 ; AlCo PT3.7 has one order list and opposite pattern indices for AY2.
; This path never interferes with a conventional multi-member 02TS footer.
alco_check:
    ld hl,(current+5)
    ld de,#4001
    or a
    sbc hl,de
    jp nc,home8
    ld a,#e0
    call map8
    ld hl,#c000
    ld de,prefix
    ld b,13
    call compare
    jp nz,home8
    ld a,(#c00d)
    cp '7'
    jp c,home8
    cp '9'+1
    jp nc,home8
    ld a,(#c062)
    cp 32
    jp z,home8
    or a
    jp z,alco_bad
    cp 86
    jp nc,alco_bad
    dec a
    ld b,a
    add a,a
    add a,b
    ld (alco_last),a
    ld a,(#c065)
    ld b,a
    ld a,(#c066)
    cp b
    jp nc,alco_bad
    ld l,b
    ld h,0
    ld de,202
    add hl,de
    ld de,(#c067)
    or a
    sbc hl,de
    jr z,.in
    jp nc,alco_bad
.in:
    ld a,(alco_last)
    ld l,a
    ld h,0
    add hl,hl
    add hl,de
    jp c,alco_bad
    ld de,6
    add hl,de
    jp c,alco_bad
    ld de,(current+5)
    or a
    sbc hl,de
    jr z,.play
    jp nc,alco_bad
.play:
    ld bc,(current+5)
    ld (ts8.tsReturnSP),sp
    jp ts8.tsMember
alco_last: db 0
alco_bad:
    call home8
    or 1
    ret
    MODULE ts8
    DEFINE PAIR_WALK
    include "ptx4a.inc"
    UNDEFINE PAIR_WALK
    ENDMODULE
