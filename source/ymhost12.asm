;; Inserts for the two locked YF16 native renderers. Only the unused
;; OS entry and OS cleanup routines are replaced. No calls to the OS.
    org #c0a3
; Generate ceil(i*length/70), with split low/high tables. IX is the
; table base, DE:HL is the duration in frames (YMT) or seconds (MIX).
; One division, then add quotient and distribute remainder.
bounds12:
    xor a
    ld b,32
.divide:
    add hl,hl
    rl e
    rl d
    rla
    cp 70
    jr c,.bit
    sub 70
    inc l
.bit:
    djnz .divide
    ld c,a
    ld (#7c44),hl
    ld (#7c46),de
    ld hl,0
    ld de,0
    ld b,70
    ld a,69
.emit:
    push bc
    ld bc,(#7c44)
    add hl,bc
    ex de,hl
    ld bc,(#7c46)
    adc hl,bc
    ex de,hl
    pop bc
    add a,c
    cp 70
    jr c,.save
    sub 70
    inc hl
    push af
    ld a,h
    or l
    jr nz,.carry
    inc de
.carry:
    pop af
.save:
    ld (ix+0),l
    ld (ix+1),h
    inc ixh
    ld (ix+0),e
    ld (ix+1),d
    dec ixh
    inc ix
    inc ix
    djnz .emit
    ret
    assert $ <= #c100
    ds #c100-$,0
; TS-18n MIX1. No stack here. Like the matrix scanner, use one
; 59T service slot at a time between samples. Only entered when
; no matrix transition needs handling. Restore both jumps to EDxx.
mixEsc18n:
    ld a,#bf
    in a,(#f7)
    ld (.test+1),a
    ld a,low .test
    ld (#f0e1),a
    jp (ix)
.test:
    ld a,0
    cp #76
    ld a,2
    jp z,.stop
    ld a,low .cont
    ld (#f0e1),a
    jp (ix)
.cont:
    exx
    ld hl,#ed1d
    ld (#f0e1),hl
    ld a,h
    ld (#f0e5),a
    exx
    jp (ix)
.stop:
    ld (#7d02),a
    jp #cf8e            ; same dispatch as MIX1 matrix stop
    assert $ <= #c133
    ds #c133-$,0
    org #c190
; Both cores use SP as synthesis state, so save it before any CALL.
pauseY12:
    ld (.restore+1),sp
    ld sp,#3b00
    call paused12
.restore:
    ld sp,0
    ld bc,#fffd
    jp #dc88
    ds #c1a4-$,0
resumeY12:
    ld (.restore+1),sp
    ld sp,#3b00
    call playing12
.restore:
    ld sp,0
    jp #dc47
    ds #c1b4-$,0
pauseM12:
    ld (.restore+1),sp
    ld sp,#3b00
    call paused12
.restore:
    ld sp,0
    exx
    ld bc,#fffd
    jp #d794
    ds #c1c8-$,0
resumeM12:
    ld (.restore+1),sp
    ld sp,#3b00
    call playing12
.restore:
    ld sp,0
    exx
    ex af,af'
    ld l,a
    ex af,af'
    jp #d7c0
    ds #c1dc-$,0
paused12:
    push hl
    ld hl,.text
    jr label12
.text: db "Paused "
playing12:
    push hl
    ld hl,.text
    jr label12
.text: db "Playing"
label12:
    push af
    push bc
    push de
    ld a,#20
    ld bc,#11af
    out (c),a
    ld de,#4b3a
    ld bc,7
    ldir
    ld a,(#c004)
    cp #8c
    ld a,(#c288)
    jr z,.page
    ld a,(#c2a2)
.page:
    ld bc,#11af
    out (c),a
    pop de
    pop bc
    pop af
    pop hl
    ret
    assert $ <= #c230
    ds #c230-$,0
    org #cc21
; Context is already validated. TS text and attributes share page 20h.
    ld a,#20
    ld (#7c09),a
    ld (#7c40),a
    ld a,1
    ld (#7c08),a
    jp #cc78
    ds #cc34-$,0
; TS-18n YMT stable branch. Replace only the old 237T delay:
; normal 32+184+11+10 and stop 37+20+158+12+10. SP is audio state.
ymtEsc18n:
    ld a,#bf
    in a,(#f7)
    cp #76
    jr z,.stop
    ld b,14
    djnz $
    ld a,0
    nop
    jp #ead7
.stop:
    ld a,2
    ld (#7d02),a
    ld b,12
    djnz $
    nop
    nop
    nop
    jp #ead7
    assert $ == #cc55
; TS-18o. Both matrix STOP matches skip the initial key-up gate.
; No stack in a sample. 67+14+10 + 200 = original 291 T.
ymtMatrix18o:
    ld b,5
    djnz $
    ld a,0
    ld a,0
    jp ymtEsc18n.stop
    assert $ <= #cc78
    ds #cc78-$,0
    org #f036
    push ix
    ld hl,(#7e04)
    ld de,0
    ld ix,#7c70
    call bounds12
    pop ix
    xor a
    ld (#7c41),a
    ld (#7c42),a
    ret
    assert $ == #f04f
; In alternate YMT service frames the screen writer normally idles.
; Use its 517 T for one more independent matrix check. No extra sample.
; 10 (entry JP) + 58 + 439 + 10 = 517. Stop sets the same pending byte.
ymtIdle18o:
    ld a,#fe
    in a,(#fe)
    ld b,a
    ld a,#f7
    in a,(#fe)
    or b
    rra
    jp nc,.esc
    ld b,33
    djnz $
    nop
    nop
    jp #ef90
.esc:
    ld a,2
    ld (#7d02),a
    ld b,31
    djnz $
    ld a,0
    ld a,0
    jp #ef90
    assert $ <= #f080
    ds #f080-$,0
    org #cc4c
; Clock packet validated by the native CRC before we retarget its
; addresses. Map digits to row 11, preserving the original slot costs.
    ld a,#20
    ld (#7c09),a
    ld (#7c39),a
    ld (#7c38),a
    ld a,1
    ld (#7c08),a
    ld (#7c3c),a
    xor a
    ld (#795f),a
    ld (#7975),a
    ld a,7
    ld (#7961),a
    ld a,#43
    ld (#7963),a
    ld a,#8b
    ld (#7979),a
    push ix
    ld hl,(#40ac)
    ld de,(#40ae)
    inc hl
    ld a,h
    or l
    jr nz,mix12_set
    inc de
mix12_set:
    ld ix,#7e00
    call bounds12
    pop ix
    jp #cc95
    assert $ <= #cc95
    ds #cc95-$,0
