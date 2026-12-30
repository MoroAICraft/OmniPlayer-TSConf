 ; #16, only during preparation in the middle window. No driver pages
 ; or directory entries borrowed. 4-byte events, rows may straddle a bank.
scan10:
    ; A first page, BC total L:H, E size high. Reject a short pattern area.
    ld (page10),a
    ld (bound10),bc
    ld a,e
    ld (bound10+2),a
    ld a,(page10)
    call .map
    ; A781..88 instrument, A791..98 effect memory, A7C0..DF maximum offset.
    xor a
    ld (#3bff),a
    ld hl,#a780
    ld de,#a781
    ld (hl),a
    ld bc,95
    ldir
    ld a,(mode10)
    ld (.width+1),a
    ld (.testwidth+1),a
    ; A fresh copy of the scanner is installed for every MOD. The
    ; stock 10..24-channel loader uses neither the GS panner nor the
    ; 9xx offset cache. Limit this private copy to timing commands.
    cp 9
    jr c,.original
    ld hl,(((.timing-.read-2) & #ff)*256)+#18
    ld (.read),hl
.original:
    ld a,(#c3b6)
    dec a
    cp 128
    jp nc,.bad
    inc a
    ld (orders10),a
    ld c,a
    ld b,0
    ld hl,#c3b8
    ld de,list10
    ldir
    xor a
    ld hl,clear10
    ld de,clear10+1
    ld (hl),a
    ld bc,last10-clear10-1
    ldir
    ld a,6
    ld (speed10),a
    ld hl,256
    ld (span10),hl
    ld hl,1536
    ld (rowtime12a),hl
.order:
    ld a,(order10)
    ld e,a
    ld a,(orders10)
    cp e
    jp z,.done
    jp c,.done
    ld d,0
    ld hl,list10
    add hl,de
    ld a,(hl)
    cp 128
    jp nc,.bad
    ld l,a
    ld h,0
    ld a,(mode10)
    cp 9
    jr c,.shortP
    call .product
    jr .strideP
.shortP:
    add hl,hl
    ld e,l
    ld d,h
    add hl,hl
    cp 4
    jr z,.strideP
    cp 6
    jr z,.six
    add hl,de
.six:
    add hl,de
.strideP:
    ld a,h
    ld h,l
    ld l,0
    ld de,1084
    add hl,de
    adc a,0
    ld (base10),hl
    ld (base10+2),a
    ld b,a
    ld a,(mode10)
    ld d,a
    ld e,0
    ld a,b
    add hl,de
    adc a,0
    ld de,(bound10)
    ex de,hl
    ld b,a
    ld a,(bound10+2)
    or a
    sbc hl,de
    sbc a,b
    jp c,.bad
.row:
    ld hl,(guard10)
    inc hl
    ld (guard10),hl
    bit 7,h
    jp nz,.bad
    ld a,(row10)
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    ld a,(mode10)
    cp 9
    jr c,.shortR
    call .product
    jr .strideR
.shortR:
    add hl,hl
    ld e,l
    ld d,h
    add hl,hl
    cp 4
    jr z,.strideR
    cp 6
    jr z,.short
    add hl,de
.short:
    add hl,de
.strideR:
    ld de,(base10)
    add hl,de
    ld a,(base10+2)
    adc a,0
    add hl,hl
    rla
    add hl,hl
    rla
    ld d,a
    ld a,(page10)
    add a,d
    call .map
    srl h
    rr l
    srl h
    rr l
    set 6,h
    set 7,h
    ld a,1
    ld (delay10),a
    xor a
    ld (jump10),a
    ld (again10),a
    ld (loopflag12a),a
    ld ix,repeat10
.width:
    ld b,8
.chan:
    ld a,h
    or l
    jr nz,.read
    ld a,(bank10)
    inc a
    call .map
    ld h,#c0
    jr .read
.timing:
    inc hl
    inc hl
    ld a,(hl)
    inc hl
    and 15
    ld c,(hl)
    inc hl
    jr .command
    assert .timing-$-2 >= -128
.read:
    ld a,(hl)
    inc hl
    inc hl
    and 16
    ld c,a
    ld a,(hl)
    rrca
    rrca
    rrca
    rrca
    and 15
    or c
    ld d,#a7
    ld e,b
    set 7,e
    jr z,.noinst
    ld (de),a
.noinst:
    ld a,(hl)
    inc hl
    and 15
    ld c,(hl)
    inc hl
    cp 8
    jp z,.pan
    cp 9
    jp z,.remember
.command:
    cp 11
    jp c,.advance
    jr z,.jump
    cp 13
    jr z,.break
    cp 14
    jr z,.extended
    cp 15
    jr nz,.advance
    ld a,c
    or a
    jp z,.done
    cp 32
    jr nc,.tempo
    ld (speed10),a
    call .rowtime
    jr .advance
.tempo:
    push hl
    ld l,a
    ld h,0
    add hl,hl
    ld de,ratios10
    add hl,de
    ld e,(hl)
    inc hl
    ld d,(hl)
    ld (span10),de
    call .rowtime
    pop hl
    jr .advance
.jump:
    ld a,c
    ld (dest10),a
    xor a
    jr .set
.break:
    ld a,(order10)
    inc a
    ld (dest10),a
    ld a,c
    and #f0
    rrca
    rrca
    rrca
    rrca
    add a,a
    ld e,a
    add a,a
    add a,a
    add a,e
    ld e,a
    ld a,c
    and 15
    add a,e
    cp 64
    jr c,.set
    xor a
.set:
    ld (target10),a
    ld a,1
    ld (jump10),a
    jr .advance
.extended:
    ld a,c
    and #f0
    cp #60
    jr z,.loop
    cp #80
    jr z,.pan
    cp #e0
    jr nz,.advance
    ld a,c
    and 15
    inc a
    ld (delay10),a
    jr .advance
.pan:
    ld (#3bff),a
    jr .advance
.loop:
    ld (loopflag12a),a
    ld (ix+2),c
.advance:
    inc ix
    inc ix
    inc ix
    dec b
    jp nz,.chan
    ; A tick in Q8.8 units of the 50 Hz clock. Native effects B/D/E6
    ; act on the last nonzero tick. The driver skips them at speed 1.
    ; Recompute only on Fxx. 31*1000 fits in 16 bits.
    ld de,(rowtime12a)
    ld c,0
    ld a,(delay10)
    ld b,a
    ld hl,(total10)
.add:
    add hl,de
    ld a,(total10+2)
    adc a,c
    ld (total10+2),a
    jr nc,.nohi
    push hl
    ld hl,total10+3
    inc (hl)
    pop hl
    jp z,.bad
.nohi:
    djnz .add
    ld (total10),hl
    ld a,(loopflag12a)
    or a
    jr z,.flow
    ld ix,repeat10
.testwidth:
    ld b,8
.looptest:
    ld a,(ix+2)
    ld (ix+2),0
    or a
    jr z,.more
    ld c,a
    ld a,(speed10)
    dec a
    jr z,.more
    ld a,c
    and 15
    jr nz,.count
    ld a,(row10)
    ld (ix),a
    ; A simultaneous E60 E6x pair denotes a same-row repeat.
    ld a,b
    cp 1
    jr z,.more
    ld a,(ix+5)
    and #f0
    cp #60
    jr nz,.more
    ld a,(row10)
    ld (ix+3),a
    jr .more
.count:
    inc (ix+1)
    cp (ix+1)
    jr nc,.again
    ld (ix+1),0
    jr .more
.again:
    ld a,(ix)
    inc a
    ld (again10),a
.more:
    inc ix
    inc ix
    inc ix
    djnz .looptest
.flow:
    ld a,(speed10)
    dec a
    jr z,.step
    ld a,(jump10)
    or a
    jr nz,.skip
    ld a,(again10)
    or a
    jr z,.step
    dec a
    ld (row10),a
    jp .row
.skip:
    ld a,(order10)
    ld b,a
    ld a,(dest10)
    cp b
    jr c,.done
    jr z,.done
    ld (order10),a
    ld a,(target10)
    ld (row10),a
    jp .order
.step:
    ld hl,row10
    inc (hl)
    ld a,(hl)
    cp 64
    jp c,.row
    ld (hl),0
    ld hl,order10
    inc (hl)
    jp .order
.remember:
    ld a,(de)
    or #c0
    set 4,e
    push hl
    ld h,d
    ld l,a
    ld a,c
    or a
    jr nz,.stored
    ld a,(de)
.stored:
    ld (de),a
    cp (hl)
    jr c,.smaller
    ld (hl),a
.smaller:
    pop hl
    jp .advance
    ; Number of 256-byte pattern units or byte offset of the row.
    ; The largest result is 4 * 63 * 24 and stays within a word.
.product:
    ld b,a
    ex de,hl
    ld hl,0
.times:
    add hl,de
    djnz .times
    ret
.rowtime:
    push hl
    push bc
    ld a,(speed10)
    ld b,a
    ld de,(span10)
    ld hl,0
.sum:
    add hl,de
    djnz .sum
    ld (rowtime12a),hl
    pop bc
    pop hl
    ret
.map:
    ld (bank10),a
    push bc
    ld bc,#13af
    out (c),a
    pop bc
    ret
.done:
    ld hl,(total10+1)
    ld a,(total10+3)
    or h
    or l
    jr z,.bad
    ld a,(total10+3)
    ret
.bad:
    xor a
    ld h,a
    ld l,a
    ret
rowtime12a: dw 0
loopflag12a: db 0
bank10: db 0
page10: db 0
orders10: db 0
list10: ds 128
bound10: ds 3
clear10:
base10: ds 3
guard10: dw 0
row10: db 0
order10: db 0
speed10: db 0
span10: dw 0
delay10: db 0
dest10: db 0
target10: db 0
jump10: db 0
again10: db 0
total10: dd 0
repeat10: ds 3*24
last10:
ratios10: incbin "tempos.bin"
