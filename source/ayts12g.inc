; Only FF/FE on the full FFFD port select a chip. Some single-PSG
; players select FE throughout. Keep their only stream on AY 1.
ay_index12:
    ld a,d
    cp #fe
    jr c,.normal
    ld a,c
    cp #fd
    jr nz,.normal
    ld a,b
    cp #ff
    jr nz,.normal
    ld a,(#470b)
    or a
    jr nz,.normal
    ld a,(ay_base12)
    or a
    jr nz,.known
    ld a,d
    ld (ay_base12),a
    jp #4525
.known:
    xor d
    cpl
    ld hl,#4513
    cp (hl)
    jp z,#4525
    ld (hl),a
    ld hl,#456e
    inc a
    jr z,.primary
    ld hl,ay_regs12
    ; Announce dual output only after a real R0..R13 write to AY 2.
    ld a,#c3
    ld (#4500),a
    ld de,ay_data12
    ld (#4501),de
.primary:
    ld (#450b),hl
    ld (#4553),hl
    ld a,(ay_other12)
    ld hl,#456c
    ld d,(hl)
    ld (hl),a
    ld a,d
    ld (ay_other12),a
    jp #4525
.normal:
    ld a,d
    ld (#456c),a
    jp #4525
