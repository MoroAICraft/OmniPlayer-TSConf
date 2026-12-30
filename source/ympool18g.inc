; Only after the last input byte and transition to gpymfx.
; For two-page input, slots 106..107 were blank. Recycle once.
ym_packed18g:
    ld a,(rt_first5)
    cp #d6
    jr nz,.fail
    ld hl,(#4b88)
    ld bc,#7866
    or a
    sbc hl,bc
    jr nz,.fail
    ld hl,(rt_files5+6)
    ld bc,(rt_size)
    sbc hl,bc
    jr nz,.fail
    ld hl,#d5d4
    ld (rt_slots5+106),hl
    ld (rt_owner5+106),hl
    ld a,l
    ld (rt_first5),a
    ld hl,rt_slots5+106
    jp rt_page5.got
.fail:
    jp ym_none18g
