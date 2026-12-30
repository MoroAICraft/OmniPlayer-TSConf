ink_map18:
    ld a,(layer18)
    dec a
    jp nz,menu_ink18
    ; The decoder can own the low window for dynamic Info and MP3 updates.
    ld a,h
    cp #4b
    ret c
    cp #5a
    ret nc
    cp #53
    jr nz,.text
    ld a,l
    cp 10
    jr c,.value
    cp 80
    jr nc,.value
    ld a,c
    cp 11
    ld c,#20
    ret nz
    ld c,#2b
    ret
.text:
    ld a,c
    cp 16
    jr nc,.key
    cp 9
    jr nz,.value
    ld a,h
    cp #58
    jr z,.key
    cp #55
    jr z,.key
    cp #4b
    jr nz,.value
    ld a,l
    cp 21
    jr c,.key
.value:
    push hl
    push de
    ld e,c
    ld d,0
    ld hl,info_inks18
    add hl,de
    ld c,(hl)
    pop de
    pop hl
    ret
.key:
    ld c,#3c
    ret
info_inks18: db #11,#12,#10,#13,#10,#13,#16,#1a,#18,#13,#1a,#12,#1d,#1d,#13,#1a
