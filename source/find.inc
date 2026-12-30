; Search never touches the card. Only the cursor and the preview change.
query equ #7100
querylen: db 0
querypos: dw 0
querystart: dw 0
querytop: dw 0
queryback: db 0
qvalid: db 0
qaccept: db 0
ruinput: db 0
rurows: db 180,168,177,162,179,160,175,176,184,174,171,164,188,178,185,167,169,170,187,165,163,172,182,183,173,191
    macro findat X,COLOR,STRING
    ld hl,#6000+X
    ld de,STRING
    ld c,COLOR
    call find_print
    endm
find_mode:
    ld hl,(count)
    ld a,h
    or l
    jp z,read_loop
    ld hl,(cursor)
    ld (querystart),hl
    ld hl,(viewtop)
    ld (querytop),hl
    xor a
    ld (querylen),a
    ld (query),a
    inc a
    ld (searching),a
    ld (qvalid),a
    ld a,'f'+128
    ld (lastkey),a
    ; A search on the right must leave the directory footer and counter intact.
    call draw_rows
find_wait:
    call wait_frame
    call readkey
    jp z,find_wait
find_command:
    cp 'X'
    jp z,find_cancel
    cp 'E'
    jr nz,.edit
    ld a,(qvalid)
    or a
    jp nz,find_exit
    jr find_wait
.edit:
    cp 'T'
    jr nz,.text
    ld a,(ruinput)
    xor 1
    ld (ruinput),a
    call find_hints
    jp find_wait
.text:
    cp 'B'
    jr z,.erase
    bit 7,a
    jr nz,.type
    cp 'U'
    jr z,.up
    cp 'L'
    jr z,.up
    cp 'D'
    jr z,.down
    cp 'N'
    jp nz,find_wait
.down:
    xor a
    jr .again
.up:
    ld a,1
.again:
    ld (queryback),a
    ld hl,(cursor)
    call qnext
    jr start_find
.erase:
    ld a,(querylen)
    or a
    jp z,find_wait
    dec a
    ld h,high query
    ld l,a
    jr .edited
.type:
    and 127
    ld b,a
    ld a,(ruinput)
    or a
    jr z,.latin
    ld a,b
    sub 97
    cp 26
    jr nc,.latin
    ld hl,rurows
    ld e,a
    ld d,0
    add hl,de
    ld b,(hl)
.latin:
    ld a,(querylen)
    cp 44
    jp nc,find_wait
    ld h,high query
    ld l,a
    ld (hl),b
    inc l
    inc a
.edited:
    ld (hl),0
    ld (querylen),a
    xor a
    ld (queryback),a
    call clear_status
    call find_hints
    ld hl,(querystart)
start_find:
    xor a
    ld (qvalid),a
    ld (qaccept),a
    ld (querypos),hl
    ld hl,(count)
    ld (qremaining),hl
.find:
    ld hl,(querypos)
    call record
    ld de,10
    add hl,de
    call contains
    jr z,.hit
    ld hl,(qremaining)
    dec hl
    ld (qremaining),hl
    ld a,h
    or l
    jr z,.miss
    ld a,l
    and 15
    jr nz,.continue
    call readkey
    jr z,.continue
    cp 69
    jp nz,find_command
    ld (qaccept),a
.continue:
    ld hl,(querypos)
    call qnext
    ld (querypos),hl
    jr .find
.hit:
    ld a,1
    ld (qvalid),a
    ld hl,(querypos)
    call set_cursor
    ld a,(qaccept)
    or a
    jp nz,find_exit
    call draw_rows
    jp find_wait
.miss:
    call clear_status
    call find_hints
    findat 64,12,no_match
    jp find_wait
qremaining: dw 0
qnext:
    ld a,(queryback)
    or a
    jr nz,.prev
    inc hl
    ld de,(count)
    or a
    sbc hl,de
    ret z
    add hl,de
    ret
.prev:
    ld a,h
    or l
    jr nz,.dec
    ld hl,(count)
.dec:
    dec hl
    ret
contains:
    ld de,query
    ld a,(de)
    or a
    ret z
    ld b,high fold
.first:
    ld a,(hl)
    or a
    jr z,.no
    ld c,a
    ld a,(bc)
    inc hl
    ld c,a
    ld a,(de)
    cp c
    jr nz,.first
    push hl
.rest:
    inc e
    ld a,(de)
    or a
    jr z,.yes
    ld c,(hl)
    ld a,(bc)
    ld c,a
    ld a,(de)
    cp c
    jr nz,.more
    inc hl
    jr .rest
.more:
    pop hl
    ld e,0
    jr .first
.no:
    inc a
    ret
.yes:
    pop hl
    ret
find_cancel:
    ld hl,(querystart)
    ld (cursor),hl
    ld hl,(querytop)
    ld (viewtop),hl
find_exit:
    xor a
    ld (searching),a
    jp display
find_hints:
    findat 2,9,find_text
    findat 8,15,query
    ld a,'_'
    call find_put
    findat 81,9,q_tab
    ld de,q_en
    ld a,(ruinput)
    or a
    jr z,.english
    ld de,q_ru
.english:
    ld c,7
    call find_print
    labelat 2,34,#90,q_arrows
    labelat 9,34,7,q_next
    labelat 26,34,#90,k_enter
    labelat 31,34,7,q_accept
    labelat 50,34,#90,q_backspace
    labelat 59,34,7,q_edit
    labelat 78,34,#90,k_back
    labelat 81,34,7,q_cancel
    ret
; Private Find map entries, not literal keyboard characters.
; Four cyan cells for Tab, three light ones for -EN or -RU.
q_tab: db 33,34,35,36,0
q_en: db 37,38,39,0
q_ru: db 40,41,42,0
find_text: db "Find",0
no_match: db "No match",0
q_arrows: db "Up/Down",0
q_next: db "-Match",0
q_accept: db "-Select",0
q_backspace: db "Backspace",0
q_edit: db "-Edit",0
q_cancel: db "-Cancel",0
