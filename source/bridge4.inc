;; Bridge in #02. No engine vectors remain live while the TS UI runs.
scratch5: db 0
busy_col: db 3
action5: db 0
cancel4: db 0
batch4: db 0
kind4: db 0
lastfmt4: db 255
savedlay4: db 0
digital4: db 0
fmt4: db 0
layout: db 0
part4: db 0
parts4: db 0
dual4: db 0
allow4: db 0
open4:
    ld hl,api_rt_load
    jp portal
frame4:
    ld hl,api_rt_frame
    call portal
    push af
    ld a,(fmt4)
    cp 40
    jr c,.ok
    ld a,(host6+9)
    or a
    jp nz,failed4
.ok:
    pop af
    ret
pause4:
    xor a
    ld (debt4),a
    ld a,(fmt4)
    or a
    jr nz,.engine
    ld a,(paused)
    or a
    ret z
    jp mute_one
.engine:
    cp 12
    jr nz,.pause
    xor a
    out (#fe),a
.pause:
    ld hl,api_rt_pause
    jp portal
close4:
    ld a,(rate4)
    or a
    jr z,.base
    ld hl,api_rt_reset_position
    call portal
    xor a
    ld (rate4),a
.base:
    ld a,(fmt4)
    or a
    ret z
    ld hl,api_rt_close
    call portal
quiet4:
    ld a,(fmt4)
    cp 12
    jr nz,.ay
    xor a
    out (#fe),a
.ay:
    ld a,(dual4)
    or a
    jr z,.one
    ld bc,#fffd
    ld a,#fe
    out (c),a
    call mute_one
.one:
    ld bc,#fffd
    ld a,#ff
    out (c),a
    ret
show4:
    ld hl,api_rt_show
    call portal
    jp draw_meter
change4:
    ld a,(allow4)
    or a
    jp z,play_loop
    ld a,(layout)
    xor 1
    ld (layout),a
    ld (savedlay4),a
    ld hl,api_rt_change
    call portal
    jp play_loop
part_prev:
    ld hl,api_rt_prev
    jr setpart4
part_next:
    ld hl,api_rt_next
setpart4:
    ld a,(fmt4)
    cp 12
    jp nz,play_loop
    call portal
    jp nz,play_loop
    call mute_hw
load_part18p:
    call open4
    jp nz,failed4
    jp restart_part
detail4:
    ld hl,api_rt_info
    jp info8
swap_pt:
    ld hl,api_rt_swap
portal:
    ld bc,#10af
    ld a,(fmt4)
    cp 28
    ld a,#bc
    jr c,.select
    ld a,(fmt4)
    cp 40
    ld a,#1b
    jr c,.select
    ld a,#0f
.select:
    out (c),a
    call .invoke
    di
    ld bc,#10af
    ld a,#23
    out (c),a
    ret
.invoke:
    jp (hl)
    include "meter4a.inc"

tempo_key6:
    ld a,(fmt4)
    cp 30                      ; user tempo switch for TFM only
    jp nz,play_loop
    ld hl,api_rt_swap          ; TS-06 private table, window 1 still screen
    call info8
    jp play_loop

prepare6:
    ld hl,(midi_pref)
    ld (host6+10),hl
    ld hl,(slow_uart)
    ld (host6+12),hl
    ld hl,(profile)
    ld (host6),hl
    ld a,(slow_tfm)
    ld (host6+2),a
    ld a,(fmt4)
    cp 28
    ret c
    jp bank6
host6: ds 14

step7:
    ld a,(batch4)
    or a
    ret z
    jp step_time4.batch

cache7 equ #3000
using7: db 0
disk7:
    ld (io7_return+1),sp
    ld sp,#7f00
    push af
    ld a,1
    ld (using7),a
    ld bc,#10af
    ld a,#23
    out (c),a
    pop af
    jr z,.next
    ld hl,(current+1)
    ld de,(current+3)
    call start_cluster
.next:
    call nextsector
    jr nc,io7_return
io7_bad:
    call release_sd
    ld hl,#ffff
    ld (cached),hl
    ld (cached+2),hl
    scf
io7_return:
    ld sp,0
    ld a,0
    ld (using7),a
    ld bc,#10af
    ld a,15
    out (c),a
    ret c
    ld hl,blk
    ld de,cache7
    ld bc,512
    ldir
    ; io7_fetch expects carry from the disk read, independent of the tap.
    push af
    ld a,(fmt4)
    cp 41
    call z,#3560
    pop af
    ret

