;; YF16. The decoder, packet compiler and their validators run first.
;; The TS adapter admits the pinned drum, SID, YMT and MIX1 renderers.
;; No Nedo keyboard hook, video or BaseConf clock lease is entered here.
rt_fx_begin5:
    ; Called only for a recognised YM tag, including MIX1.
    ld a,(rt_format)
    cp 25
    jp nz,rt_abort
    ld a,(#4b7a)
    cp 2
    jp nz,rt_abort
    ld hl,(#7516)
    ld (rt_rate),hl
    ld hl,(#7518)
    ld (rt_length),hl
    ld a,(#4b7b)
    call rt_bound
    ld (rt_context5),a
    ld a,(#4b77)
    call rt_safe3
    jp rt_pcm12
.classic:
    ld hl,(#c004)
    ld de,#c088
    or a
    sbc hl,de
    jp z,.sid
    ld hl,(#c004)
    ld de,#c090
    or a
    sbc hl,de
    jp nz,rt_abort
    ld hl,(#c00c)
    ld de,15612
    or a
    sbc hl,de
    jp nz,rt_abort
    ld hl,(#4b88)
    ld a,l
    cp 'd'
    jp nz,rt_abort
    ld a,h
    sub '0'
    cp 6
    jp nc,rt_abort
    ; Omit the old mapping-port probe. Map only packets from the
    ; validated ownership list. Preserve the 22T slots of two port reads.
    ld a,#c3
    ld (#c9c8),a
    ld hl,#c9e5
    ld (#c9c9),hl
    ld a,(#4b89)
    cp '2'
    ld hl,.normal
    jr c,.patch
    ld hl,.other
.patch:
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    push hl
    ld hl,.power
    ld bc,5
    ldir
    inc de
    inc de
    inc de
    inc de
    ld a,1
    ld (de),a
    pop hl
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    ld a,#af
    ld (de),a
    inc de
    ld a,#12
    ld (de),a
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    push hl
    ld hl,.verify
    ld bc,5
    ldir
    pop hl
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    ld a,#c3
    ld (de),a
    inc de
    ld a,low rt_drum_meter5
    ld (de),a
    inc de
    ld a,high rt_drum_meter5
    ld (de),a
    ld e,(hl)
    inc hl
    ld d,(hl)
    ld (rt_drum_done5+2),de
    ld hl,rt_drum_pause5
    ld (#cad4),hl
    ld hl,(#caf8)
    ld (rt_drum_resume5+4),hl
    ld a,#cd
    ld (#caf7),a
    ld hl,rt_drum_resume5
    ld (#caf8),hl
    ld hl,#c134
    ld (rt_live5+1),hl
    ld hl,#c291
    ld (rt_exit5+1),hl
    ld a,#c9
    ld (#c174),a
    ld hl,#c24e
    ld a,1
    jr .ready
.sid:
    ld hl,(#c00c)
    ld de,6537
    or a
    sbc hl,de
    jp nz,rt_abort
    call ym_bind18g
    ld (#c29a),hl
    ld a,#cd
    ld (#c2a9),a
    ld hl,rt_sid_resume5
    ld (#c2aa),hl
    ld hl,#c133
    ld (rt_live5+1),hl
    ld hl,#c2e0
    ld (rt_exit5+1),hl
    ld a,#c9
    ld (#c171),a
    ld a,#c3
    ld (#c8fd),a
    ld hl,rt_sid_meter5
    ld (#c8fe),hl
    ld hl,#c24b
    ld a,2
.ready:
    ld (rt_fx5),a
    ld (hl),#c3
    inc hl
    ld (hl),low rt_check_ay5
    inc hl
    ld (hl),high rt_check_ay5
.init:
    xor a
    ld (rt_ui5),a
    ld hl,0
    ld (rt_fx_pos5),hl
    ld (rt_bar5),hl
    ld hl,(rt_rate)
    ld (rt_second5),hl
    ld hl,#930a
    ld (rt_ptr5),hl
    ld hl,#3030
    ld (rt_digits5),hl
    ld (rt_digits5+2),hl
    jp rt_ym_setup12
.normal: dw #cdd5,#ce3b,#ce54,#d1af,#cea5
.other:  dw #cd8b,#cdeb,#ce00,#d0fd,#ce4a
.power: ld a,r
    ld a,(#7d12)
.verify: ld a,r
    ld a,(#7d03)
rt_check_ay5:
    ld a,(rt_pg2)
    cp d
    ret

rt_fx_tick5:
    di
    ld (rt_return5+1),sp
    ld a,(rt_context5)
    ld bc,#11af
    out (c),a
    ld sp,#fe00
    ld bc,#20af
    ld a,5
    out (c),a
rt_live5:
    call 0
rt_exit5:
    ld a,(0)
    ld (rt_ui5),a
    or a
    jr nz,.done
    ; A drum stream reports the boundary between two packets. Its
    ; final packet has no successor. Finish the UI at normal EOF only.
    ld hl,(rt_fx_pos5)
    inc hl
    ld de,(rt_length)
    sbc hl,de
    jr nz,.done
    ld a,(rt_pg2)
    call rt_meter_fx5
.done:
    ld bc,#20af
    ld a,6
    out (c),a
    ld b,#11
    ld a,#d0
    out (c),a
rt_return5:
    ld sp,0
    xor a
    ret
rt_context5: db 0
rt_ui5: db 0
rt_fx_pos5: dw 0
rt_bar5: dw 0
rt_ptr5: dw 0
rt_second5: dw 0
rt_digits5: db "0000"

rt_drum_pause5:
    call rt_draw_pause5
    jp #c25e
rt_drum_resume5:
    call rt_draw_resume5
    ld hl,0
    ret
rt_sid_pause5:
    call rt_draw_pause5
    jp #c25b
rt_sid_resume5:
    call rt_draw_resume5
    ld hl,(#c2db)
    ret
rt_draw_pause5:
    push hl
    ld hl,.text
    jr rt_draw_label5
.text: db "Paused "
rt_draw_resume5:
    push hl
    ld hl,.text
    jr rt_draw_label5
.text: db "Playing"
rt_draw_label5:
    push af
    push bc
    push de
    ld a,(rt_fx5)
    cp 2
    ld a,(#7d06)
    jr nz,.set
    ld a,(#ca37)
.set:
    ld (rt_scr_restore5+1),a
    ld bc,#12af
    ld a,#20
    out (c),a
    ld de,#8b3a
    ld bc,7
    ldir
    call rt_scr_restore5
    pop de
    pop bc
    pop af
    pop hl
    ret

rt_drum_meter5:
    ld (rt_drum_sp5+1),sp
    ld sp,#3b00
    push hl
    push de
    push bc
    ld a,(#7d06)
    call rt_meter_fx5
    pop bc
    pop de
    pop hl
rt_drum_sp5:
    ld sp,0
rt_drum_done5:
    ld iy,0
    ld (#7a00),iy
    jp (ix)

rt_sid_meter5:
    ld b,19
.wait:
    djnz .wait
    ld a,(#ca37)
rt_meter_fx5:
    ld (rt_scr_restore5+1),a
    ld hl,rt_fx_pos5
    inc (hl)
    jr nz,.step
    inc hl
    inc (hl)
.step:
    ld hl,(rt_second5)
    dec hl
    ld (rt_second5),hl
    ld a,h
    or l
    jr nz,.bar
    ld hl,(rt_rate)
    ld (rt_second5),hl
    ld hl,rt_digits5+3
    ld b,4
.carry:
    inc (hl)
    ld a,(hl)
    cp '9'+1
    jr z,.next
    ld a,b
    cp 3
    jr nz,.draw
    ld a,(hl)
    cp '6'
    jr c,.draw
.next:
    ld (hl),'0'
    dec hl
    djnz .carry
.draw:
    ld a,#20
    ld bc,#12af
    out (c),a
    ld hl,(rt_digits5)
    ld (#8b46),hl
    ld hl,(rt_digits5+2)
    ld (#8b49),hl
    call rt_scr_restore5
.bar:
    ld hl,(rt_bar5)
    ld de,70
    add hl,de
    ld de,(rt_length)
    jr nc,.less
    or a
    sbc hl,de
    jr .do
.less:
    sbc hl,de
    jr c,.skip
.do:
    ld (rt_bar5),hl
    ld hl,(rt_ptr5)
    ld a,l
    cp 80
    ret nc
    ld a,#20
    ld bc,#12af
    out (c),a
    ld (hl),0
    set 7,l
    ld (hl),11
    res 7,l
    inc l
    ld (rt_ptr5),hl
    jp rt_scr_restore5
.skip:
    add hl,de
    ld (rt_bar5),hl
    ret
rt_scr_restore5:
    ld a,0
    ld bc,#12af
    out (c),a
    ret

rt_ym_setup12:
    ld a,(rt_fx5)
    cp 4
    jp nz,rt_setup5
    ld hl,(rt_rate)
    dec hl
    ld a,h
    or l
    jp nz,rt_abort
    ld a,1
    ld (rt_hz),a
    ld hl,64
    ld (rt_denom5),hl
    jp rt_set

