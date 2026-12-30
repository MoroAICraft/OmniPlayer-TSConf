;; #BC resident only during a call from the native music loop.
;; Local player ABI, RAM at 0000 / one private module / two data windows.
    jp rt_abort
    ds 5-$,0
    jp rt_request
    jp rt_poll5
    IFNDEF SIX
; AY alone can spend multiple video frames inside one VM call.
; Sample the level during that call. The outer loop consumes a single
; stop after the guest returns. Never enter guest, page or mute in IRQ.
ay_irq18o:
    call rt_poll
    jr z,.debt
    ld a,'X'
    ld (rt_ui5),a
.debt:
    ld a,1
    ld (rt_crossed),a
    pop af
    ei
    ret
    assert $ <= #20
    ENDIF
    IFDEF SIX
    IFDEF SEVEN
    ds #10-$,0
    ret
    ENDIF
    ds #18-$,0
    jp rt_safe1
    ENDIF
    ds #20-$,0
    jp rt_safe2
    ds #28-$,0
    jp rt_safe3
    IFNDEF SIX
irq_mode18o:
    push af
    ld a,(rt_format)
    cp 12
    jp z,ay_irq18o
    pop af
    jp busy_irq
    ENDIF
    ds #38-$,0
    ret
    IFNDEF SIX
    ; 51h..65h is not part of the 44h/49h-50h page mirrors or NMI.
    ; The locked e13 page-clear loop fills C001h..FFFFh from C000h.
    ; Cancel only before AY INIT. Never interrupt the emulated song.
    ds #51-$,0
ay_clear18o:
    push af
.again:
    rst #08                  ; existing matrix cancellation / rt_abort
    ldir
    ld a,d
    or a                     ; DE wraps on the last chunk
    jr z,.end
    ld b,#10                 ; C = 0, next 4096 bytes
    jr .again
.end:
    pop af
    ret
; Only YM preparation uses this second entry. The destination ends
; at FFFFh, like the AY clear above. Copy the first 4095 bytes.
ym_clear18o:
    ld b,#10
    dec bc
    jp ay_clear18o
    assert $ <= #66
    ds #6a-$,0
    ; One extra sample in SID table setup, before the audio clock.
    ; ym_bind18g reinstalls the regular callback on every new load.
sid_init_key18o:
    call rt_poll
    jr z,.ready
    ld hl,ym_latch18g
    ld (#c65d),hl
.ready:
    ld hl,#d5d9
    ret
; The table is built after clearing the pending action byte,
; with a regular stack, before the first timed DAC slice.
drum_table18o:
    call drum_init_key18o
    ld hl,#7f00
    ret
    assert $ <= #80
    ENDIF
    ds #80-$,0
rt_map2:
    push bc
    ld bc,#12af
    out (c),a
    ld (#004a),a
    ld (rt_pg2),a
    pop bc
    ret
rt_map3:
    push bc
    ld bc,#13af
    out (c),a
    ld (#004b),a
    IFDEF SIX
    ld (#0050),a
    ENDIF
    ld (rt_pg3),a
    pop bc
    ret
rt_safe2:
    call rt_bound
    jp rt_map2
rt_safe3:
    call rt_bound
    jp rt_map3
rt_bound:
    push af
    cp #d1
    jp c,rt_check5
    push hl
    ld hl,rt_format
    push af
    ld a,(hl)
    cp 21
    jr c,.old
    pop af
    pop hl
    cp #d4
    jp nc,rt_stage5
    pop af
    ret
.old:
    pop af
    pop hl
    cp #e0
    jp nc,rt_abort
    pop af
    ret
rt_pg2: db 0
rt_pg3: db 0
rt_irqpages: dw 0
rt_runpages: dw 0
rt_stack: dw 0
rt_size: dw 0
rt_pos: dw 0
rt_count: dw 0
rt_clock: dw 0
rt_alloc: db 0
rt_mode: db 0
rt_format: db 0
rt_error: db 0
rt_part: db 0
rt_parts: db 0
rt_length: dw 0
rt_allowed: dw 0
rt_call: dw 0
rt_slot: db 0
rt_irq: dw 0
rt_name: db "track."
rt_ext: db "pt3",0
rt_request:
    ld a,(rt_format)
    cp 21
    jp nc,rt_abi5
.base:
    ld a,c
    cp #f1
    jr z,.time
    cp #f2
    jr z,.ok
    cp #43
    jr z,.open
    cp #45
    jr z,.ok
    cp #48
    jp z,rt_read
    cp #da
    jr z,.size
    cp #d5
    jr z,.song
    cp #fc
    jr z,.page
    cp #fd
    jr z,.ok
    cp #cc
    jr z,.zero
    jp rt_abort
.zero:
    ld hl,0
.ok:
    xor a
    ret
.time:
    ld hl,(rt_clock)
    ld de,0
    xor a
    ret
.open:
    ld hl,0
    ld (rt_pos),hl
    ld b,7
    xor a
    ret
.size:
    ld hl,(rt_size)
    ld de,0
    xor a
    ret
.song:
    ld (rt_irq),hl
    ld hl,(rt_pg2)
    ld (rt_irqpages),hl
    xor a
    ret
.page:
    ld a,(rt_alloc)
    cp #e0
    jr nc,.full
    ld e,a
    inc a
    ld (rt_alloc),a
    xor a
    ret
.full:
    or a
    ret
rt_read:
    ; Source is paged into #4000 only during the copy. The module
    ; itself remains in #D0. Use a separate window for a low destination.
    push bc
    ld bc,(rt_pos)
    push hl
    ld hl,(rt_size)
    or a
    sbc hl,bc
    pop bc
    jr c,.empty
    or a
    sbc hl,bc
    jr nc,.ok
    add hl,bc
    ld b,h
    ld c,l
.ok:
    ld a,c
    or b
    jr z,.empty
    ld h,d
    ld l,e
    add hl,bc
    jr nc,.safe
    ld a,h
    or l
    jp nz,rt_abort
.safe:
    ld (rt_count),bc
    ld hl,(rt_pos)
    add hl,bc
    ld (rt_pos),hl
    or a
    sbc hl,bc
    ld a,h
    rlca
    rlca
    and 3
.sq_source equ $+1
    add a,#e0
    res 7,h
    set 6,h
    bit 7,d
    jr z,.low
.bank:
    ld (busy_copy),a
    ld (.restore_sp+1),sp
    ld sp,#39f0
.loop:
    push bc
    ld bc,#11af
    out (c),a
    pop bc
    push af
    call .copy
    pop af
    inc a
    push af
    ld a,b
    or c
    jr z,.endcopy
    pop af
    ld hl,#4000
    jr .loop
.endcopy:
    pop af
    IFDEF SIX
    ld a,(#44)
    ELSE
    ld a,#d0
    ENDIF
    ld bc,#11af
    out (c),a
.restore_sp:
    ld sp,0
    xor a
    ld (busy_copy),a
.done:
    ld hl,(rt_count)
    pop bc
    xor a
    ret
.empty:
    ld hl,0
    pop bc
    ld a,1
    or a
    ret
.low:
    bit 6,d
    jp z,rt_abort
    push af
    push hl
    add hl,bc
    call .below
    ld h,d
    ld l,e
    add hl,bc
    call .below
    pop hl
    ld a,(rt_pg2)
    ld (.restore+1),a
    pop af
    call rt_map2
    set 7,h
    res 6,h
    ldir
.restore:
    ld a,0
    call rt_map2
    jr .done
.below:
    dec hl
    bit 7,h
    jp nz,rt_abort
    ret
.copy:
    ; min(BC, 8000-HL), retaining excess for the next bank.
    push hl
    add hl,bc
    ld a,h
    or l
    jr z,.wrap
    bit 7,h
    jr z,.fits
.wrap:
    res 7,h
    ld a,c
    sub l
    ld c,a
    ld a,b
    sbc a,h
    ld b,a
    ex (sp),hl
    IFDEF SEVEN
    call copy_any8
    ELSE
    ldir
    ENDIF
    pop bc
    ret
.fits:
    pop hl
    IFDEF SEVEN
    jp copy_any8
    ELSE
    ldir
    ret
    ENDIF

    IFNDEF SIX
ym_spares18g:
    ld a,(rt_format)
    cp 25
    jp z,ym_packed18g
ym_none18g:
    pop bc
    pop hl
    ld a,1
    or a
    ret
    ENDIF
    ds #0240-$,0
api_rt_load: jp rt_load
api_rt_frame: jp rt_frame
api_rt_pause: jp rt_pause
api_rt_reset_position: jp rt_reset_position
api_rt_close: jp rt_close
api_rt_show: jp rt_show
api_rt_change: jp rt_change
api_rt_prev: jp rt_prev
api_rt_next: jp rt_next
api_rt_info: jp rt_info
api_rt_swap: jp rt_swap
    IFNDEF SIX
    include "ymview12.inc"
; Prime the SID edge detector so a one-scan pulse takes the normal stop path.
ym_latch18g:
    ld hl,2
    ld (#c6fe),hl
    ld a,l
    ret
    ENDIF
    IFDEF SEVEN
cl4Pan12e: db "GS / Stereo / 9.38 kHz",0
ng4Pan12e: db "GS / Stereo / 18.75 kHz",0
ms4Pan12e: db "GS / Stereo / 12.46 kHz",0
gsPan12e: db "GS / Stereo / 12.5 kHz",0
classicPan12e: db "GS / Stereo / 5.36 kHz",0
msPan12e: db "GS / Stereo / 7.48 kHz",0
    ENDIF
    IFDEF SIX
    IFNDEF SEVEN
    include "saa18k.inc"
    ENDIF
    ENDIF
    assert $ <= #300
    ds #300-$,0
rt_conf:
    IFDEF SIX
    dw rt_service,rt_service
    ds 24,0
    dw 1707
    ds 4,0
    ELSE
    ds 34,0
    ENDIF
    db #d1,#d2,#d3,3,0,2,0
    IFDEF SIX
    db 0
    ENDIF
    ; Private vectors only for a normal AY VM call or the FUR sync wait.
    ; The #20 screen (including its original IM2 table) is unmapped here.
    include "mem5.inc"
    IFNDEF SIX
    include "aydata12g.inc"
    ENDIF
    ds #b37-$,0
    ret
    ; The two initial sample transfers in the locked DigiDrum images
    ; run with a regular stack. Latch Esc here without touching the DAC.
    IFNDEF SIX
drum_init_key18o:
    call rt_poll
    jr z,.ready
    inc a
    ld (#7d02),a
.ready:
    ld hl,(#fc04)
    ret
    ENDIF
    ds #b45-$,0
    ret
    IFNDEF SIX
ay_name12: ds 71,0
    include "ayts12g.inc"
    include "ayaddress12g.inc"
    ENDIF
    IFDEF SEVEN
    include "s3m13.inc"
    ENDIF
    IFDEF SIX
    IFNDEF SEVEN
    include "leave18q.inc"
    ENDIF
    ENDIF
    ds #c00-$,0
    ds 257,#0d
    IFNDEF SIX
; #0C00..#0D00 is the complete IM2 table. Still DI during setup.
; C=0 after LDIR and rt_map3 preserves BC. Do not poll in other codecs.
clear_gate18o:
    ld a,(rt_format)
    cp 25
    jp z,ym_clear18o
    dec bc
    ldir
    ret
    assert $ <= #d0d
    ENDIF
    ds #d0d-$,0
    IFDEF SIX
    jp busy_irq
    ELSE
    jp irq_mode18o
    ENDIF
    IFDEF SIX
    IFNDEF SEVEN
    include "vgm18e.inc"
    ENDIF
    ENDIF
    IFNDEF SIX
    ; Keep the #38fc and #39f0 private stacks free for all codecs.
    include "ym12.inc"
    include "aybind12g.inc"
    ENDIF
    IFDEF SEVEN
    include "four12e.inc"
    ENDIF
    ds #e15-$,0
    jp rt_request
    IFNDEF SIX
; #64f3 is the byte source for slot 13 metadata. A is zero on entry.
; This read belongs to the loader, not to the CPU being emulated.
ay_input18o:
    ld a,e
    and 15
    jr nz,.done
    rst #08
.done:
    xor a
    ld hl,(#7823)
    ret
    ENDIF
    ds #e24-$,0
    jp rt_request
    include "busy5a.inc"
    IFNDEF SIX
    include "ymlabel12.inc"
    include "ay12g.inc"
    ENDIF
    IFDEF SEVEN
    include "mod13a.inc"
    ; #0ffc is a device signature. Leave it and its neighbours alone.
    ds #1000-$,0
    include "midbind18l.inc"
    assert $ <= #1064
    ENDIF
    ds #1064-$,0
    jp #5065

rt_load:
    IFDEF SIX
    ld hl,host6
    ld de,prefs6
    IFDEF SEVEN
    ld bc,14
    ELSE
    ld bc,10
    ENDIF
    ldir
    ENDIF
    ld a,(busy_col)
    ld (busy_x),a
    ld a,(breaking)
    ld (busy_break),a
    ld a,(fmt4)
    ld (rt_format),a
    xor a
    ld (rt_cancel),a
    ld (rt_dual),a
    ld a,(fmt4)
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    ld de,rt_rows
    add hl,de
    ld de,rt_ext
    ld bc,3
    ldir
    inc de
    ld a,(hl)
    ld (rt_slot),a
    inc hl
    ld e,(hl)
    inc hl
    ld d,(hl)
    ld (rt_allowed),de
    inc hl
    ld e,(hl)
    inc hl
    ld d,(hl)
    ld (rt_desc),de
    ld a,(fmt4)
    cp 2
    jr nz,.single
    ld a,1
    ld (dual4),a
.single:
    ld a,(fmt4)
    cp 6
    ld a,0
    jr nz,.start
    inc a
.start:
    ld b,a
    ld a,(lastfmt4)
    ld hl,kind4
    cp (hl)
    ld a,b
    jr nz,.fresh
    ld a,(savedlay4)
.fresh:
    ld (layout),a
    ld (rt_mode),a
    ld hl,(current+5)
    ld (rt_size),hl
    ld (rt_files5+3),hl
    ld a,(current+7)
    ld (rt_files5+5),a
    IFDEF SEVEN
    ld a,(current+8)
    ld (wide7),a
    ENDIF
    ld a,(scratch5)
    ld (rt_bottom5),a
    ld a,(part4)
    ld (rt_part),a
    ld hl,rt_begin
    call rt_enter
    push af
    IFDEF SIX
    ld a,(rt_error)
    ld (host6+9),a
    ENDIF
    IFNDEF SIX
    ld a,(sq_missing)
    or a
    jr z,.no_error
    ld (host6+9),a             ; err_pair or err_beep18p
    ds 2,0                     ; retain the tested player addresses
.no_error:
    ENDIF
    ld a,(rt_format)
    cp 21
    jr c,.keys_ready
    ld a,(busy_break)
    ld (breaking),a
    xor a
    ld (extended),a
    ld (psheld),a
.keys_ready:
    ld a,(rt_cancel)
    ld (cancel4),a
    ld hl,(rt_length)
    ld (ticks),hl
    ld a,(rt_hi)
    ld (tick_hi4),a
    ld a,(rt_hz)
    ld (rate4),a
    ld hl,(rt_denom5)
    ld (denom5),hl
    ld a,(rt_dual)
    ld (dual4),a
    ld hl,(rt_allowed)
    ld a,h
    or l
    ld (allow4),a
    ld a,(rt_parts)
    ld (parts4),a
    ld a,(rt_part)
    ld (part4),a
    ld a,(rt_fa)
    ld (digital4),a
    pop af
    ret
rt_frame:
    xor a
    ld (rt_ui5),a
    ld (rt_crossed),a
    IFDEF SIX
    IFNDEF SEVEN
    call vgm_select18e
    ELSE
    ld hl,rt_tick
    ENDIF
    ELSE
    ld hl,rt_tick
    ENDIF
    call rt_enter
    push af
    IFDEF SEVEN
    ld a,(rt_cancel)
    or a
    jr z,.check7
    ld a,'X'
    ld (rt_ui5),a
.check7:
    ld a,(rt_error)
    ld (host6+9),a
    ENDIF
    ld a,(rt_format)
    cp 12
    jr nz,.batch
    IFNDEF SIX
    call ay_status12
    ENDIF
    ld a,(rt_crossed)
    ld (debt4),a
.batch:
    ld a,(rt_ui5)
    ld (action5),a
    ld a,(rt_batch)
    ld (batch4),a
    pop af
    ret
rt_pause:
    ld hl,rt_pause_i
    jp rt_enter
rt_close:
    ld hl,rt_stop
    jp rt_enter
rt_change:
    ld a,(layout)
    ld (rt_mode),a
    ld a,(fmt4)
    or a
    jr z,rt_layout_jump
    ld hl,rt_switch
    IFNDEF SIX
    ld a,(sq_pair)
    or a
    jr z,.one
    ld hl,sq_switch
.one:
    ENDIF
    call rt_enter
rt_layout_jump:
    jp rt_layout
rt_enter:
    ld (rt_call),hl
    ld (rt_stack),sp
    ld sp,#3dfe
    ld bc,#2aaf
    IFDEF SEVEN
    ; A line interrupt may fall during the DI window of a keyboard scan.
    ; Writing a zero mask acknowledges it. Keep the pending tick for rt_tick.
    ld a,h
    cp high rt_tick
    jr nz,.mask
    ld a,l
    cp low rt_tick
    jr z,.mapped
.mask:
    ENDIF
    xor a
    out (c),a
.mapped:
    ld a,#d0
    ld b,#11
    out (c),a
    ld hl,(rt_runpages)
    ld a,(rt_call+1)
    cp high rt_begin
    jr nz,.set
    ld a,(rt_call)
    cp low rt_begin
    jr nz,.set
    ld hl,#d2d1
.set:
    call rt_map
    ld hl,(rt_call)
    call .invoke
    jr rt_leave
.invoke:
    jp (hl)
rt_abort:
    di
    ld (rt_dbg5),sp
    ld (rt_dbg5+2),a
    ld (rt_dbg5+3),bc
    ld (rt_dbg5+5),de
    ld (rt_dbg5+7),hl
    ld sp,#3dfe
    IFDEF SIX
    call fail6
    ENDIF
    ld a,1
    or a
rt_leave:
    di
    push af
    ld a,#7c
    ld i,a
    ld hl,(rt_pg2)
    ld (rt_runpages),hl
    ld bc,#11af
    ld a,#20
    out (c),a
    inc b
    ld a,2
    out (c),a
    inc b
    ld a,#21
    out (c),a
    ld b,#2a
    ld a,1
    out (c),a
    pop af
    ld sp,(rt_stack)
    ret
rt_map:
    ld a,l
    call rt_map2
    ld a,h
    jp rt_map3
    IFDEF SIX
    IFDEF SEVEN
    include "engine7.inc"
    ELSE
    include "engine6.inc"
    ENDIF
    ELSE
rt_begin:
    ld hl,0
    ld (rt_clock),hl
    ld (rt_irq),hl
    ld (rt_length),hl
    ld (rt_hi),hl
    ld (rt_parts),hl
    ld (rt_fa),hl
    ld (rt_batch),hl
    xor a
    ld (sq_pair),a
    ld (sq_missing),a
    ld a,#e0
    ld (rt_read.sq_source),a
    ld a,#d4
    ld (rt_alloc),a
    ld a,(rt_format)
    cp 12
    call z,ay_checked18p
    ld a,(rt_fa)
    or a
    jr z,.normal
    xor a
    ret
.normal:
    ld a,(rt_format)
    cp 6
    jp z,sq_open
rt_single:
    ld a,(rt_slot)
    call rt_map3
    ld hl,#c000
    ld de,#4000
    ld bc,#4000
    ldir
    ld a,#d2
    call rt_map3
    xor a
    ld (#8000),a
    ld hl,#8000
    ld de,#8001
    ld b,#80
    call clear_gate18o
    ld a,(rt_slot)
    ld hl,rt_tail4
    ld bc,52
    cp #bd
    jr z,.tail
    ld hl,rt_tail8
    ld bc,48
    cp #be
    jr z,.tail
    cp #c2
    jr nz,.ready
    ld hl,rt_tail13
    ld bc,88
.tail:
    ld de,#8000
    ldir
.ready:
    ld bc,#fffd
    ld a,#ff
    out (c),a
    ld ix,rt_conf
    ld a,#d0
    call #4000
    ret nz
    ld a,(rt_format)
    cp 14
    call z,rt_fur_init
    ld a,(rt_format)
    cp 12
    jr nz,.load
    call ay_bind12
.load:
    call pt2_gate18j
    cp 21
    jp nc,rt_start5
    ld hl,rt_ext
    ld c,(hl)
    inc hl
    ld d,(hl)
    inc hl
    ld e,(hl)
    ld hl,rt_name
    call #4006
    ret nz
    ld hl,(rt_irq)
    ld a,h
    cp #40
    jr nc,.live
    or 1
    ret
.live:
    ld a,(rt_slot)
    cp #bd
    call z,probe_pt8
    ld a,(rt_slot)
    cp #be
    call z,rt_classic
    ld hl,(#7bd2)
    ld (rt_rate),hl
    call rt_metadata
    call rt_set
    xor a
    ret
rt_set:
    ld hl,(rt_allowed)
    ld a,h
    or l
    ret z
    ld a,(rt_mode)
    ld (hl),a
    ret
rt_tick:
    ld a,(rt_format)
    cp 21
    jp nc,rt_tick5
    ld a,(rt_fa)
    or a
    jp nz,rt_fa_tick
    ld hl,(rt_clock)
    inc hl
    ld (rt_clock),hl
    ; e19 at #49D8 writes the NedoOS scratch byte at #133D on SKS load.
    ; Keep this address out of instructions on the BC runtime page.
    jr .rate
    assert $ <= #133d
    ds #1342-$,0
.rate:
    ld a,(rt_hz)
    or a
    jr z,.ordinary
    ; Engine mode 2. Supply one unit to the same player, never a burst.
    ld hl,3125
    ld (#7bd4),hl
    jp #400c
.ordinary:
    ld a,(sq_pair)
    or a
    jp nz,sq_tick
    ld hl,(rt_irqpages)
    call rt_map
    ld hl,(rt_irq)
    ; Stable Nedo-style callback inputs, including the silent PT1 branch.
    ld de,0
    call rt_enter.invoke
    ld hl,(rt_runpages)
    call rt_map
    ld a,(rt_format)
    cp 14
    jp z,rt_fur_tick
    cp 12
    jp nz,#400c
    ; Only the virtual CPU, not DigiTune or PTSPlay, uses an uninterrupted
    ; physical stack throughout. Latch at most one frame, never reenter.
    ; Use the existing #0C IM2 table during AY only. Keep the #08
    ; wait and all rate converters unchanged. Re-arm only input/debt.
    call ay_arm18o
    ei
    jp #400c
rt_pause_i:
    ld a,(rt_format)
    cp 21
    jp nc,rt_pause5
    ld a,(rt_fa)
    or a
    jr z,.engine
    ld bc,#fffd
    ld e,8
.loop:
    ld b,#ff
    out (c),e
    ld b,#bf
    xor a
    out (c),a
    inc e
    ld a,e
    cp 11
    jr c,.loop
    ret
.engine:
    ld a,(sq_pair)
    or a
    jp nz,sq_pause
    call #401c
    jp ay_pause12
rt_stop:
    ld a,(rt_format)
    cp 21
    jp nc,rt_stop5
    ld a,(rt_fa)
    or a
    ret nz
    ld a,(sq_pair)
    or a
    jp nz,sq_stop
rt_release:
    call ay_release18u
    jp #4003

rt_tail4: incbin "e4.bin",16384
rt_tail8: incbin "e8.bin",16384
rt_tail13: incbin "e13.bin",16384
rt_rate: dw 0
rt_metadata:
    ld a,(rt_format)
    cp 20
    jp z,rt_pt_duration
    cp 12
    jr nz,.regular
    ld hl,(rt_ayticks)
    ld a,h
    or l
    ret z
    ld de,(#63e2)          ; fade length actually installed by the VM
    add hl,de
    jr nc,.length
    ld a,1
    ld (rt_hi),a
    jr .length
.regular:
    cp 14
    jp z,rt_fur_length
    jp c,rt_scan
    cp 15
    ld hl,(#45c5)
    jr z,.length
    ld hl,(#461d)
    cp 18
    jr c,.length
    ld hl,(#4631)
    jr z,.length
    ld hl,(#46a9)
.length:
    ld (rt_length),hl
    ret
rt_rows:
    db "pt3",#bd
    dw 0,r_pt3
    db "pt2",#bd
    dw #521f,r_pt2
    db "ts",0,#bd
    dw 0,r_ts
    db "asc",#be
    dw #65ff,r_asc
    db "stc",#be
    dw #65ff,r_stc
    db "stp",#be
    dw #65ff,r_stp
    db "sqt",#be
    dw #65ff,r_sqt
    db "pt1",#bf
    dw #6202,r_pt1
    db "gtr",#c0
    dw #7b00,r_gtr
    db "fls",#c0
    dw #7b00,r_fls
    db "psc",#c1
    dw #7b00,r_psc
    db "ftc",#c1
    dw #7b00,r_ftc
    db "ay",0,#c2
    dw 0,r_ay
    db "fxm",#c3
    dw #7675,r_fxm
    db "fur",#c4
    dw 0,r_fur
    db "ayc",#c5
    dw #4a3c,r_ayc
    db "sng",#c6
    dw #4df9,r_sng
    db "snd",#c6
    dw #4df9,r_snd
    db "128",#c7
    dw #50d1,r_128
    db "sks",#c8
    dw #58c2,r_sks
    db "pt3",#bd
    dw #521f,r_pt3
    assert $-rt_rows == 168
    db "psg",#cb
    dw 0,r_psg
    db "vtx",#cb
    dw 0,r_vtx
    db "xps",#cb
    dw #70fe,r_xps
    db "yps",#cb
    dw #70fe,r_yps
    db "ym",0,#cb
    dw 0,r_ym
    db "fym",#cc
    dw #75d4,r_fym
    db "vt2",#cd
    dw #5c3c,r_vt
    assert $-rt_rows == 224
r_psg: db "PSG / AY register stream",0
r_vtx: db "VTX / Vortex",0
r_xps: db "XPSG / AY register stream",0
r_yps: db "YPSG / YM register stream",0
r_ym: db "YM  / Atari ST",0
r_fym: db "FYM / AY register stream",0
r_vt: db "VT2 / Vortex Tracker II",0
rt_desc: dw 0
r_pt3: db "PT3 / Pro Tracker 3",0
r_pt2: db "PT2 / Pro Tracker 2",0
r_ts: db "TS / TurboSound",0
r_asc: db "ASC / ASC Sound Master",0
r_stc: db "STC / Sound Tracker",0
r_stp: db "STP / Sound Tracker Pro",0
r_sqt: db "SQT / SQ-Tracker",0
r_pt1: db "PT1 / Pro Tracker 1",0
r_gtr: db "GTR / Global Tracker",0
r_fls: db "FLS / Flash Tracker",0
r_psc: db "PSC / Pro Sound Creator",0
r_ftc: db "FTC / Fast Tracker",0
r_ay: db "AY / ZXAYEMUL",0
r_fxm: db "FXM / Fuxoft AY Language",0
r_fur: db "FUR / Furnace AY",0
r_ayc: db "AYC / CPC register stream",0
r_sng: db "SNG / CPC Soundtrakker",0
r_snd: db "SND / CPC Soundtrakker",0
r_128: db "128 / CPC Soundtrakker 128",0
r_sks: db "SKS / CPC STarKos",0

rt_show:
    call rt_heading
    labelat 10,16,5,formatlabel
    labelat 10,17,5,chipslabel
    ld hl,#5013
    ld de,(rt_desc)
    ld c,15
    call print
    ld a,(fmt4)
    cp 25
    call z,rt_ym_label5
    ld a,(dual4)
    or a
    jr z,.one
    labelat 19,17,15,rt_two
    labelat 62,17,15,rt_pair
    jr .time
.one:
    labelat 19,17,15,chipname
    labelat 62,17,15,outputname
.time:
    ld a,(digital4)
    or a
    jr z,.exact
    labelat 53,16,5,rt_estimate
    jr .source
.exact:
    labelat 53,16,5,lengthlabel
.source:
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
rt_info:
    ld a,(fmt4)
    or a
    jr nz,.engine
    ld a,1
    ld (allow4),a
.engine:
    ld a,(fmt4)
    cp 21
    jp nc,rt_info5
    cp 6
    jr nz,.generic
    labelat 17,21,7,sq_label
    ld de,rt_three
    ld a,(dual4)
    or a
    jr z,.sq
    ld de,rt_six
.sq:
    ld hl,#5517
    ld c,7
    call print
    jp rt_layout
.generic:
    ld a,(fmt4)
    cp 12
    jr z,.ay
    ld a,(dual4)
    or a
    jr z,.single
    labelat 17,21,7,rt_six
    ret
.single:
    ld a,(fmt4)
    cp 20
    jr z,.standard
    cp 15
    jr nc,.cpc
    cp 14
    jp z,rt_fur_info
.standard:
    labelat 17,21,7,rt_three
    jr rt_layout
.cpc:
    labelat 17,21,7,rt_cpc
    jr rt_layout
.ay:
    ; describe8 writes columns 17..59. Keep the song keys and
    ; up to three digits per counter in a separate field.
    ld a,(parts4)
    cp 2
    ret c
    ld hl,#553e
    ld de,rt_brackets
    ld c,9
    call brackets18p
    ld hl,#5547
    ld c,15
    ld a,(parts4)
    cp 100
    jr nc,.long
    ld a,(part4)
    call two
    ld a,47
    call put
    ld a,(parts4)
    jp two
.long:
    ld a,(part4)
    call rt_three_digits
    ld a,'/'
    call put
    ld a,(parts4)
    jp rt_three_digits
rt_layout:
    ld a,(allow4)
    or a
    ret z
    labelat 74,21,#b0,rt_a
    ld a,(layout)
    or a
    ld de,rt_abc
    jr z,.label
    ld de,rt_acb
.label:
    ld hl,#554b
    ld c,15
    jp print
sq_label: db "SQT | ",0
rt_two: db "2 x AY / YM PSG",0
rt_pair: db "AY 1 + AY 2",0
rt_estimate: db "Length~",0
rt_unknown: db "--:--",0
rt_three: db "3 ch / 1 PSG  |  Tick per frame  |  PSG 1.75 MHz",0
rt_cpc: db "3 ch / CPC 1 MHz  |  Tick per frame  |  AY 1.75 MHz",0
rt_six: db "6 ch / 2 PSG  |  Tick per frame  |  PSG 1.75 MHz",0

rt_a: db "A",0
rt_abc: db "-ABC",0
rt_acb: db "-ACB",0

rt_brackets: db "[ ] Song",0
rt_three_digits:
    ld b,47
.quot:
    inc b
    sub 100
    jr nc,.quot
    add a,100
    push af
    ld a,b
    cp 48
    jr nz,.put
    ld a,32
.put:
    call put
    pop af
    jp two
rt_prev:
    ld a,(part4)
    dec a
    jr z,rt_keep
    jr rt_select
rt_next:
    ld a,(parts4)
    ld hl,part4
    cp (hl)
    jr z,rt_keep
    ld a,(hl)
    inc a
rt_select:
    ld (part4),a
    cp a
    ret
rt_keep:
    ld a,1
    or a
    ret
rt_swap:
    ld hl,(core.VARS1+core.VRS.AYREGS+2)
    ld de,(core.VARS1+core.VRS.AYREGS+4)
    ld (core.VARS1+core.VRS.AYREGS+2),de
    ld (core.VARS1+core.VRS.AYREGS+4),hl
    ld hl,(core.VARS1+core.VRS.AYREGS+9)
    ld a,h
    ld h,l
    ld l,a
    ld (core.VARS1+core.VRS.AYREGS+9),hl
    ld hl,core.VARS1+core.VRS.AYREGS+7
    ld a,(hl)
    rrca
    xor (hl)
    and #12
    ld e,a
    add a,a
    or e
    xor (hl)
    ld (hl),a
    ret
    include "fa4.inc"
    include "time4.inc"
    include "length4a.inc"
    include "asc4a.inc"
    include "ptx4a.inc"
    include "sync4a.inc"
    include "outputs4.inc"
    include "title4.inc"
    include "play5.inc"
    include "sq6a.inc"
    include "aystate12g.inc"
    assert $ <= #3555
    ds #3555-$,0
rt_service:
    xor a
    ret
rt_dbg5: ds 9
    include "pair8c.inc"
    include "ayinit12g.inc"
    ; SID key hook tail, outside the IM2 vector bytes.
ym_bind_tail18g:
    ld a,22
    ld (#c6a8),a
    ld hl,rt_sid_pause5
    ret
    ds #3600-$,0
    ds 257,#37
    include "ympool18g.inc"
    ds #3737-$,0
    jp rt_consume5
    include "sqplay6a.inc"
    include "pairplay8c.inc"
    assert $ <= #38d1
    ; FA yield pushes ten words down from #38fc. No SID code there.
    ds #3900-$,0
    include "ymkeys18g.inc"
    assert $ <= #3930
    include "pt2gate18j.inc"
    assert $ <= #3980 ; keep 112 bytes clear below the disk-copy stack
    ; BC only. #39f0 grows down, #3dfe has more than 980 bytes left.
    ; Sample on the entry side of a long AY call too. The next vertical
    ; interrupt can occur just after a short press has already ended.
    ds #3a00-$,0
ay_arm18o:
    push af
    call rt_poll
    jr z,.arm
    ld a,'X'
    ld (rt_ui5),a
.arm:
    pop af
    jp busy_arm.armed
    assert $ <= #3a10
    include "aycheck18p.inc"
    ENDIF
