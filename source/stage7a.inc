; The screen page remains mapped. For MID/MOD/S3M the data sector goes
; directly into the staging page at #c000, FAT still uses blk. Use the
; idle IM2 vector only during the reads/copies of staged sound files.
; The IRQ touches screen cells only. No disk, bank or keyboard access.
stage_begin7a:
    ld hl,stage_irq7a
    ld (#7d7e),hl
    ld hl,0
    ld (stage_clock7a),hl
    ld a,14
    ld (stage_ink7a),a
    jp stage_delay17
stage_read7a:
    push de
    ld a,(fmt4)
    cp 21
    jr c,.plain
    ld a,#c3
    ld (#7d7d),a
    ei
    ld a,(fmt4)
    cp 40
    jr c,.plain
    ld b,d
    ld c,e
    call nextsector.direct
    pop de
    jr c,.out
    inc d
    inc d
    jr .out
.plain:
    call nextsector
    pop de
    jr c,.out
    ld hl,blk
    ld bc,512
    ldir
.out:
    di
    ld a,#c9
    ld (#7d7d),a
    ret
stage_irq7a:
    push af
    push hl
    push bc
    push de
    ld hl,stage_delay7a
    ld a,(hl)
    or a
    jr z,.clock
    dec (hl)
    jr nz,.done
    jr .paint
.clock:
    ld hl,(stage_clock7a)
    ld de,64
    add hl,de
    ld de,3125
    or a
    sbc hl,de
    jr nc,.blink
    add hl,de
    ld (stage_clock7a),hl
    jr .done
.blink:
    ld (stage_clock7a),hl
    ld a,(stage_ink7a)
    xor 1
    ld (stage_ink7a),a
.paint:
    call stage_draw17
.done:
    pop de
    pop bc
    pop hl
    pop af
    ei
    reti
stage_draw17:
    ld a,(right)
    or a
    ld a,3
    jr z,.left
    ld a,47
.left:
    ld hl,stage_text7a
    ld d,#60
    ld e,a
    ld bc,12
    ldir
    inc d
    ld e,a
    ld c,12
    ldir
    or #80
    ld l,a
    ld h,#60
    ld a,(stage_ink7a)
    ld b,12
.ink:
    ld (hl),a
    inc h
    ld (hl),a
    dec h
    inc l
    djnz .ink
    ret
stage_delay7a: db 0
stage_clock7a: dw 0
stage_ink7a: db 14
