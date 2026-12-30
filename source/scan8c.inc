 ; PSG #FE is a delay in the common grammar, an AY2 switch in PSG-TS.
; Keep a valid ordinary file on the original reader even if ambiguous.
; Both passes use the staged bounds. The common case exits on first error.
pair_scan:
    ld (pscan_sp),sp
    ld a,(current+7)
    cp 5
    ld a,#d4
    jr c,.base
    ld a,(backup+pool-state)
.base:
    ld (scan_base),a
    call map8
    ld hl,(#c000)
    ld de,#5350
    or a
    sbc hl,de
    jp nz,scan_other
    ld hl,(#c002)
    ld de,#1a47
    or a
    sbc hl,de
    jp nz,scan_other
    ld a,(scan_base)
    cp #d4
    jr nz,.dual
    xor a
    ld (scan_ts),a
    call scan_head
.standard:
    call scan_get
    cp #ff
    jr z,.standard
    cp #fd
    jp z,home8
    cp #fe
    jr z,.wait
    cp 16
    jr nc,.dual
.wait:
    call scan_get
    jr .standard
.dual:
    ld a,1
    ld (scan_ts),a
    call scan_head
    call scan_get
    cp #ff
    jp nz,scan_bad
    ld ix,0
    xor a
    ld (scan_count+2),a
    ld (scan_mark),a
.frame:
    inc ix
    ld a,ixh
    or ixl
    jr nz,.start
    ld a,(scan_count+2)
    inc a
    ld (scan_count+2),a
.start:
    ld bc,#4000
.reg:
    ld a,(scan_base)
    cp #d4
    jr z,.more
    ld a,(scan_high)
    or d
    or e
    jr nz,.more
    ; End on a complete record boundary only. The arena has four
    ; unused banks, even for the largest accepted file. RAM copy only.
    ld (hl),#fd
    jr .end
.more:
    call scan_get
    cp #ff
    jr z,.frame
    cp #fd
    jr z,.end
    cp #fe
    jr nz,.value
    ld a,(scan_base)
    cp #d4
    jp nz,scan_bad
    dec c
    jp z,scan_bad
    ld c,1
    ld (scan_mark),a
    call scan_get
.value:
    cp 14
    jp nc,scan_bad
    call scan_get
    djnz .reg
    jp scan_bad
.end:
    ld a,(scan_high)
    or d
    or e
    jp nz,scan_bad
    ld a,(scan_base)
    cp #d4
    jr nz,.publish
    ld a,(scan_mark)
    or a
    jp z,scan_bad
.publish:
    ld (scan_count),ix
    ld a,#bc
    call map8
    ld a,(scan_base)
    ld (#c000+pair_base),a
    ld hl,scan_count
    ld de,#c000+pair_frames
    ld bc,3
    ldir
    jp home8
scan_head:
    ld a,(scan_base)
    call map8
    ld (scan_page),a
    ld hl,(current+5)
    ld de,16
    or a
    sbc hl,de
    ex de,hl
    ld a,(current+7)
    sbc a,0
    ld (scan_high),a
    ld hl,#c010
    ret
scan_get:
    ld a,d
    or e
    jr nz,.ok
    ld a,(scan_high)
    or a
    jr z,.truncated
    dec a
    ld (scan_high),a
.ok:
    dec de
    ld a,(hl)
    inc hl
    inc l
    dec l
    ret nz
    push af
    ld a,h
    and 7
    jr nz,.resume
    push bc
    push de
    push hl
    call key
    pop hl
    pop de
    pop bc
    cp 'X'
    jr z,.cancel
    ld a,h
    or a
    jr nz,.resume
    ld a,(scan_page)
    inc a
    ld (scan_page),a
    call map8
    ld hl,#c000
.resume:
    pop af
    ret
.cancel:
    ld a,1
    ld (cancel4),a
    ld sp,(pscan_sp)
    call home8
    or 1
    ret
.truncated:
    ld sp,(pscan_sp)
    ld a,(scan_ts)
    or a
    jp nz,scan_bad
scan_other:
    ld a,(scan_base)
    cp #d4
    jp z,home8
scan_bad:
    call home8
    ld a,13
    ld (host6+9),a
    or a
    ret
scan_base: db 0
scan_high: db 0
scan_ts: db 0
scan_count: ds 3
scan_page: db 0
scan_mark: db 0
pscan_sp: dw 0
