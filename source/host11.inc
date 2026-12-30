    ; Runtime in D1, separate from the ROM-based 4-channel player.
    ; Source is the read-only, contiguous, inactive directory arena.
begin11:
    xor a
    ld (paused11),a
    ld (up11),a
    ld a,(prefs6+6)
    ld (first11),a
    call rt_map3
    ld a,(#c3b6)
    ld b,a
    ld hl,#c3b8
    xor a
.find:
    cp (hl)
    jr nc,.less
    ld a,(hl)
.less:
    inc hl
    djnz .find
    cp 128
    jp nc,bad11
    inc a
    ld (patterns11),a
    ld l,a
    ld h,0
    ld de,0
    ld a,(mode10)
    ld b,a
    ld e,l
    ld l,d
.size:
    add hl,de
    djnz .size
    ld a,h
    ld h,l
    ld l,0
    ld de,1084
    add hl,de
    adc a,0
    ld (data11),hl
    ld (data11+2),a
    ld ix,#c014
    ld iy,samples11
    ld b,31
.samples:
    push af
    ld a,(ix+25)
    cp 65
    jp nc,bad11
    ld a,(ix+24)
    cp 16
    jp nc,bad11
    ld d,(ix+22)
    ld e,(ix+23)
    sla e
    rl d
    jp c,bad11
    pop af
    add hl,de
    adc a,0
    ld (iy),e
    ld (iy+1),d
    push af
    push hl
    push bc
    ld h,(ix+26)
    ld l,(ix+27)
    ld b,(ix+28)
    ld c,(ix+29)
    ld a,b
    or a
    jr nz,.repeat
    ld a,c
    cp 2
    jr nc,.repeat
.single:
    ld (iy+2),e
    ld (iy+3),d
    ld (iy+4),0
    ld (iy+5),0
    jr .next
.repeat:
    add hl,bc
    jr c,.single
    add hl,hl
    jr c,.single
    or a
    sbc hl,de
    jr z,.valid
    jr nc,.single
.valid:
    add hl,de
    ld (iy+2),l
    ld (iy+3),h
    sla c
    rl b
    ld (iy+4),c
    ld (iy+5),b
.next:
    pop bc
    pop hl
    pop af
    ld de,30
    add ix,de
    ld de,6
    add iy,de
    dec b
    jp nz,.samples
    ld b,a
    ld de,(rt_files5+3)
    ex de,hl
    ld a,(rt_files5+5)
    or a
    sbc hl,de
    sbc a,b
    jp nz,bad11
    ld a,h
    or a
    jp nz,bad11
    ld a,l
    cp 2
    jp nc,bad11
    ; A command 14 transfer at 5000, then command 13, as for MP3.
    ld a,#f3
    out (#bb),a
    ; A cold start on an unfamiliar GS ROM may still be testing RAM.
    ; Wait only with a pending command and allow Esc during this wait.
    call busy_arm
    ld e,120
.reset:
    ld bc,0
.ready:
    in a,(#bb)
    rra
    jr nc,.go
    dec bc
    ld a,b
    or c
    jr nz,.ready
    dec e
    jr nz,.reset
    jp timefail11
.go:
    call busy_stop
    ld a,(pan12e)
    or a
    ld a,#16
    ld hl,#e700
    jr z,.image
    ld a,#0d
    ld hl,#e000
.image:
    call rt_map3
    ld de,gsbytes11
    ld a,e
    out (#b3),a
    ld a,#14
    out (#bb),a
    call waitcmd11
    ld a,d
    call send11
    xor a
    call send11
    ld a,#50
    call send11
.load:
    ld a,(hl)
    call send11
    inc hl
    dec de
    ld a,d
    or e
    jr nz,.load
    xor a
    out (#b3),a
    ld a,#13
    out (#bb),a
    call waitcmd11
    ld a,#50
    call send11
    call reply11
    cp #93
    jp z,small11
    ld (route12),a
    cp #91
    jr z,.device
    cp #92
    jr z,.multi
    ; A classic board returns A0h plus its number of 32K banks.
    cp #a4
    jr z,.classic
    cp #a8
    jr z,.classic
    cp #b0
    jr z,.classic
    cp #c0
    jp nz,unsupported11
.classic:
    sub #a2
    call fits12c
    jr c,.room
.noroom:
    call exit11
    jp small11
.room:
    ; round(3546895 * 256 / 12500) = 72640. Feed the 17th bit
    ; into the division remainder, not into the 16-bit divisor.
    ld a,1
    ld (startdiv12c+1),a
    ld hl,72640-65536
    jr .rate
.multi:
    ld hl,48578
.rate:
    ld (rate12+1),hl
    ld a,96
    ld (limit12+1),a
    ld (floor12+1),a
 ; A panned image reserves 256 guard bytes per bank on all boards.
 ; Fit large modules before writing any samples to the card.
.device:
    ld a,(pan12e)
    or a
    jr z,.fits
    ld a,(route12)
    cp #a0
    jr nc,.fits              ; classic RAM already checked
    ld a,(rt_files5+5)
    cp 14
    jr c,.fits
    ld a,30
    call fits12c
    jr nc,.noroom
.fits:
    ld a,1
    ld (up11),a
    call busy_arm
    ; 30 x #7F80 payload bytes for the 1 MiB boards. Files below
    ; 896 KiB leave room even for 31 x (767 extra + 128 guard)
    ; and the leading silent sample. Classic banks never expand.
    ld a,(mode10)
    cp 4
    ld a,#36
    jr z,.begin
    ld a,(route12)
    cp #a0
    jr nc,.compact
    ld a,(rt_files5+5)
    cp 14
    jr nc,.compact
    ld a,#35
    jr .begin
.compact:
    ld a,#31
.begin:
    call command11
    ld a,(pan12e)
    or a
    ld hl,#f000
    jr nz,.gains
    ld a,(route12)
    cp #91
    jr z,.afterlut
    ld hl,lut12
.gains:
    ld de,4096
.table:
    ld a,(hl)
    call send11
    inc hl
    dec de
    ld a,d
    or e
    jr nz,.table
.afterlut:
    ld hl,(data11)
    ld a,(data11+2)
    call seek11
    ld ix,samples11
    ld a,31
.more:
    push af
    ld e,(ix+2)
    ld d,(ix+3)
    ld a,e
    call send11
    ld a,d
    call send11
    ld a,(ix+4)
    call send11
    ld a,(ix+5)
    call send11
    ; Up to 256 bytes per inner pass. Still acknowledge every byte and
    ; leave the cancel IRQ live. No function/stack traffic on the hot path.
    ld a,d
    or e
    jr z,.after
    ld b,e
    dec de
    ld c,d
    inc c
.stream:
    ld a,(hl)
    out (#b3),a
    inc hl
    ld a,h
    or l
    call z,next11
    in a,(#bb)
    rlca
    call c,waitbyte12a
    djnz .stream
    dec c
    jr nz,.stream
.after:
    ld e,(ix)
    ld d,(ix+1)
    ld c,(ix+2)
    ld b,(ix+3)
    ex de,hl
    or a
    sbc hl,bc
    ex de,hl
    ; Skip any unused sample bytes after the loop end.
    res 6,h
    res 7,h
    add hl,de
    ld a,0
    adc a,0
    add hl,hl
    rla
    add hl,hl
    rla
    ld d,a
    ld a,(cur11)
    add a,d
    call map11
    ld de,6
    add ix,de
    pop af
    dec a
    jp nz,.more
    call ack18b
    cp #63
    jp nz,timefail11
    call busy_stop
    ld a,(first11)
    call rt_map3
    ; Reuse the pinned tracker's tick, instruments, portamento, finetune,
    ; arpeggio, vibrato, tremolo, volume, B/D/E/F and delayed notes.
    ld a,#c9
    ld (#4003),a
    ld (#49d5),a
    ld (#4f05),a
    ld a,#c3
    ld (#4009),a
    ld hl,exit11
    ld (#400a),hl
    ld (#401c),a
    ld hl,pause11
    ld (#401d),hl
    ld (#4222),a
    ld hl,play11
    ld (#4223),hl
    ld (#49f5),a
    ld hl,row11
    ld (#49f6),hl
    ld (#4f18),a
    ld hl,pitch11
    ld (#4f19),hl
    ld (#4f4f),a
    ld hl,gain11
    ld (#4f50),hl
    ld (#4f74),a
    ld hl,note11
    ld (#4f75),hl
    ld hl,#71b9
    ld de,#71ba
    ld bc,653
    ld (hl),0
    ldir
    ld a,(mode10)
    ld (#71b1),a
    ld iy,#71bf
    ld b,8
    xor a
.init:
    ld (iy),a
    ld (iy+5),#fc
    ld (iy+6),1
    ld (iy+3),#fc
    ld (iy+4),1
    ld de,21
    add iy,de
    inc a
    djnz .init
    ld a,#ff
    ld (#71ba),a
    ld a,6
    ld (#71bd),a
    ld a,1
    ld (#71be),a
    ld (live6),a
    ld hl,frame11
    ld de,frame11+1
    ld (hl),0
    ld bc,39
    ldir
    call meta7
    ld hl,chip11
    ld de,device11
    ld a,(route12)
    cp #91
    jr z,.show
    ld hl,chip12c
    ld de,device12c
    cp #92
    jr nz,.show
    ld hl,chip12
    ld de,device12
.show:
    ld (chip7),hl
    ld (out7),de
    call setupPan12e
    call set10
    jp rt_setup5
bad11:
    ld a,(mode10)
    cp 4
    jr nz,.fail
    ld a,(up11)
    or a
    jp z,stock12e
.fail:
    ld a,9
    jp fail7
small11:
    ld a,(mode10)
    cp 4
    jp z,stock12e
    ld a,19
    jp fail7
unsupported11:
    ld a,(mode10)
    cp 4
    jp z,stock12e
    ld a,17
    jp fail7
timefail11:
    ld a,18
    jp fail7
waitcmd11:
    ld bc,0
.wait:
    in a,(#bb)
    rra
    ret nc
    dec bc
    ld a,b
    or c
    jr nz,.wait
    jp timefail11
command11:
    out (#bb),a
    jp waitcmd11
waitbyte12a:
    in a,(#bb)
    rlca
    ret nc
    in a,(#bb)
    rlca
    ret nc
    push bc
    call send11.waitlong
    pop bc
    ret
send11:
    out (#b3),a
    in a,(#bb)
    rlca
    ret nc
    in a,(#bb)
    rlca
    ret nc
.waitlong:
    ld bc,0
.wait:
    in a,(#bb)
    rlca
    ret nc
    dec bc
    ld a,b
    or c
    jr nz,.wait
    jp timefail11
reply11:
    ld bc,0
.wait:
    in a,(#bb)
    rlca
    jr c,.ok
    dec bc
    ld a,b
    or c
    jr nz,.wait
    jp timefail11
.ok:
    in a,(#b3)
    ret
exit11:
    xor a
    ld (up11),a
    ld (live6),a
    ld a,#f3
    out (#bb),a
    ld bc,0
.wait:
    in a,(#bb)
    and 1
    ret z
    dec bc
    ld a,b
    or c
    jr nz,.wait
    ret
pause11:
    ld a,(paused11)
    xor 1
    ld (paused11),a
    ld a,#34
    jr z,.resume
    dec a
.resume:
    jp command11
seek11:
    add hl,hl
    rla
    add hl,hl
    rla
    ld d,a
    ld a,(first11)
    add a,d
map11:
    srl h
    rr l
    srl h
    rr l
    set 6,h
    set 7,h
    ld (cur11),a
    jp rt_map3
next11:
    ld a,(cur11)
    inc a
    ld (cur11),a
    ld hl,#c000
    jp rt_map3
row11:
    ld a,(#71ba)
    inc a
    cp 64
    jr c,.row
    call #49a9
    xor a
.row:
    ld (#71ba),a
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    ld e,l
    ld d,h
    add hl,hl
    ld a,(mode10)
    cp 4
    jr z,.stride
    cp 6
    jr z,.six
    add hl,de
.six:
    add hl,de
.stride:
    ld de,1084
    add hl,de
    ld a,(#71b9)
    ld b,a
    ld a,(#c3b6)
    cp b
    jp c,bad11
    jp z,bad11
    ld e,b
    ld d,0
    push hl
    ld hl,#c3b8
    add hl,de
    ld a,(hl)
    pop hl
    ld e,a
    ld a,(patterns11)
    cp e
    jp c,bad11
    jp z,bad11
    ; Pattern # times channel count in units of 256 bytes.
    ld a,(mode10)
    ld b,a
    ld d,e
    ld e,0
    xor a
.offset:
    add hl,de
    adc a,0
    djnz .offset
    call seek11
    ld de,#9000
    ld a,(mode10)
    add a,a
    add a,a
    ld b,a
.read:
    ld a,(hl)
    ld (de),a
    inc de
    inc hl
    ld a,h
    or l
    call z,next11
    djnz .read
    ld a,(first11)
    call rt_map3
    ld hl,#9000
    ld (#436c),hl
    jp #4a0a
play11:
    call #46e1
    ld a,(#71bd)
    or a
    ret z
    ld a,(pan12e)
    or a
    jr z,.push
    call changed12e
    jr nz,.push
    ld a,1
    or a                     ; Z means end of track to the engine
    ret
.push:
    ld a,#32
    call command11
    ld hl,frame11
    ld de,40
.send:
    ld a,(hl)
    call send11
    inc hl
    dec e
    jr nz,.send
    xor a
    ld hl,frame11
    ld de,5
    ld b,8
.clear:
    ld (hl),a
    add hl,de
    djnz .clear
    inc a
    ret
ptr11:
    ld a,(iy)
    add a,a
    add a,a
    add a,(iy)
    ld e,a
    ld d,0
    add hl,de
    ret
note11:
    bit 7,(iy+18)
    ret nz
    ld hl,frame11
    call ptr11
    ld a,(iy+1)
    cp 32
    jp nc,bad11
    ld (hl),a
    push hl
    call offset9
    pop hl
    inc hl
    ld (hl),a
    ret
gain11:
    cp 64
    jr c,.ok
    ld a,63
.ok:
    push hl
    push de
    push af
    ld hl,frame11+4
    call ptr11
    ld a,(pan12e)
    or a
    jr z,.plain
    pop af
    jp gainPan12e
.plain:
    ld a,(route12)
    cp #91
    jr nz,.native
    ; Only NeoGS uses 8 physical DACs with 3/2 output gain.
    ; 4 x 128 x 42 x 1.5 = 32256, within signed 16-bit headroom.
    pop af
    push hl
    ld e,a
    ld d,0
    ld hl,neolevel12
    add hl,de
    ld a,(hl)
    pop hl
    jr .save
.native:
    pop af
    push hl
    ld e,a
    ld d,0
    ld hl,mslevel12a
    add hl,de
    ld a,(hl)
    pop hl
.save:
    ld (hl),a
    pop de
    pop hl
    ret
pitch11:
    ld a,h
    or l
    ret z
    ; Q8.8 step = PAL Paula clock / (period * sample rate).
    bit 4,(iy+19)
    jr z,.normal
    add hl,hl
.normal:
    ex de,hl
rate12:
    ld bc,24213
    ld a,d
    or a
    jr nz,divisor12
    ld a,e
limit12:
    cp 48
    jr nc,divisor12
floor12:
    ld e,48
divisor12:
    ld h,d
    ld l,e
    srl h
    rr l
    add hl,bc
    ld b,h
    ld c,l
startdiv12c:
    ld hl,0
    ld a,16
.div:
    sla c
    rl b
    adc hl,hl
    or a
    sbc hl,de
    jr nc,.fit
    add hl,de
    jr .next
.fit:
    inc c
.next:
    dec a
    jr nz,.div
    ld hl,frame11+2
    call ptr11
    ld (hl),c
    inc hl
    ld (hl),b
    ret
; A = count of usable classic banks. Account for the 256-byte zero
; sample, the clipped instrument lengths and one guard per instrument.
; Keep a free byte at the end so put never needs a non-existent bank.
fits12c:
    ld c,a
    ld hl,256
    xor a
    ld ix,samples11
    ld b,31
.sum:
    ld e,(ix+2)
    ld d,(ix+3)
    push af
    ld a,d
    or e
    jr z,.empty
    pop af
    add hl,de
    adc a,0
    ld de,256
    add hl,de
    adc a,0
    jr .next
.empty:
    pop af
.next:
    ld de,6
    add ix,de
    djnz .sum
    ld b,c
    ld de,#7f00
    or a
.test:
    sbc hl,de
    sbc a,0
    ret c
    djnz .test
    ret
paused11: db 0
up11: db 0
first11: db 0
patterns11: db 0
cur11: db 0
data11: ds 3
samples11: ds 31*6
frame11: ds 40
mslevel12a: incbin "vol12.bin"
route12: db 0
neolevel12: incbin "neo12.bin"
lut12: incbin "lut12.bin"
