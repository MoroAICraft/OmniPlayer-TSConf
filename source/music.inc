    assert $ <= #a17e
    ds #a17e-$,0
    include "ptcheck.inc"
; One call per frame at 14 MHz, 286720 T per TS frame (3125/64 Hz).
; No interrupt may enter PTSPlay with SP pointing at instrument data.
manual_start:
    ld hl,0
    ld (badcount),hl
start_music:
    ld sp,#7fff
    ; The upper 14 KiB of the font page is not fetched by text mode.
    ; Save only the area obscured by Info/errors (rows 11 through 25).
    ld bc,#13af
    ld a,font_page18
    out (c),a
    ld hl,#4b00
    ld de,#c000+info_backup18
    call save_view18
    call clear_band
    call verify_entry
    xor a
    ld (host6+9),a
    ld (allow4),a
    ld (digital4),a
    ld (tick_hi4),a
    ld (rate4),a
    call load_track
    ld hl,0
    ld (badcount),hl
restart_part:
    ld a,(kind4)
    ld hl,lastfmt4
    cp (hl)
    jr z,.same
    ld (hl),a
    ld a,(layout)
    ld (savedlay4),a
.same:
    call set_clock4
    call player18
    call playing_footer
    ld a,(fmt4)
    or a
    jr nz,.initialized
    ; A long filename in playing_footer maps the glyphs in #21.
    ; Native PT3 reads the original module in #22 for its entire life.
    ld bc,#13af
    ld a,#22
    out (c),a
    ld a,#ff
    ld bc,#fffd
    out (c),a
    ld a,1
    ld (core.SETUP),a
    call init_pt
.initialized:
    xor a
    ld (paused),a
    ld h,a
    ld l,a
    ld (elapsed),hl
    ld (played),hl
    ld (play_hi4),a
    ld (bar_hi4),a
    ld (fraction),hl
    ld (barrem),hl
    ld hl,#530a
    ld (barptr),hl
    call start_key18o
front_end18:
    assert $ <= #a4d0
    ds #a4d0-$,0
play_loop:
    ld a,(paused)
    or a
    jr z,.prepare
    call wait_frame
    jr .keys
.prepare:
    ld a,(fmt4)
    or a
    jr z,.native
    ld a,(digital4)
    or a
    call z,sync4
    call frame4
    jp z,.end
    ld a,(action5)
    or a
    jr nz,.command
    jr .progress
.native:
    ld a,(tick_hi4)
    cp 44
    jr nc,.decode
    ld hl,play_hi4
    cp (hl)
    jr nz,.decode
    ld hl,(played)
    ld de,(ticks)
    or a
    sbc hl,de
    jr z,.end
.decode:
    ; Single-chip path only. Decode BEFORE frame sync. No queue, no dropping
    ; or duplicating a write to R13, and no UI work between sync and ROUT.
    ld iy,core.VARS1+100
    call core.PLAY_
    ld a,(core.SETUP)
    bit 7,a
    jp nz,.end
    ld a,(layout)
    or a
    jr nz,.acb
    call wait_frame
    call core.ROUT
    jr .progress
.acb:
    call swap_pt
    call wait_frame
    call core.ROUT
    call swap_pt
.progress:
    call step_time4
.keys:
    call readkey
    jp z,play_loop
.command:
    cp 't'
    jp z,tempo_key6
    cp 'X'
    ; The AY guest and some fast loops report Stop via action5 without
    ; readkey. Consume this press before Esc can be taken as Parent.
    jp z,stop_fx5a
    cp 'P'
    jr z,.pause
    cp 'A'
    jp z,change4
    cp '['
    jp z,part_prev
    cp ']'
    jp z,part_next
    cp 'L'
    jp z,previous
    cp 'U'
    jp z,previous
    cp 'N'
    jp z,following
    cp 'D'
    jp z,following
    cp 'S'
    jp z,following
    jp play_loop
.end:
    ld a,(fmt4)
    cp 25
    jr nz,.normal
    ld a,(action5)
    cp 3
    jp z,previous
    cp 4
    jp z,following
    or a
    jp nz,stop_fx5a
.normal:
    ; MOD and S3M can signal end on the same tick as the last cell.
    ; Only finish a nearly full bar on natural end, never on a key press.
    sub 41
    cp 2
    jr nc,.wait
    ld a,(barptr)
    cp #4f
    jr nz,.wait
    call last_cell18
.wait:
    call wait_frame
    ld a,(truncated)
    or a
    jp nz,stop_music
    ld hl,(files)
    dec hl
    ld a,h
    or l
    jp z,stop_music
    jr following
.pause:
    ld a,(paused)
    xor 1
    ld (paused),a
    call pause4
    ld a,(paused)
    or a
    jr z,.resume
    label18 58,11,11,msg_paused
    jp play_loop
.resume:
    label18 58,11,9,msg_playing
    jp play_loop
previous:
    ld hl,(cursor)
    ld de,(firstfile)
    or a
    sbc hl,de
    jr nz,.prev
    ld a,(action5)
    cp 3
    jp z,stop_music
    jp play_loop
.prev:
    add hl,de
    dec hl
    jr switch_song
following:
    ld hl,(cursor)
    inc hl
    ld de,(count)
    or a
    sbc hl,de
    jr c,.next
    ld hl,(firstfile)
    jr switch_song
.next:
    add hl,de
switch_song:
    push hl
    call mute_hw
    pop hl
    call set_cursor
    call draw_browser
    jp start_music
draw_browser:
    call restore_overlay
    jp draw_rows
stop_music:
    call mute_hw
restore_browser:
    ld sp,#7fff
    ; A long renderer may consume part of a scan sequence. Resynchronise
    ; only when returning to the browser. Preserve lastkey (debounce Esc).
    call ps_init
    call matrix_arm18n
    call restore_overlay
    call clear_band
    call long_footer
    jp read_loop
restore_overlay:
    xor a
    ld (layer18),a
    ld bc,#13af
    ld a,font_page18
    out (c),a
    ld hl,#c000+info_backup18
    ld de,#4b00
    call restore_view18
    ret
; Avoid modifying the decoder's envelope/volume state on pause.
mute_hw:
    call close4
mute_one:
    ld bc,#fffd
    ld a,7
    out (c),a
    ld b,#bf
    ld a,63
    out (c),a
    ld e,8
.vol:
    ld b,#ff
    out (c),e
    ld b,#bf
    xor a
    out (c),a
    inc e
    ld a,e
    cp 11
    jr nz,.vol
    ret

;; As in 221 slot 4, use the additional tuning table, and start every
;; channel on a valid sample before the first explicit sample instruction.
init_pt:
    ld hl,song
    call core.START+3
    ld a,(song+99)
    cp 4
    jr nz,.sample
    ld hl,notes4
    ld de,core.NT_
    ld bc,192
    ldir
.sample:
    ld hl,(song+107)
    ld de,202
    or a
    sbc hl,de
    jr c,.none
    add hl,de
    ld bc,(current+5)
    push hl
    inc hl
    inc hl
    or a
    sbc hl,bc
    pop hl
    jr nc,.none
    ld de,song
    add hl,de
    push hl
    ld a,(hl)
    inc hl
    cp (hl)
    jr nc,.failed
    ld e,(hl)
    ld d,0
    inc hl
    add hl,de
    add hl,de
    add hl,de
    add hl,de
    ld de,(check_end)
    or a
    sbc hl,de
    jr c,.valid
    jr nz,.failed
.valid:
    pop hl
    jr .save
.failed:
    pop hl
.none:
    ld hl,default_sample
.save:
    ld (core.VARS1+core.VRS.ChanA+core.CHP.SamPtr),hl
    ld (core.VARS1+core.VRS.ChanB+core.CHP.SamPtr),hl
    ld (core.VARS1+core.VRS.ChanC+core.CHP.SamPtr),hl
    ret
default_sample: db 0,1,1,#90,0,0
notes4: incbin "table4.bin"

; Progress uses a remainder. Never multiply a 16-bit position by bar width.
    assert $ <= #a794
    ds #a794-$,0
minutes:
    ld a,c
    ld (minute_colour4),a
    push de
    ld de,60
    ld bc,0
.loop:
    or a
    sbc hl,de
    jr c,.done
    inc bc
    jr .loop
.done:
    add hl,de
    ld a,l
    pop hl
    push af
    call minute_digits4
    pop af
    jp two
two:
    ld b,'0'-1
.tens:
    inc b
    sub 10
    jr nc,.tens
    add a,'0'+10
    push af
    ld a,b
    call put
    pop af
    jp put

info_window:
    ld hl,#4b07
    ld d,15
.wipe:
    push hl
    ld bc,#4c00
    ld a,32
    call fill
    pop hl
    inc h
    dec d
    jr nz,.wipe
    ld hl,#4b07
    ld bc,#4c0b
    ld de,#0d01
    call box
    call labels18
    labelrow18 9,11,9,msg_title
    labelrow18 58,11,9,msg_playing
    labelrow18 70,11,9,msg_zero
    db 0
    ld a,(fmt4)
    or a
    jp nz,show4
    ld hl,song+30
    ld b,32
.find:
    ld a,(hl)
    cp 33
    jr nc,.title
    inc hl
    djnz .find
    ld hl,#4d0a
    ld de,selected_name
    ld bc,#460f
    call print_n
    jr .author
.title:
    ld de,song+30
    ld hl,#4d0a
    call field
.author:
    ld hl,song+66
    ld b,32
.check_author:
    ld a,(hl)
    cp 33
    jr nc,.has_author
    inc hl
    djnz .check_author
    jr .format
.has_author:
    label18 10,14,5,msg_by
    ld de,song+66
    ld hl,#4e0d
    call field
.format:
    call labels18
    labelrow18 10,16,5,formatlabel
    labelrow18 10,17,5,chipslabel
    labelrow18 19,16,15,ptname
    db 0
    ld a,(edition)
    cp ' '
    ld de,vtname
    jr z,.variant
    ld de,ptversion
.variant:
    call print
    call labels18
    labelrow18 19,17,15,chipname
    labelrow18 53,16,5,lengthlabel
    db 0
    ld a,(tick_hi4)
    cp 44
    jr c,.known
    label18 62,16,7,unbounded_time
    jr .output
.known:
    call total_time
    ld de,#503e
    ld c,15
    call minutes
.output:
    call labels18
    labelrow18 53,17,5,outputlabel
    labelrow18 62,17,15,outputname
    db 0
draw_meter:
    ld hl,(ticks)
    ld a,(tick_hi4)
    cp 44
    ld a,10
    jr nc,.bar
    ld a,(tick_hi4)
    or h
    or l
    ld a,0
    jr nz,.bar
    ld a,10
.bar:
    ld hl,#530a
    ld bc,#4602
    call fill
    label18 10,21,5,infolabel
    call detail4
    ld hl,#570a
    ld bc,#4602
    ld a,10
    call fill
    call labels18
    labelrow18 11,24,9,p_key
    labelrow18 12,24,7,p_hint
    labelrow18 27,24,9,prev_key
    labelrow18 34,24,7,prev_hint
    labelrow18 43,24,9,next_key
    labelrow18 59,24,7,next_hint
    labelrow18 69,24,9,esc_key
    labelrow18 72,24,7,esc_hint
    db 0
    ret
unbounded_time: db "--:--",0
field:
    ld b,32
    ld c,15
.loop:
    ld a,(de)
    or a
    ret z
    call printable
    call put
    inc de
    djnz .loop
    ret
    include "dninfo.inc"
    assert $ <= #a977
info_end18:
    ds #a977-$,0
elapsed: dw 0
played: dw 0
barptr: dw 0
barrem: dw 0
fraction: dw 0
paused: db 0
msg_playing: db "Playing",0
msg_paused: db "Paused ",0
msg_zero: db "00:00",0
msg_by: db "by",0
formatlabel: db "Format",0
chipslabel: db "Chips",0
chipname: db "1 x AY / YM PSG",0
lengthlabel: db "Length",0
outputlabel: db "Output",0
outputname: db "AY 1",0
ptname: db "PT3 / ",0
ptversion: db "Pro Tracker 3."
edition: db "5",0
vtname: db "Vortex Tracker",0
infolabel: db "Info",0

p_key: db "P",0
p_hint: db "-Pause/Play",0
prev_key: db "Left/Up",0
prev_hint: db "-Prev",0
next_key: db "Right/Down/Space",0
next_hint: db "-Next",0
esc_key: db "Esc",0
esc_hint: db "-Stop",0
