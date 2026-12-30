; e5 copies this fragment from #8098 to #403d AFTER running its init.
; The four original thunks pass F8/F9 (YM), FE/FF (AY) or F2 (SAA)
; in A with BC=#fffd. Keep bit 3 from the caller, keep FM enabled.
; One OUT, no mutable state and no interrupt mode changes.
    org #403d
select_chip:
    push af
    and #fb
    out (c),a
    pop af
    ret

; Shared tail of the two YM and two AY write paths. The original
; register select and both busy waits are left in place. On OmniSound,
; bit 3 also gates the SAA clock. If the file enabled SAA (#519c), put
; its clock back on after each YM/AY write, including the last in a tick.
write_data:
    assert write_data == #4044
    out (c),d
    push af
    ld a,(#4206)
    and 4
    jr z,.done
    ld b,#ff
    ld a,#f2
    out (c),a
    ld b,#bf
.done:
    pop af
    ret
    assert $ <= #405d
    defs #405d-$,0

; #4072 selects SAA at stream init. Both SAA paths end here.
; TS-Conf has dedicated SAA ports. Do not touch the SD controller
; on #77 or use the BaseConf page-switching sequence. Save only
; the output enable bit for pause; do not repeat sync pulses.
    disp #407c
saa_data9:
    push af
    ld a,e
    cp #1c
    jr nz,.data
    ld a,d
    and 1
    ld (#40ac),a
.data:
    pop af
    jr saa_out9
    assert $ <= #4090
    defs #4090-$,0
; On MultiSound the caller's M1 fetch must be outside low memory
; for #xxFF. Also enter here to pause without changing the saved bit.
saa_out9:
    assert $ == #4090
    push bc
    ld bc,#05ff
    out (c),e
    dec b
    out (c),d
    pop bc
    ret
    assert $ <= #40ac
    defs #40ad-$,0
    ent
