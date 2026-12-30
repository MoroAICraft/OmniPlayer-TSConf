;; Stand-alone memory files: no disk calls or writes from a decoder.
;; 32 bytes per entry, independent 24-bit cursor. First record is the song.
rt_files5:
    db #d4
    dw 0,0
    ds 27,0
    IFDEF SIX
    ds 32,0
    IFDEF SEVEN
    db #0e
    dw 0,8160
    db 0,0,0,0,"gpm198.bin",0
    ds 12,0
    db #ca
    dw 0,16384
    db 0,0,0,0,"gpdur.bin",0
    ds 13,0
    db #0e
    dw #2100,4096
    db 0,0,0,0,"gptime.bin",0
    ds 12,0
    ELSE
    db #1a
    dw #3000,3492
    db 0,0,0,0,"gpmtc.bin",0
    ds 13,0
    ENDIF
    ELSE
    include "library5.inc"
    ENDIF
rt_filesend5:
    assert rt_filesend5-rt_files5 < 1024
rt_slots5:
    ds 108,0
rt_owner5: ds 108,0
rt_first5: db 0
rt_bottom5: db 0
    IFNDEF SIX
    include "aygate18b.inc"
    ENDIF
    IFDEF SIX
    IFNDEF SEVEN
    include "mtc15scan.inc"
    include "raw18c.inc"
    ENDIF
    ENDIF
    IFDEF SEVEN
    include "mp3info8b.inc"
    include "s3mtime12d.inc"
    assert $ <= #620          ; file name scratch used by TIM4 at #632
    ds #6c0-$,0
    include "estimate15.inc"
    include "middup18l.inc"
    assert $ <= #800
    ENDIF
    ds #800-$,0
    ds 257,#09
    ds #909-$,0
rt_latch4:
    IFDEF SEVEN
    jp latch7
    ENDIF
    push af
    ld a,1
    ld (rt_crossed),a
    pop af
    ret
rt_crossed: db 0
rt_open5:
    push hl
    push de
    IFDEF SIX
    call file6
    jr z,.found
    jr c,.bad
    ENDIF
    ld hl,rt_name
    or a
    sbc hl,de
    ld hl,rt_files5
    ld b,1
    jr z,.found
    ld hl,.path
    ld b,8
.prefix:
    ld a,(de)
    cp (hl)
    jr nz,.bad
    inc hl
    inc de
    djnz .prefix
    ld hl,rt_files5+32+9
    ld b,2
.next:
    push hl
    push de
.compare:
    ld a,(de)
    cp (hl)
    jr nz,.no
    inc hl
    inc de
    or a
    jr nz,.compare
    pop de
    pop hl
    ld de,-9
    add hl,de
.found:
    ld de,6
    add hl,de
    xor a
    ld (hl),a
    inc hl
    ld (hl),a
    inc hl
    ld (hl),a
    pop de
    pop hl
    ret
.no:
    pop de
    pop hl
    ld a,b
    cp (rt_filesend5-rt_files5)/32
    jr nc,.bad
    inc b
    push de
    ld de,32
    add hl,de
    pop de
    jr .next
.bad:
    pop de
    pop hl
    ld a,4
    or a
    ret
.path: db "/bin/gp/"
rt_file5:
    ld a,b
    dec a
    cp (rt_filesend5-rt_files5)/32
    jp nc,rt_abort
    push hl
    push de
    ld h,0
    ld l,a
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld ix,rt_files5
    push hl
    pop de
    add ix,de
    pop de
    pop hl
    ret
rt_size5:
    push ix
    call rt_file5
    ld l,(ix+3)
    ld h,(ix+4)
    ld e,(ix+5)
    ld d,0
    pop ix
    xor a
    ret
rt_seek5:
    push ix
    call rt_file5
    ld a,d
    or a
    jp nz,rt_abort
    ld (ix+6),l
    ld (ix+7),h
    ld (ix+8),e
    pop ix
    xor a
    ret
rt_read5:
    push ix
    call rt_file5
    push bc
    ld b,h
    ld c,l
    push de
    ld l,(ix+3)
    ld h,(ix+4)
    ld e,(ix+6)
    ld d,(ix+7)
    ld a,(ix+5)
    or a
    sbc hl,de
    sbc a,(ix+8)
    jr c,.empty
    or a
    jr nz,.ok
    ld a,h
    or l
    jr nz,.remaining
    ; A read starting exactly at EOF returns #FF and zero bytes.
    ; The preparation cache requires this after its 16 KiB payload.
    pop de
    pop bc
    pop ix
    ld a,#ff
    or a
    ret
.remaining:
    sbc hl,bc
    jr nc,.ok
    add hl,bc
    ld b,h
    ld c,l
.ok:
    ld a,b
    or c
    jr z,.empty
    ld (rt_count),bc
    ld h,d
    ld l,e
    add hl,bc
    ld (ix+6),l
    ld (ix+7),h
    ld a,(ix+8)
    jr nc,.same
    inc (ix+8)
.same:
    ex de,hl
    ld e,(ix+1)
    ld d,(ix+2)
    add hl,de
    adc a,0
    ; high octet * 4 + top two bits of the offset
    add hl,hl
    rla
    add hl,hl
    rla
    add a,(ix+0)
    ld (rt_src5),a
    srl h
    rr l
    srl h
    rr l
    set 6,h
    pop de
    push hl
    ld h,d
    ld l,e
    bit 7,h
    jr z,.fits
    add hl,bc
    jr nc,.fits
    ld a,h
    or l
    jp nz,rt_abort
    ; restore the source page independently of the wrap flag
    ld a,(rt_src5)
.fits:
    pop hl
    pop bc
    pop ix
    push bc
    ld bc,(rt_count)
    bit 7,d
    IFDEF SIX
    jp copy6
    ELSE
    jp z,rt_read.low
    ENDIF
    jp rt_read.bank
.empty:
    pop de
    pop bc
    pop ix
    ld hl,0
    ld a,1
    or a
    ret
rt_src5: db 0
rt_page5:
    push hl
    push bc
    ld hl,rt_slots5
    ld b,108
.scan:
    ld a,(hl)
    or a
    jr nz,.got
    inc hl
    djnz .scan
    IFNDEF SIX
    jp ym_spares18g
    ds 3,0
    ELSE
    pop bc
    pop hl
    ld a,1
    or a
    ret
    ENDIF
.got:
    ld e,a
    ld (hl),0
    pop bc
    pop hl
    xor a
    ret
rt_free5:
    push hl
    push bc
    ld hl,rt_owner5
    ld a,e
    ld bc,108
    cpir
    jr nz,.done
    ld bc,rt_slots5-rt_owner5-1
    add hl,bc
    ld (hl),e
.done:
    pop bc
    pop hl
    xor a
    ret
rt_check5:
    push hl
    ld l,a
    ld a,(rt_format)
    cp 21
    jp c,rt_abort
    ld a,l
    ld hl,rt_bottom5
    IFDEF SIX
    cp #1d
    ELSE
    cp #1c
    ENDIF
    jp c,rt_abort
    cp #20
    jr c,.ok
    cp #fa
    jr c,.pool
    cp #fe
    jp nc,rt_abort
    jr .ok
.pool:
    IFDEF SIX
    ld hl,prefs6+7
    cp (hl)
    jp c,rt_abort
    ld hl,rt_bottom5
    ENDIF
    sub (hl)
    cp 68
    jp nc,rt_abort
.ok:
    pop hl
    pop af
    ret
rt_stage5:
    cp #fa
    jp nc,rt_check5
    push hl
    ld hl,rt_first5
    cp (hl)
    jp c,rt_abort
    cp #e8
    jp nc,rt_abort
    pop hl
    pop af
    ret
rt_poll5:
    call rt_poll
    ret z
.cancel:
    ld a,1
    ld (rt_cancel),a
    jp rt_abort
rt_abi5:
    IFDEF SEVEN
    jp service7
normal7:
    ENDIF
    ld a,c
    IFDEF SIX
    cp #fb
    jp z,pages6
.normal6:
    ENDIF
    cp #43
    jp z,rt_open5
    cp #48
    jp z,rt_read5
    cp #4a
    jp z,rt_seek5
    cp #da
    jp z,rt_size5
    cp #fc
    jp z,rt_page5
    cp #fd
    jp z,rt_free5
    cp #cc
    jr nz,.next
    ld hl,1
    xor a
    ret
.next:
    cp #e8
    jp nz,rt_request.base
    ld a,4
    or a
    ret
