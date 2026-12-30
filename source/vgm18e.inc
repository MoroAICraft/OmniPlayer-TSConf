; TS-18e. Private clock for slot 11h only. In this bank VGM and VGZ
; share the 441-sample decoder. The ISR never runs the decoder, switches
; banks or reads the keyboard. Foreground can cross a compare point.
vgm_select18e:
    ld hl,rt_tick
    ld a,(rt_slot)
    cp #11
    ret nz
    ld hl,vgm_run18e
    ret

; Private IM2 table. Route all possible bus vectors to the same entry.
; DI on entry and exit. The loading vector (#0c) is never touched.
vgm_vectors18e:
    ld hl,#0800
    ld de,#0801
    ld bc,256
    ld (hl),a
    ldir
    ret
vgm_restore18e:
    ld a,#09
    jp vgm_vectors18e

vgm_run18e:
    ld a,#0e
    call vgm_vectors18e
    xor a
    ld (vgm_due18e),a
    call rt_arm4
.next:
    ; A stopped INT source must not trap the machine in HALT. Even at
    ; 14 MHz the timeout spans several complete video frames.
    ld bc,0
    ei
.wait:
    ld a,(vgm_due18e)
    or a
    jr nz,.run
    dec bc
    ld a,b
    or c
    jr nz,.wait
    ld a,'X'
    ld (rt_ui5),a
    or a
    jr .exit
.run:
    ; Only this loop consumes ticks. A single DEC (HL) is atomic on Z80.
    ld hl,vgm_due18e
    dec (hl)
    call rt_tick.ready
    jr z,.exit

    ; Same UI pages and routines as play_loop. This ISR does not need
    ; the decoder pages, even if an interrupt falls between two OUTs.
    ld bc,#11af
    ld a,#20
    out (c),a
    inc b
    ld a,2
    out (c),a
    inc b
    ld a,#21
    out (c),a
    call step_time4
    ld bc,#dff7
    ld a,#f0
    out (c),a
    call readkey
    ld (rt_ui5),a
    ld bc,#13af
    ld a,(rt_pg3)
    out (c),a
    dec b
    ld a,(rt_pg2)
    out (c),a
    dec b
    ld a,#d0
    out (c),a
    ld a,(rt_ui5)
    or a
    jr z,.next
.exit:
    di
    push af
    call vgm_restore18e
    pop af
    ret

vgm_irq18e:
    push af
    push bc
    push de
    push hl
    ; 100 Hz = 35000 positions = 156*224 + 56. Phase follows the last
    ; compare, never the end of a redraw or the total number of writes.
    ld hl,(rt_line)
    ld de,156
    add hl,de
    ld a,56
    call rt_schedule.join
    ld b,#2a
    ld a,1
    out (c),a
    ld hl,vgm_due18e
    inc (hl)
    jr nz,.end
    dec (hl)
.end:
    pop hl
    pop de
    pop bc
    pop af
    ei
    reti
vgm_due18e: db 0
    assert $ <= #0e0e
    ds #0e0e-$,0
    jp vgm_irq18e
vgm_end18e:
    assert $ <= #0e15
