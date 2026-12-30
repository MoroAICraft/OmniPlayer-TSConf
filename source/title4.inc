;; Bound all title reads to the staged file and its first window.
;; A blank, invalid or absent field falls back to the selected filename.
rt_heading:
    ld a,#e0
    ld bc,#13af
    out (c),a
    ld a,(fmt4)
    cp 21
    jr c,.old
    cp 22
    jr nz,.stored
    ld a,#d4
    ld bc,#13af
    out (c),a
    ld de,#c010
    ld b,70
    call .valid
    jp nc,.file
    call .print
    ld b,70
.skipname:
    ld a,(de)
    inc de
    or a
    jr z,.credit
    djnz .skipname
    jp .done
.credit:
    ld b,67
    call .author
    jp .done
.stored:
    cp 26
    jp c,.file
    ld a,#d0
    ld bc,#13af
    out (c),a
    ld a,(fmt4)
    cp 26
    ld de,#cc5b
    ld b,50
    jp z,.field
    ld de,#d3c1
    ld b,40
    call .valid
    jp nc,.file
    call .print
    ld de,#d3ea
    ld b,32
    call .author
    jp .done
.old:
    cp 12
    jp z,.ay
    ld de,#c045
    ld b,30
    cp 7
    jp z,.field
    ld de,#c065
    cp 1
    jp z,.field
    ld de,#c007
    ld b,20
    cp 4
    jp z,.field
    cp 11
    jr nz,.ts
    ld hl,(#c000)
    ld de,#6f4d ; Mo
    or a
    sbc hl,de
    jp nz,.file
    ld de,#c008
    ld b,42
    jp .field
.ts:
    cp 2
    jr z,.pt
    cp 20
    jr nz,.asc
.pt:
    ld a,(#c000)
    cp 'P'
    jr z,.title
    cp 'V'
    jr nz,.file
.title:
    ld de,#c01e
    ld b,32
    call .valid
    jr nc,.file
    call .print
    ld de,#c042
    ld b,32
    call .author
    jr .done
.asc:
    cp 3
    jr nz,.file
    ld de,#c008
    ld b,56
.scan:
    ld a,(de)
    cp 'A'
    jr nz,.skip
    push bc
    push de
    ld hl,.sig
    ld b,19
.cmp:
    ld a,(de)
    cp (hl)
    jr nz,.nomatch
    inc hl
    inc de
    djnz .cmp
    pop hl
    pop bc
    ld b,20
    call .valid
    jr nc,.file
    call .print
    ld bc,24
    ex de,hl
    add hl,bc
    ex de,hl
    ld b,20
    call .author
    jr .done
.nomatch:
    pop de
    pop bc
.skip:
    inc de
    djnz .scan
    jr .file
.ay:
    ld a,(parts4)
    cp 2
    jr c,.one_ay
    ld de,ay_name12
    ld a,(de)
    or a
    jr z,.file
    ld b,70
    call .print
    jr .done
.one_ay:
    ld hl,(rt_title_ptr)
    call .relative
    jr nc,.file
    ld b,70
.field:
    call .valid
    jr nc,.file
    call .print
    jr .done
.file:
    ld hl,#4d0a
    ld de,selected_name
    ld bc,#460f
    call print_n
.done:
    ld a,(fmt4)
    cp 12
    jr nz,.restore
    ld hl,#c00c
    call .relative
    jr nc,.restore
    ld b,67
    call .author
.restore:
    ld bc,#13af
    ld a,#21
    out (c),a
    ret
.author:
    call .valid
    ret nc
    push bc
    push de
    labelat 10,14,5,msg_by
    pop de
    pop bc
    ld hl,#4e0d
    ld c,15
    jp print_n
.print:
    push de
    ld hl,#4d0a
    ld c,15
    call print_n
    pop de
    ret
.relative:
    ld d,(hl)
    inc hl
    ld e,(hl)
    dec hl
    ld a,d
    or e
    ret z
    add hl,de
    ex de,hl
    scf
    ret
.valid:
    ld a,(fmt4)
    cp 26
    jr nc,.engine
    cp 22
    jr nz,.sized
    ld a,(rt_files5+5)
    or a
    jr z,.sized
.engine:
    ; Fixed-size engine title or VTX with at least one full input page.
    push bc
    push de
    ld c,0
    jr .character
.sized:
    push bc
    push de
    ld c,0
.again:
    ld a,d
    cp #c0
    jr c,.reject
    ld h,d
    ld l,e
    res 7,h
    res 6,h
    push de
    ld de,(rt_size)
    or a
    sbc hl,de
    pop de
    jr nc,.reject
.character:
    ld a,(de)
    or a
    jr z,.break
    cp 32
    jr c,.reject
    cp 127
    jr nc,.reject
    cp 32
    jr z,.space
    inc c
.space:
    inc de
    ld a,(fmt4)
    cp 26
    jr nc,.unchecked
    cp 22
    jr nz,.more
    ld a,(rt_files5+5)
    or a
    jr z,.more
.unchecked:
    djnz .character
    jr .break
.more:
    djnz .again
.break:
    ld a,c
    or a
    jr z,.reject
    scf
    jr .out
.reject:
    or a
.out:
    pop de
    pop bc
    ret
.sig: db "ASM COMPILATION OF "
rt_title_ptr: dw 0
