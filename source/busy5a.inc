;; Temporary IM2 handler for the register-stream loaders. BC stays at
;; zero throughout. Never install this vector for playback or file I/O.
busy_irq:
    push af
    push bc
    push de
    push hl
    call rt_poll
    jp nz,rt_poll5.cancel
    ; A short PS/2 make may already have its release queued. Only consume
    ; input during preparation. Preserve a split break across interrupts.
    ld bc,#bff7
    ld d,16
.key:
    in a,(c)
    or a
    jr z,.timer
    cp #ff
    jr z,.timer
    cp #f0
    jr nz,.code
    ld (busy_break),a
    jr .again
.code:
    ld e,a
    ld a,(busy_break)
    or a
    jr nz,.release
    ld a,e
    cp #76
    jp z,rt_poll5.cancel
.release:
    xor a
    ld (busy_break),a
.again:
    dec d
    jr nz,.key
.timer:
    ld hl,busy_wait
    ld a,(hl)
    or a
    jr z,.second
    dec (hl)
    jr nz,.done
    jr .phase
.second:
    ; TS frame = 64/3125 s. Preserve the fraction over both phases.
    ld hl,(busy_second)
    ld de,64
    add hl,de
    ld de,3125
    or a
    sbc hl,de
    jr nc,.toggle
    add hl,de
    jr .clock
.toggle:
    ld a,(busy_colour)
    xor 1
    ld (busy_colour),a
    ld a,#ff
    ld (busy_mode),a
.clock:
    ld (busy_second),hl
.phase:
    ; rt_read may page a source bank into window 1. In that case
    ; keep polling the keyboard but defer the paint to the next frame.
    IFDEF SIX
    call check_copy6
    ELSE
    ld a,(busy_copy)
    ENDIF
    or a
    jr nz,.done
    ld a,(rt_format)
    IFDEF SIX
    cp 36
    ld a,0
    jr nz,.check
    ld a,24
    ELSE
    cp 26
    jr z,.zlib
    ld a,0
    jr nc,.check
    ld a,(#759c)             ; LH5 decoding flag in the checked slot 12
    or a
    jr z,.check
    ld a,24
    jr .check
.zlib:
    ld a,(#4b9c)             ; FYM loader emits 11h then 10h
    cp #11
    ld a,0
    jr nz,.check
    ld a,24
    ENDIF
.check:
    ld hl,busy_mode
    cp (hl)
    jr z,.done
    ld (hl),a
    call busy_paint
.done:
    pop hl
    pop de
    pop bc
    pop af
    ei
    reti
busy_paint:
    ld a,(busy_mode)
    ld e,a
    ld d,0
    ld hl,busy_labels
    add hl,de
    ; SP may belong to D0. No calls, pushes, or pops until D0 is back.
    ld bc,#11af
    ld a,#20
    out (c),a
    ld a,(busy_x)
    ld e,a
    ld d,#60
    ld bc,12
    ldir
    ld a,(busy_x)
    ld e,a
    inc d
    ld c,12
    ldir
    ld a,(busy_x)
    or #80
    ld l,a
    ld h,#60
    ld a,(busy_colour)
    ld b,12
.colour:
    ld (hl),a
    inc h
    ld (hl),a
    dec h
    inc l
    djnz .colour
    ld bc,#11af
    IFDEF SIX
    IFNDEF SEVEN
    ; Restore the actual TFE source page for standalone and mixed files.
    ld a,(#44)
    ELSE
    ld a,#d0
    ENDIF
    ELSE
    ld a,#d0
    ENDIF
    out (c),a
    ret
busy_arm:
    xor a
    ld (busy_copy),a
    IFDEF SIX
    IFNDEF SEVEN
    ld a,(m15_kind)
    or a
    jr nz,.armed
    ; Standalone TFE can spend seconds with a source page in window 1.
    ; Paint synchronously while interrupts are still off and D0 is mapped.
    ; Mixed tracks above already started the same clock in prepare15.
    ld a,(rt_format)
    cp 33
    jr nz,.ordinary
    call m17_status
    jr .armed
.ordinary:
    xor a
    ENDIF
    ENDIF
    dec a
    ld (busy_mode),a
    IFNDEF SEVEN
    ld hl,0
    ld (busy_second),hl
    ld a,14
    ld (busy_colour),a
    ld a,12
    ld (busy_wait),a
    ENDIF
.armed:
    ld a,#0c
    ld i,a
    ld bc,#2aaf
    ld a,1
    out (c),a
    ei
    ret
busy_stop:
    di
    push af
    xor a
    ld bc,#2aaf
    out (c),a
    ld a,#7c
    ld i,a
    pop af
    ret
    IFDEF SIX
    ds #f35-$,0
    ENDIF
busy_labels: incbin "labels.bin"
busy_mode: db 0
busy_x: db 0
busy_copy: db 0
busy_wait: db 0
busy_second: dw 0
busy_colour: db 0
busy_break: db 0
