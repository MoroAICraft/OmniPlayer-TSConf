options:
    ld sp,#7fff
    ld hl,settings
    ld de,opened_options
    ld bc,11
    ldir
    xor a
    ld (op_index),a
    call draw_options
    call shade_options
.wait:
    call wait_frame
    call readkey
    jr z,.wait
    cp 'X'
    jp z,close_options
    ld b,a
    ld a,(op_index)
    ld c,a
    ld a,b
    cp 'U'
    jr z,.up
    cp 'D'
    jr z,.down
    cp 'T'
    jr z,.tab
    cp 'L'
    jr z,.left
    cp 'N'
    jr z,.right
    cp 'E'
    jr z,.select
    cp 'S'
    jr nz,.wait
    ld a,c
    cp 17
    jr z,.wait
.select:
    ld a,c
    cp 17
    jp z,create_shortcut
    call set_option
    call option_rows
    jr .wait
; Stable preference IDs are independent of their screen coordinates.
.up:
    ld hl,op_up
    jr .move
.left:
    ld hl,op_left
    jr .move
.right:
    ld hl,op_right
    jr .move
.tab:
    ld hl,op_jump
    jr .move
.down:
    ld hl,op_down
.move:
    ld b,0
    add hl,bc
    ld a,(hl)
    ld (op_index),a
    call option_rows
    jp .wait
op_up:    db 17,0,1,2,3,17,5,6,7,8,9,4,11,10,13,12,15,16
op_down:  db 1,2,3,4,11,6,7,8,9,10,13,12,15,14,17,16,17,0
op_left:  db 0,1,2,3,4,0,1,2,4,11,12,11,12,15,16,15,16,16
op_right: db 5,6,7,7,8,5,6,7,8,9,10,9,10,13,14,13,14,14
op_jump:  db 5,5,5,5,5,8,8,8,11,15,15,9,9,17,17,13,13,0
op_index: db 0
prefs_dirty: db 0
settings:
midi_pref: db 0
mod_pref: db 0
profile: db 0
fm_only: db 0
slow_tfm: db 0
slow_uart: db 0
loud_pcm: db 0
skipbad: db 1
delaysec: db 5
theme: db 2
font_id: db 2
settings_end:
mid_values: db 0,1,3,4,5
set_option:
    cp 5
    jr nc,.mod
    ld e,a
    ld d,0
    ld hl,mid_values
    add hl,de
    ld a,(hl)
    ld (midi_pref),a
    jr .dirty
.mod:
    cp 8
    jr nc,.misc
    sub 5
    ld (mod_pref),a
    jr .dirty
.misc:
    cp 8
    jr nz,.toggle
    ld a,(profile)
    inc a
    cp 3
    jr c,.apply
    xor a
.apply:
    ld (profile),a
    jr .dirty
.toggle:
    cp 16
    jr nz,.not_font
    ld a,(font_id)
    inc a
    cp 3
    jr c,.font
    xor a
.font:
    ld (font_id),a
    call font_install
    jp .repaint         ; rebuild the background before the active dialog
.not_font:
    cp 14
    jr nz,.normal
    ld a,(skipbad)
    or a
    ret z
    ld a,(delaysec)
    inc a
    cp 6
    jr c,.time
    ld a,2
.time:
    ld (delaysec),a
    jr .dirty
.normal:
    ld hl,settings-6
    ld e,a
    ld d,0
    add hl,de
    cp 15
    jr z,.theme
    ld a,(hl)
    xor 1
    ld (hl),a
    jr .dirty
.theme:
    ld a,(hl)
    inc a
    cp 3
    jr c,.use
    xor a
.use:
    ld (hl),a
    call set_palette
.repaint:
    call repaint18
    call draw_options
    call shade_options
.dirty:
    ld hl,settings
    ld de,saved_options
    ld b,11
    call compare
    ld a,0
    jr z,.matched
    inc a
.matched:
    ld (prefs_dirty),a
    ret
saved_options: db 0,0,0,0,0,0,0,1,5,2,2
opened_options: ds 11
remember_settings:
    ld hl,settings
    ld de,saved_options
    ld bc,11
    ldir
    ret
set_palette:
    ld hl,palette
    ld a,(theme)
    or a
    jr z,.copy
    ld hl,blue
    dec a
    jr z,.copy
    ld hl,palette18
.copy:
    call gate18
    ld bc,#15af
    ld a,#14
    out (c),a
    ld de,#4000
    ld bc,32
    ldir
    xor a
    ld bc,#15af
    out (c),a
    ret
blue:
    dw #0030,#0508,#08a9,#0085,#2635,#52dd,#0ad6,#6318
    dw #014d,#1f1f,#6318,#6302,#61a6,#4400,#1f1f,#6318
draw_options:
    ld hl,#4507
    ld d,26
    ld b,76
    call erase_rect
    ld hl,#4507
    ld bc,#4c0b
    ld de,#1801
    call box
    label18 40,5,11,op_title
    ld ix,op_lines
    ld d,9
.line:
    ld l,(ix+0)
    ld h,(ix+1)
    ld b,(ix+2)
    ld c,#14
    ld a,10
    call fill
    inc ix
    inc ix
    inc ix
    dec d
    jr nz,.line
    call labels18
    labelrow18 11,7,9,op_midi
    labelrow18 49,7,9,op_mod
    labelrow18 11,14,9,op_midip
    labelrow18 49,14,9,op_hard
    labelrow18 11,18,9,op_theme
    labelrow18 49,18,9,op_skip
    labelrow18 11,28,#90,nav
    labelrow18 18,28,7,nav_move
    labelrow18 30,28,#90,k_tab
    labelrow18 33,28,7,nav_jump
    labelrow18 46,28,#90,k_enter
    labelrow18 51,28,7,nav_set
    labelrow18 71,28,#90,k_back
    labelrow18 74,28,7,nav_done
    db 0
option_rows:
    ld ix,op_rows
    xor a
.loop:
    push af
    ld l,(ix+0)
    ld h,(ix+1)
    ld b,(ix+2)
    ld c,#17
    cp 14
    jr nz,.choose
    ld a,(skipbad)
    or a
    jr nz,.delay
    ld c,#15
.delay:
    ld a,14
.choose:
    ld e,a
    ld a,(op_index)
    cp e
    jr nz,.plain
    ld c,#8f
.plain:
    push hl
    ld a,32
    call fill
    pop hl
    ld a,e
    push af
    inc l
    ld e,(ix+3)
    ld d,(ix+4)
    call print
    ld l,(ix+0)
    ld a,(ix+2)
    add a,l
    sub 5
    ld l,a
    pop af
    call op_value
.advance:
    ld de,7
    add ix,de
    pop af
    inc a
    cp 18
    jp c,.loop
    ld hl,#590a
    ld bc,#4610
    ld a,32
    call fill
    ld hl,#5a0a
    ld bc,#4610
    ld a,32
    call fill
    ld a,(op_index)
    ld e,a
    ld d,0
    ld h,d
    ld l,e
    add hl,hl
    add hl,hl
    add hl,hl
    or a
    sbc hl,de
    ld de,op_rows+5
    add hl,de
    ld e,(hl)
    inc hl
    ld d,(hl)
    ld hl,#590b
    ld c,#1f
    call print
    ld a,(op_index)
    cp 8
    jr c,.future
    jr z,.profile
    cp 11
    jr c,.status
    cp 13
    jr nc,.status
.future:
    label18 11,26,#15,op_future
    ret
.profile:
    label18 11,26,#15,op_unrouted
    ret
.status:
    ld de,save_now
    ld a,(prefs_dirty)
    or a
    ret z
    ld hl,#5a0b
    ld c,#15
    jp print
op_value:
    cp 17
    jr nz,.config
    push hl
    ld l,49
    ld a,c
    cp #8f
    jr z,.cur
    ld c,#15
.cur:
    ld de,op_path
    call print
    pop hl
    ld de,k_enter
    ld c,#90
    jp print
.config:
    ld d,a
    cp 14
    jr nz,.tone
    ld a,(skipbad)
    or a
    jr z,.delay
.tone:
    ld a,c
    ld c,#39
    cp #8f
    jr nz,.field
    ld c,#93
.field:
    ld a,d
    cp 5
    jr nc,.mod
    push hl
    ld e,a
    ld d,0
    ld hl,mid_values
    add hl,de
    ld a,(midi_pref)
    cp (hl)
    pop hl
    jr .check
.mod:
    cp 8
    jr nc,.misc
    sub 5
    ld b,a
    ld a,(mod_pref)
    cp b
    jr .check
.misc:
    push hl
    ld e,a
    ld d,0
    ld hl,settings-6
    add hl,de
    ld b,(hl)
    pop hl
    cp 8
    jr z,.profile
    cp 14
    jr z,.delay
    cp 15
    jr z,.theme
    cp 16
    jr z,.font
    dec b
.check:
    ld de,op_on
    jp z,print
    ld a,c
    cp #39
    jr nz,.off
    ld c,#35
.off:
    ld de,op_off
    jp print
.delay:
    ld a,(delaysec)
    add a,'0'
    call put
    ld de,op_sec
    jp print
.theme:
    ld de,op_dark
    dec b
    jp m,print
    ld de,op_blue
    jp z,print
    ld de,op_dn
    ld a,8
    jr .align
.profile:
    ld de,op_auto
    dec b
    jp m,print
    ld de,op_ext
    ld a,6
    jr z,.align
    ld de,op_std
    ld a,3
    jr .align
.font:
    ld de,op_original
    ld a,3
    dec b
    jp m,.align
    ld de,op_tech
    ld a,4
    jr z,.align
    ld de,op_soft
    jp print
.align:
    ld b,a
    ld a,l
    sub b
    ld l,a
    jp print
erase_rect:
    call dialog18
.clear:
    push bc
    push hl
    ld c,0
    ld a,32
    call fill
    pop hl
    pop bc
    inc h
    dec d
    jr nz,.clear
    ret
op_title: db " Options ",0
op_midi: db "MIDI device",0
op_mod: db "MOD device",0
op_hard: db "FM hardware",0
op_skip: db "File errors",0
op_theme: db "Appearance",0
op_midip: db "MIDI settings",0
op_path: db "SD1:/OMNI.SPG",0
op_unrouted: db "ZXM Extreme output is unavailable in TS-19h",0
op_future: db "Manual output stays selected if unavailable.",0
save_now: db "Esc closes Options. Save to keep changes.",0
nav: db "Up/Down",0
nav_move: db "-Move",0
nav_jump: db "-Jump",0
nav_set: db "-Change",0
nav_done: db "-Done",0
op_on: db "[On ]",0
op_off: db "[Off]",0
op_sec: db " sec",0
op_dark: db "Dark ",0
op_blue: db "Blue ",0
op_auto: db "Auto ",0
op_ext: db "ZXM Extreme",0
op_std: db "Standard",0
op_lines: ; x,y,width
    db 23,#47,18,60,#47,19,49,#4b,30
    db 25,#4e,16,61,#4e,18
    db 22,#52,19,61,#52,18
    db 11,#56,68,11,#58,68
op_rows:
    dw #480a
    db 31
    dw caption0,tip0
    dw #490a
    db 31
    dw caption1,tip1
    dw #4a0a
    db 31
    dw caption2,tip2
    dw #4b0a
    db 31
    dw caption3,tip3
    dw #4c0a
    db 31
    dw caption4,tip4
    dw #4830
    db 31
    dw caption5,tip5
    dw #4930
    db 31
    dw caption6,tip6
    dw #4a30
    db 31
    dw caption7,tip7
    dw #4c30
    db 31
    dw caption8,tip8
    dw #4f30
    db 31
    dw caption9,tip9
    dw #5030
    db 31
    dw caption10,tip10
    dw #4f0a
    db 31
    dw caption11,tip11
    dw #500a
    db 31
    dw caption12,tip12
    dw #5330
    db 31
    dw caption13,tip13
    dw #5430
    db 31
    dw caption14,tip14
    dw #530a
    db 31
    dw caption15,tip15
    dw #540a
    db 31
    dw font_caption,font_tip
    dw #570a
    db 69
    dw caption16,tip16
caption0: db "Auto",0
tip0: db "Choose an available MIDI output.",0
caption1: db "MoonSound OPL4",0
tip1: db "Prefer the MoonSound wave table for MIDI.",0
caption2: db "UART AY1  (MS Old)",0
tip2: db "Use MultiSound MIDI on AY 1.",0
caption3: db "UART AY2  (MS New)",0
tip3: db "Use MultiSound MIDI on AY 2.",0
caption4: db "UART YM2608",0
tip4: db "Use the YM2608 MIDI serial port.",0
caption5 equ caption0
tip5: db "Choose an available tracker output.",0
caption6 equ caption1
tip6: db "Prefer MoonSound for tracker modules.",0
caption7: db "GS / NeoGS",0
tip7: db "Prefer General Sound or NeoGS for modules.",0
caption8: db "Sound profile",0
tip8: db "Auto, ZXM Extreme or Standard.",0
caption9: db "OPL3 only  (BomgeMoon)",0
tip9: db "Disable the OPL4 wave ports on FM-only hardware.",0
caption10: db "Slow TurboSound FM",0
tip10: db "Allow extra time between TurboSound FM writes.",0
caption11: db "UART at 3.5 MHz",0
tip11: db "Set the MIDI serial timing preference.",0
caption12: db "OPL4 extra volume",0
tip12: db "Boost the MIDI wave output level.",0
caption13: db "Skip bad files",0
tip13: db "Skip unplayable files automatically.",0
caption14: db "Error delay",0
tip14: db "Delay before skipping. Enable Skip bad files to edit.",0
caption15: db "Theme",0
tip15: db "Switch between Dark, Blue and DOS Navigator.",0
op_dn: db "DOS Navigator",0
    assert $-op_dn == 14 && 11+5+1 <= 41-13
caption16: db "Create root shortcut",0
tip16: db "Find OMNI.SPG and create a shortcut on SD1.",0

; Recolour the text window only. Keep highlighted fields and keycaps.
; Keep all following disk, keyboard and player bridge routines at
; their proven TS-17b addresses. The tail holds two browser helpers.
    include "dnhints.inc"
    include "dnmenu.inc"
    include "dnshade.inc"
    assert $ <= #19a9
dn_end18:
; Small browser helpers occupy only former padding in the same FAT/UI
; page. Keep resident keyboard, playback, and all page entries fixed.
saved_reload19:
    call remember               ; save this folder before refreshing GPL
    jp reload
    assert $ <= #19a9
    ds #19a9-$,0
    include "vstage18c.inc"
menu_spare18:
    assert $ <= #1a0a
    ds #1a0a-$,0
shade_options:
    ld hl,#4587
    ld de,#1a4c
    ld c,#10
    jr shade_window
shade_dialog:
    ld hl,#4e8b
    ld de,#0844
shade_window:
    jp shade18
; The playlist has no directory scan and its truncated byte is zero.
; Tab exchanges state and pl_state. Test the browser in either position.
partial19:
    ld a,(truncated)
    ld hl,pl_state+truncated-state
    or (hl)
    ret
reset_seek19:
    ld (want_id),a              ; A=0 on cancelled scan
    ld (find_saved),a
    ret
    assert $ <= #1a2d
    ds #1a2d-$,0
