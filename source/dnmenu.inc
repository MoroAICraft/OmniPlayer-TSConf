;; UI bank #23. No playback entry may follow a pointer to this bank.
palette18:
    dw #a12a,#eb5a,#90c7,#84cc,#b6b6,#df19,#8129,#f7bd,#ab1f,#cbdf,#8443,#b3d8,#ff8e,#d400,#c39f,#ffff
    assert $-palette18 == 32
gate18:
    xor a
    ld (layer18),a
    ld a,h
    cp high palette18
    ld de,0
    ld a,0
    jr z,.use
    ld d,+(rawput18-put-2) & 255
    ld e,+(rawprint18-print_n-2) & 255
    ld a,+(rawfill18-fill-2) & 255
.use:
    ld (fill+1),a
    ld a,d
    ld (put+1),a
    ld a,e
    ld (print_n+1),a
    ret
shade18:
    ld a,(theme)
    cp 2
    ret z
    jp shade_row18
dialog18:
    ld a,2
    ld (layer18),a
shadow18:
    ld a,(theme)
    cp 2
    ret nz
    push hl
    push de
    push bc
    ld a,l
    add a,b
    or #80
    ld l,a
.edge:
    inc h
    ld (hl),#aa
    dec d
    jr nz,.edge
.bottom:
    ld (hl),#aa
    dec l
    djnz .bottom
    pop bc
    pop de
    pop hl
    ret
player18:
    ld hl,#4b07
    ld b,76
    ld d,15
    call shadow18
    jp info_window
menu_ink18:
    ld a,c
    cp #8f
    jr nz,.key
    ld c,#8a
    ret
.key:
    cp #90
    jr nz,.check
    ld c,#3c
    ret
.check:
    cp #df
    ret z
    ld a,(layer18)
    or a
    jr nz,.dialog
    ld a,h
    cp #62
    jr nz,.browser
    ld c,#1a
    ret
.browser:
    cp #41
    jr nz,.frame
    ld a,c
    cp 9
    ret nz
    ld c,12
    ret
.frame:
    ld a,c
    cp 11
    jr nz,.other
    ld c,4
    ret
.other:
    cp 15
    ret nz
    ld a,h
    cp #43
    jr z,.grey
    cp #5d
    jr z,.grey
    cp #5f
    jr z,.grey
    ld a,l
    cp 45
    jr z,.grey
    cp 88
    ret nz
.grey:
    ld c,5
    ret
.dialog:
    ld a,c
    cp #35
    jr nz,.on
    ld c,#52
    ret
.on:
    cp #39
    jr nz,.sel
    ld c,#6f
    ret
.sel:
    cp #93
    jr nz,.lookup
    ld c,#3f
    ret
.lookup:
    cp 9
    jr z,.cap
    cp 11
    jr nz,.table
.cap:
    ld a,h
    cp #47
    jr c,.title
    and #fb
    cp #4a
    jr nz,.table
    ld a,l
    cp 14
    jr c,.table
.title:
    ld a,l
    cp 11
    jr c,.table
    cp 41
    jr nc,.table
    ld c,#3c
    ret
.table:
    ld a,c
    and 15
    push hl
    push de
    ld hl,dialog_inks18
    ld e,a
    ld d,0
    add hl,de
    ld c,(hl)
    pop de
    pop hl
    ret
dialog_inks18:
    db #11,#12,#12,#13,#10,#13,#16,#1a,#18,#13,#1a,#12,#1d,#1d,#13,#1a
dir18:
    ld a,(theme)
    cp 2
    ret nz
    bit 7,c
    ret nz
    ld c,9
    ret
panel_head18:
    call pl_background
    ld a,(theme)
    cp 2
    ret nz
    ld bc,#6c0c
titles18:
    ld hl,#4303
    call .one
    ld l,62
    ld b,c
.one:
    ld a,(hl)
    cp 5                ; border 1/4 ends the title, glyph 9 is an ellipsis
    ret c
    set 7,l
    ld (hl),b
    res 7,l
    inc l
    jr .one
focus18:
    ld hl,#4381
    ld d,29
.line:
    push hl
    ld b,88
.cell:
    ld a,(hl)
    cp 4
    jr nz,.f
    ld (hl),5
    jr .next
.f:
    cp 5
    jr nz,.selected
    res 7,l
    ld a,(hl)
    set 7,l
    cp 12
    jr nc,.next
    ld (hl),4
    jr .next
.selected:
    cp #8a
    jr nz,.next
    ld (hl),#25
.next:
    inc l
    djnz .cell
    pop hl
    inc h
    dec d
    jr nz,.line
    ld bc,#0c6c
    jr titles18
dn_added18:
    ld a,(theme)
    cp 2
    ret nz
    ld hl,(cursor)
    jp showrow
; Match the actual directory record address, sector and fingerprint.
; Scan at most 40 entries, never reopen the file or read the disk.
mark18:
    ld a,(theme)
    cp 2
    ret nz
    ld a,h
    cp #5e
    ret z
    ld a,(current)
    bit 4,a
    jr z,.song
    jp dir18
.song:
    ld a,(disk_id)
    push hl
    ld hl,pl_disk
    cp (hl)
    pop hl
    jr nz,.finish
    ld a,(pl_count)
    or a
    jr z,.finish
    push hl
    push bc
    push af
    call pl_bank
    ld hl,plbase
    pop af
.test:
    push af
    push hl
    ld de,current-8
    ld b,8
    call compare
    pop hl
    jr z,.match
    ld de,plstride
    add hl,de
    pop af
    dec a
    jr nz,.test
    pop bc
    pop hl
    jr .finish
.match:
    pop af
    pop bc
    pop hl
    push bc
    bit 7,c
    ld c,#0b
    jr z,.plus
    ld c,#6b
.plus:
    ld (hl),'+'
    set 7,l
    ld (hl),c
    res 7,l
    pop bc
.finish:
    ret

labels18:
    ex (sp),hl
    ld a,(hl)
    inc hl
    or a
    jr z,.end
    ld c,a
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    ld a,(hl)
    inc hl
    ld b,(hl)
    inc hl
    ex (sp),hl
    ld l,a
    ld h,b
    call print
    jr labels18
.end:
    ex (sp),hl
    ret
label_one18:
    ex (sp),hl
    ld c,(hl)
    inc hl
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    ld a,(hl)
    inc hl
    ld b,(hl)
    inc hl
    ex (sp),hl
    ld l,a
    ld h,b
    jp print


last_cell18:
    ld a,(theme)
    cp 2
    ld a,11
    jr nz,.write
    ld a,#2b
.write:
    ld (#53cf),a
    ret

; Only DN covers one additional row. Use the existing overlay store,
; transferring 90 visible bytes in each half-row. No access to padding.
    assert 32*90 <= info_bytes18
save_view18:
    ld a,(theme)
    cp 2
    jr nz,plain_copy18
    ld a,1              ; use only the resident ink path during preparation
    ld (layer18),a
    ld a,32
.loop:
    ld bc,90
    ldir
    ld c,38
    add hl,bc
    dec a
    jr nz,.loop
    ret
restore_view18:
    ld a,(theme)
    cp 2
    jr nz,plain_copy18
    ld a,32
.loop:
    ld bc,90
    ldir
    ld c,38
    ex de,hl
    add hl,bc
    ex de,hl
    dec a
    jr nz,.loop
    ret
plain_copy18:
    ld bc,info_bytes18
    ldir
    ret

cd_entry18:
    ld hl,palette
    call set_palette.copy
    jp cd8_start
    assert (high palette18) != (high palette) && (high palette18) != (high blue)
