; Classic theme. Coordinates are native character cells, 90 by 36.
title_addr:
    ld a,(dir_level)
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld de,titles
    add hl,de
    ret
save_title:
    call title_addr
    ex de,hl
    assert selected_name == current+10
    ld hl,current+9
    ld a,(hl)
    inc hl
    or a
    jr z,.terminate             ; never run LDIR with BC=0 on a blank SFN
    ld b,0
    cp 32
    jr c,.normal
    sub 30
    ld c,a
    add hl,bc
    ld a,9
    ld (de),a
    inc de
    ld a,30
.normal:
    ld c,a
    ldir
.terminate:
    xor a
    ld (de),a
    ret
chrome:
    call wipe
    call device_label
    call labels18
    labelrow18 39,1,9,msg_title
    labelrow18 52,1,5,verlabel
    db 0

    ld hl,#4301
    ld bc,#2c0b
    ld de,#1b01
    call box
    ld hl,#432d
    ld bc,#2c0f
    ld de,#1b01
    call box
    label18 62,3,15,msg_list
    call root_label
    ld a,(dir_level)
    or a
    jr z,.root
    cp 1
    jr z,.path
    ld de,ell
    call print
.path:
    push hl
    call title_addr
    ex de,hl
    pop hl
    ld c,11
    call print
.root:
    ld a,' '
    call put
    ld hl,#5d01
    ld c,11
    call divider
    ld c,15
    call divider
    call panel_head18
    xor a
    ld (wide),a
    ret
divider:
    ld a,7
    call put
    ld b,42
    ld a,1
    call fill
    ld a,8
    jp put

draw_rows:
    ld a,(right)
    or a
    jp nz,pl_draw
    ld hl,(viewtop)
    ld (rowid),hl
    ld a,#44
.loop:
    ld (row),a
    ld hl,(rowid)
    ld de,(count)
    or a
    sbc hl,de
    jr nc,.blank
    add hl,de
    call showrow
    jr .next
.blank:
    ld a,(row)
    ld h,a
    ld l,2
    ld bc,#2a00
    ld a,32
    call fill
.next:
    ld hl,(rowid)
    inc hl
    ld (rowid),hl
    ld a,(row)
    inc a
    cp #5d
    jr c,.loop
    ld hl,(items)
    ld a,h
    or l
    jp nz,footer
    ld de,msg_nopt
    ld a,(has_content)
    or a
    jr nz,.explain
    ld de,msg_none
.explain:
    ld hl,#4603
    ld c,5
    call print
    jp footer
showrow:
    push hl
    call fetch
    pop hl
    ld de,(cursor)
    or a
    sbc hl,de
    ld c,7
    jr nz,.plain
    ld c,#8f
.plain:
    add hl,de
    ld de,(viewtop)
    or a
    sbc hl,de
    ld a,l
    add a,#44
    ld h,a
    ld l,2
show_name:
    push hl
    ld b,42
    ld a,32
    call fill
    pop hl
    call mark18
    inc l
    ld de,selected_name
    ld b,22
    ld a,h
    cp #5e
    jr nz,.common
    ld a,(current+7)
    push hl
    ld hl,current+8
    or (hl)
    pop hl
    jr z,.common
    ld b,16
    ld a,(current+9)
    cp 29
    jr .check
.common:
    ld a,(current+9)
    cp 35
.check:
    jr nc,.long
    call print
    jr .size
.long:
    call print_n
    ld a,9
    call put
    ld a,(current+9)
    sub 11
    ld e,a
    ld d,0
    push hl
    ld hl,selected_name
    add hl,de
    ex de,hl
    pop hl
    call print
.size:
    bit 7,c
    jr nz,.selected
    ld c,5
.selected:
    ld l,38
    ld a,(current)
    bit 4,a
    jr z,.file
    call dir18
    ld de,msg_dir
    jp print
.file:
    ld de,(current+5)
    ld a,(current+7)
    ld b,a
    ld a,(current+8)
    or b
    ld l,42
    jp z,decimal
    ld a,h
    cp #5e
    jp z,full_size
    jp size7a
footer:
    ld hl,#4207
    ld bc,#1e00
    ld a,32
    call fill
    ld hl,(count)
    ld a,h
    or l
    jr z,.nomusic
    ld hl,(cursor)
    call fetch
    ld hl,#5e02
    ld c,15
    call show_name
    ld a,(current)
    bit 4,a
    jr nz,.dir
    call is_gpl
    jr z,.dir
    label18 7,2,7,msg_file
    ld hl,(cursor)
    ld de,(firstfile)
    or a
    sbc hl,de
    inc hl
    ex de,hl
    ld hl,#420c
    call unsigned
    ld de,msg_of
    call print
    ld de,(files)
    call unsigned
    ld de,k_play
    jr .finish
.nomusic:
    xor a
    ld (current+9),a
.dir:
    ld hl,#4207
    ld de,(files)
    ld c,7
    call unsigned
    ld de,msg_files
    ld a,(files+1)
    or a
    jr nz,.many
    ld a,(files)
    dec a
    jr nz,.many
    ld de,msg_one
.many:
    call print
    ld de,k_open
.finish:
    push de
    ld a,(truncated)
    or a
    jr z,.good
    ld de,msg_more
    ld c,12
    call print
.good:
    ld hl,#4207
    ld b,30
    call caption_ink
    call clear_status
    pop de
    ld a,(searching)
    or a
    jp nz,find_hints
    call hints
playing_footer:
    ; Only extend a name that Info does not already display in full.
    ld a,(current+9)
    cp 71
    jr nc,long_footer
    or a
    ret z
    ld b,a
    ld hl,selected_name
    ld de,#4d0a
.same:
    ld a,(hl)
    or a
    call m,display_alias
    ld c,a
    ld a,(de)
    cp c
    jr nz,long_footer
    inc de
    inc hl
    djnz .same
    ret
long_footer:
    ld a,(right)
    or a
    jr z,.left
    ld a,(current+9)
    cp 41
    jr .full
.left:
    ld a,(current+7)
    ld hl,current+8
    or (hl)
    ld a,(current+9)
    jr z,.regular
    cp 29
    jr .full
.regular:
    cp 35
.full:
    ret c
    ld de,selected_name
    ld hl,#6002
    ld c,15
    cp 87
    jp c,strip_name
    push af
    ; A shared full-width frame for exactly two or three lines.
    ld a,1
    ld (wide),a
    ld hl,#5e01
    ld d,3
.wipe:
    push hl
    ld bc,#5800
    ld a,32
    call fill
    pop hl
    inc h
    dec d
    jr nz,.wipe
    ld hl,#5d01
    ld bc,#580b
    ld de,#0201
    ld a,(current+9)
    cp 173
    jr c,.sized
    inc d
.sized:
    call box
    label18 3,29,11,msg_full
    ld de,selected_name
    ld hl,#5e02
    ld c,15
    ld b,86
    call print_n
    ld hl,#5f02
    pop af
    cp 173
    jp c,print
    ld b,86
    call print_n
    ld hl,#6002
    jp print
clear_status:
    call clear_band
    ld hl,#6201
    ld bc,#5800
    ld a,32
    jp fill
clear_band:
    ld a,(wide)
    or a
    jr z,.clear
    xor a
    ld (wide),a
    ld hl,#5d01
    ld c,11
    call divider
    ld c,15
    call divider
    ld hl,#5e01
    ld bc,#5800
    ld a,32
    call fill
    ld hl,#5e01
    ld c,11
    call bottom
    ld c,15
    call bottom
    call restore_pair
.clear:
    ld hl,#6001
    ld bc,#5800
    ld a,32
    call fill
    inc h
    ld l,1
    ld b,88
    call fill
    jp strip_restore
bottom:
    ld a,2
    call put
    ld a,l
    add a,42
    ld l,a
    ld a,11
    call put
    inc h
    ld a,l
    sub 44
    ld l,a
    ld a,5
    call put
    ld b,42
    ld a,1
    call fill
    ld a,6
    call put
    dec h
    ret

; Print unpadded 16-bit count at HL and advance HL.
unsigned:
    push hl
    ; Keep the terminator outside the 496-byte centred-text scratch.
    ld hl,#7145
    ld b,6
.digit:
    ld (hl),0
    dec l
    djnz .digit
    ld hl,#7144
    call decimal
    inc l
    ex de,hl
    pop hl
    ld b,5
    jp print_n
hints:
    call main_hints
    ld a,(truncated)
    or a
    ret z
    ld de,msg_limit
    cp 1
    jr z,.alert
    ld de,msg_mem
.alert:
    ld hl,#4102
    ld c,12
    jp print

row: db 0
rowid: dw 0
wide: db 0
selected_name equ current+10
msg_full: db " Full name ",0
msg_title: db " OmniPlayer ",0
; Use the same six-cell field as TS-17b (and render the final space).
verlabel: db "TS-19h",0
sdlabel: db "SD1",0
msg_list: db " Playlist ",0
msg_empty: db "Playlist is empty",0
msg_zero_list: db "0 tracks",0
msg_file: db "File ",0
msg_files: db " files",0
msg_one: db " file",0
msg_more: db "+",0
msg_of: db " of ",0
msg_none: db "Folder is empty",0
msg_nopt: db "No music files found",0
msg_dir: db "<DIR>",0
rootlabel: db " SD:/",0
ell: db 9,"/",0
k_pg: db "Left/Right",0
k_page: db "-Page",0
k_enter: db "Enter",0
k_play: db "-Play",0
k_open: db "-Open",0
k_find: db "F",0
k_search: db "-Find",0
k_back: db "Esc",0
k_parent: db "-Parent",0
k_retry: db "R",0
k_reload: db "-Rescan",0

full_size:
    ld hl,#5e20
    ld b,11
    ld a,32
    call fill
    ld hl,(current+7)
    ld de,(current+5)
    ld ix,#5e2a
.digit:
    ld b,32
    xor a
.bit:
    sla e
    rl d
    adc hl,hl
    rla
    cp 10
    jr c,.low
    sub 10
    inc e
.low:
    djnz .bit
    add a,'0'
    ld (ix+0),a
    push hl
    push ix
    pop hl
    set 7,l
    ld (hl),c
    pop hl
    dec ix
    ld a,h
    or l
    or d
    or e
    jr nz,.digit
    ret
