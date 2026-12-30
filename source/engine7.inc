rt_safe1:
    cp #d0
    jr z,map1_6
    call rt_bound
map1_6:
    ld (#44),a
    push bc
    ld bc,#11af
    out (c),a
    pop bc
    ret
prefs6: ds 14
rt_fa: db 0
rt_dual: db 0
rt_ui5: db 0
rt_rate: dw 0
rt_hz: db 0
rt_hi: db 0
rt_desc: dw 0
live6: db 0
rt_prev:
rt_next:
rt_switch:
rt_layout:
    ret
file6:
    ld a,(de)
    cp '/'
    jr nz,.plain
    inc de
    ld a,(de)
    cp 't'
    jr z,.plain
    dec de
.plain:
    ld hl,rt_name
    push de
    ld b,10
.cmp:
    ld a,(de)
    cp (hl)
    jr nz,.not
    inc hl
    inc de
    djnz .cmp
    pop de
    ld hl,0
    ld (io7_pos),hl
    ld (io7_pos+2),hl
    ld hl,rt_files5
    ld b,1
    xor a
    ret
.not:
    pop de
    or 1
    ret
fail6:
    call busy_stop
    ld a,(ready7)
    or a
    jr z,.map
    ld a,(rt_cancel)
    or a
    jr nz,.map
    ld a,10
    ld (rt_error),a
.map:
    ld a,#d0
    call map1_6
    jp cancel11
wide7: db 0
route7: db 0
choice7: db "0",0
mod7: db "0",0
slow7: db "0",0
delay7: db "32",0
ready7: db 0
idle7: db 0
clock7: dw 0
high7: dw 0
err7: db 0
; On a CD prefix accept only CD81 and CD61. Same A and Z contract
; as .chn in detect10. The little-endian suffix difference for 61
; against 81 is -2, just as for 6C against 8C.
octa18a:
    ld hl,(#c43a)
    ld de,#3138
    or a
    sbc hl,de
    ret z
    inc hl
    inc hl
    ld a,h
    or l
    ret
    align 2,0
wideKey18a: db 0            ; diagnostic, valid only on a wide hit
    assert $ <= #12eb
    ds #12eb-$,0
    incbin "waits68.bin"
    assert $ == #1342
    ds #1348-$,0
    db "/",0
rt_begin:
    ld hl,0
    ld (rt_clock),hl
    ld (high7),hl
    ld (clock7),hl
    ld (rt_irq),hl
    ld (rt_length),hl
    ld (rt_hz),hl
    ld (rt_parts),hl
    ld (rt_fa),hl
    ld (ready7),hl
    xor a
    ld (gs_mask8),a
    ld (rt_batch),a
    ld (live6),a
    ld (rt_hi),a
    ld (rt_error),a
    ld (err7),a
    ld (mode10),a
    ld (approx8),a
    ld (io7_valid),a
    ld hl,50
    ld (rt_rate),hl
    ld a,#d0
    ld (#49),a
    ld (#44),a
    ld a,10
    ld (#ffc),a
    ld hl,#0c00
    ld (rt_conf+37),hl
    xor a
    ld (rt_conf+30),a
    ld (rt_conf+31),a
    ld (rt_conf+41),a
    ld (#1341),a
    ld (#224e),a
    ld a,(prefs6+13)
    or a
    jr z,.normallevel
    ld a,8
.normallevel:
    ld (#3e54),a
    ld hl,choice7
    ld (rt_conf+20),hl
    ld hl,mod7
    ld (rt_conf+22),hl
    ld hl,delay7
    ld (rt_conf+18),hl
    ld hl,slow7
    ld (rt_conf+26),hl
    ld a,(prefs6+12)
    add a,'0'
    ld (slow7),a
    ld hl,0
    ld (duration7),hl
    ld (tail13),hl
    ; One clock per track: probing, measurement and initialization can
    ; each rearm IM2, but they must not restart the visible blink phase.
    ld (busy_second),hl
    ld a,14
    ld (busy_colour),a
    ld a,12
    ld (busy_wait),a
    ; header7 is earlier than the first driver file-open, including when
    ; replaying, auto-advancing or recovering from an aborted stream.
    ld (io7_pos),hl
    ld (io7_pos+2),hl
    call route_select7
    call check10
    call header7
load7:
    call pool6
    ld a,(rt_slot)
    cp 11
    jr nz,.go
    ld a,(prefs6+6)
    ld hl,prefs6+7
    cp (hl)
    jr z,.go
    ld a,(mode10)
    or a
    jp nz,run11
.go:
    ld a,(rt_slot)
    call rt_map3
    ld hl,#c000
    ld de,#4000
    ld bc,#4000
    call copy16_8
    ld a,#d1
    call rt_map2
    ld a,(rt_slot)
    cp #bd
    jr z,.uart
    inc a
    call rt_map3
    ld hl,#c000
    ld de,#8000
    ld bc,#4000
    call copy16_8
    jr .init
.uart:
    ld a,#0e
    call rt_map3
    ld hl,#e000
    ld de,#8000
    ld bc,52
    ldir
.init:
    ld a,#d2
    call rt_map3
    ld bc,#fffd
    ld a,#ff
    out (c),a
    ld a,(rt_slot)
    cp 9
    call z,ram7
    ld a,(rt_slot)
    cp 11
    jr nz,.start
    ld hl,send7
    ld (#42bd),hl
    call mp3_upload7
    call busy_arm
.start:
    call timeline7
    ld ix,rt_conf
    ld a,#d0
    call #4000
    jp nz,init_failure7
    call wide_opl12a
    ld a,1
    ld (live6),a
    call busy_arm
    call pool6.params
    call #400f
    jp nz,init_failure7
    ld a,(rt_format)
    cp 43
    jr c,.prepare
    call busy_stop
    call measure7
    call busy_arm
.prepare:
    call pool6.params
    call #4006
    call busy_stop
    jp nz,init_failure7
    ld a,(#1341)
    or a
    jp nz,init_failure7
    call meta7
    call set10
    call detail7
    jp rt_setup5
init_failure7:
    call busy_stop
    ld a,(rt_cancel)
    or a
    jp nz,rt_abort
    ld a,(rt_slot)
    cp 9
    jr nz,.other
    ld a,(rt_format)
    cp 41
    jr nz,.bad
    ld a,(prefs6+11)
    or a
    jr nz,.bad
    ld a,(gs7)
    or a
    jr z,.bad
    call rt_stop
    call use_gs7
    xor a
    ld (err7),a
    jp load7
.other:
    cp 11
    jr nz,.bad
    ld a,(rt_format)
    cp 43
    ld a,8
    jr nc,fail7
.bad:
    ld a,(err7)
    or a
    jr nz,fail7
    ld a,9
fail7:
    ld (rt_error),a
    jp rt_abort
gs7: db 0
route_select7:
    xor a
    ld (gs7),a
    ld (route7),a
    ld a,(rt_format)
    cp 40
    jp z,midi7
    cp 42
    jr z,.wave
    in a,(#bb)
    cp #ff
    jr z,.test
    ld a,1
    ld (gs7),a
    ld hl,rt_conf+37
    set 4,(hl)
.test:
    ld a,(rt_format)
    cp 43
    jr nc,use_gs7
    ld a,(prefs6+11)
    cp 2
    jr z,use_gs7
.wave:
    call probe_opl6
    ld a,(rt_conf+30)
    cp 2
    jr nz,.nowave
    ld hl,rt_conf+38
    set 1,(hl)
    ld a,'1'
    ld (mod7),a
    ld a,9
    jr select_slot7
.nowave:
    ld a,(rt_format)
    cp 42
    jr z,need_wave7
    ld a,(prefs6+11)
    or a
    jr nz,need_wave7
use_gs7:
    ld a,(gs7)
    or a
    ld a,7
    jp z,missing_card19e
    ld a,'2'
    ld (mod7),a
    ld a,11
select_slot7:
    ld (rt_slot),a
    ret
need_wave7:
    ld a,1
    jp fail7
midi7:
    ld a,(prefs6+10)
    cp 3
    jr nc,.serial
    call probe_opl6
    ld a,(rt_conf+30)
    cp 2
    jr z,.wave
    ld a,(prefs6+10)
    cp 1
    jr z,need_wave7
.serial:
    ld a,(prefs6+10)
    cp 5
    jr z,.opna
    call probe_fm6
    ld a,(rt_conf+31)
    or a
    jr z,.missing
    ld a,(prefs6+10)
    cp 3
    jr nc,.go
    ld a,4
    jr .go
.opna:
    call opna7
    jr nz,.missing
    ld a,5
.go:
    ld (route7),a
    add a,'0'
    ld (choice7),a
    ld a,#bd
    jr select_slot7
.missing:
    ld a,6
    jp fail7
.wave:
    ld a,'1'
    ld (choice7),a
    ld a,12
    jr select_slot7
pool6:
    ld a,(prefs6+6)
    ld (rt_files5),a
    ld a,(prefs6+8)
    ld (rt_files5+32),a
    ld hl,prefs6+3
    ld de,rt_files5+35
    ld bc,3
    ldir
    ld hl,rt_owner5
    ld de,rt_owner5+1
    ld bc,107
    ld (hl),0
    ldir
    ld hl,rt_owner5
    ld a,(rt_bottom5)
    add a,68
    ld b,a
    ld a,(prefs6+7)
    ld c,a
    ld a,b
    sub c
    jp c,rt_abort
    jr z,.fixed
    ld b,a
    ld a,c
    call .fill
.fixed:
    ld a,#1d
    ld b,3
    call .fill
    ld a,#fa
    ld b,4
    call .fill
    ld a,#d4
    ld (rt_first5),a
    ld b,20
    call .fill
    ld hl,rt_owner5
    ld de,rt_slots5
    ld bc,108
    ldir
    ret
.fill:
    ld (hl),a
    inc hl
    inc a
    djnz .fill
    ret
.params:
    ld hl,rt_ext
    ld c,(hl)
    inc hl
    ld d,(hl)
    inc hl
    ld e,(hl)
    ld hl,rt_name
    ret
probe_fm6:
    ld a,#f8
    call ymtest6
    ret nz
    ld a,#f9
    call ymtest6
    ret nz
    ld a,(prefs6+2)
    inc a
    ld (rt_conf+31),a
    ld a,3
    ld (rt_conf+37),a
    ; A positive GS status signature selects MultiSound's #01ff/#00ff.
    ; Avoid issuing any GS command while probing the SAA route.
    in a,(#bb)
    cp #ff
    ld a,1
    jr z,.save
    inc a
.save:
    ld (rt_conf+41),a
    ret
ymtest6:
    ld bc,#fffd
    out (c),a
    ld de,#3027
    call ymput6
    ld de,#ff24
    call ymput6
    ld de,#0325
    call ymput6
    ld de,#0527
    call ymput6
    ld b,0
.again:
    push bc
    ld b,#ff
    in a,(c)
    and #03
    cp 1
    pop bc
    jr z,.ok
    djnz .again
    or 1
.ok:
    push af
    ld de,#3027
    call ymput6
    pop af
    ret
ymput6:
    ld bc,#fffd
    out (c),e
    call delay6
    ld b,#bf
    out (c),d
delay6:
    xor a
.wait:
    dec a
    jr nz,.wait
    ret
probe_opl6:
    in a,(#c4)
    cp #ff
    ret z
    call oplstop6
    in a,(#c4)
    and #e0
    ret nz
    ld de,#ff03
    call oplput6
    ld de,#4204
    call oplput6
    call delay6
    call delay6
    in a,(#c4)
    and #e0
    cp #a0
    push af
    call oplstop6
    pop af
    ret nz
    ld a,1
    ld (rt_conf+30),a
    ld hl,rt_conf+37
    set 2,(hl)
    inc hl
    set 4,(hl)
    ld a,(prefs6+1)
    or a
    ret nz
    ; Firmware 1.01 switches the wave ports to #c2/#c3 on IN #c6.
    in a,(#c6)
    ld a,5
    out (#c6),a
    call delay6
    ld a,3
    out (#c7),a
    call delay6
    ld a,2
    out (#c2),a
    call delay6
    in a,(#c3)
    and #e0
    cp #20
    ret nz
    ld a,2
    ld (rt_conf+30),a
    ld hl,rt_conf+37
    set 3,(hl)
    inc hl
    set 0,(hl)
    ret
oplstop6:
    ld de,#0004
    call oplput6
    ld de,#8004
    call oplput6
    ld de,#0004
oplput6:
    ld a,e
    out (#c4),a
    call delay6
    ld a,d
    out (#c5),a
    jp delay6
service7:
    ld a,b
    cp 1
    jr nz,local_service7
    ld a,(prefs6+7)
    push hl
    ld hl,prefs6+6
    cp (hl)
    pop hl
    jp z,io7_wide
local_service7:
    ld a,c
    cp #f1
    jr z,.time
    cp #f2
    jr z,.yield
    cp #e5
    jr z,.tell
    cp #f7
    jr c,.normal
    cp #fa
    jr c,.turbo
.normal:
    jp normal7
.tell:
    push ix
    call rt_file5
    ld l,(ix+6)
    ld h,(ix+7)
    ld e,(ix+8)
    ld d,0
    pop ix
    xor a
    ret
.time:
    ld hl,(rt_clock)
    ld de,(high7)
    xor a
    ret
.yield:
    ld a,(ready7)
    or a
    jr nz,.active
    ld a,(rt_slot)
    cp 11
    jr nz,.done
    ld a,i
    cp #0c
    jr nz,.done
    ei
    halt
    xor a
    ret
.active:
    ld hl,(clock7)
    ld de,(rt_clock)
    or a
    sbc hl,de
    ret nz
    ei
    halt
    xor a
    ret
.turbo:
    cp #f9
    jr nz,.done
    ld a,(prefs6+12)
    or a
    ret z
    ld a,(rt_slot)
    cp #bd
    jr nz,.done
    push bc
    ld bc,#20af
    ld a,6
    bit 3,e
    jr z,.speed
    ld a,4
.speed:
    out (c),a
    pop bc
.done:
    xor a
    ret
latch7:
    push af
    push hl
    push de
    push bc
    call tick7
    pop bc
    pop de
    pop hl
    pop af
    ei
    reti
tick7:
    ld hl,(rt_clock)
    inc hl
    ld (rt_clock),hl
    ld a,h
    or l
    jr nz,.schedule
    ld hl,(high7)
    inc hl
    ld (high7),hl
.schedule:
    call rt_schedule
    ld b,#2a
    ld a,1
    out (c),a
    ret
rt_tick:
    ld a,1
    ld (ready7),a
    call rt_arm4
    ei
driver7:
    ei
    ld a,(rt_format)
    cp 40
    jp z,midi_loop7
    cp 43
    jr nc,.play
    ; A tracker update may run into the following IRQ. Do not lose that
    ; tick by going straight into a second HALT, or by remapping the UI.
    ld hl,(rt_clock)
    ld de,(clock7)
    or a
    sbc hl,de
    jr nz,.tracker
    halt
.tracker:
    ld hl,(clock7)
    inc hl
    ld (clock7),hl
.play:
    ld hl,(rt_irq)
    ld a,h
    cp #40
    jr c,.normal
    ld hl,(rt_irqpages)
    call rt_map
    ld hl,(rt_irq)
    ld de,0
    call rt_enter.invoke
    ld hl,(rt_runpages)
    call rt_map
.normal:
    call #400c
    push af
    ld a,(#1341)
    or a
    ld a,10
    jp nz,fail7
    pop af
    ret z
    ld a,(rt_format)
    cp 43
    ld e,1
    jp c,key7
    ld hl,(rt_clock)
    ld de,(clock7)
    ld (clock7),hl
    or a
    sbc hl,de
    jr z,driver7
    ld e,l
    call sampleTime8
    jp key7
rt_pause_i:
    call #401c
    di
    ld hl,#0909
    ld (#89e),hl
    ret
rt_stop:
    xor a
    ld (ready7),a
    ld a,(live6)
    or a
    ret z
    xor a
    ld (live6),a
    call #4009
    call #4003
    di
    ld bc,#20af
    ld a,6
    out (c),a
    ret
rt_swap:
    ret
rt_poll:
    ld a,#fe
    in a,(#fe)
    rra
    jr c,.ok
    ld a,#f7
    in a,(#fe)
    cpl
    and 1
    ret
.ok:
    xor a
    ret
rt_cancel: db 0
rt_batch: db 0
rt_setup5:
    ld hl,(rt_length)
    ld (rt_left5),hl
    ld a,(rt_hi)
    ld (rt_left5+2),a
    or h
    or l
    ld hl,(rt_rate)
    ld a,h
    or l
    jp z,rt_setrate6.frame
rt_setrate6:
    ld de,49
    or a
    sbc hl,de
    jp c,rt_abort
    ld de,952
    sbc hl,de
    jp nc,rt_abort
    ; Each video line lasts 224 TS clocks, 320 lines. Divide once at
    ; load time. Carry both the integer column and the fractional residue.
    ld hl,(rt_rate)
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld (rt_denom5),hl
    ld (rt_hz),a
    ld hl,0
    ld (rt_phase5),hl
    ld de,(rt_rate)
    ld bc,3500000 & 65535
    ld a,3500000 >> 16
    ; 24-bit / 16-bit. Quotient in A:BC, remainder HL.
    ld l,a
    or a
    sbc hl,de
    ld ix,0
    jr nc,.extra16
    add hl,de
    jr .regular
.extra16:
    inc ix
.regular:
    ld a,16
.bits:
    sla c
    rl b
    adc hl,hl
    or a
    sbc hl,de
    jr nc,.bit
    add hl,de
    jr .next
.bit:
    inc c
.next:
    dec a
    jr nz,.bits
    ld (rt_rem5),hl
    ld h,b
    ld l,c
    ld de,224
    ld bc,0
    ld a,ixl
    or a
    jr z,.lines
    ; 65536 = 292 * 224 + 128
    ld bc,292
    ld de,128
    add hl,de
    ld de,224
.lines:
    or a
    sbc hl,de
    jr c,.done
    inc bc
    jr .lines
.done:
    add hl,de
    ld a,l
    ld (rt_delta5),a
    ld (rt_lines5),bc
    ld a,1
    ld (rt_hz),a
.frame:
    xor a
    ret
rt_wait5:
    ld a,(rt_hz)
    or a
    ret z
    call rt_arm4
    ei
    halt
    di
    ld hl,(rt_phase5)
    ld de,(rt_rem5)
    add hl,de
    ld de,(rt_rate)
    or a
    sbc hl,de
    jr nc,.extra
    add hl,de
    or a
    jr .pos
.extra:
    scf
.pos:
    ld (rt_phase5),hl
    ld a,(rt_delta5)
    adc a,0
    ld hl,(rt_line)
    ld de,(rt_lines5)
    add hl,de
    jp rt_schedule.join
rt_left5: ds 3
rt_fast5: db 0
rt_fx5: db 0
rt_model5: db 0
rt_vlayout5: db 0
rt_rem5: dw 0
rt_phase5: dw 0
rt_lines5: dw 0
rt_delta5: db 0
rt_denom5: dw 0

    include "sync4a.inc"
rt_rows:
    ds 40*8
    db "mid",12
    dw 0,desc_mid7
    db "mod",9
    dw 0,desc_mod7
    db "s3m",9
    dw 0,desc_s3m7
    db "mp3",11
    dw 0,desc_mp37
    assert $-rt_rows == 44*8
desc_mid7: db "MID / Standard MIDI File",0
desc_mod7: db "MOD / Amiga module",0
desc_s3m7: db "S3M / Scream Tracker 3",0
desc_mp37: db "MP3 / MPEG Audio",0
wave7: db "YMF278B / OPL4 PCM",0
moon7: db "MoonSound OPL4",0
uart7: db "MIDI serial",0
ms17: db "UART AY1 (MS Old)",0
ms27: db "UART AY2 (MS New)",0
ym7: db "UART YM2608",0
gsname7: db "GS / NeoGS",0
ngs7: db "NeoGS",0
dsp7: db "Audio decoder",0
pcm7: db "PCM mixer",0
seq7: db "MIDI tempo map",0
trk7: db "Tracker tempo",0
str7: db "MPEG audio",0
chip7: dw 0
out7: dw 0
info7: dw 0
meta7:
    ld hl,wave7
    ld de,moon7
    ld bc,seq7
    ld a,(rt_slot)
    cp 12
    jr z,.midi
    cp #bd
    jr nz,.module
    ld hl,uart7
    ld de,ms17
    ld a,(route7)
    cp 3
    jr z,.midi
    ld de,ms27
    cp 4
    jr z,.midi
    ld de,ym7
.midi:
    call .save
    ld hl,#6c18
    ld a,(rt_slot)
    cp 12
    jr z,.time
    ld hl,#60bc
.time:
    call read_pair7
    ret c
    call .sixty
    push de
    call read_pair7
    pop bc
    ret c
    ex de,hl
    add hl,bc
    ex de,hl
    call .sixty
    push de
    call read_pair7
    pop hl
    ret c
    add hl,de
    jp seconds7
.sixty:
    inc hl
    push hl
    ld h,d
    ld l,e
    add hl,hl
    add hl,hl
    ld d,h
    ld e,l
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    or a
    sbc hl,de
    ex de,hl
    pop hl
    ret
.module:
    ld bc,trk7
    cp 9
    jr z,.moduleinfo
    ld hl,pcm7
    ld de,gsname7
    ld a,(rt_format)
    cp 43
    jr c,.moduleinfo
    ld hl,dsp7
    ld de,ngs7
    ld bc,str7
.moduleinfo:
    call .save
    ld hl,(duration7)
    jp seconds7
.save:
    ld (chip7),hl
    ld (out7),de
    ld (info7),bc
    ret
read_pair7:
    ld a,(hl)
    sub '0'
    cp 10
    ccf
    ret c
    add a,a
    ld b,a
    add a,a
    add a,a
    add a,b
    ld b,a
    inc hl
    ld a,(hl)
    inc hl
    sub '0'
    cp 10
    ccf
    ret c
    add a,b
    ld e,a
    ld d,0
    ret
seconds7:
    ld b,50
    ld d,h
    ld e,l
    ld hl,(tail13)  ; zero except after a successful S3M scan
    xor a
.times:
    add hl,de
    adc a,0
    djnz .times
    ld (rt_length),hl
    ld (rt_hi),a
    ret
output6:
    ld hl,#5113
    ld de,(chip7)
    ld bc,#200f
    call print_n
    ld hl,#513e
    ld de,(out7)
    ld bc,#120f
    jp print_n
rt_info:
    ld hl,#5511
    ld de,(info7)
    ld c,7
    jp print
rt_show:
    ld hl,#4d0a
    ld de,selected_name
    ld bc,#460f
    call print_n
    labelat 10,14,7,title7
    labelat 10,16,5,formatlabel
    labelat 10,17,5,chipslabel
    ld hl,#5013
    ld de,(rt_desc)
    ld c,15
    call print
    call output6
    labelat 53,16,5,lengthlabel
    labelat 53,17,5,outputlabel
    ld hl,(ticks)
    ld a,(tick_hi4)
    or h
    or l
    jr z,.unknown
    ld a,(approx8)
    or a
    jr z,.exact
    labelat 53,16,5,approxtext8
.exact:
    call total_time
    ld de,#503e
    ld c,15
    jp minutes
.unknown:
    labelat 62,16,7,rt_unknown
    ret

rt_unknown: db "--:--",0
check_copy6:
    ld a,(#44)
    sub #d0
    ret nz
    ld a,(busy_copy)
    ret
copy6:
    jp z,rt_read.low
    jp rt_read.bank
pages6:
    ld de,#0fd0
    ld a,(rt_pg2)
    ld h,a
    ld a,(rt_pg3)
    ld l,a
    xor a
    ret
    include "measure7.inc"
    include "stream7.inc"
send7:
    call #4a9c
    jp #4ab1
    include "mp3init8b.inc"
; Dedicated MOD type table in the fixed engine window. The original
; 16 binary records end immediately before the ProTracker string.
; Z for an exact match. On success A still holds the MOD id (41)
; for CD81/8CHN. The OR of the adjusted difference is 0 for CD61/6CHN.
detect10:
    ld a,(rt_format)
    cp 41
    ret nz
    ld hl,(#c438)
    ld de,#4443
    or a
    sbc hl,de
    jr nz,.other
    jp octa18a
    ds 1,0                  ; preserve bus alignment of the CHN path
.other:
    ld hl,(#c438)
    ld de,#4338
    or a
    sbc hl,de
    jr z,.chn
    inc hl
    inc hl
    ld a,h
    or l
    ret nz
.chn:
    ld hl,(#c43a)
    ld de,#4e48
    or a
    sbc hl,de
    ret
modtypes10:
    incbin "e0.bin",#112c,16*7
    db "CD81",8
    dw #51bf
    db "CD61",6
    dw #51bf
    assert $-modtypes10 == 18*7
    assert $ <= #224e
    ds #2250-$,0
    include "midi_ui7.inc"
    include "ram7.inc"
    include "header7.inc"
    include "timeline7a.inc"
    include "fast8a.inc"
    include "mp3clock8b.inc"
    include "s3mstream12d.inc"
    ; Only the missing-card path reaches here. MOD (41) needs GS/NeoGS
    ; and MP3 (43) requires a decoder. Keep both successful paths intact.
    assert $ == #2fed
missing_card19e:
    ld a,(rt_format)
    cp 43
    ld a,8
    sbc a,0             ; error 7 for MOD, error 8 for MP3
    jp fail7
    assert $ <= cache7
    ds cache7-$,0
    ds 512,0
    include "mp3data8b.inc"
chip12c: db "GS / 4 DAC / 12.5 kHz",0
device12c: db "GS 12 MHz",0

    assert $ <= #3555
    ds #3555-$,0
rt_service:
    xor a
    ret
rt_dbg5: ds 9

    assert $ == #3560
gs_cache8:
    ; First three sectors of a large GS MOD only. No SD seek or reread.
    ld hl,(io7_idx+2)
    ld a,h
    or l
    ret nz
    ld a,(io7_idx+1)
    or a
    ld b,1
    ld hl,cache7
    ld de,gs_head8
    ld c,2
    jr z,.blk
    cp 2
    ld b,2
    jr nz,.signature
    ld de,gs_head8+512
    ld a,(gs_mask8)
    or b
    ld (gs_mask8),a
    ld bc,438
    ldir
    ret
    ; measure7 writes #358E..#3590 for the duration provider.
    assert $ <= #358e
    ds #3591-$,0
.signature:
    cp 4
    ret nz
    ld hl,cache7+56
    ld de,gs_head8+950
    ld b,4
    ld c,0
.blk:
    ld a,(gs_mask8)
    or b
    ld (gs_mask8),a
    ld b,c
    ld c,0
    ld a,b
    or a
    jr nz,.copy
    ld c,4
.copy:
    ldir
    ret
    assert $ <= #35bf
    ds #35bf-$,0
gs_mask8: db 0
gs_head8: ds 954
    assert $ <= #3980
    include "clock10.inc"
