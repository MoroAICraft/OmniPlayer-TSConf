; TS-18n, two fixed-time slices of the six pinned DigiDrum renderers.
; 7D00 = matrix action, 7D01 = previous, 7D02 = pending, 7A00 = next slice.
; The preceding slice writes the operand of CP at base+4. IX is the audio
; continuation. No stack, no extra slice and no change of BC, DE or HL.
; F0 keyboard mode is selected at entry. Read at most one scan per idle
; pass, including the pause loop. Exit uses the existing pending action 2.
    macro tail18n dest
    ld iy,dest
    ld (#7a00),iy
    jp (ix)
    endm

    macro key18n begin_addr, end_addr, idle, fresh, held, delay
; #C9C8..CA is already a JP #C9E5 installed by fx5.inc. Put only
; the held branch in the skipped native hardware probe.
    org #c9cb
    rept delay+1
    inc iy ; 10 T. IY is immediately reloaded, flags unchanged.
    endr
    tail18n held
    assert $ <= #c9e5
    ds #c9e5-$,0
    org begin_addr
    ld a,(#7d01)
    cp 0
    assert $ == begin_addr+5
    jr nz,.change
    ld a,#bf
    in a,(#f7)
    cp #76
    jr z,.stop
; Idle, including the tail. 13+7+7+7+11+7+7+30/0+42 = 131/101 T.
    rept delay
    inc iy
    endr
.resume:
    tail18n idle
.change:
; Both edges. 13+7+12+7+10+40/10+42 = 131/101 T.
    cp #ff
    jp z,#c9cb
    rept delay+1
    inc iy
    endr
    tail18n fresh
.stop:
    ld a,2
    ld (#7d02),a
    jr .resume
    assert $ <= end_addr
    ds end_addr-$,0
    endm
    module d01
    key18n #ccb3,#ccf3,#cea5,#cd1e,#ccf3,3
    endmodule
    module d25
    key18n #cc82,#ccba,#ce4a,#cce5,#ccba,0
    endmodule
