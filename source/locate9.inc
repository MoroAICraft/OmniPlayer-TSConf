 ; SD1 shortcut search. #16 is in the top window only while Options
 ; holds #23 in window zero. Never borrow the browser or playlist index.
 ; At most 31 saved parents (also the OPLINK07 path limit). Keep the
 ; sector cursor and the FAT loop detector, not a sector per parent.
seek9:
    xor a
    ld (depth9),a
    ld (seen9),a
    ld (skipped9),a
    ; The standard installation and a root executable take priority
    ; over an expensive tree walk. Names here are FAT short components.
    ld (preferred9),a
    call fs_root
    ld bc,omni9
    call fs_find
    jr nz,.root
    bit 4,(ix+11)
    jr z,.root
    call fs_cluster
    ld bc,app_sfn
    call fs_find
    jr nz,.root
    call full9
    jr nz,.root
    ld a,1
    ld (preferred9),a
.root:
    call fs_root
    ld bc,app_sfn
    call fs_find
    jr nz,.offer
    call full9
    jp z,already9
.offer:
    ld a,(preferred9)
    or a
    jr z,.walk
    ld (depth9),a
    ld (seen9),a
    ld hl,omni9
    ld de,components9
    ld bc,11
    ldir
    call offer9
    call verify_volume
    xor a
    ld (depth9),a
.walk:
    ld hl,components9
    ld (lk_tip9),hl
    ld hl,frames9
    ld (frame9),hl
    ld hl,0
    ld (budget9),hl
    ld a,4
    ld (budget9+2),a
    call search_notice9
    call fs_root
.down:
    ld ix,(frame9)
    ld (ix+0),l
    ld (ix+1),h
    ld (ix+2),e
    ld (ix+3),d
    call start_cluster
.sector:
    call readkey
    cp 'X'
    jp z,cancel9
    ld hl,(budget9)
    ld a,h
    or l
    jr nz,.debit
    ld a,(budget9+2)
    or a
    jp z,limit9
    dec a
    ld (budget9+2),a
.debit:
    dec hl
    ld (budget9),hl
    call nextsector
    jp c,.up
    ld ix,blk
.row:
    ld a,(ix+0)
    or a
    jp z,.up
    cp #e5
    jr z,.next
    cp '.'
    jr z,.next
    bit 3,(ix+11)
    jr nz,.next
    bit 4,(ix+11)
    jr nz,.folder
    push ix
    pop hl
    ld de,app_sfn
    ld b,11
    call compare
    jr nz,.next
    ld a,(preferred9)
    or a
    jr z,.inspect
    ld a,(depth9)
    cp 1
    jr nz,.inspect
    ld hl,components9
    ld de,omni9
    ld b,11
    call compare
    jr z,.next
.inspect:
    call save9
    call full9
    jr nz,.restore
    ld a,(depth9)
    or a
    jp z,already9
    ld (seen9),a
    call offer9
    call verify_volume
    call search_notice9
.restore:
    call restore9
.next:
    ld bc,32
    add ix,bc
    ld a,ixh
    cp high (blk+512)
    jr c,.row
    jp .sector
.folder:
    ld a,(depth9)
    cp 31
    jr nc,.bad
    call fs_cluster
    ld a,d
    or e
    or h
    jr nz,.valid
    ld a,l
    cp 2
    jr c,.bad
.valid:
    push de
    push hl
    ld (child9),hl
    ld (child9+2),de
    ld a,(depth9)
    inc a
    ld c,a
    ld hl,frames9
.check:
    push hl
    push bc
    ld de,child9
    ld b,4
    call compare
    pop bc
    pop hl
    jr z,.cycle
    ld de,32
    add hl,de
    dec c
    jr nz,.check
    push hl
    call save9
    pop hl
    ld (frame9),hl
    push ix
    pop hl
    ld de,(lk_tip9)
    ld bc,11
    ldir
    ld (lk_tip9),de
    ld hl,depth9
    inc (hl)
    pop hl
    pop de
    jp .down
.cycle:
    pop hl
    pop de
.bad:
    ld a,1
    ld (skipped9),a
    jp .next
.up:
    ld a,(depth9)
    or a
    jp z,finished9
    dec a
    ld (depth9),a
    ld hl,(lk_tip9)
    ld de,-11
    add hl,de
    ld (lk_tip9),hl
    ld hl,(frame9)
    ld de,-32
    add hl,de
    ld (frame9),hl
    jp .restore

save9:
    ld hl,(frame9)
    ld de,4
    add hl,de
    ex de,hl
    ld hl,cluster
    ld bc,9
    ldir
    ld hl,anchor
    ld bc,8
    ldir
    ld hl,lastlba
    ld bc,4
    ldir
    push ix
    pop hl
    ex de,hl
    ld (hl),e
    inc hl
    ld (hl),d
    ret
restore9:
    ld hl,(frame9)
    ld de,4
    add hl,de
    ld de,cluster
    ld bc,9
    ldir
    ld de,anchor
    ld bc,8
    ldir
    ld de,lastlba
    ld bc,4
    ldir
    ld e,(hl)
    inc hl
    ld d,(hl)
    push de
    ld hl,(lastlba)
    ld de,(lastlba+2)
    call readblk
    pop ix
    ret
    assert lba == cluster+5 && period == anchor+6

; A folder or the short loader cannot qualify as the complete program.
full9:
    ld a,(ix+11)
    and #18
    ret nz
    push ix
    pop hl
    ld de,28
    add hl,de
    ld de,size9
    ld b,4
    call compare
    ret nz
    call fs_cluster
    call start_cluster
    call nextsector
    jr c,.no
    ld hl,blk
    ld de,app_id
    ld b,44
    call compare
    ret nz
    ld hl,blk+256
    ld de,app_blocks
    ld b,6
    jp compare
.no:
    ld a,1
    or a
    ret
size9: dd #f0400

search_notice9:
    ld de,searching9
    call dialog
    labelat 16,19,11,cancel_text
    ld c,#30
    jp shade_dialog
offer9:
    ld hl,#4a0b
    ld b,68
    ld d,15
    call erase_rect
    ld hl,#4a0b
    ld bc,#440b
    ld de,#0d01
    call box
    labelat 14,10,11,choose9
    labelat 15,12,15,prompt9
    ld hl,components9
    ld de,lk_caption9+5
    ld a,(depth9)
.part:
    push af
    ld b,8
    call .field
    ld a,(hl)
    cp 32
    jr z,.ext
    ld a,'.'
    ld (de),a
    inc de
.ext:
    ld b,3
    call .field
    ld a,'/'
    ld (de),a
    inc de
    pop af
    dec a
    jr nz,.part
    ld hl,tail9
    ld bc,9
    ldir
    ld hl,#4e0f
    ld de,lk_caption9
    ld c,9
.line:
    ld b,60
    call print_n
    ld a,(de)
    or a
    jr z,.keys
    inc h
    ld l,15
    jr .line
.field:
    ld a,(hl)
    inc hl
    cp 32
    jr z,.space
    ld (de),a
    inc de
.space:
    djnz .field
    ret
.keys:
    labelat 15,22,#90,key_y
    labelat 16,22,7,yes9
    labelat 35,22,#90,no9
    labelat 36,22,7,next9
    labelat 62,22,#90,k_back
    labelat 65,22,7,q_cancel
    ld hl,#4a8b
    ld de,#0f44
    ld c,#30
    call shade_window
.ask:
    call wait_frame
    call readkey
    cp 'X'
    jp z,cancel9
    cp 'Y'
    jr z,.select
    cp 'Q'
    jr nz,.ask
    call draw_options
    call shade_options
    ret
.select:
    ; Check every short component again after user interaction.
    call verify_volume
    ld bc,components9
    ld a,(depth9)
    ld (link_path9),a
    call fs_root
    ld a,(depth9)
.verify:
    push af
    push bc
    call fs_find
    jp nz,changed9
    bit 4,(ix+11)
    jp z,changed9
    call fs_cluster
    pop bc
    push hl
    ld hl,11
    add hl,bc
    ld b,h
    ld c,l
    pop hl
    pop af
    dec a
    jr nz,.verify
    ld bc,app_sfn
    call fs_find
    jp nz,changed9
    call full9
    jp nz,changed9
    ld hl,components9
    ld de,link_path9+1
    ld bc,31*11
    ldir
    jp link_submit
cancel9:
    jp redraw_pair
finished9:
    ld a,(skipped9)
    or a
    jr nz,limit9
    ld a,(seen9)
    or a
    jp z,not_source
    ld de,none9
    jr inform9
already9:
    ld de,root9
inform9:
    ; Normal end of a read-only check, same color as a successful link.
    ld sp,#7fff
    call dialog
    labelat 16,19,#90,k_back
    labelat 19,19,7,nav_done
    ld c,#30
    call shade_dialog
    jp dismiss
limit9:
    ld de,limited9
    jp panel_notice
changed9:
    ld de,lost9
    jp panel_notice
searching9: db "Looking for OMNI.SPG on SD1...",0
choose9: db " Root shortcut ",0
prompt9: db "Create or update SD1:/OMNI.SPG for this player?",0
yes9: db "-Use this copy",0
no9: db "N",0
next9: db "-Find next",0
root9: db "The full player is already at SD1:/OMNI.SPG.",0
none9: db "No more players found. Run Create root shortcut to retry.",0
limited9: db "Search incomplete. Check nested folders or card.",0
lost9: db "Player changed. Check SD1 and try again.",0
tail9: db "OMNI.SPG",0
omni9: db "OMNI       "
preferred9: db 0
depth9: db 0
seen9: db 0
skipped9: db 0
lk_tip9: dw 0
frame9: dw 0
budget9: ds 3
child9: ds 4
components9: ds 31*11
lk_caption9: db "SD1:/"
    ds 31*13+10
frames9: ds 32*32
