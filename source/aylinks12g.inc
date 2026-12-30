; Known ZXAYEMUL layout with a shared 1088-byte INIT block at offset
; 32. The 4th reference is too far back for a signed word. Neither an
; arbitrary wrap nor a filename is a reason to accept a bad offset.
; Require the loader and all four independent destination/length and
; displacement tuples. Every other layout uses the stock slot-13 reader.
ay_links12:
    ld a,(fmt4)
    cp 12
    ret nz
    ; pre8 has already cleared the flag for every file.
    ld hl,(current+5)
    ld de,37384
    or a
    sbc hl,de
    ret nz
    ld a,#e0
    call map8
    ld a,(#c010)
    cp 3
    ret nz
    ld de,.expected
    ld hl,#c020
    ld b,12
    call .match
    ret nz
    ld hl,#ed1c
    call .link
    ret nz
    ld a,#e1
    call map8
    ld hl,#d5fc
    call .link
    ret nz
    ld hl,#f2f2
    call .link
    ret nz
    ld a,#e2
    call map8
    ld hl,#d1fa
    call .link
    ret nz
    ld a,#bc
    call map8
    ld a,1
    ld (#c000+ay_mirror12),a
    ret
.link:
    ld b,6
.match:
    ld a,(de)
    cp (hl)
    ret nz
    inc hl
    inc de
    djnz .match
    ret
.expected:
    db #f3,#31,#ff,#01,#fe,#02,#28,#04,#af,#32,#4d,#03
    db 2,1,4,#40,#d3,0
    db 2,1,4,#40,#aa,#20
    db 2,1,4,#40,#8d,#2a
    db 2,1,4,#40,#6e,#22
