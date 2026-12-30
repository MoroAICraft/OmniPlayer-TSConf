; Bounded probes on the output actually needed by the requested format.
; Reset timers both before and after the test. Never hard-reset GS or IDE.
hardware6:
    xor a
    ld (rt_error),a
    ld (rt_conf+30),a
    ld (rt_conf+31),a
    ld (rt_conf+41),a
    ld hl,#0c00
    ld (rt_conf+37),hl
    ld a,(prefs6+2)
    ld (rt_conf+24),a
    ld a,(rt_slot)
    cp #13
    jr z,.saa
    cp #14
    jr z,.tfm
    cp #cc
    jr z,.mtc
    cp #11
    call z,probe_fm6
    call probe_opl6
    ld a,(rt_slot)
    cp #11
    jp z,equipment6
    ld a,(rt_conf+30)
    cp 2
    jr z,.ready
    ld a,1
    jr .error
.ready:
    jp equipment6
.tfm:
    call probe_fm6
    ld a,(rt_conf+31)
    or a
    jr z,.needfm
    jp equipment6
.mtc:
    call probe_fm6
    jp equipment6
.saa:
    call probe_fm6
    ld a,(rt_conf+31)
    or a
    jr z,.needfm
    jp equipment6
.needfm:
    ld a,2
.error:
    ld (rt_error),a
    jp rt_abort
probe_fm6:
    ld a,#f8
    call ymtest6
    ret nz
    ld a,#f9
    call ymtest6
    ret nz
    ld a,(prefs6+2)
    inc a
    ld (rt_conf+31),a
    ld a,3
    ld (rt_conf+37),a
    ; A positive GS status signature selects MultiSound's #01ff/#00ff.
    ; Avoid issuing any GS command while probing the SAA route.
    in a,(#bb)
    cp #ff
    ld a,1
    jr z,.save
    inc a
.save:
    ld (rt_conf+41),a
    ret
ymtest6:
    ld bc,#fffd
    out (c),a
    ld de,#3027
    call ymput6
    ld de,#ff24
    call ymput6
    ld de,#0325
    call ymput6
    ld de,#0527
    call ymput6
    ld b,0
.again:
    push bc
    ld b,#ff
    in a,(c)
    and #03
    cp 1
    pop bc
    jr z,.ok
    djnz .again
    or 1
.ok:
    push af
    ld de,#3027
    call ymput6
    pop af
    ret
ymput6:
    ld bc,#fffd
    out (c),e
    call delay6
    ld b,#bf
    out (c),d
delay6:
    xor a
.wait:
    dec a
    jr nz,.wait
    ret
probe_opl6:
    in a,(#c4)
    cp #ff
    ret z
    call oplstop6
    in a,(#c4)
    and #e0
    ret nz
    ld de,#ff03
    call oplput6
    ld de,#4204
    call oplput6
    call delay6
    call delay6
    in a,(#c4)
    and #e0
    cp #a0
    push af
    call oplstop6
    pop af
    ret nz
    ld a,1
    ld (rt_conf+30),a
    ld hl,rt_conf+37
    set 2,(hl)
    inc hl
    set 4,(hl)
    ld a,(prefs6+1)
    or a
    ret nz
    ; Firmware 1.01 switches the wave ports to #c2/#c3 on IN #c6.
    in a,(#c6)
    ld a,5
    out (#c6),a
    call delay6
    ld a,3
    out (#c7),a
    call delay6
    ld a,2
    out (#c2),a
    call delay6
    in a,(#c3)
    and #e0
    cp #20
    ret nz
    ld a,2
    ld (rt_conf+30),a
    ld hl,rt_conf+37
    set 3,(hl)
    inc hl
    set 0,(hl)
    ret
oplstop6:
    ld de,#0004
    call oplput6
    ld de,#8004
    call oplput6
    ld de,#0004
oplput6:
    ld a,e
    out (#c4),a
    call delay6
    ld a,d
    out (#c5),a
    jp delay6
wave_load6:
    push af
    push bc
    ld b,0
.wait:
    in a,(#c4)
    and 3
    jr z,.done
    djnz .wait
.done:
    pop bc
    pop af
    ret
saa6:
    push bc
    ld bc,#01ff
    out (c),d
    dec b
    out (c),a
    pop bc
    ret
saa_end6:
