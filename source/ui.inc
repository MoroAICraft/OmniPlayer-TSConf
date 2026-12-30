; Browser positions are zero-based, including the optional virtual parent.
    macro labelat X,Y,COLOR,STRING
    ld hl, #4000+256*Y+X
    ld de,STRING
    ld c,COLOR
    call print
    endm
rows equ 25
titles equ #7400
scan_sp: dw 0
pollcount: db 0
want_id: db 0
go:
    ld sp,#7fff
    call reset_volume
    call init_fold
    call ps_init
    xor a
    ld (dir_level),a
    ld (searching),a
    ld (want_id),a
    ld (lastkey),a
    call key
    ld (lastkey),a
    ld a,#ff
    ld (level),a
    ld (backup+level-state),a
    ld hl,0
    ld (cursor),hl
    ld (viewtop),hl
    call mount
    call after_mount
reload:
    call swap_state
    ld a,(dir_level)
    ld (level),a
    call chrome
    call catalog
    ld a,(want_id)
    or a
    call nz,restore_selection
    xor a
    ld (want_id),a
    call clamp
    call select_saved
    jp display
remember:
    call pathptr
    ld de,4
    add hl,de
    ex de,hl
    ld hl,cursor
    ld bc,4
    ldir
    ; A directory entry can move. Keep its cluster, SFN fingerprint,
    ; and a flag distinguishing '..' and the empty selection.
    ld hl,(count)
    ld a,h
    or l
    jr z,.save
    ld hl,(cursor)
    ld a,h
    or l
    jr nz,.valid
    ld a,(level)
    or a
    jr nz,.virtual
.valid:
    ld a,1
    jr .save
.virtual:
    xor a
.save:
    ld (de),a
    inc de
    ld hl,current-2
    ld c,2
    ldir
    ld hl,current+1
    ld c,4
    ldir
    ret
restore_view:
    call pathptr
    ld de,4
    add hl,de
    ld de,cursor
    ld bc,4
    ldir
    ret
restore_selection:
    call restore_view
    ld a,(hl)
    or a
    ret z
    inc hl
    ld (wanted),hl
    ld hl,0
.find:
    ld de,(count)
    or a
    sbc hl,de
    ret nc
    add hl,de
    push hl
    call record
    dec hl
    dec hl
    ld de,(wanted)
    ld b,2
    call compare
    jr nz,.not
    inc hl
    ld b,4
    call compare
    jr nz,.not
    pop hl
    jp set_cursor
.not:
    pop hl
    inc hl
    ld a,l
    and 63
    call z,poll_cancel
    jr .find
wanted: dw 0
clamp:
    ld hl,(count)
    ld a,h
    or l
    jr nz,.check
    ld (cursor),hl
    ld (viewtop),hl
    ret
.check:
    dec hl
    ld de,(cursor)
    or a
    sbc hl,de
    ex de,hl
    jr nc,set_jump
    add hl,de
set_jump:
    jp set_cursor

browser:
    call chrome
display:
    call draw_rows
    jp read_loop
read_loop:
    call wait_frame
    call readkey
    jr z,read_loop
    call panel_commands
    cp 'R'
    jp z,rescan
    cp 'F'
    jp z,find_mode
    cp 'U'
    jp z,move_up
    cp 'D'
    jp z,move_down
    cp 'X'
    jp z,parent
    cp 'L'
    jp z,page_up
    cp 'N'
    jp z,page_down
    cp 'H'
    jp z,home
    cp 'Z'
    jp z,end18p
    cp 'E'
    jr nz,read_loop
choose:
    ld hl,(count)
    ld a,h
    or l
    jr z,read_loop
    ld hl,(cursor)
    ld a,(level)
    or a
    jr z,.real
    ld a,h
    or l
    jp z,parent
.real:
    ; The footer and current refer to the highlighted file.
    ld a,(current)
    and 16
    jp z,manual_start
    ld a,(level)
    cp 31
    jp nc,too_deep
    call verify_entry
    call remember_component
    call remember
    ld hl,dir_level
    inc (hl)
    call pathptr
    ex de,hl
    ld hl,current+1
    ld bc,4
    ldir
    call save_title
    ld a,(backup+level-state)
    ld hl,dir_level
    cp (hl)
    jr nz,.fresh
    ld hl,backup+arenaId-state
    ld de,current+1
    ld b,4
    call compare
    jr nz,.fresh
    call swap_state
    call restore_view
    jp browser
.fresh:
    ld hl,0
    ld (cursor),hl
    ld (viewtop),hl
    jp reload
rescan:
    call verify_volume
    call remember
    ld a,1
    ld (want_id),a
    jp reload
parent:
    ld a,(level)
    or a
    jp z,read_loop
    call verify_volume
    call remember
    ld hl,dir_level
    dec (hl)
    ld a,(backup+level-state)
    cp (hl)
    jr nz,.reread
    call swap_state
    call restore_view
    jp browser
.reread:
    ld a,1
    ld (want_id),a
    jp reload

; Full-panel jumps. PgDn still uses last_visible on the last page.
home:
    ld hl,0
    jr repaginate
end18p:
    ld hl,(count)
    ld de,0                     ; clamp count to count-1, reject empty
    jr move_clamped
last_visible:
    ld hl,(viewtop)
    ld de,rows-1
    jr move_clamped
page_up:
    ld hl,(viewtop)
    ld de,rows
    or a
    sbc hl,de
    jr nc,.view
    ld hl,0
.view:
    ld (viewtop),hl
    ld hl,(cursor)
    or a
    sbc hl,de
    jr nc,repaginate
    ld hl,0
repaginate:
    call set_cursor
    jp display
page_down:
    ld hl,(viewtop)
    ld de,rows
    add hl,de
    ld de,(count)
    or a
    sbc hl,de
    jr nc,last_visible
    add hl,de
    ld (viewtop),hl
    ld hl,(cursor)
    ld de,rows
move_clamped:
    add hl,de
    ld de,(count)
    or a
    sbc hl,de
    jr c,.ok
    ld a,d
    or e
    jp z,read_loop
    ex de,hl
    dec hl
    jr repaginate
.ok:
    add hl,de
    jr repaginate
move_up:
    ld hl,(cursor)
    ld a,l
    or h
    jp z,read_loop
    dec hl
    jr move_cursor
move_down:
    ld hl,(cursor)
    inc hl
    ld de,(count)
    or a
    sbc hl,de
    jp nc,read_loop
    add hl,de
move_cursor:
    ld de,(viewtop)
    push de
    ld de,(cursor)
    push de
    call set_cursor
    pop bc
    pop de
    ld hl,(viewtop)
    or a
    sbc hl,de
    jp nz,display
    ld a,(right)
    or a
    jp nz,display
    ld h,b
    ld l,c
    call showrow
    ld hl,(cursor)
    call showrow
    call footer
    jp read_loop
set_cursor:
    ld (cursor),hl
    ld de,(viewtop)
    or a
    sbc hl,de
    jr c,.above
    ld de,rows
    sbc hl,de
    ret c
    ld hl,(cursor)
    ld de,rows-1
    or a
    sbc hl,de
    ld (viewtop),hl
    ret
.above:
    ld hl,(cursor)
    ld (viewtop),hl
    ret

; Updating one field only, once per 8 sectors. Poll Esc more often.
scan_progress:
    ld a,(pollcount)
    or a
    jr nz,.status
    ld hl,(items)
    ld de,rows
    or a
    sbc hl,de
    jr c,.status
    ; One early, unselected preview. The final index defines selection.
    ld hl,(cursor)
    push hl
    ld hl,(viewtop)
    push hl
    ld hl,#ffff
    ld (cursor),hl
    inc hl
    ld (viewtop),hl
.preview:
    push hl
    call showrow
    pop hl
    inc l
    ld a,l
    cp rows
    jr c,.preview
    ld (pollcount),a
    pop hl
    ld (viewtop),hl
    pop hl
    ld (cursor),hl
.status:
    ld hl,#6102
    ld bc,#5600
    ld a,32
    call fill
    label18 2,33,9,scan_title
    ld hl,#611d
    ld de,(files)
    ld c,15
    call decimal
    call labels18
    labelrow18 31,33,7,found
    labelrow18 75,33,9,cancel_text
    db 0
    jp poll_cancel
sort_progress:
    ld hl,#6102
    ld bc,#4800
    ld a,32
    call fill
    label18 2,33,9,sort_title
    ld de,(oldruns)
    ld hl,#611d
    ld c,15
    call decimal
    label18 31,33,7,groups
poll_cancel:
    call key
    cp 'X'
    jr z,.escape
    ld (lastkey),a
    ret
.escape:
    ld a,(lastkey)
    cp 'X'
    ret z
    ld a,'X'
    ld (lastkey),a
    ld sp,#7fff
    xor a
    call reset_seek19
    ld a,(backup+level-state)
    cp #ff
    jp z,cancel_root
    ld (dir_level),a
    call swap_state
    ld a,#ff
    ld (backup+level-state),a
    call restore_view
    jp browser
cancel_root:
    call chrome
    label18 3,5,7,msg_cancelled
    jr retry
io_error:
    di
    ld a,(cd8_io)
    or a
    jp nz,#e821
    ld a,(using7)
    or a
    jp nz,io7_bad
    ld a,(writing)
    or a
    jp nz,write_error
    ld a,(probing)
    or a
    jp nz,probe_failed
    xor a
    ld (disk_id),a
    ld sp,#7fff
    call release_sd
    call wipe
    call labels18
    labelrow18 23,14,11,msg_title
    labelrow18 23,17,12,msg_sd
    labelrow18 23,19,9,msg_retry
    db 0
retry:
    call wait_frame
    call readkey
    cp 'R'
    jr nz,retry
    ; A timed-out CMD17 can still be sending a sector. In particular
    ; Z-controller chip deselection need not cancel a queued response.
    ; Only on explicit retry, clock out one packet plus R1/token/CRC.
    ; All MOSI bytes are FF. Do not retry playback or issue a write.
    ld a,1
    out (#77),a
    ld bc,#0057
    dup 2
    in a,(c)
    djnz $-2
    edup
    ld b,32
.drain:
    in a,(c)
    djnz .drain
    call release_sd
    jp go
too_deep:
    label18 2,33,12,msg_deep
    jp read_loop
scan_title: db "Reading directory...",0
found: db "files found",0
sort_title: db "Sorting directory...",0
groups: db "groups left",0
cancel_text: db "Esc-Cancel",0
msg_cancelled: db "Reading stopped. R-Rescan",0
msg_deep: db "Folder depth limit",0
msg_sd: db "SD1 changed or unreadable. Check FAT32.",0
msg_retry: db "R-Retry",0
    include "dngates.inc"
box:
    push hl
    push bc
    ld a,e
    add a,2
    call put
    ld a,e
    dec b
    dec b
    call fill
    add a,3
    call put
    pop bc
    pop hl
.sides:
    inc h
    push hl
    ld a,e
    inc a
    call put
    ld a,l
    add a,b
    sub 2
    ld l,a
    ld a,11
    call put
    pop hl
    dec d
    jr nz,.sides
    inc h
    ld a,e
    add a,4
    call put
    ld a,e
    dec b
    dec b
    call fill
    add a,5
    jp put

; Unsigned decimal field ending at HL (inclusive). Value DE. 
decimal:
    ; At most 41 subtractions. One reusable five-byte scratch field.
    push hl
    push bc
    ex de,hl
    ld bc,#73f0
    ld de,-10000
    call .pair
    ld de,-1000
    call .pair
    ld de,-100
    call .pair
    ld de,-10
    call .pair
    ld a,l
    add a,'0'
    ld (bc),a
    ld d,b
    ld e,c
    pop bc
    pop hl
.write:
    ld a,(de)
    call put
    dec l
    dec l
    dec e
    ld a,e
    cp #f0
    jr nc,.write
    ret
.pair:
    ld a,'0'-1
.div:
    inc a
    add hl,de
    jr c,.div
    sbc hl,de
    cp '0'
    jr nz,.emit
    ld a,c
    cp #f0
    ret z
    ld a,'0'
.emit:
    ld (bc),a
    inc c
    ret
