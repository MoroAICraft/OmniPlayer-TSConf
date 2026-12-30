 ; Multi-song ZXAYEMUL. Only the index belongs to the first bank.
; Use the regular bounded input reader before slot 13 clears D1/D2.
; Do not change the file layout, the VM or the single-song FA probe.
ay_multi12:
    push hl
    call ay_offset12
    jp c,rt_abort
    ld (rt_pos),hl
    ld de,#8000
    ld hl,14
    call rt_read
    ld a,l
    cp 14
    jp nz,rt_abort
    ld hl,(#8004)
    ld b,l
    ld c,h
    ld (rt_ayticks),bc
    pop hl
    dec hl
    dec hl
    xor a
    ld (ay_name12),a
    call ay_offset12
    jr c,.done
    ld (rt_pos),hl
    ld de,#8000
    ld hl,70
    call rt_read
    ld a,l
    or a
    jr z,.done
    ld b,a
    ld c,0
    ld hl,#8000
.scan:
    ld a,(hl)
    or a
    jr z,.end
    cp 32
    jr c,.done
    cp 127
    jr nc,.done
    cp 32
    jr z,.next
    inc c
.next:
    inc hl
    djnz .scan
.end:
    ld a,c
    or a
    jr z,.done
    xor a
    ld (hl),a
    ld bc,#8000
    sbc hl,bc
    inc hl
    ld b,h
    ld c,l
    ld hl,#8000
    ld de,ay_name12
    ldir
.done:
    jp rt_ay.normal
; HL = pointer field in the index at E0:C000. Return unsigned file
; offset in HL. A negative relative displacement must not underflow.
ay_offset12:
    push hl
    call rt_word
    pop hl
    res 7,h
    res 6,h
    ld a,b
    or c
    scf
    ret z
    add hl,bc
    bit 7,b
    ret z
    ccf
    ret

 ; Private AY VM only. Hook CALL 4232 in the D0 copy, never in the template.
ay_hook18b:
    ld hl,ay_fast18b
    ld (#40e8),hl
    jp sq_detect12

