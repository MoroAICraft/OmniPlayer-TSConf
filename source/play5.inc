;; TS clock, without an OPL timer or an external operating system.
rt_start5:
    xor a
    ld (rt_fast5),a
    ld (rt_fx5),a
    ld (rt_vlayout5),a
    jp pair_init
unpaired5:
    ld hl,rt_owner5
    ld a,(rt_bottom5)
    ld b,68
    call .fill
    ld a,#1c
    ld b,4
    call .fill
    xor a
    ld b,12
.blank:
    ld (hl),a
    inc hl
    djnz .blank
    ld a,#fa
    ld b,4
    call .fill
    push hl
    ld hl,(rt_size)
    dec hl
    ld a,(rt_files5+5)
    ld d,a
    ld a,h
    and l
    inc a
    jr nz,.page
    dec d
.page:
    ld a,d
    add hl,hl
    rla
    add hl,hl
    rla
    add a,#d5
    ld (rt_first5),a
    pop hl
    ld b,20
.stage:
    cp #e8
    jr c,.next
    ld a,#e8
    ld (hl),0
    jr .skip
.next:
    ld (hl),a
    inc a
.skip:
    inc hl
    djnz .stage
    ld hl,rt_owner5
    ld de,rt_slots5
    ld bc,108
    ldir
    ld a,(rt_format)
    cp 25
    jr nz,.regular
    ; The standalone keyboard belongs to TS-Conf, not NedoOS.
    ld hl,0
    ld (#4b66),hl
    ld a,#d0
    ld (#0049),a
    xor a
    ld (#4b68),a
    ; Valid host entry in e12 itself (JP 0005h). Legacy 0E15h lies
    ; outside the resident ABI accepted by the MIX/YMT validators.
    ld hl,#4a15
    ld (#4bb1),hl
.regular:
    cp 22
    jr nz,.vt
    ; Fixed TS target AY1. Enable the original per-register permutation
    ; for layouts 1..6. Preserve 0 (mono) and reserved 7 as direct data.
    ld hl,#0918
    ld (#716a),hl
    ld a,#ff
    ld (#718c),a
    ld (#71bc),a
    jr .probe
.vt:
    cp 27
    jr nz,.probe
    ; VT compiler and resident cores, with the original timer test bypassed.
    ld a,1
    ld (#5390),a
    ld hl,#c9af
    ld (#44b8),hl
    ld a,#c9
    ld (#4522),a
.probe:
    call busy_arm
    call .params
    call #400f
    jp nz,rt_abort
    call .params
    call #4006
    call busy_stop
    jp nz,rt_abort
    ld a,(rt_format)
    cp 27
    jp z,rt_vt5
    cp 26
    jr z,.fym
    call rt_kind12
    ld b,a
    ld a,(rt_format)
    sub 21
    ld e,a
    ld d,0
    ld hl,.kinds
    add hl,de
    ld a,b
    cp (hl)
    jp nz,rt_abort
    ld a,(#7515)
    or a
    jr nz,.model
    ; YM3b appends a 4-byte loop position after the 14 lanes.
    ld a,(#7518)
    ld b,a
    add a,a
    add a,a
    add a,a
    sub b
    add a,a
    ld b,a
    ld a,(#7528)
    sub b
    cp 8
    ld a,'3'
    jr nz,.model
    ld a,'b'
.model:
    ld (rt_model5),a
    ld a,(#7283)
    and 7
    ld (rt_vlayout5),a
    ld a,(#4b76)
    or a
    jp nz,rt_fx_begin5
    ld a,(#7512)
    cp 3
    jr nz,.dump
    ld a,(#7514)
    cp 13
    jp nz,rt_abort
.dump:
    ld hl,(#7516)
    ld (rt_rate),hl
    ld hl,(#7518)
    jr .save
.fym:
    ld a,(#774b)
    ld l,a
    ld h,0
    ld (rt_rate),hl
    ld hl,(#4c20)
.save:
    ld (rt_length),hl
    jp rt_setup5
.kinds: db 0,1,3,3,2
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
rt_vt5:
    ld a,(#53a9)
    dec a
    cp 2
    jp nc,rt_abort
    ld (rt_dual),a
    or a
    jr z,.one
    ld hl,0
    ld (rt_allowed),hl
.one:
    ld a,(#5477)
    dec a
    cp 4
    jp nc,rt_abort
    add a,a
    ld e,a
    ld d,0
    ld hl,.rates
    add hl,de
    ld e,(hl)
    inc hl
    ld d,(hl)
    ld (rt_rate),de
    ld a,(#5477)
    cp 4
    jr nz,.slower
    ld (rt_fast5),a
    call #50cb
    call rt_no_sp5
    ld a,#c9
    ld (#8196),a
    ld (#c196),a
    xor a
    ld (#490a),a
    ld (#490f),a
    ld (rt_missed5),a
    ld (rt_missed5+1),a
    ld (rt_allowed),a
    ld (rt_allowed+1),a
.slower:
    ld hl,(#546c)
    ld de,(#546e)
    call rt_store_length
    jp rt_setup5
.rates: dw 50,0,200,1000
rt_setup5:
    ld hl,(rt_length)
    ld (rt_left5),hl
    ld a,(rt_hi)
    ld (rt_left5+2),a
    or h
    or l
    jp z,rt_abort
    call rt_set
    ld hl,(rt_rate)
    ld a,h
    or l
    jp z,.frame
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
rt_tick5:
    ld a,(rt_fast5)
    or a
    jp nz,rt_1000
    ld a,(rt_fx5)
    or a
    jp nz,rt_fx_tick5
    ld hl,(rt_left5)
    ld a,(rt_left5+2)
    or h
    or l
    ret z
    ld a,h
    or l
    jr nz,.dec
    ld hl,rt_left5+2
    dec (hl)
    ld hl,0
.dec:
    dec hl
    ld (rt_left5),hl
    call rt_wait5
    ld a,(rt_format)
    cp 27
    jr z,.vt
    cp 26
    jr z,.fym
    call pair_step
    jr .more
.fym:
    call #45a1
    jr .more
.vt:
    call #46a2
    ld hl,(rt_left5)
    ld a,(rt_left5+2)
    or h
    or l
    call nz,#4636
    di
    call #42d7
.more:
    ld a,1
    or a
    ret
    include "irq5.inc"
    include "vtfast5.inc"
rt_pause5:
    jp pair_pause
rt_stop5:
    ret
rt_switch5:
    cp #cc
    jp z,#7555
    jp nc,#5b9b
    ld bc,#fffd
    ld a,#ff
    out (c),a
    ld hl,0
    jp rt_switch.save
    include "fx5.inc"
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
rt_info5:
    ld a,(rt_fx5)
    cp 3
    jp nc,rt_pcm_info12
    ld hl,(rt_rate)
    ld a,h
    or l
    jr nz,.number
    labelat 17,21,7,.frame
    ld a,(dual4)
    or a
    jp z,rt_layout
    labelat 17,21,7,.two
    ret
.number:
    labelat 17,21,7,.base
    ld a,(dual4)
    or a
    jr z,.rate
    labelat 17,21,7,.two
.rate:
    ld hl,(rt_rate)
    ld de,1000
    or a
    sbc hl,de
    jr z,.thousand
    add hl,de
    ld de,100
    ld b,47
.tens:
    inc b
    or a
    sbc hl,de
    jr nc,.tens
    add hl,de
    ld a,l
    push af
    ld a,b
    cp 48
    jr nz,.write
    ld a,32
.write:
    ld hl,#5529
    ld c,15
    call put
    pop af
    call two
    jr .extra
.thousand:
    labelat 40,21,15,.kilo
.extra:
    ld a,(fmt4)
    cp 22
    jp nz,rt_layout
    ld a,(rt_vlayout5)
    or a
    jr nz,.mapped
    labelat 68,21,15,.mono
    ret
.mapped:
    add a,a
    add a,a
    ld e,a
    ld d,0
    ld hl,.names
    add hl,de
    ex de,hl
    ld hl,#5546
    ld c,15
    jp print
.mono: db "MONO (HW)",0
.names: db "MON",0,"ABC",0,"ACB",0,"BAC",0,"BCA",0,"CAB",0,"CBA",0,"---",0
.frame: db "3 ch / 1 PSG  |  Tick per frame  |  PSG 1.75 MHz",0
.base: db "3 ch / 1 PSG  |  Tick     0 Hz  |  PSG 1.75 MHz",0
.two: db "6 ch / 2 PSG",0
.kilo: db "1000",0
