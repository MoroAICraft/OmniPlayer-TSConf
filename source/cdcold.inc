; All copies are finished before SP, the catalogue, or a decoder is used.
; C5 and C6 are short modules with build-verified zero tails.
cd8_cold:
    ld bc,#11af
    ld a,#c5
    out (c),a
    ld b,#13
    ld a,6
    out (c),a
    ld hl,#5000
    ld de,#c000
    ld bc,#3000
    ldir
    ld hl,#5000
    ld de,#5001
    ld bc,#2fff
    ld (hl),0
    ldir
    ld a,#c6
    ld bc,#11af
    out (c),a
    ld hl,#5000
    ld de,#f000
    ld bc,#1000
    ldir
    ld a,7
    ld bc,#13af
    out (c),a
    ld de,#e800
    ld bc,#1800
    ldir
    ld hl,#5000
    ld de,#5001
    ld bc,#27ff
    ld (hl),0
    ldir
    ld a,(cd8_solo)
    or a
    jp z,relocate5
    ld a,#aa
    jp cd8_move

; Unattended SPG entry has no OS process to return to. Enter the boot ROM.
cd8_bios:
    di
    im 1
    ld bc,#2aaf
    xor a
    out (c),a
    ld b,#10
    out (c),a
    ld b,#13
    out (c),a
    ld b,#06
    out (c),a
    ld b,#00
    out (c),a
    ld b,#20
    out (c),a
    ld b,#21
    ld a,4
    out (c),a
    ld b,#22
    ld a,1
    out (c),a
    ld b,#2a
    out (c),a
    ld b,#11
    ld a,5
    out (c),a
    ld b,1
    out (c),a
    jp 0
