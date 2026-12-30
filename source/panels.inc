; TS-03. Both panels use the same movement, search, Info and PT3 player.
; Swap the numeric view only. Keep the two FAT caches and cwd independent.
plpage equ #ba
plbuf equ #c000
plbase equ #ca00
plstride equ 320
    assert plbase+40*plstride <= #fc00
right: db 0
pl_state: ds state_size
pl_cursor: dw 0
pl_top: dw 0
pl_count equ pl_state+count-state
pl_files equ pl_state+files-state
pl_items equ pl_state+items-state
pl_dirty: db 0
pl_disk: db 0
pl_volume: ds 90
inactive: db 0
dir_access: ds 31
dir_names: ds 31*11
remember_component:
    ld a,(dir_level)
    ld e,a
    ld d,0
    ld hl,dir_access
    add hl,de
    ld a,(ix+11)
    ld (hl),a
    push ix
    pop hl
    ld de,dir_names
    ld a,(dir_level)
    or a
    jr z,.save
    ld b,a
.add:
    push bc
    ld bc,11
    ex de,hl
    add hl,bc
    ex de,hl
    pop bc
    djnz .add
.save:
    ld bc,11
    ldir
    ret

pl_active: db plpage
pl_bank:
    ld a,(pl_active)
    ld bc,#13af
    out (c),a
    ret
pl_record:
    ; HL = 0..39. Record header starts at payload + 8.
    call pl_bank
    ld h,l
    ld l,0
    ld d,h
    ld e,l
    srl h
    rr l
    srl h
    rr l
    add hl,de
    ld de,plbase+8
    add hl,de
    ret
pl_path:
    ; A = 0..39. Return HL = GPL path.
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    ld d,h
    ld e,l
    add hl,hl
    add hl,de
    add hl,hl
    add hl,hl
    add hl,de
    ld de,plbuf+6
    add hl,de
    ret

swap_view:
    ld a,(right)
    xor 1
    ld (right),a
    ld hl,pl_state
    ld de,state
    ld b,state_size
    call .swap
    ld hl,pl_cursor
    ld de,cursor
    ld b,4
.swap:
    ld a,(de)
    ld c,(hl)
    ld (hl),a
    ld a,c
    ld (de),a
    inc hl
    inc de
    djnz .swap
    ret
to_left:
    ld a,(right)
    or a
    ret z
    jp swap_view
to_right:
    ld a,(right)
    or a
    ret nz
    jp swap_view
pl_set_size:
    ld l,a
    ld h,0
    ld (pl_count),hl
    ld (pl_items),hl
    ld (pl_files),hl
    ret
pl_change:
    ld a,1
    ld (pl_dirty),a
    ret

panel_commands:
    cp 'C'
    jp z,cd8_open
    cp '?'
    jp z,show_help
    cp 'O'
    jp z,options
    cp 'I'
    jp z,drive_menu
    cp 'T'
    jp z,tab_panel
    cp 'W'
    jp z,save_list
    cp 'B'
    jp z,ask_clear
    cp 'S'
    jp z,edit_list
    cp 'X'
    jr z,.esc
    cp 'R'
    jr z,.reload
    cp 'E'
    jp z,check_open
    ret
.esc:
    ld a,(right)
    or a
    jp nz,tab_panel
    ld a,(dir_level)
    or a
    jp z,root_exit
    ld a,'X'
    ret
.reload:
    ld a,(right)
    or a
    jp nz,panel_idle
    ld a,'R'
    ret
; Dispatchers jump out of CALLs. Never leave a stale return address.
panel_idle:
    ld sp,#7fff
    jp read_loop
tab_panel:
    ld sp,#7fff
    call clear_status
    call swap_view
    jp redraw_pair
redraw_pair:
    ld sp,#7fff
    call set_palette
    call repaint18
    jp panel_idle
repaint18:
    ld a,(right)
    push af
    call to_left
    call chrome
    call draw_rows
    pop af
    or a
    ret z
    call clear_status
    call to_right
    call pl_focus
    jp draw_rows
pl_focus:
    ; Swap only colours of the two panel borders and their titles.
    ld a,(theme)
    cp 2
    jp z,focus18
    ld hl,#4381
    ld d,29
.line:
    push hl
    ld b,88
.char:
    ld a,(hl)
    cp 11
    jr z,.white
    cp 15
    jr nz,.next
    ld a,h
    cp #43
    jr z,.yellow
    cp #5d
    jr z,.yellow
    cp #5f
    jr z,.yellow
    ld a,l
    cp #ad
    jr z,.yellow
    cp #d8
    jr nz,.next
.yellow:
    ld (hl),11
    jr .next
.white:
    ld (hl),15
.next:
    inc l
    djnz .char
    pop hl
    inc h
    dec d
    jr nz,.line
    ; A visible but subdued selection on the inactive side.
    ld hl,(pl_cursor)
    ld de,(pl_top)
    or a
    sbc hl,de
    ld a,l
    cp 25
    ret nc
    add a,#44
    ld h,a
    ld l,#82
    ld b,42
.fade:
    ld a,(hl)
    cp #8f
    jr nz,.skip
    ld (hl),#25
.skip:
    inc l
    djnz .fade
    ret

; The playlist is kept in a dedicated page and never points into a sort arena.
pl_background:
    ld a,1
    ld (inactive),a
    call swap_view
    call pl_rows
    xor a
    ld (inactive),a
    call pl_foot
    jp swap_view
pl_draw:
    call pl_rows
    call pl_foot
    call clear_status
    ld a,(searching)
    or a
    jp nz,find_hints
    ld de,k_play
    call main_hints
    jp long_footer
pl_rows:
    ld hl,#42c8
    ld b,17
.zero:
    ld (hl),0
    res 7,l
    ld (hl),32
    set 7,l
    inc l
    djnz .zero
    ld de,(files)
    ld hl,#424f
    ld c,9
    call unsigned
    ld de,track_text
    ld c,5
    ld a,(files)
    cp 1
    jr nz,.number
    ld de,track_one
.number:
    call print
    ld hl,#424f
    ld b,10
    call caption_ink
    ld a,#44
    ld (pl_y),a
    ld hl,(viewtop)
    ld (pl_i),hl
.loop:
    ld hl,(pl_i)
    ld de,(count)
    or a
    sbc hl,de
    ld c,7
    jr nc,.fill
    add hl,de
    ld de,(cursor)
    or a
    sbc hl,de
    jr nz,.fill
    ld a,(inactive)
    or a
    ld c,#25
    jr nz,.fill
    ld c,#8f
.fill:
    ld a,(pl_y)
    ld h,a
    ld l,46
    ld b,42
    ld a,32
    call fill
    ld hl,(pl_i)
    ld a,(count)
    cp l
    jr z,.next
    jr c,.next
    push bc
    call pl_record
    ld de,10
    add hl,de
    ex de,hl
    pop bc
    ld a,(pl_y)
    ld h,a
    ld l,51
    ld b,36
    call print_n
    ld a,(pl_y)
    ld h,a
    ld l,48
    ld de,(pl_i)
    inc de
    bit 7,c
    jr nz,.num
    ld c,5
.num:
    call decimal
.next:
    ld hl,pl_i
    inc (hl)
    ld hl,pl_y
    inc (hl)
    ld a,(hl)
    cp #5d
    jr c,.loop
    ret
pl_foot:
    ld hl,#5e2e
    ld bc,#2a00
    ld a,32
    call fill
    ld a,(count)
    or a
    jr nz,.some
    ld (current+9),a
    label18 47,30,5,msg_empty
    ret
.some:
    ld hl,(cursor)
    call fetch
    ld hl,#5e2f
    ld de,selected_name
    ld bc,#280f
    jp print_n
restore_pair:
    ld a,(right)
    push af
    call to_left
    ld hl,(count)
    ld a,h
    or l
    jr z,.empty
    ld hl,(cursor)
    call fetch
    ld hl,#5e02
    ld c,15
    call show_name
.empty:
    call to_right
    call pl_foot
    pop af
    or a
    jp nz,fix_divider
    call to_left
    ld hl,(count)
    ld a,h
    or l
    ret z
    ld hl,(cursor)
    jp fetch
fix_divider:
    ld hl,#5d01
    ld c,15
    call divider
    ld c,11
    call divider
    ld hl,#5e01
    ld c,15
    call bottom
    ld c,11
    jp bottom
pl_i: dw 0
pl_y: db 0
track_text: db " tracks",0
track_one: db " track",0

edit_list:
    ld sp,#7fff
    ld a,(count)
    ld hl,count+1
    or (hl)
    jp z,panel_idle
    ld a,(right)
    or a
    jp nz,remove_track
    ld a,(current)
    bit 4,a
    jp nz,panel_idle
    call is_gpl
    jp z,panel_idle
    ld a,(pl_count)
    cp 40
    ld de,pl_full
    jp nc,panel_notice
    call check_volume
    call verify_entry
    call pl_bank
    ld a,(pl_count)
    push ix
    call pl_path
    ex de,hl
    pop ix
    call make_path
    ld a,(pl_count)
    ld l,a
    ld h,0
    call pl_record
    ld de,-8
    add hl,de
    ex de,hl
    ld hl,current-8
    ld bc,274
    ldir
    ld hl,bootid
    ld de,pl_volume
    ld bc,90
    ldir
    ld a,(disk_id)
    ld (pl_disk),a
    ld a,(pl_count)
    inc a
    call pl_set_size
    call pl_change
    call to_right
    ld hl,(count)
    dec hl
    call set_cursor
    call to_left
    call clear_status
    call pl_background
    call dn_added18
    call footer
    jp panel_idle
remove_track:
    ld a,(count)
    or a
    jp z,panel_idle
    ld hl,(cursor)
    call pl_record
    ld de,-8
    add hl,de
    push hl
    ld a,(cursor)
    call pl_path
    push hl
    ld a,(cursor)
    ld b,a
    ld a,(count)
    dec a
    sub b
    ld b,a
    pop de
    pop hl
    jr z,.done
.shift:
    push bc
    push hl
    ld hl,52
    add hl,de
    ld bc,52
    ldir
    pop hl
    ex de,hl
    push hl
    ld hl,plstride
    add hl,de
    ld bc,plstride
    ldir
    pop hl
    ex de,hl
    pop bc
    djnz .shift
.done:
    call to_left
    ld a,(pl_count)
    dec a
    call pl_set_size
    call pl_change
    call to_right
    ld hl,(count)
    ld a,h
    or l
    jr nz,.clamp
    ld (cursor),hl
    ld (viewtop),hl
.clamp:
    call clamp
    jp redraw_pair
ask_clear:
    ld sp,#7fff
    ld a,(right)
    push af
    call to_left
    ld a,(pl_count)
    or a
    jr z,.done
    ld de,clear_msg
    call confirm
    jr nz,.done
    call pl_empty
    call pl_change
.done:
    pop af
    or a
    call nz,to_right
    jp redraw_pair
pl_empty:
    xor a
    call pl_set_size
    ld (pl_cursor),hl
    ld (pl_top),hl
    ret
clear_msg: db "Clear the entire playlist?",0
pl_full: db "Playlist full - 40 tracks",0

main_hints:
    push de
    call labels18
    labelrow18 2,34,#90,k_tab
    labelrow18 5,34,7,t_pane
    labelrow18 12,34,#90,k_enter
    db 0
    pop de
    ld c,7
    call print
    label18 23,34,#90,k_space
    ld de,t_add
    ld a,(right)
    or a
    jr z,.left
    ld de,t_remove
.left:
    ld c,7
    call print
    call labels18
    labelrow18 36,34,#90,k_save
    labelrow18 37,34,7,t_save
    labelrow18 44,34,#90,k_find
    labelrow18 45,34,7,k_search
    labelrow18 52,34,#90,k_opt
    labelrow18 53,34,7,t_opt
    labelrow18 62,34,#90,k_drive
    labelrow18 63,34,7,t_drive
    labelrow18 71,34,#90,k_help
    labelrow18 72,34,7,t_help
    db 0
    jp cd8_hint
k_tab: db "Tab",0
t_pane: db "-Panel",0
k_space: db "Space",0
t_add: db "-Add",0
t_remove: db "-Remove",0
k_save: db "S",0
t_save: db "-Save",0
k_opt: db "O",0
t_opt: db "-Options",0
k_drive: db "D",0
t_drive: db "-Drive",0
k_help: db "H",0
t_help: db "-Help",0

panel_notice:
    ld sp,#7fff
    push de
    call dialog
    call labels18
    labelrow18 16,19,#90,k_back
    labelrow18 19,19,7,nav_done
    db 0
    pop de
    ld hl,link_ok
    or a
    sbc hl,de
    ld c,#d0
    jr nz,.color
    ld c,#30
.color:
    call shade_dialog
    jp dismiss
dialog:
    push de
    ld hl,#4e0b
    ld b,68
    ld d,8
    call erase_rect
    ld hl,#4e0b
    ld bc,#440b
    ld de,#0601
    call box
    label18 14,14,9,msg_title
    pop de
    ld hl,#5110
    ld bc,#3c0f
    jp print_n
confirm:
    call dialog
    call labels18
    labelrow18 16,19,#90,key_y
    labelrow18 17,19,7,choice_yes
    labelrow18 35,19,#90,key_n
    labelrow18 40,19,7,q_cancel
    db 0
    ld c,#30
    call shade_dialog
.ask:
    call wait_frame
    call readkey
    cp 'Y'
    ret z
    cp 'X'
    jr z,.no
    cp 'Q'
    jr nz,.ask
.no:
    ld a,1
    or a
    ret
key_y: db "Y",0
choice_yes: db "-Yes",0
key_n: db "N/Esc",0
dismiss:
    call wait_frame
    call readkey
    cp 'X'
    jp z,redraw_pair
    cp 'E'
    jr nz,dismiss
    jp redraw_pair
show_help:
    ld sp,#7fff
    ld hl,#4607
    ld b,76
    ld d,23
    call erase_rect
    ld hl,#4607
    ld bc,#4c0b
    ld de,#1501
    call box
    label18 11,6,11,help_title
    ld bc,#13af
    ld a,#1a
    out (c),a
    ld de,help_body
    ld hl,#480c
.loop:
    push hl
    ld c,9
    call print
    inc de
    ld l,36
    ld c,15
    call print
    inc de
    pop hl
    inc h
    ld a,(de)
    or a
    jr nz,.loop
    ld bc,#13af
    ld a,#21
    out (c),a
    call labels18
    labelrow18 12,27,#90,k_back
    labelrow18 15,27,7,nav_done
    db 0
    ld hl,#4687
    ld de,#174c
    ld c,#10
    call shade_window
    jp dismiss
help_title: db " Keyboard ",0
