; #0F, below the private TIM4 scratch. Construct one bounded ASCII line.
makeInfo8:
    xor a
    ld (changed8),a
    ld hl,info8buf
    ld de,info8buf+1
    ld (hl),' '
    ld bc,49
    ldir
    xor a
    ld (de),a
    ld de,info8buf
    ld hl,modes8
    ld a,(mode8)
    call .nth
    ld hl,sep8
    call .text
    ld hl,hzNames8
    ld a,(index8)
    call .nth
    ld hl,suffix8
    call .text
    ld a,(variable8)
    or a
    jr z,.cbr
    ld hl,(frameCount8)
    ld a,(frameCount8+2)
    or h
    jr nz,.average
    ld a,l
    cp 16
    ld hl,noavg8
    jr c,.text
.average:
    push de
    call avg8
    pop de
    call .decimal
    ld hl,vbr8
    jr .text
.cbr:
    ld hl,(rate8b)
    ld a,h
    or l
    ret z
    call .decimal
    ld hl,cbr8
    jr .text
.decimal:
    ld bc,100
    or a
    sbc hl,bc
    add hl,bc
    jr nc,.hundreds
    ld a,l
    cp 10
    jr c,.units
    jr .tens
.hundreds:
    call .digit
.tens:
    ld bc,10
    call .digit
.units:
    ld a,l
    add a,'0'
    ld (de),a
    inc de
    ret
.digit:
    ld a,'0'-1
.more:
    inc a
    or a
    sbc hl,bc
    jr nc,.more
    add hl,bc
    ld (de),a
    inc de
    ret
.nth:
    or a
    jr z,.text
    ld b,a
    xor a
.skip:
    cp (hl)
    inc hl
    jr nz,.skip
    djnz .skip
.text:
    ld a,(hl)
    or a
    ret z
    ld (de),a
    inc hl
    inc de
    jr .text

; Average the nominal bitrates of complete audio frames. Samples/frame
; and sample rate stay fixed within the validated MPEG chain.
avg8:
    ld hl,(rateSum8)
    ld de,(rateSum8+2)
    ld bc,(frameCount8)
    ld a,(frameCount8+2)
    ld (.high+1),a
    push ix
    ld ix,0
.again:
    or a
    sbc hl,bc
    ld a,e
.high:
    sbc a,0
    ld e,a
    ld a,d
    sbc a,0
    jr c,.end
    ld d,a
    inc ix
    ld a,ixh
    or a
    jr z,.again
    ld a,ixl
    cp 64
    jr c,.again
    jr .ok
.end:
    ; The last subtraction was negative. If twice the deficit is
    ; less than or equal to one denominator, round up.
    add hl,hl
    rl e
    add hl,bc
    ld a,(frameCount8+2)
    adc a,e
    jr nc,.ok
    inc ix
.ok:
    push ix
    pop hl
    pop ix
    ret
