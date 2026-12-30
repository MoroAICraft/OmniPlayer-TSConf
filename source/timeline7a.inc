; Both MIDI images are SHA-pinned in build.py. Only the D0 working
; copy is adjusted, after LDIR and before init. No hooks in playback.
; 221 stored 64 tempo points and integrated them after all tracks.
; Instead carry the 64-bit sum (tick * us/quarter) along track zero.
; At most (2^32-1)*(2^24-1) fits in 56 bits. Divide once, not per
; interval. Expand the secondary tempo guard. Keep maximum end tick,
; unknown-time path, native rounding, UI clock and player unchanged.
timeline7:
    ld a,(rt_slot)
    cp 12
    jp z,time_wave7
    cp #bd
    ret nz
    jp time_uart7

    macro MIDI_SUM7 routine, state, ticksnow, writepoint, finish, divide
routine:
    ; Redirect the original first-track writer (after the 210 guard).
    ld a,#c3
    ld (writepoint+6),a
    ld hl,.point
    call bind_dups18l
    ld (finish+5),a
    ld hl,.last
    ld (finish+6),hl
    ret
.point:
    ; md_state is cleared for every validation. One entry holds the
    ; effective tick-0 tempo for duplicate tempo checks in later tracks.
    call .initial
    ld a,1
    ld (state),a
    ld hl,ticksnow
    ld de,state+19             ; md_interval_end
    ld bc,4
    ldir
    ld hl,(ticksnow)
    ld de,(ticksnow+2)
    ld a,h
    or l
    or d
    or e
    jr nz,.advance
    ld hl,state+8             ; md_tempo_value
    ld de,state+69+4          ; md_events[0].tempo
    ld bc,3
    ldir
    jr .save
.advance:
    call .span
.save:
    ld hl,state+8
    ld de,state+69+7          ; previous tempo in the unused second entry
    ld bc,3
    ldir
    ret
.initial:
    ld a,(state)
    or a
    ret nz
    ld hl,500000%65536
    ld a,500000/65536
    ld (state+69+4),hl
    ld (state+69+6),a
    ld (state+69+7),hl
    ld (state+69+9),a
    ret
.span:
    ld hl,(state+19)
    ld de,(state+15)
    or a
    sbc hl,de
    ld (state+23),hl
    ld hl,(state+21)
    ld de,(state+17)
    sbc hl,de
    ld (state+25),hl
    ld hl,state+19
    ld de,state+15
    ld bc,4
    ldir
    push ix
    push iy
    ld ix,state+23
    ld iy,state+42
    ld bc,(state+69+7)
    ld a,(state+69+9)
    ld e,a
    call accumulate7
    pop iy
    pop ix
    ret
.last:
    call .initial
    ld hl,state+11            ; md_total_ticks over ALL tracks
    ld de,state+19
    ld bc,4
    ldir
    call .span
    ld hl,state+42            ; md_sum
    ld de,state+34            ; md_num
    ld bc,8
    ldir
    ld hl,(state+59)          ; PPQN
    ld a,h
    or l
    ret z
    ld (state+50),hl
    ld hl,0
    ld (state+52),hl
    call divide
    jp finish+#60             ; md_finish round and format md_num (us)
    endm

    MIDI_SUM7 time_wave7,#5a97,#5791,#57b5,#580f,#5944
    MIDI_SUM7 time_uart7,#5818,#5512,#5536,#5590,#56c5
; Add an unsigned tick span times a 24-bit tempo directly to the sum.
; IX = four little-endian delta bytes, IY = 64-bit accumulator,
; E:BC = tempo. Only nonzero bytes cost a 24 x 8 product.
    macro TEMPO_BIT7 n
    add hl,hl
    rla
    rl d
    bit n,(ix+0)
    jr z,.skipbit
    add hl,bc
    adc a,e
    jr nc,.skipbit
    inc d
.skipbit:
    endm
accumulate7:
    ld a,4
.loop:
    push af
    ld a,(ix+0)
    or a
    jp z,.next
    xor a
    ld d,a
    ld hl,0
    TEMPO_BIT7 7
    TEMPO_BIT7 6
    TEMPO_BIT7 5
    TEMPO_BIT7 4
    TEMPO_BIT7 3
    TEMPO_BIT7 2
    TEMPO_BIT7 1
    TEMPO_BIT7 0
    push bc
    ld c,a
    ld a,l
    add a,(iy+0)
    ld (iy+0),a
    ld a,h
    adc a,(iy+1)
    ld (iy+1),a
    ld a,c
    adc a,(iy+2)
    ld (iy+2),a
    ld a,d
    adc a,(iy+3)
    ld (iy+3),a
    pop bc
    jr nc,.next
    push iy
.more:
    inc (iy+4)
    inc iy
    jr z,.more
    pop iy
.next:
    inc ix
    inc iy
    pop af
    dec a
    jp nz,.loop
    ret
