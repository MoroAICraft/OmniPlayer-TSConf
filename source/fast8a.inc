; Private TS-08a preparation helpers. No callbacks are installed in the
; original files. Only the SHA-locked copies in scratch RAM are redirected.
; TIM4 has already read ID3v2 and tested Xing/Info/VBRI at this point.
tim4_start8:
    ld a,#c3
    ld (#c15e),a
    ld hl,rate8
    ld (#c15f),hl
    jp #c000

approx8: db 0
approxtext8: db "Approx",0
rate_index8: db 0
payload8: dd 0
rate8:
    ld hl,(#c4ac)              ; complete audio frames, below 16 here
    ld a,l
    or h
    jr nz,.check
    ld hl,(#c494)              ; remaining bytes after TIM4 read-ahead
    ld de,(#c496)
    ld bc,(#c4a4)              ; include unconsumed bytes in its buffer
    inc bc
    inc bc
    inc bc
    inc bc
    add hl,bc
    jr nc,.bytes
    inc de
.bytes:
    ld (payload8),hl
    ld (payload8+2),de
    ; Keep original exact frame count for short streams.
    ld a,d
    or a
    jr nz,.first
    ld a,e
    cp 2
    jr c,.original
.first:
    ld a,(#c49c)
    and #f0
    jr z,.original
    cp #f0
    jr z,.original
    ld (rate_index8),a
    jr .normal
.check:
    ld a,(#c49c)
    and #f0
    ld b,a
    ld a,(rate_index8)
    cp b
    jr nz,.original           ; indexless VBR: preserve original TIM4
    ld a,l
    cp 15
    jr nc,.cbr
.normal:
    ld hl,(#c4ba)
    jp #c161
.original:
    ld a,#2a
    ld (#c15e),a
    ld hl,#c4ba
    ld (#c15f),hl
    jr .normal
.cbr:
    ; MPEG1 and MPEG2/2.5 Layer III. 16 validated consecutive headers
    ; with identical kbps, padding bit may alternate. Duration is a UI
    ; estimate only. Decoder EOF and stop remain authoritative.
    ld a,b
    rrca
    rrca
    rrca
    ld e,a
    ld d,0
    ld hl,.hi
    ld a,(#c4b5)
    or a
    jr z,.lookup
    ld hl,.lo
.lookup:
    add hl,de
    ld c,(hl)
    inc hl
    ld b,(hl)
    ld hl,(payload8)
    ld de,(payload8+2)
    ld ix,0
.div:
    or a
    sbc hl,bc
    jr nc,.one
    ld a,d
    or e
    jr z,.finish
    dec de
.one:
    inc ix
    ld a,ixh
    cp #18
    jr c,.div
    jp #c483
.finish:
    ld a,1
    ld (approx8),a
    jp #c47a
.hi:
    dw 0,4000,5000,6000,7000,8000,10000,12000
    dw 14000,16000,20000,24000,28000,32000,40000
.lo:
    dw 0,1000,2000,3000,4000,5000,6000,7000
    dw 8000,10000,12000,14000,16000,18000,20000

; Fixed-size memory moves in bank 0F. The file reader can request any
; positive size. Preserve the final BC/HL/DE and the existing stack.
copy_any8:
    ld a,c
    and 15
    jr z,copy16_8
.tail:
    ldi
    ret po
    dec a
    jr nz,.tail
copy16_8:
    dup 16
    ldi
    edup
    jp pe,copy16_8
    ret
