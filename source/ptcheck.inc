;; Single PT3 validation and timing. Walk channel rows and delayed commands
;; in decode order (A, B, C). No music I/O or repeated playback for sizing.
song equ #c000
check_end: dw 0
ticks: dw 0
tempo: db 0
positions: db 0
posptr: dw 0
table: dw 0
chan: ds 12 ; (ptr, countdown, reload)*3
pending equ #6d00
load_pt:
    ld hl,(current+7)
    ld a,h
    or l
    jp nz,bad_song
    ld hl,(current+5)
    ld de,203
    or a
    sbc hl,de
    jp c,bad_song
    add hl,de
    ld de,#3e01
    or a
    sbc hl,de
    jp nc,bad_song
    add hl,de
    ld de,song
    add hl,de
    ld (check_end),hl
    ld bc,#13af
    ld a,#22
    out (c),a
    ld hl,(current+1)
    ld de,(current+3)
    call start_cluster
    ld de,song
.read:
    call check_cancel
    push de
    call nextsector
    jp c,bad_song
    pop de
    ld hl,blk
    ld bc,512
    ldir
    ld hl,(check_end)
    or a
    sbc hl,de
    jr c,.clear
    jr nz,.read
.clear:
    ; Sector padding may contain unrelated data. Preserve only actual bytes.
    ld hl,(check_end)
    ld bc,#ffff
    ld a,c
    sub l
    ld c,a
    ld a,b
    sbc a,h
    ld b,a
    ld d,h
    ld e,l
    inc de
    ld (hl),0
    ldir
    ld hl,(check_end)
    dec hl
    ld a,(hl)
    cp 'S'
    jr nz,.header
    dec hl
    ld a,(hl)
    cp 'T'
    jr nz,.header
    dec hl
    ld a,(hl)
    cp '2'
    jr nz,.header
    ld a,2
    ld (fmt4),a
    jp load_engine
.header:
    ld hl,song
    ld de,prefix
    ld b,13
    call compare
    jr z,.standard
    ld hl,song
    ld de,vtprefix
    ld b,14
    call compare
    jp nz,bad_song
    ld a,' '
    ld (edition),a
    jr .table
.standard:
    ld a,(song+13)
    cp '0'
    jp c,bad_song
    cp '9'+1
    jp nc,bad_song
    ld (edition),a
    cp '7'
    jr c,.table
    ld a,(song+98)
    cp 32
    jp nz,alco_short8   ; verify AlCo against the complete staged member
.table:
    ld a,(song+100)
    or a
    jp z,bad_song
    ld (tempo),a
    ld a,(song+101)
    or a
    jp z,bad_song
    ld (positions),a
    ld b,a
    ld a,(song+102)
    cp b
    jp nc,bad_song
    ld hl,song+201
    ld (posptr),hl
    ld e,b
    ld d,0
    add hl,de
    call take
    cp 255
    jp nz,bad_song
    ld de,(song+103)
    ld a,d
    cp #3e
    jp nc,bad_song
    ex de,hl
    ld bc,song
    add hl,bc
    ld (table),hl
    or a
    sbc hl,de
    jp c,bad_song
    ; Keep every sample and ornament header inside the module. The guard
    ; suffix above is zeroed for short/truncated steps as in the 221 reader.
    ld hl,song+105
    ld b,48
.ptr:
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    push hl
    ld hl,(current+5)
    or a
    sbc hl,de
    jp c,bad_song
    pop hl
    djnz .ptr
    ld hl,0
    ld (ticks),hl
    ld (chan+2),hl
    ld (chan+6),hl
    ld (chan+10),hl
    ld a,1
    ld (chan+6),a
    ld (chan+10),a
.pattern:
    call check_cancel
    ld hl,(posptr)
    ld a,(hl)
    cp 255
    jp z,bad_song
    inc hl
    ld (posptr),hl
    ld l,a
    ld h,0
    add hl,hl
    ld de,(table)
    add hl,de
    jp c,bad_song
    ld ix,chan
    ld b,3
.bind:
    push bc
    call take
    ld c,a
    call take
    ld b,a
    ld de,song
    ex de,hl
    add hl,bc
    jp c,bad_song
    ld (ix+0),l
    ld (ix+1),h
    ex de,hl
    ld bc,4
    add ix,bc
    pop bc
    djnz .bind
    jr .first
.row:
    ld hl,rowpoll
    dec (hl)
    jr nz,.fast
    ld (hl),16
    call check_cancel
.fast:
    ld hl,chan+2
    dec (hl)
    jr nz,.bc
    ld hl,(chan)
    call take
    or a
    jr z,.end_pattern
.first:
    ld ix,chan
    call decode_line
.bc:
    ld ix,chan+4
    dec (ix+2)
    call z,decode_line
    ld ix,chan+8
    dec (ix+2)
    call z,decode_line
    ld hl,(ticks)
    ld a,(tempo)
    ld e,a
    ld d,0
    add hl,de
    jr nc,.sum
    push hl
    ld hl,tick_hi4
    inc (hl)
    pop hl
.sum:
    ld (ticks),hl
    jr .row
.end_pattern:
    ld hl,positions
    dec (hl)
    jp nz,.pattern
    ret

; Each data fetch is range checked, including all suffix arguments.
take:
    ld a,h
    cp #c0
    jp c,bad_song
    ld a,(check_end+1)
    cp h
    jr c,.fail
    jr nz,.ok
    ld a,(check_end)
    cp l
    jr z,.fail
    jr c,.fail
.ok:
    ld a,(hl)
    inc hl
    ret
.fail:
    jp bad_song
decode_line:
    ld l,(ix+0)
    ld h,(ix+1)
    ld de,pending
.cmd:
    call take
    or a
    jp z,bad_song
    cp #10
    jr c,.effect
    jr z,.one
    cp #20
    jr c,.three
    cp #50
    jr c,.cmd
    cp #b0
    jr c,.terminal
    jr z,.cmd
    cp #b1
    jr z,.skip
    cp #c0
    jr c,.two
    jr z,.terminal
    cp #d0
    jr c,.cmd
    jr z,.terminal
    cp #f0
    jr c,.cmd
.one:
    call take
    jr .cmd
.three:
    call take
.two:
    call take
    jr .one
.skip:
    call take
    ld (ix+3),a
    jr .cmd
.effect:
    ld (de),a
    inc e
    ld a,e
    cp 17
    jp nc,bad_song
    jr .cmd
.terminal:
    ld a,(ix+3)
    ld (ix+2),a
.effects:
    ld a,e
    or a
    jr z,.finish
    dec e
    ld a,(de)
    cp 9
    jr nz,.args
    call take
    or a
    jp z,bad_song
    ld (tempo),a
    jr .effects
.args:
    push hl
    ld hl,widths
    ld c,a
    ld b,0
    add hl,bc
    ld b,(hl)
    pop hl
    ld a,b
    or a
    jr z,.effects
.consume:
    call take
    djnz .consume
    jr .effects
.finish:
    ld (ix+0),l
    ld (ix+1),h
    ret
widths: db 0,3,5,1,1,2,0,0,3,1,0,0,0,0,0,0

compare:
    ld a,(de)
    cp (hl)
    ret nz
    inc de
    inc hl
    djnz compare
    ret
prefix: db "ProTracker 3."
vtprefix: db "Vortex Tracker"
