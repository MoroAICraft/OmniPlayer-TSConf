; Slot 13 has built the initial VM registers. Keep its reset, stack,
; both register sets and page shadows. No nested allocation, I/O or
; IRQ during this call. The first free VM page is dead on return.
ay_fast18b:
    call #4232
    push af
    push hl
    ld a,(rt_alloc)
    cp #d9                 ; file handle plus the four AY VM pages
    jr c,.done
    cp #e0
    jr nc,.done
    ld hl,#7808
    cp (hl)
    jr c,.done
    jr z,.done
    ld a,(hl)
    cp #d4
    jr c,.done
    push de
    push bc
    push ix
    ex af,af'
    push af
    exx
    push hl
    push de
    push bc
    ld hl,(rt_pg2)
    push hl
    ld a,(rt_alloc)
    call rt_map2
    ld a,#0e
    call rt_map3
    ld hl,#f100
    ld de,#8000
    ld bc,#0f00
    ldir
    ld a,(#7808)
    call rt_map3
    call #8000
    pop hl
    call rt_map
    pop bc
    pop de
    pop hl
    exx
    pop af
    ex af,af'
    pop ix
    pop bc
    pop de
.done:
    pop hl
    pop af
    ret
ay_gate_end18b:
    assert $ <= #800
