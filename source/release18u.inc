    ; #BC. Called by rt_release on the normal exit path, before
    ; slot 13 clears R7. #3B00 grows down, #3DFE is the call stack.
    ; Ramp only nonzero, fixed AY amplitudes. Keep envelope phase
    ; and the noise/mixer registers untouched until native reset.
    ds #3b00-$,0
ay_release18u:
    ld a,(rt_format)
    cp 12
    jp nz,#4009
    ld hl,(rt_call)
    ld de,rt_stop
    or a
    sbc hl,de
    jp nz,#4009
    ld a,(#401f)
    or a
    jp nz,#4009
    ld hl,(#400a)
    ld de,#41c0
    or a
    sbc hl,de
    jp nz,#4009
    ld a,(rt_dual)
    ld h,a
    ld l,15
.pass:
    ld d,0
    ld a,h
    or a
    jr z,.first
    ld a,#fe
    call .chip
.first:
    ld a,#ff
    call .chip
    ld a,d
    or a
    jp z,#4009
    dec l
    jp z,#4009
    ld b,250
.hold:
    djnz .hold
    jr .pass
.chip:
    ld bc,#fffd
    out (c),a
    ld e,8
.level:
    out (c),e
    nop
    nop
    in a,(c)
    and 31
    dec a
    cp 15
    jr nc,.skip
    ld b,#bf
    out (c),a
    ld b,#ff
    or d
    ld d,a
.skip:
    inc e
    ld a,e
    cp 11
    jr c,.level
    ret
end_release18u:
    assert $ <= #3b80
