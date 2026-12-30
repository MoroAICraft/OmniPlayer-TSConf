; Stop only. No changes to decode, hardware detection, pause or song timing.
; #1B, in the gap between the legacy request entry and the IM2 table.
leave18q:
    ; Preserve the old cleanup on rejected streams or after pause.
    push af
    ld hl,(rt_call)
    ld de,rt_stop
    or a
    sbc hl,de
    call z,.live
    pop af
    jp z,vgm_leave9
    ret
.live:
    ld a,(rt_format)
    ; TS-19c. e7 reset #6a8b is shared by TFM/TFC/TFD/TFE (IDs 30..33).
    sub 30
    jr z,.fm                   ; keep TFM and TFC dispatch cycles unchanged
    cp 4
    jr c,.fm
    ld a,(rt_slot)
    cp #11
    ret nz
    jr fade18q
.fm:
    ; The original e7 reset writes B0..30 before doing KEY OFF.
    ; Release active notes first on both verified YM2203s.
    ld a,(#401f)
    or a
    ret nz
    ld a,#f8
    call release18q
    ld a,#f9
    call release18q
    ld h,2                    ; SSG on either chip, during FM release
    jr ramp18q
release18q:
    ld bc,#fffd
    out (c),a
    ld e,#80
    ld d,#0f
.op:
    call release_put18q
    inc e
    ld a,e
    and 3
    cp 3
    jr nz,.op
    inc e
    bit 4,e
    jr z,.op
    ld de,#0028
.keys:
    call release_put18q
    inc d
    ld a,d
    cp 3
    jr nz,.keys
    ret
release_put18q:
    ld b,#ff
    out (c),e
    call .wait
    ld b,#bf
    out (c),d
.wait:
    ld a,38
.hold:
    dec a
    jr nz,.hold
    ret

; Pure AY VGM/VGZ. Use the same chip selectors and readback as pause.
; No envelope restart, no write on an absent bus or a zero fixed level.
fade18q:
    ld a,(vgm_hold8)
    or a
    ret nz
    ld a,(#4205)
    dec a
    cp 2
    ret nc
    inc a
    ld h,a
    ld a,(#4206)
    or a
    ret nz
ramp18q:
    ld l,15
.pass:
    ld a,#fa
    call .chip
    bit 1,h
    jr z,.wait
    ld a,#fb
    call .chip
.wait:
    ld b,255
.tick:
    djnz .tick
    dec l
    jr nz,.pass
    ret
.chip:
    ld bc,#fffd
    out (c),a
    ld e,8
.level:
    out (c),e
    nop
    nop
    in a,(c)
    dec a
    cp 15
    jr nc,.skip
    ld b,#bf
    out (c),a
    ld b,#ff
.skip:
    inc e
    ld a,e
    cp 11
    jr c,.level
    ret
end_leave18q:
    assert $ <= #c00
