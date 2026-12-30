; Keep #0F mapped and IM2 live across the UI work between MIDI batches.
; No page-zero substitution or interrupt acknowledgement in the key scan.
midi_loop7:
    call #400c
    ret z
    ld hl,(rt_clock)
    ld de,(clock7)
    ld (clock7),hl
    or a
    sbc hl,de
    jr z,midi_loop7
    ld e,l
key7:
    ld bc,#11af
    ld a,#20
    out (c),a
    ld b,#12
    ld a,2
    out (c),a
    ld a,(rt_format)
    cp 43
    call z,progress8b
    ld a,e
    ld (batch4),a
    call step7
    call readkey
    push af
    ld bc,#11af
    ld a,#d0
    out (c),a
    ld b,#12
    ld a,(rt_pg2)
    out (c),a
    pop af
    jp z,driver7
    ld (rt_ui5),a
    ret
