ay_data12:
    ld a,(#4513)
    cp #fe
    jr nz,.resume
    ld a,(#456c)
    cp 14
    jr nc,.resume
    ld a,1
    ld (rt_dual),a
.resume:
    ld a,(#456c)
    jp #4503
ay_sig12:
    db #f3,#31,#ff,#01,#fe,#02,#28,#04,#af,#32,#4d,#03
    db #3e,#fe,#3c,#32,#4c,#03,#f6,#fe,#01,#fd,#ff,#ed,#79
