; Codes 1,2,3,5 are returned by boards6 and file6. Keep SQT separate.
err_pair equ #80
err_beep18p equ 26
api_beep_text equ #3e00
api_beep_key equ #3e03
rowpoll: db 1
badcount: dw 0
check_cancel:
    push de
    call key
    pop de
    cp 'X'
    ret nz
    ld (lastkey),a
    ld sp,#7fff
    jp restore_browser

bad_song:
    di
    ld sp,#7fff
    call restore_overlay        ; hide the old Info panel on sub-song errors
    nop                         ; retain downstream addresses
    ld hl,#4c09
    ld d,10
.clear:
    push hl
    ld bc,#48df
    ld a,32
    call fill
    pop hl
    inc h
    dec d
    jr nz,.clear
    ld hl,#4c09
    ld bc,#48df
    ld de,#0801
    call box
    label18 12,12,#df,msg_title
    ld hl,#4e0c
    ld de,selected_name
    ld bc,#42df
    call print_n
    ld a,(host6+9)
    cp err_beep18p
    jr nz,.file
    ld hl,api_beep_text
    call portal
    jr .buttons
.file:
    push af
    label18 12,16,#df,msg_bad
    pop af
    or a
    jr z,.ordinary
    cp err_pair
    ld de,needpair6
    jr z,.reason
    cp 6
    jr c,.old
    add a,a
    ld e,a
    ld d,0
    ld hl,msg7-12
    add hl,de
    ld e,(hl)
    inc hl
    ld d,(hl)
    jr .reason
.old:
    dec a
    ld de,needmoon6
    jr z,.reason
    dec a
    ld de,needfm6
    jr z,.reason
    dec a
    ld de,needmwk6
    jr z,.reason
    ld de,needmbk6
    jr .reason
.ordinary:
    ld de,msg_req
    ld a,(fmt4)
    cp 37
    jr z,.checkkit
    cp 39
    jr nz,.checkvt
.checkkit:
    ld de,needkit6
    jr .reason
.checkvt:
    cp 27
    jr nz,.reason
    ld de,vt_limit5
.reason:
    ld hl,#510c
    ld c,#df
    call print
.buttons:
    label18 63,20,#df,cancel_text
    ld a,(skipbad)
    or a
    jr z,.hold
    ld a,(truncated)
    or a
    jr nz,.hold
    ld hl,(badcount)
    inc hl
    ld (badcount),hl
    ld de,(files)
    or a
    sbc hl,de
    jr nc,.all
    label18 12,20,#df,msg_skip
    ld a,(delaysec)
.seconds:
    push af
    add a,'0'
    ld (#5419),a
    ld b,49
.frame:
    push bc
    call wait_frame
    call bad_key18p
    pop bc
    cp 'X'
    jr z,abort_skip
    djnz .frame
    pop af
    dec a
    jr nz,.seconds
    ld hl,(cursor)
    inc hl
    ld de,(count)
    or a
    sbc hl,de
    jr c,.next
    ld hl,(firstfile)
    jr .load
.next:
    add hl,de
.load:
    call set_cursor
    call draw_browser
    jp start_music
.all:
    label18 12,20,#df,msg_all
.hold:
    label18 63,20,#df,msg_return
.wait:
    call wait_frame
    call bad_key18p
    cp 'X'
    jr nz,.wait
    jp restore_browser
abort_skip:
    ld sp,#7fff
    jp restore_browser

; Reload only after a legal move. Discard countdown and call frames.
key_part18p:
    ld hl,api_beep_key
    call portal
    ld a,e                      ; portal remaps #23 in A
    ret nz
    ld sp,#7fff
    jp load_part18p
msg_bad: db "Cannot play this file",0
needpair6: db "Two independent AY/YM chips required.",0
needmoon6: db "MoonSound OPL4 required. Check OPL3 only.",0
needkit6: db "Check the module, bank and OPL4 memory.",0
needfm6: db "No TurboSound FM response.",0
needmwk6: db "Missing MWK beside the track.",0
needmbk6: db "Missing MBK beside the track.",0
msg_req: db "Check the format, variant and size.",0
msg_skip: db "Next file in 5 s",0
msg_all: db "No playable files",0
msg_return: db "Esc-Back  ",0
