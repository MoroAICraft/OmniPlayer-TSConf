;; Only the 62 extra Find tiles (codes 194..255) are shared with
;; the filename and loading message. The two states never coexist.
;; Build the line outside visible VRAM. Keep the #13 mapping, screen
;; font, panel frames and header glyphs intact while composing it.
;; #7200..#73ef is disjoint from #7140..45, #73f0..f4 and titles.
strip_pixels equ #7200
    assert strip_pixels+62*8 <= #73f0
    assert query+45 <= #7140 && #73f5 <= titles
strip_count: db 0

strip_bytes: dw 0
strip_left: db 0
strip_name:
    ld (strip_left),a
    ld bc,#13af
    ld a,#21
    out (c),a
    ld hl,strip_upper
    ld de,strip_upper+1
    ld bc,194+256-1
    ld (hl),0
    ldir
    xor a
    ld (strip_count),a
    ld hl,strip_pixels
    ld (strip_bytes),hl
    ld de,selected_name
    ld hl,strip_line
.next:
    push hl
    ld a,(de)
    inc de
    push de
    or a
    call m,display_alias
    cp 194
    jp nc,.bad
    ld c,a
    ld b,0
    ld hl,strip_upper
    add hl,bc
    ld a,(hl)
    or a
    jr nz,.present
    call .reserve
    jp c,.bad
    ld h,b
    ld l,c
    add hl,hl
    add hl,hl
    add hl,hl
    ld bc,face
    add hl,bc
    xor a
    ld (de),a
    inc de
    ld (de),a
    inc de
    ld bc,6
    ldir
    ld (strip_bytes),de
    ld a,(strip_count)
    add a,193
    jr .fragment
.present:
    ld h,b
    ld l,c
    add hl,hl
    add hl,hl
    add hl,hl
    ld bc,face+6
    add hl,bc
.fragment:
    ld (strip_hi),a
    ld c,(hl)
    inc hl
    ld b,(hl)
    ld a,c
    or b
    ld a,32
    jr z,.put
    ; A perfect hash of the two tail bytes for this font (build.py).
    ld a,c
    rlca
    rlca
    xor b
    ld e,a
    ld d,0
    ld hl,strip_lower
    add hl,de
    ld a,(hl)
    or a
    jr nz,.put
    call .reserve
    jp c,.bad
    ld a,c
    ld (de),a
    inc de
    ld a,b
    ld (de),a
    inc de
    ld b,6
    xor a
.tail:
    ld (de),a
    inc de
    djnz .tail
    ld (strip_bytes),de
    ld a,(strip_count)
    add a,193
.put:
    pop de
    pop hl
    ld (hl),a
    inc hl
    ld a,(strip_hi)
    ld (hl),a
    inc hl
    ld a,l
    sub low strip_line
    srl a
    ld c,a
    ld a,(strip_left)
    cp c
    jp nz,.next
    ld hl,(strip_bytes)
    ld de,-strip_pixels
    add hl,de
    ld b,h
    ld c,l
    ld hl,strip_pixels
    call strip_show
    ld hl,strip_line
    ld de,#6002
    ld a,(strip_left)
    ld b,a
.draw:
    inc d
    ld a,(hl)
    ld (de),a
    inc hl
    set 7,e
    ld a,15
    ld (de),a
    dec d
    ld (de),a
    res 7,e
    ld a,(hl)
    ld (de),a
    inc hl
    inc e
    djnz .draw
    ret
.bad:
    pop de
    pop hl
    ; Even a contrived name with >62 distinct fragments is never clipped.
    ld de,selected_name
    ld hl,#6002
    ld c,15
    jp print
.reserve:
    ld a,(strip_count)
    cp 62
    ccf
    ret c
    inc a
    ld (strip_count),a
    add a,193
    ld (hl),a
    ld de,(strip_bytes)
    ret
strip_hi: db 0

strip_busy:
    ld hl,strip_words
    ld de,strip_pixels
    ld bc,256
    push bc
    ldir
    pop bc
    ld hl,strip_pixels
    jp strip_show

