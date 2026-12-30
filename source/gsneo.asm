    DEVICE ZXSPECTRUM128
    org #4000
    ; The standard GS upload is staged at 5000h. Keep the ROM settings
    ; until execution starts and relocate only once, before the gain LUT.
    jp bootstrap12+#1000
entry12:
    di
    ld sp,#5000
    ; A command 13 booted this temporary program. Leave the flash alone.
    in a,(5)
    ld b,0
.delay: djnz .delay
    in a,(#0f)
    cp #ff
    jp z,classic
    ld (oldconfig),a
    IFDEF PAN12E
    ; The four software busses are unsigned, unlike the signed Neo path.
    ld a,#05
    ELSE
    ld a,#85
    ENDIF
    out (#0f),a
    xor a
    out (#0e),a
    ld a,#91
    jp detected
classic:
    ; Distinguish the longer 16 MHz MultiSound interrupt period from
    ; a classic 12 MHz GS. Accept only the measured interval. No HALT.
    ld a,#4e
    ld i,a
    ld hl,measure12
    ld (#4eff),hl
    im 2
    ld b,9
    ld de,0
    ei
.clock:
    inc de
    ld a,d
    or a
    jr z,.clock
    di
    jp not12
measure12:
    push af
    ld a,b
    cp 9
    jr nz,.count
    ld de,0
.count:
    pop af
    djnz .next
    pop hl
    ld a,e
    ld (speed12),a
    ; 8 interrupt periods minus handler costs, 26 T per pass.
    ; 320/321 T is in the low 70s, 428 T is above 100.
    cp 68
    jr c,not12
    cp 83
    jp c,classic12c
    cp 89
    jr c,not12
    cp 122
    jr nc,not12
    ld a,#92
    jp detected
.next:
    ei
    ret
not12:
    ld a,#94
decline:
    out (3),a
    ld bc,0
.wait:
    in a,(4)
    rlca
    jp nc,reject
    dec bc
    ld a,b
    or c
    jr nz,.wait
    jp reject
; The legacy 12 MHz route advances by up to 190 bytes per 64 samples.
; The stereo 12 MHz route needs up to 221 bytes per 32 samples.
; Mirror one whole page, reducing payload to 7F00h. These patches
; live exclusively in the board's freshly uploaded private RAM copy.
classic12c:
    di
    IFDEF PAN12E
    ld a,7                   ; 37500 / 7 for two stereo groups on a 12 MHz GS
    ELSE
    ld a,3
    ENDIF
    ld (irq12.divisor+1),a
    IFDEF PAN12E
    jr guard12e.probeGuard
guard12e:
    ENDIF
    ld hl,0
    ld (put.setbit),hl
    ld (put.clrbit),hl
    xor a
    ld (put.mirror+1),a
    ld (put.tail+1),a
    ld (detected.tail+1),a
    ld (advance.tail+1),a
    ld (detected.wrapcount+1),a
    ld (detected.zerocount+1),a
    ld (detected.payload+1),a
    ld (offset12a.payload+1),a
    ; -7F00h = 8100h.
    ld hl,#8100
    ld (advance.fix+1),hl
    ld (offset12a.fix+1),hl
    IFDEF PAN12E
    ret
.probeGuard:
    ENDIF
    ; Detect 128, 256, 512 or >=1024 KiB using scratch pages only.
    ; Check for inaccessible pages as well as a wrap to bank 2.
    ld a,2
    out (0),a
    ld hl,#8000
    ld (hl),#32
    ld a,(hl)
    cp #32
    ld a,#93
    jp nz,decline
    ld b,4
.probe:
    ld a,b
    add a,2
    out (0),a
    ld (hl),#45
    ld a,(hl)
    cp #45
    jr nz,.limit
    ld a,2
    out (0),a
    ld a,(hl)
    cp #32
    jr nz,.limit
    sla b
    ld a,b
    cp 32
    jr c,.probe
.limit:
    ld a,2
    out (0),a
    ld a,b
    ld (put.maxbank+1),a
    add a,#a0
    ld (type),a
    jp detected.confirmed12c
detected:
    ld (type),a
    ; Bank 2 and bank 18 may alias on small boards. Only allocate the
    ; upper banks after a presence check, never touch page 1 (workspace).
    ld a,2
    out (0),a
    ld hl,#8000
    ld (hl),#32
    ld a,18
    out (0),a
    ld (hl),#45
    ld a,2
    out (0),a
    ld a,(hl)
    cp #32
    ld a,#93
    jp nz,decline
.confirmed12c:
    IFDEF PAN12E
    call guard12e
    ENDIF
    ld a,(type)
    out (3),a
    ; Wait until the host has consumed our reply, then a host command.
.ready:
    in a,(4)
    rra
    jr nc,.ready
    in a,(1)
    IFDEF PAN12E
    cp #36
    call z,four12e
    ENDIF
    cp #35
    jr nz,.plain
    ld (extend12c),a
    ld a,#31
.plain:
    cp #31
    jp nz,abort
    out (5),a
    IFNDEF PAN12E
    ld a,(type)
    cp #91
    jr z,.pcm
    ENDIF
    ld hl,#5000
.lut:
    call rx
    ld (hl),a
    inc hl
    ld a,h
    cp #60
    jr nz,.lut
.pcm:
    ld hl,#8000
    xor a
    ld (hl),a
    ld de,#8001
    ld bc,255
    ldir
    inc hl
    ; #4000..#4027 will become the live packet. The following
    ; 32 descriptors overlay only the spent bootstrap. Each carries
    ; real end as well as mix end, so 9xx cannot start in copied padding.
    ld ix,table+12
    ld a,31
    jp .next
    ds #41a8-$,0
.next:
    push af
    call rx
    ld c,a
    call rx
    ld b,a
    call rx
    ld (len),a
    call rx
    ld (len+1),a
    ld a,b
    or c
    jp z,.empty
    ld a,(page)
    ld (ix),a
    ld (ix+1),l
    ld (ix+2),h
    ; Receive a signed PCM bank. Input is clipped to the loop end.
.stream:
    ; Cancellation has priority even if data and command arrive together.
    in a,(4)
    and #81
    jr z,.stream
    cp #80
    jp nz,abort
    in a,(2)
    ld (hl),a
    ld a,h
    cp #80
    jp z,.edge
    cp #ff
    jp z,.edge
    inc hl
.streamnext:
    dec bc
    ld a,b
    or c
    jr nz,.stream
    ld a,(page)
    ld (ix+3),a
    ld (ix+4),l
    ld (ix+5),h
    ld (ix+9),a
    ld (ix+10),l
    ld (ix+11),h
    ld bc,(len)
    ld a,b
    or c
    jp z,.oneshot
    push hl
    ld a,(page)
    ; Subtract loop length in 32640-byte banks.
.sub:
.payload:
    ld de,#7f80
    push hl
    ld h,b
    ld l,c
    or a
    sbc hl,de
    jr c,.rest
    ld b,h
    ld c,l
    pop hl
    dec a
    jr .sub
.rest:
    pop hl
    or a
    sbc hl,bc
    bit 7,h
    jr nz,.save
    add hl,de
    dec a
.save:
    ld (ix+6),a
    ld (ix+7),l
    ld (ix+8),h
    ex de,hl
    pop hl
    ld c,a
    ; Ultra-short loops on fast DACs may wrap several times per block.
    ; For banks with room, append full cycles covering >=512 bytes
    ; during the upload. No extra reads on the host. A 12 MHz GS
    ; always keeps its smaller footprint and uses modulo in advance.
    ld a,(extend12c)
    or a
    jr z,.wrapcount
    ld a,(len+1)
    or a
    jr nz,.wrapcount
    push hl
    push de
    ld de,(len)
    ld hl,511
    ld b,0
.repeat:
    inc b
    sbc hl,de
    jr nc,.repeat
    ld a,b
    ld (copies12c),a
    pop de
    pop hl
.cycle:
    ld a,(len)
    ld b,a
    jr .pad
.wrapcount:
    ld b,128
.pad:
    ld a,c
    out (0),a
    ld a,(de)
    push af
    ld a,(page)
    out (0),a
    pop af
    call put
    inc de
    ; Test loop endpoint and bank boundary independently.
    ld a,d
    cp #ff
    jr nz,.same
    ld a,e
.tail:
    cp #80
    jr c,.same
    inc c
    ld de,#8000
.same:
    ld a,c
    cp (ix+3)
    jr nz,.keep
    ld a,d
    cp (ix+5)
    jr nz,.keep
    ld a,e
    cp (ix+4)
    jr nz,.keep
    ld c,(ix+6)
    ld e,(ix+7)
    ld d,(ix+8)
.keep:
    djnz .pad
    ld a,(copies12c)
    or a
    jr z,.advance
    dec a
    ld (copies12c),a
    jr nz,.cycle
    ld a,(page)
    ld (ix+3),a
    ld (ix+4),l
    ld (ix+5),h
    jr .wrapcount
.oneshot:
    ld (ix+6),2
    ld (ix+7),0
    ld (ix+8),0
.zerocount:
    ld b,128
.zero:
    xor a
    call put
    djnz .zero
    jr .advance
.empty:
    push hl
    push ix
    pop de
    ld hl,empty12c
    ld bc,12
    ldir
    pop hl
.advance:
    ld de,12
    add ix,de
    pop af
    dec a
    jp nz,.next
    ld a,(type)
    jp launch
detected.edge:
    ld a,(hl)
    call put
    jp detected.streamnext
put:
    ld (hl),a
    ld a,h
    cp #80
    jr z,.dup
.bump:
    inc hl
    ld a,h
    cp #ff
    ret nz
    ld a,l
.tail:
    cp #80
    ret c
    ld a,(page)
    inc a
.maxbank:
    cp 32
    jp nc,abort
    ld (page),a
    out (0),a
    ld hl,#8000
    ret
.dup:
    ld a,l
    and #80
.mirror:
    jr nz,.bump
    ; Mirror the first 128 bytes of each bank as a resampler guard.
    push de
    ld e,(hl)
    ld a,(page)
    dec a
    out (0),a
.setbit:
    set 7,l
    ld h,#ff
    ld (hl),e
.clrbit:
    res 7,l
    ld h,#80
    inc a
    out (0),a
    inc hl
    pop de
    ret
rx:
    in a,(4)
    rra
    jp c,abort
    rlca
    rlca
    jr nc,rx
    in a,(2)
    ret
abort:
    in a,(2)
    in a,(5)
reject:
    di
    xor a
    out (0),a
    ld a,(oldconfig)
    out (#0f),a
    jp restore12
oldconfig: db #30
page: db 2
type: db 0
speed12: db 0
extend12c: db 0
copies12c: db 0
len: dw 0
    ; Code here also remains resident after mixer start.
launch:
    ld sp,#5000
    call waitack18b
    nop
    ld a,#4e
    ld i,a
    im 2
    IFDEF PAN12E
    call mute
    ld hl,panTmp12e
    ld de,panTmp12e+1
    ld bc,63
    ld (hl),0
    ldir
    ld a,(type)
    cp #91
    jr nz,.pan
    ld a,(render.lastgroup+1)
    cp #61
    ld a,3
    jr nz,.normal
    dec a
.normal:
    ld (irq12.divisor+1),a
.pan:
    ELSE
    ld hl,irq
    ld a,(type)
    cp #91
    jr z,.install
    ENDIF
    ld hl,irq12
.install:
    ld (#4eff),hl
    exx
    IFDEF PAN12E
    ld bc,#100
    ELSE
    ld hl,#6000
    ld b,1
    ENDIF
    exx
    ld iy,0
    ld a,#63
    out (3),a
    jp idle
    ; Voices are in tracker order. Destination order is LRRL LRRL.
    ; +0 pointer, +2 bank, +3 phase, +4 step, +6 volume port,
    ; +7 sample end page, +8 end, +10 loop page, +11 loop address, +13 gain
    macro voice port
    dw #8000
    db 2,0
    dw 0
    db port,2
    dw #8080
    db 2
    dw #8000
    db 0
    endm
voices:
    voice 6
    voice 8
    voice 9
    voice 7
    voice 22
    voice 24
    voice 25
    voice 23
started: db 0
underruns: dw 0
packets: dw 0
mute:
    xor a
    out (6),a
    out (7),a
    out (8),a
    out (9),a
    out (22),a
    out (23),a
    out (24),a
    out (25),a
    ret
quit:
    di
    call mute
    jp abort
pause:
    di
    call mute
    out (5),a
idle:
    in a,(4)
    rra
    jr nc,idle
handle:
    in a,(1)
    cp #32
    jr z,.receive
    cp #33
    jr z,pause
    cp #34
    jp nz,quit
    out (5),a
    ei
    jp refresh
.receive:
    out (5),a
    ld hl,packet
    ld b,40
.read:
    in a,(4)
    rra
    jp c,quit
    rlca
    rlca
    jr nc,.read
    in a,(2)
    ld (hl),a
    inc hl
    djnz .read
    ld hl,(packets)
    inc hl
    ld (packets),hl
    ld hl,packet
    ld ix,voices
    ld b,8
.next:
    ld a,(hl)
    inc hl
    or a
    jr z,.keep
    push hl
    push bc
    ld l,a
    ld h,0
    ld d,h
    ld e,l
    add hl,hl
    add hl,de
    add hl,hl
    add hl,hl
    ld de,table
    add hl,de
    ld a,(hl)
    ld (ix+2),a
    inc hl
    ld a,(hl)
    ld (ix),a
    inc hl
    ld a,(hl)
    ld (ix+1),a
    inc hl
    ld (ix+3),0
    push ix
    pop de
    ld bc,7
    ex de,hl
    add hl,bc
    ex de,hl
    ld c,6
    ldir
    ex de,hl                 ; DE = physical sample end descriptor
    pop bc
    pop hl
    ld a,(hl)
    or a
    call nz,offset12a
.keep:
    inc hl
    ld a,(hl)
    inc hl
    ld (ix+4),a
    ld a,(hl)
    inc hl
    ld (ix+5),a
    ld a,(hl)
    inc hl
    ld (ix+13),a
    ld a,(ix+7)
    or a
    jr nz,.live
    ld (ix+4),a
    ld (ix+5),a
    ld (ix+13),a
.live:
    ld de,14
    add ix,de
    dec b
    jp nz,.next
refresh:
    IFNDEF PAN12E
    ld a,(type)
    cp #91
    jr z,.neo
    ENDIF
    ld a,63
    out (6),a
    IFNDEF PAN12E
    out (7),a
    ENDIF
    out (8),a
    IFDEF PAN12E
    ld a,(render.lastgroup+1)
    cp #61
    jr z,.check
    ld a,63
    out (7),a
    ENDIF
    out (9),a
    IFNDEF PAN12E
    jr .check
.neo:
    ld ix,voices
    ld b,8
.gain:
    ld c,(ix+6)
    ld a,(ix+13)
    out (c),a
    ld de,14
    add ix,de
    djnz .gain
    ENDIF
.check:
    ld a,(started)
    or a
    jr z,render
room:
    in a,(4)
    rra
    jp c,handle
    di
    exx
    IFDEF PAN12E
    ld a,(irq12.pos+1)
    ELSE
    ld a,l
    ENDIF
    exx
    ei
    neg
    add a,iyl
    cp 192
    jr nc,room
    cp 12
    jr nc,render
    ld hl,(underruns)
    inc hl
    ld (underruns),hl
    IFDEF PAN12E
    include "mixpan12e.inc"
    ELSE
render:
    ld a,(type)
    cp #91
    jp nz,render12
    ld ix,voices
    ld d,#60
    ld a,8
.voice:
    push af
    ld a,(ix+2)
    out (0),a
    ld a,(ix+6)
    bit 4,a
    jr z,$+4
    sub 12
    add a,#60-6
    ld d,a
    ld e,iyl
    ld l,(ix)
    ld h,(ix+1)
    ld a,(ix+4)
    ld iyh,a
    ld c,(ix+5)
    ld b,0
    ld a,(ix+3)
    ; 64 PCM positions. The signed guard guarantees no transition
    ; between banks or loop endpoints during a block.
    ; LDI increments HL and DE without touching A. Subtract that
    ; integer step once up front. INC BC cancels LDI's decrement.
    ; The carry for ADC is always from the fractional ADD below.
    dec bc
    dup 64
    ldi
    inc bc
    add a,iyh
    adc hl,bc
    edup
    ld (ix+3),a
    call advance
    ld bc,14
    add ix,bc
    pop af
    dec a
    jp nz,render.voice
    ld a,iyl
    add a,64
    ENDIF
queued11:
    ld iyl,a
    ld a,(started)
    or a
    jp nz,room
    ld a,iyl
    cp 192
    jp c,render
    ld (started),a
    ei
    jp room
advance:
    bit 7,h
    jr z,.bank
    ld a,h
    cp #ff
    jr nz,.test
    ld a,l
.tail:
    cp #80
    jr c,.test
.bank:
    ld a,(ix+2)
    cp (ix+7)
    jr z,.test
.fix:
    ld bc,#8080
    add hl,bc
    inc (ix+2)
.test:
    ld a,(ix+2)
    cp (ix+7)
    IFDEF PAN12E
    jp nz,.save
    ELSE
    jr nz,.save
    ENDIF
    ld c,(ix+8)
    ld b,(ix+9)
    or a
    sbc hl,bc
    jr c,.normal
    ld a,(ix+10)
    ld (ix+2),a
    ld c,(ix+11)
    ld b,(ix+12)
    ld a,b
    or c
    jr nz,.loop
    ld hl,#8000
    ld (ix+7),0
    ld (ix+4),0
    ld (ix+5),0
    ld (ix+13),0
    jr .save
.loop:
    ; HL is the overshoot, always < 256. Reduce it to one loop
    ; before resolving a bank boundary. Walking advance repeatedly
    ; can starve the DAC for short loops and high notes.
    ld a,(ix+7)
    sub (ix+2)
    cp 2
    jr nc,.cross
    push hl
    ld l,(ix+8)
    ld h,(ix+9)
    or a
    jr z,.distance
    ld de,(advance.fix+1)
    sbc hl,de             ; add 7F00h (classic) or 7F80h modulo 64K
    or a
.distance:
    sbc hl,bc
    ld a,h
    ld e,l
    pop hl
    or a
    jr nz,.resolved
    ld a,e
    or a
    jr z,.resolved
    cp 32
    ld a,l
    jr nc,.fine
    ld a,e
    IFDEF PAN12E
    ; A four-byte repeat at the top octave used to take up to 6
    ; subtraction passes. Reduce any power-of-two loop in one step.
    dec a
    ld d,a
    and e
    jr nz,.divide
    ld a,l
    and d
    jr .masked
.divide:
    ld a,e
    ENDIF
    add a,a
    add a,a
    add a,a
    ld d,a
    ld a,l
.groups:
    sub d
    jr nc,.groups
    add a,d
.fine:
    sub e
    jr nc,.fine
    add a,e
.masked:
    ld l,a
.resolved:
    ld a,(ix+7)
    cp (ix+2)
    jr nz,.cross
    add hl,bc
    jr .save
.cross:
    add hl,bc
    jp advance
.normal:
    add hl,bc
.save:
    ld (ix),l
    ld (ix+1),h
    ret
    IFNDEF PAN12E
irq:
    exx
    push af
    ld h,#60
    ld a,(hl)
    inc h
    ld a,(hl)
    inc h
    ld a,(hl)
    inc h
    ld a,(hl)
    inc h
    ld a,(hl)
    inc h
    ld a,(hl)
    inc h
    ld a,(hl)
    inc h
    ld a,(hl)
    inc l
    pop af
    exx
    ei
    ret
    ; Six/eight tracker channels, pairs (0,4),(1,5),(2,6),(3,7).
    ; Each pair feeds one DAC, first and last on the left. The unused
    ; half of each sample guard is reserved for fractional resampling.
render12:
    ld ix,voices
    ld a,4
.pair:
    push af
    call position12
    include "mix12_0.inc"
    ld (ix+3),a
    call advance
    ld de,56
    add ix,de
    call position12
    ex af,af'
    push ix
    ld a,(ix+6)
    add a,#60-22
    ld ixh,a
    ld a,iyl
    ld ixl,a
    ex af,af'
    include "mix12_1.inc"
    pop ix
    ld (ix+3),a
    call advance
    ld de,-42
    add ix,de
    pop af
    dec a
    jp nz,render12.pair
    ld a,iyl
    add a,64
    jp queued11
position12:
    ld a,(ix+2)
    out (0),a
    ld a,(ix+13)
    or #50
    ld b,a
    ld l,(ix)
    ld h,(ix+1)
    ld a,(ix+4)
    ld iyh,a
    ld e,(ix+5)
    ld d,0
    ld a,(ix+3)
    ret
    ENDIF
; Offsets are 256-byte units. A bank contains #7f80 payload bytes.
; Resolve a possibly two-bank skip before the first read, never cross
; the end of this instrument. Mark an invalid start as an ended voice.
offset12a:
    push hl
    push de
    ld h,a
    ld l,0
    ld e,(ix)
    ld d,(ix+1)
    res 7,d
    add hl,de
    jr nc,.check
    inc (ix+2)
.fix:
    ld de,#8080
    add hl,de
.check:
.payload:
    ld de,#7f80
    or a
    sbc hl,de
    jr c,.done
    inc (ix+2)
    jr .check
.done:
    add hl,de
    set 7,h
    pop de
    ld a,(de)
    cp (ix+2)
    jr c,.stop
    jr nz,.ok
    inc de
    push hl
    ex de,hl
    ld e,(hl)
    inc hl
    ld d,(hl)
    pop hl
    or a
    sbc hl,de
    jr nc,.stop
    add hl,de
.ok:
    ld (ix),l
    ld (ix+1),h
    pop hl
    ret
.stop:
    ld (ix+7),0
    ld (ix+2),2
    ld (ix),0
    ld (ix+1),#80
    pop hl
    ret
    IFDEF PAN12E
; EXX is also live inside the stereo kernel. Never assume a particular
; register bank was interrupted. The countdown and reader live in code.
irq12:
    push af
.count:
    ld a,1
    dec a
    jr nz,.done
    push hl
.pos:
    ld hl,#6000
    ld a,(hl)
    inc h
    ld a,(hl)
    inc h
    ld a,(hl)
    inc h
    ld a,(hl)
    inc l
    ld a,l
    ld (.pos+1),a
    pop hl
.divisor:
    ld a,5
.done:
    ld (.count+1),a
    pop af
    ei
    ret
    ELSE
irq12:
    exx
    djnz .done
.divisor:
    ld b,2
    ; These instructions preserve all flags, even carry between
    ; the fractional ADD and the pointer ADC in either half of the mixer.
    ld h,#60
    ld c,(hl)
    ld h,#61
    ld c,(hl)
    ld h,#62
    ld c,(hl)
    ld h,#63
    ld c,(hl)
    inc hl
.done:
    exx
    ei
    ret
    ENDIF
    IFDEF PAN12E
four12e:
    ld a,#61
    ld (render.lastgroup+1),a
    ld a,(type)
    cp #a0
    ld a,3
    jr c,.set
    inc a
.set:
    ld (irq12.divisor+1),a
    ld a,#31
    ret
    ENDIF
packet equ #4000 ; 40 bytes of expired bootstrap, DI on first packet
table equ #4028
    assert table+32*12 <= detected.next
empty12c: db 2,0,#80,2,#80,#80,2,0,0,2,#80,#80
saved12: ds 5
finish:
    ; Only the temporary multi-channel MOD loader uses command 37h.
    ; Port 4 bit 0 belongs to commands. Leave bit 7 low for the host
    ; to observe until the final byte is confirmed, even across IM2.
waitack18b:
    ld bc,0
.loop:
    in a,(4)
    rra
    jr c,.command
    dec bc
    ld a,b
    or c
    jr nz,.loop
    jp reject
.command:
    in a,(1)
    cp #37
    jp nz,abort
    out (5),a
    ret
endack18b:
    assert $ <= #4eff
    ds #4f02-$,0
    ; High byte of the IM2 vector at #4f00. Stack grows down from #5000.
bootstrap12:
    di
    ld a,(#4080)
    ld (saved12+#1000),a
    ld a,(#40b2)
    ld (saved12+#1001),a
    ld hl,(#41a0)
    ld (saved12+#1002),hl
    ld a,(#41a2)
    ld (saved12+#1004),a
    ; ROM 1.05b warm reset leaves 4000..403F untouched. These are
    ; the bank numbers for the native MOD loader. Preserve them in the
    ; relocated copy of this bootstrap, which never executes at 4F02.
    ld hl,#5040
    ld de,#4040
    ld bc,tail12-#4040
    ldir
    ld hl,#4000
    ld de,bootstrap12
    ld bc,64
    ldir
    ld hl,#5000
    ld de,#4000
    ld bc,64
    ldir
    jp entry12
    ds bootstrap12+64-$,0
restore12:
    assert restore12 >= bootstrap12+64
    ld hl,bootstrap12
    ld de,#4000
    ld bc,64
    ldir
    ; The 1.05b GS F3h handler starts a stock warm reset. Only enter
    ; this handler when both it and its ROM entry match. All other
    ; firmware takes the ordinary cold reset through address zero.
    in a,(#0f)
    cp #ff
    jp nz,0
    ld hl,#0679
    ld de,signature12
    ld b,5
    call check12
    ld hl,#c000
    ld b,11
    call check12
    ld a,(saved12)
    ld (#4080),a
    ld a,(saved12+1)
    ld (#40b2),a
    ld hl,(saved12+2)
    ld (#41a0),hl
    ld a,(saved12+4)
    ld (#41a2),a
    jp #0679
check12:
    ld a,(de)
    cp (hl)
    jp nz,0
    inc hl
    inc de
    djnz check12
    ret
signature12:
    db #d3,#05,#c3,#00,#c0
    db #f3,#cd,#dc,#1c,#08,#3a,#80,#40,#31,#00,#80
tail12:
    assert $ <= #4fa0
