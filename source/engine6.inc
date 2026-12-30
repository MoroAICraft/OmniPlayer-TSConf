; TS-06 secondary overlay. No OS, browser or SD calls inside the decoder.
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
prefs6: ds 10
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
    ld a,(rt_format)
    cp 37
    jr nz,.mbm
    ld a,(rt_ext+2)
    cp 'k'
    jr z,.bank
    ld hl,rt_name
    or a
    sbc hl,de
    jr nz,.bank
    jr .song
.mbm:
    cp 39
    jr nz,.normal
    ld hl,rt_name
    or a
    sbc hl,de
    jr z,.song
.bank:
    ld hl,rt_files5+32
    ld b,2
    ld a,(hl)
    or a
    jr nz,.found
    ld a,(rt_format)
    sub 34
    ld (rt_error),a
    xor a
    scf
    inc a
    ret
.normal:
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
.song:
    ld hl,rt_files5
    ld b,1
.found:
    xor a
    ret
.not:
    pop de
    ld a,1
    or a
    ret
fail6:
    ; rt_abort resets SP, bypassing the normal VGM clock epilogue.
    ld hl,(rt_call)
    ld de,vgm_run18e
    or a
    sbc hl,de
    call z,vgm_restore18e
    ld a,#d0
    call map1_6
    jp rt_stop
    ds #1309-$,0
wave_delay6:
    push bc
    ld bc,#00c4
    push af
.loop:
    in a,(c)
    rra
    jr nc,.done
    djnz .loop
.done:
    pop af
    pop bc
    ret
    ds #1339-$,0
    jp wave_load6
    ds #1342-$,0
rt_begin:
    ld hl,0
    ld (rt_clock),hl
    ld (rt_irq),hl
    ld (rt_length),hl
    ld (rt_hz),hl
    ld (rt_parts),hl
    ld (rt_fa),hl
    xor a
    ld (rt_batch),a
    ld (rt_error),a   ; prepare15 can fail before the hardware probes
    ld (live6),a
    ld (wave_timer6),a
    ld (rt_hi),a
    ld hl,50
    ld (rt_rate),hl
    ld a,#d0
    ld (#49),a
    ld (#44),a
    call select15
    call rt_map3
    ld hl,#c000
    ld de,#4000
    ld bc,#4000
    ldir
    ld a,(rt_slot)
    inc a
    call rt_map3
    ld hl,#c000
    ld de,#8000
    ld bc,#4000
    ldir
    ld a,#d2
    call rt_map3
    ld a,(rt_slot)
    cp #14
    jr z,.third
    ld hl,#c000
    ld de,#c001
    ld (hl),0
    ld bc,#3fff
    ldir
    ld a,(rt_slot)
    cp #11
    jr z,.ready
    cp #17
    jr z,.ready
    ld hl,#8000
    ld de,#8001
    ld (hl),0
    ld bc,#3fff
    ldir
    jr .ready
.third:
    ld a,#16
    call rt_map2
    ld hl,#8000
    ld de,#c000
    ld bc,195
    ldir
    ; Restore exactly the old zero tail in the private decoder workspace.
    ex de,hl
    ld d,h
    ld e,l
    inc de
    ld (hl),0
    ld bc,#4000-196
    ldir
    ld a,#d1
    call rt_map2
.ready:
    call prepare15
    call hardware6
    ld bc,#fffd
    ld a,#ff
    out (c),a
    ld ix,rt_conf
    ld a,#d0
    call #4000
    jp nz,rt_abort
    ld a,1
    ld (live6),a
    call busy_arm
    call pool6.params
    call #400f
    jp nz,rt_abort
    call pool6.params
    call #4006
    call busy_stop
    jp nz,reject8
    call meta6
    call m15_show
    jp rt_setup5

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

    include "boards6.inc"
equipment6:
    ld a,10
    ld (#ffc),a
    ld a,(rt_slot)
    cp #13
    jr nz,.not_saa
    ; No BaseConf #77 overlay dance on the TS-Conf SD port.
    call saa_bind18k
    ld de,#4860
    ld bc,saa_end6-saa6
    ldir
    ret
.not_saa:
    cp #cc
    jr nz,.not_mtc
    ; The legacy, checksum-identified 200 Hz stream uses the same PSG
    ; callback as 50 Hz, paced by the line counter, without an OPL timer.
    ld a,#18
    ld (#729d),a
    ; After the exact signature match use the TS timer in place of
    ; the NedoOS timer capability check. Preserve actual sound flags.
    xor a
    ld (#7275),a
    ld (#7276),a
    ld (#7277),a
    ret
.not_mtc:
    cp #14
    jr nz,.not_tfm
    ; Mask off 221 BaseConf turbo/port helpers. The clocks belong to TS.
    ld a,#c3
    ld (#5437),a
    ld (#5614),a
    ld hl,#544b
    ld (#5438),hl
    ld hl,#5628
    ld (#5615),hl
    jp tfe_timer8
.not_tfm:
    ld a,(rt_slot)
    cp #11
    ret nz
    ; Isolate legacy gzip tables and generated Huffman code.
    ld hl,vgm_restore12
    ld (#5024),hl
    ld hl,zip_in6
    ld (#5679),hl
    ld hl,zip_out6
    ld (#735b),hl
    xor a
    ld (vgm_hold8),a
    ret
meta6:
    ld a,(rt_format)
    cp 38
    jp c,measure6
    jr nz,.mbm
    ld hl,#6d58
    ld de,#6d68
    ld (hl),#c3
    inc hl
    ld (hl),e
    inc hl
    ld (hl),d
    ld a,#c9
    ld (#6e93),a
    ld a,(#7871)
    ld hl,(#7869)
    ld de,(#786b)
    jr .save
.mbm:
    ld a,#c3
    ld (#6a3c),a
    ld hl,#6a4c
    ld (#6a3d),hl
    ld a,#c9
    ld (#6b7e),a
    ld a,(#783a)
    ld hl,(#7842)
    ld de,(#7844)
.save:
    ld (rt_rate),a
    ld (rt_length),hl
    ld a,e
    ld (rt_hi),a
    ret
rt_tick:
    ; Streams with a verified one-pass length may otherwise loop forever.
    ld a,(rt_format)
    cp 33
    jr c,.limit
    cp 37
    jr nz,.run
.limit:
    ld hl,(rt_length)
    ld a,(rt_hi)
    or h
    or l
    jr z,.run
    ld hl,(rt_left5)
    ld a,(rt_left5+2)
    or h
    or l
    ret z
    ld a,h
    or l
    jr nz,.low
    ld hl,rt_left5+2
    dec (hl)
    ld hl,0
.low:
    dec hl
    ld (rt_left5),hl
.run:
    ld a,(wave_timer6)
    or a
    jr z,.ts
    call wave_clock6
    jr .ready
.ts:
    call rt_wait5
.ready:
    ld hl,(rt_clock)
    inc hl
    ld (rt_clock),hl
    ld a,(rt_slot)
    cp #14
    jp z,play15
    cp #cc
    jr nz,.normal
    ld a,(#7497)
    or a
    jr z,.normal
    call #5cf7
    ld a,(#4c22)
    xor 1
    ret
.normal:
    ld hl,(rt_irq)
    ld a,h
    cp #40
    jp c,#400c
    ld hl,(rt_irqpages)
    call rt_map
    ld hl,(rt_irq)
    ld de,0
    call rt_enter.invoke
    ld hl,(rt_runpages)
    call rt_map
    jp #400c
rt_pause_i:
    call pause6
    ld hl,#0909
    ld (#89e),hl
    ret
pause6:
    ld a,(rt_slot)
    cp #11
    jp z,vgm_pause8
    cp #14
    jp z,pause15
    ld a,(#401c)
    cp #c3
    jp z,#401c
    ret
rt_stop:
    ld a,(live6)
    or a
    ret z
    xor a
    ld (live6),a
    ld a,(rt_slot)
    cp #11
    call leave18q
    call stop15
    jp #4003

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
    ds 28*8
    db "saa",#13
    dw 0,desc_saa
    db "cop",#13
    dw 0,desc_cop
    db "tfm",#14
    dw 0,desc_tfm
    db "tfc",#14
    dw 0,desc_tfc
    db "tfd",#14
    dw 0,desc_tfd
    db "tfe",#14
    dw 0,desc_tfe
    db "mtc",#cc
    dw 0,desc_mtc
    db "vgm",#11
    dw 0,desc_vgm
    db "vgz",#11
    dw 0,desc_vgz
    db "mwm",#10
    dw 0,desc_mwm
    db "mfm",#17
    dw 0,desc_mfm
    db "mbm",#19
    dw 0,desc_mbm
    assert $-rt_rows == 40*8
desc_saa: db "SAA / E-Tracker",0
desc_cop: db "COP / SAM Coupe",0
desc_tfm: db "TFM / TFM Music Maker",0
desc_tfc: db "TFC / TFM compiled",0
desc_tfd: db "TFD / TFM register stream",0
desc_tfe: db "TFE / TFM Music Maker",0
desc_mtc: db "MTC / Multi-track container",0
desc_vgm: db "VGM / Video Game Music",0
desc_vgz: db "VGZ / Video Game Music",0
desc_mwm: db "MWM / MoonBlaster Wave",0
desc_mfm: db "MFM / MoonBlaster FM",0
desc_mbm: db "MBM / MoonBlaster",0
rt_show:
    ld hl,#4d0a
    ld de,selected_name
    ld bc,#460f
    call print_n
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
    call total_time
    ld de,#503e
    ld c,15
    jp minutes
.unknown:
    labelat 62,16,7,rt_unknown
    ret

rt_unknown: db "--:--",0
    include "display6.inc"
    include "scan6.inc"
check_copy6:
    ; Both native TFE and MTC with a TFE child run with rt_format=33.
    ; busy_paint restores #44. Still defer during a transient copy.
    ld a,(rt_format)
    cp 33
    jr z,.staged
    ld a,(#44)
    sub #d0
    ret nz
.staged:
    ld a,(busy_copy)
    ret
copy6:
    jp copy18c
    ds 3,0
pages6:
    ld de,#1bd0
    ld a,(rt_pg2)
    ld h,a
    ld a,(rt_pg3)
    ld l,a
    xor a
    ret
    include "timer8c.inc"
; e5's #401c vector only accepts an OPL-only stream. Dispatch by
; actual active routes; reuse its native OPL3 pan / OPL4 mixer save
; and restore paths, without entering the NedoOS time call at #7dee.
vgm_pause8:
    ld a,(vgm_hold8)
    xor 1
    ld (vgm_hold8),a
    call vgm_pause_ay12
    ld a,(#4205)
    bit 3,a
    call nz,vgm_opl9
    ld a,(#4205)
    bit 2,a
    call nz,vgm_ym9
    ld a,(#4206)
    bit 2,a
    ret z
    ; Keep SAA enabled for mixed streams. Gate output only.
    ; Direct #xxFF must execute above #3fff on MultiSound.
    ld bc,#fffd
    ; #F2 re-enables YM FM. Keep its gate closed until resume.
    ld a,(vgm_hold8)
    or a
    ld a,#f2
    jr z,.saa
    ld a,#f6
.saa:
    out (c),a
    ld a,(vgm_hold8)
    xor 1
    ld hl,#40ac
    and (hl)
    ld d,a
    ld e,#1c
    jp #4090
vgm_opl9:
    ld a,(vgm_hold8)
    ld (#401f),a
    jp #7df4
vgm_leave9:
    ld a,(#401f)
    or a
    ret z
    xor a
    ld (vgm_hold8),a
    jp vgm_opl9
vgm_ym9:
    ; VGM header lives at #762c. YM2203 clock is at offset #44.
    ld a,(#7670)
    ld hl,#7671
    or (hl)
    inc hl
    or (hl)
    ret z
    ld hl,vgm_levels8
    ld bc,#fffd
    ld a,#fa
    call .chip
    ld a,(#7673)
    bit 6,a
    jr z,.gate
    ld a,#fb
    call .chip
.gate:
    ld a,(vgm_hold8)
    or a
    ld a,#fa
    jr z,.set
    ld a,#fe
.set:
    out (c),a
    ret
.chip:
    out (c),a
    ld e,8
.reg:
    out (c),e
    ld a,(vgm_hold8)
    or a
    ld a,(hl)
    jr z,.write
    in a,(c)
    and #1f
    ld (hl),a
    xor a
.write:
    ld b,#bf
    out (c),a
    ld b,#ff
    inc hl
    inc e
    ld a,e
    cp 11
    jr c,.reg
    ret
vgm_hold8: db 0
vgm_levels8: ds 6,0
    include "vgm12f.inc"
    include "mtc15.inc"
    include "mtc17a.inc"

; e5 pads the 64-byte caption with spaces. Remove only its empty
; "] by " suffix after a game title, never edit the GD3 or e5 buffers.
vgm_title18c:
    call title_copy6
    ld a,b
    or a
    ret nz                    ; not a full printable field
    ld hl,title6+63
    ld a,(hl)
    cp ' '
    ret nz
    ld b,60
.scan:
    dec hl
    ld a,(hl)
    cp ' '
    jr nz,.end
    djnz .scan
    ret
.end:
    cp 'y'
    ret nz
    dec hl
    ld a,(hl)
    cp 'b'
    ret nz
    dec hl
    ld a,(hl)
    cp ' '
    ret nz
    dec hl
    ld a,(hl)
    cp ']'
    ret nz
    inc hl
    ld (hl),0
    ret

    ; TS-19f. e5 SAA reset tail. Keep the device clock
    ; running briefly after sync on a pure SAA transition. No wait on
    ; Esc, paused close, failed initialization or mixed-chip playback.
    assert $ == #34f9
saa_sync19f:
    ; e5 installs the active SAA route at runtime. The first seven
    ; bytes at #5195 and all I/O before the sync edge stay untouched.
    ld hl,#4206
    set 2,(hl)                  ; original tail
    ld a,(rt_call)
    cp low rt_stop
    jr nz,.done
    ld a,(#4205)
    or a
    jr nz,.done
    ld a,(#4206)
    cp 4
    jr nz,.done
    ld a,(rt_ui5)
    cp 'X'
    jr z,.done
    ld a,(vgm_hold8)
    or a
    jr nz,.done
    push hl
    ld hl,(rt_call)
    ld a,h
    cp high rt_stop
    jr nz,.back
    ; Bounded in DI. At 14 MHz 9000*26 T fits one display period.
    ld hl,9000
.wait:
    dec hl
    ld a,h
    or l
    jr nz,.wait
.back:
    pop hl
.done:
    xor a                       ; original return status
    ret
saa_sync_end19f:
    assert $ <= #3555
    ds #3555-$,0
rt_service:
    xor a
    ret
rt_dbg5: ds 9
    include "zip6.inc"
