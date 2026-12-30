 ; TS-18v. AY VM accelerators. Match the fixed player loop, not the filename or audio.
 ; In each case only our Z80 code moves into the retired reader at 6800.
 ; Input bytes are never executed outside the existing virtual machine.
 ; Keep AV/Rob F preparation and all unrecognised programs unchanged.
 ; The first free VM page already held the decoder and CRC table
 ; at 8000..88xx. Code below and AF89..AFDB are dead after prepare.
 ; The selected routines execute in D0, never in the guest pages.
 ; VM addresses, opcode slots and ports are pinned by build.py.
 ; #56A4 sets the slice limit, not the frame period. A frame remains
 ; 69888 guest T. All writes here run on behalf of the main loop.
 ; Native code runs for at most a single slice before rejoining the VM.
 ORG #9000
try18t:
 ld hl,(#f8fe)
 ld de,#200d
 or a
 sbc hl,de
 jr nz,.ch
 ld bc,#f8c5
 ld iy,#3f
 call tag18t
 dd #21352136
 jp z,setThan
.ch:
 ld hl,(#f8a9)
 ld de,#28a7
 or a
 sbc hl,de
 jr nz,.arc
 ; Both engines share the instructions. Ignore the sync flag and audio.
 ld bc,#f8a9
 ld iy,#49
 call tag18t
 dd #ce0b531a
 jr nz,.arc
 ld bc,#fa3a
 ld iy,#38
 call tag18t
 dd #12d138ee
 jp z,setChase
.arc:
 ld hl,(#c90a)
 ld de,#200d
 or a
 sbc hl,de
 jr nz,.tdm
 ld bc,#c890
 ld iy,#ba
 call tag18t
 dd #b6fae64d
 jp z,setArc
.tdm:
 ld hl,(#fe47)
 ld de,#083e
 or a
 sbc hl,de
 jr nz,.boost
 ld bc,#fdf2
 ld iy,#20d
 call tag18t
 dd #f254cbaf
 jp z,setTdm
.boost:
 ld hl,(#f989)
 ld de,#0826
 or a
 sbc hl,de
 jp nz,tryWait
 ; Fingerprint just the loop. Normalise six step operands and three
 ; sample restart pointers in private scratch, never in the guest.
 ld hl,#f989
 ld de,#af89
 ld bc,#53
 ldir
 xor a
 ld (#af90),a
 ld (#af9a),a
 ld (#afa6),a
 ld (#afb0),a
 ld (#afbb),a
 ld (#afc5),a
 ld hl,0
 ld (#afce),hl
 ld (#afd3),hl
 ld (#afd8),hl
 ld bc,#af89
 ld iy,#53
 call tag18t
 dd #7ad5be45
 jp z,setBoost
 jp tryWait
tag18t:
 ; Compute standard CRC32 over a small, fixed, bounded code range.
 ; Match all four bytes against the identifier after the call.
 push iy
 ld l,#ff
 ld d,l
 ld e,l
 ld ixh,#ff
.loop:
 ld a,(bc)
 xor l
 ld l,a
 ld h,#84
 ld a,e
 xor (hl)
 ex af,af'
 inc h
 ld a,d
 xor (hl)
 ld e,a
 inc h
 ld a,ixh
 xor (hl)
 ld d,a
 inc h
 ld a,(hl)
 ld ixh,a
 ex af,af'
 ld l,a
 inc bc
 dec iy
 ld a,iyl
 or iyh
 jr nz,.loop
 pop iy
 ld c,l
 pop hl
 ld a,(hl)
 xor c
 ld b,a
 inc hl
 ld a,(hl)
 xor e
 and b
 ld b,a
 inc hl
 ld a,(hl)
 xor d
 and b
 ld b,a
 inc hl
 ld a,(hl)
 xor ixh
 and b
 inc hl
 inc a
 jp (hl)
 ; The VM fetches the first instruction, updates R and debits its cost.
 ; All fast paths rejoin 4715 with the exact next PC and a positive
 ; remaining budget. The ordinary interpreter handles the last fragment.
 ; (5D3A-1):IYH holds remaining T-1. Never step over its wrap.
 ; A=opcode and DE points past the opcode on entry. Z means a live VM.
 MACRO live18t addr,fallback
 ld a,d
 cp high addr
 jp nz,fallback
 ld a,e
 cp low addr
 jp nz,fallback
 ld a,(#44b1)
 cp #c0
 jp nz,fallback
 ld a,(#4715)
 cp #fd
 jp nz,fallback
 ENDM
 ; preserve tick residue and add M1 count to low 7 bits as in slot 13
 MACRO debit18t cycles,fetches
 ld a,iyl
 add a,fetches
 ld iyl,a
 ld a,iyh
 sub low (cycles)
 ld iyh,a
 ld a,(#5d3a)
 sbc a,high (cycles)
 ld (#5d3a),a
 ENDM
 ; Keep the normal preparation window untouched for earlier bindings.
 ; #12:1000..1FFF is unused by e5. Copy this part only for the two
 ; additional kernels, restoring the live page for the matcher.
extra18x:
 ld a,(#00cb)
 push af
 ld a,#12
 call #008e
 ld hl,#d000
 ld de,#b000
 ld bc,#1000
 ldir
 pop af
 rst #28
 ret
setThan:
 call extra18x
 ld hl,#8880
 ld (#56a4),hl
 ld hl,srcThan
 ld de,#6800
 ld bc,thanLimit-#6800
 ldir
 ld hl,thanBlock18x
 ld (#73c6),hl
 ld hl,thanRest18x
 ld (#7202),hl
 ld hl,pitch18x
 ld (#7107),hl
 ld hl,thanDec
 ld (#720e),hl
 ret
setChase:
 ld hl,#8880
 ld (#56a4),hl
 ld hl,srcChase
 ld de,#6800
 ld bc,chaseLimit-#6800
 ldir
 ld hl,chaseIdle
 ld (#733f),hl
 ld hl,chaseDrum
 ld (#7107),hl
 ld hl,chaseNoise
 ld (#7122),hl
 ret
srcChase:
 DISP #6800
chaseIdle:
 live18t #b8a8,#7f67
 ld a,(de)
 or a
 jp nz,#7f67
 ; The guest ISR changes this flag between calls. Skip only whole
 ; groups of 88 or eleven LD A,0 / AND A / JR Z while the flag is zero.
.more:
 ld a,(#5d3a)
 cp 9
 jr c,.fine
 debit18t 2024,8
 jr .more
.fine:
 cp 2
 jp c,#7f67
 debit18t 253,33
 jr .fine

chaseDrum:
 live18t #b8ce,#57c5
 ld a,(de)
 cp 3
 jr z,.ok
 cp 8
 jp nz,#57c5
.ok:
 ld a,(#5d3a)
 cp 4
 jp c,#57c5
 exx
 call chaseSafe
 jr c,.high
.skip:
 exx
 jp #57c5
.high:
 ; Eight RLC (HL) leave the byte as found. It is in the guest
 ; quadrant already mapped at 8000, not at the host stack address.
 push bc
 res 6,h
 ld c,(hl)
 set 6,h
 ld a,(#b8ce)
 ld b,a
.bit:
 rlc c
 ld a,#10
 jr c,.on
 xor a
 inc iyl
 inc iyl
 push af
 ld a,iyh
 sub 3
 ld iyh,a
 jr nc,.small
 ld a,(#5d3a)
 dec a
 ld (#5d3a),a
.small:
 pop af
 jr .emit
.on:
 push af
 pop af
 push af
 pop af
 push af
 pop af
 nop
 nop
.emit:
 out (#fe),a
 nop
 djnz .bit
 push af
 ld a,(#b8ce)
 cp 3
 jr nz,.eight
 ; The three-bit drum variant stores its rotated byte for later use.
 res 6,h
 ld (hl),c
 set 6,h
 debit18t 217,27
 jr .flags
.eight:
 debit18t 587,72
.flags:
 pop af
 rrc c
 rlc c
 pop bc
 ld b,0
 inc hl
 dec d
 jr z,.end
 ld a,(#b8a8)
 and a
 ex af,af'
 exx
 debit18t 44,6
 ld de,#b8e9
 ld a,(#b8a8)
 or a
 jp nz,#4715
 ld de,#b8cd
 ld a,(#5d3a)
 cp 4
 jp c,#4715
 debit18t 7,1
 exx
 call chaseSafe
 jp c,.high
.wrap:
 exx
 inc de
 jp #57c5
.end:
 ex af,af'
 exx
 debit18t 22,3
 ld de,#b8eb
 jp #4715

chaseSafe:
 ld a,h
 cp #f9
 jr c,.lo
 scf
 ret z
 cp #fa
 jr nz,.bad
 ld a,l
 cp #3a
 ret
.lo:
 cp #f8
 jr nz,.bad
 ld a,l
 cp #f2
 ccf
 ret
.bad:
 or a
 ret
chaseNoise:
 live18t #ba3e,#4a45
 exx
 ld a,e
 dec a
 cp 23
 jr c,.safe
 exx
 jp #4a45
.safe:
 exx
 ld a,(#5d3a)
 cp 3
 jp c,#4a45
 exx
 ; The two DJNZs in one pulse take a total of 24 iterations.
 ; Only FE bit 4 leaves this core. No guest port is forwarded.
 ld hl,#ba72
 inc (hl)
 inc (hl)
 inc (hl)
 ld b,(hl)
 inc hl
 ld a,(hl)
 sub #8d
 ld (hl),a
 add a,b
 inc hl
 rlca
 rrc (hl)
 add a,(hl)
 ld (hl),a
 set 6,h
 and #10
 jr z,.quiet
 ld a,24
 sub e
 ld b,a
.low:
 djnz .low
 ld a,#10
 out (#fe),a
 ld a,e
 ld b,a
.high:
 djnz .high
 xor a
 out (#fe),a
 dec d
 ex af,af'
 exx
 debit18t 494,51
 jr .next
.quiet:
 dec d
 ex af,af'
 exx
 debit18t 145,19
.next:
 exx
 ld a,d
 exx
 or a
 ld de,#ba3d
 jp nz,#4715
 ; The untaken JR is five ticks shorter.
 ld de,#ba67
 ld a,iyh
 add a,5
 ld iyh,a
 jp nc,#4715
 ld hl,#5d3a
 inc (hl)
 jp #4715
chaseLimit:
 ASSERT $<=#6c70
 ENT

setArc:
 ld hl,#8880
 ld (#56a4),hl
 ld hl,srcArc
 ld de,#6800
 ld bc,arcLimit-#6800
 ldir
 ld hl,arcBurst
 ld (#73e7),hl
 ld hl,arcDec
 ld (#720e),hl
 ret
srcArc:
 DISP #6800
arcBurst:
 ; LD A,R has just executed. Resume the stock VM before a slice edge.
 live18t #88b1,#7fa1
 ld a,(de)
 and #80
 jp nz,#7fa1
 ld a,(#5d3a)
 cp 2
 jp c,#7fa1
 exx
 ex af,af'
 push hl
 ld hl,#88b1
.repeat:
 and (hl)
 push af
 and #10
 out (#fe),a
 pop af
 ex af,af'
 djnz .next
 pop hl
 exx
 debit18t 19,2
 ld de,#88b6
 jp #4715
.next:
 debit18t 40,5
 cp 2
 jr nc,.more
 ld a,iyh
 cp 40
 jr nc,.more
 ; Leave the last LD A,R and AND to the VM.
 pop hl
 exx
 ld a,iyh
 add a,16
 ld iyh,a
 ld a,iyl
 sub 3
 ld iyl,a
 ld de,#88ae
 jp #4715
.more:
 ld a,iyl
 dec a
 jr .repeat
arcDec:
 live18t #890b,#7b5a
 ld a,(#5d3a)
 cp 2
 jp c,#7b5a
 ; The mix mask, XOR values and counters are live, not constants.
 ld a,(#8919)
 ld (.mix+1),a
 ; DEC C is precharged. Count complete pulses through JR NZ.
 dec iyl
 ld a,iyh
 add a,4
 ld iyh,a
 jr nc,.go
 ld hl,#5d3a
 inc (hl)
.go:
 exx
 ex af,af'
.loop:
 dec c
 jr nz,.d
 ex af,af'
 ld a,(#8910)
 ld c,a
 debit18t 9,2
 ld a,(#890e)
 ld e,a
 ex af,af'
 xor e
.d:
 dec d
 jr nz,.bits
 ex af,af'
 ld a,(#8917)
 ld d,a
 debit18t 9,2
 ld a,(#8915)
 ld e,a
 ex af,af'
 xor e
.bits:
.mix:
 and 3
 jr z,.send
 cp 3
 ld a,#10
 jr nz,.one
 ld a,#18
 ex af,af'
 debit18t 2,1
 ex af,af'
.one:
 ex af,af'
 debit18t 21,3
 ex af,af'
.send:
 ld e,a
 and #10
 out (#fe),a
 dec hl
 ld a,h
 or l
 ld a,e
 jr z,.end
 ex af,af'
 debit18t 96,13
 cp 2
 jr c,.out
 ex af,af'
 jp .loop
.out:
 exx
 ld de,#890a
 jp #4715
.end:
 ex af,af'
 exx
 debit18t 91,13
 ld de,#892d
 jp #4715
arcLimit:
 ASSERT $<=#6c70
 ENT
setTdm:
 ld hl,#8880
 ld (#56a4),hl
 ld hl,srcTdm
 ld de,#6800
 ld bc,tdmEnd-#6800
 ldir
 ld hl,tdmStart
 ld (#733f),hl
 ret
srcTdm:
 DISP #6800
 ; Three DAC streams. Preserve 8,10,9 order and the three live masks.
 ; Charge a full 303 T plus the page carries and voice endings. Only
 ; the two data windows change, the main stack remains in D0.
tdmStart:
 live18t #be48,#7f67
 ld a,(#5d3a)
 cp 3
 jp c,#7f67
 exx
 ld a,b
 cp #ff
 jr nz,.skip
 ld a,c
 cp #fd
 jr z,.go
.skip:
 exx
 jp #7f67
.go:
 exx
 ld a,(#4513)
 cp #ff
 jp nz,#7f67
 ld a,(#470b)
 or a
 jp nz,#7f67
 ; Recheck all instructions of the three voices, allowing only live
 ; phase and mask operands. A modified program stays in the VM.
 push de
 ld de,#be47
 ld hl,.pattern
 ; Each segment skips exactly one operand until the last jump.
 ld b,6
 call .check
 jr nz,.miss
 ld b,5
 call .check
 jr nz,.miss
 ld b,3
 call .check
 jr nz,.miss
 ld b,22
 call .check
 jr nz,.miss
 ld b,5
 call .check
 jr nz,.miss
 ld b,3
 call .check
 jr nz,.miss
 ld b,23
 call .check
 jr nz,.miss
 ld b,5
 call .check
 jr nz,.miss
 ld b,3
 call .check
 jr nz,.miss
 ld b,20
 call .check
 jr nz,.miss
 pop de
 jp .validated
.miss:
 pop de
 jp #7f67
.check:
 ld a,(de)
 cp (hl)
 ret nz
 inc hl
 inc de
 djnz .check
 inc hl
 inc de
 ret
.pattern:

 db #3e,8,#ed,#79,#7e,#e6,#ff,#f6,#80,#d3,#fd,#3e,#ff,#83,#5f,#3e
 db #ff,#8d,#6f,#d2,#67,#fe,#24,#fd,#25,#c2,#67,#fe,#af,#32,#4d,#fe
 db #3e,10,#ed,#79,#d9,#0a,#e6,#ff,#f6,#80,#d3,#fd,#3e,#ff,#83,#5f
 db #3e,#ff,#89,#4f,#d2,#88,#fe,4,#dd,#25,#c2,#88,#fe,#af,#32,#6e
 db #fe,#d9,#3e,9,#ed,#79,#d9,#7e,#e6,#ff,#f6,#80,#d3,#fd,#3e,#ff
 db #82,#57,#3e,#ff,#8d,#6f,#d2,#aa,#fe,#24,#dd,#2d,#c2,#aa,#fe,#af
 db #32,#90,#fe,#d9,#15,#c2,#47,#fe
 ASSERT $-.pattern==#68
.validated:
 ld a,(#00cb)
 push af
 ld a,(#780a)
 rst #20
 ld a,(#780b)
 rst #28
 ; Snapshot the six steps and three masks. A voice ending clears
 ; its live guest mask and the cached copy. The high read on 10
 ; uses the same mask and is gated by the zero test.
 ld a,(#fe53)
 ld (tdmMixer8.step53+1),a
 ld a,(#fe57)
 ld (tdmMixer8.step57+1),a
 ld a,(#fe4d)
 and #0f
 ld (tdmMixer8.mask+1),a
 ld a,(#fe74)
 ld (tdmMixer10.step74+1),a
 ld a,(#fe78)
 ld (tdmMixer10.step78+1),a
 ld a,(#fe6e)
 and #0f
 ld (tdmMixer10.mask+1),a
 ld (tdmMixer10.high+1),a
 ld a,(#fe96)
 ld (tdmMixer9.step96+1),a
 ld a,(#fe9a)
 ld (tdmMixer9.step9a+1),a
 ld a,(#fe90)
 and #0f
 ld (tdmMixer9.mask+1),a
 ld a,(#7808)
 ld (tdmBase+1),a
 ld a,(#780b)
 ld (tdmTop+1),a
 ld a,1
 ld (#70f6),a
 ld bc,(#53b1)
 ld de,(#53b3)
 ld hl,(#53b5)
 exx
 ld a,9
 ld (#456c),a
 dec iyl
 ld a,iyh
 add a,7
 ld iyh,a
 jr nc,tdmLoop
 ld a,(#5d3a)
 inc a
 ld (#5d3a),a
tdmLoop:
tdmMixer8:
 ld a,8
 out (c),b
 out (c),a
.mask:
 ld a,0
 or a
 jr z,.zero
 bit 7,h
 jr z,.low
 and (hl)
 jr .masked
.low:
 call tdmLowHL
.masked:
.zero:
 or #80
 ld (#4576),a
 ld b,#bf
 out (c),a
 ld b,#ff
 nop
 ld a,e
.step53:
 add a,0
 ld e,a
 ld a,l
.step57:
 adc a,0
 ld l,a
 jr nc,.done
 inc h
 push af
 call tdmSelectY
 debit18t 22,4
 pop af
 dec ixh
 jr nz,.done
 xor a
 ld (#fe4d),a
 ld (.mask+1),a
 push af
 debit18t 17,2
 pop af
.done:
tdmMixer10:
 ld a,10
 out (c),b
 out (c),a
 exx
.mask:
 ld a,0
 or a
 jr z,.zero
 bit 7,b
 jr z,.low
 ld a,(bc)
.high:
 and 0
 jr .masked
.low:
 call tdmLowBC
.masked:
.zero:
 or #80
 ld (#4578),a
 exx
 ld b,#bf
 out (c),a
 ld b,#ff
 nop
 exx
 ld a,e
.step74:
 add a,0
 ld e,a
 ld a,c
.step78:
 adc a,0
 ld c,a
 jr nc,.done
 inc b
 push af
 call tdmSelectX
 debit18t 22,4
 pop af
 dec ixh
 jr nz,.done
 xor a
 ld (#fe6e),a
 ld (.mask+1),a
 push af
 debit18t 17,2
 pop af
.done:
 exx
tdmMixer9:
 ld a,9
 out (c),b
 out (c),a
 exx
.mask:
 ld a,0
 or a
 jr z,.zero
 bit 7,h
 jr z,.low
 and (hl)
 jr .masked
.low:
 call tdmLowHL
.masked:
.zero:
 or #80
 ld (#4577),a
 exx
 ld b,#bf
 out (c),a
 ld b,#ff
 nop
 exx
 ld a,d
.step96:
 add a,0
 ld d,a
 ld a,l
.step9a:
 adc a,0
 ld l,a
 jr nc,.done
 inc h
 push af
 call tdmSelectX
 debit18t 22,4
 pop af
 dec ixl
 jr nz,.done
 xor a
 ld (#fe90),a
 ld (.mask+1),a
 push af
 debit18t 17,2
 pop af
.done:
 exx
 dec d
 jr z,.last
 ex af,af'
 debit18t 303,48
 cp 3
 jp nc,tdmLoop
 cp 2
 jr c,.exit
 ld a,iyh
 cp 164
 jp nc,tdmLoop
.exit:
 ld a,#47
 jr .leave
.last:
 ex af,af'
 debit18t 303,48
 ld a,#af
.leave:
 exx
 ld (#53b1),bc
 ld (#53b3),de
 ld (#53b5),hl
 ld e,a
 ld d,#be
 pop af
 rst #28
 ld a,(#780b)
 rst #20
 jp #4715
tdmSelectY:
 ld a,#fd
 jr tdmSelect
tdmSelectX:
 ld a,#dd
tdmSelect:
 push hl
 ld hl,#53c5
 ld (hl),#7f
 ld hl,#476a
 cp (hl)
 jr z,.same
 ld (hl),a
 ld hl,(#53b9)
 ld (#53b9),ix
 push hl
 pop ix
.same:
 pop hl
 ret
tdmLowBC:
 push hl
 ld h,b
 ld l,c
 jr tdmLow
tdmLowHL:
 push hl
tdmLow:
 push bc
 push af
 ld a,h
 rlca
 rlca
 and 1
tdmBase:
 add a,0
 ld bc,#13af
 out (c),a
 set 7,h
 set 6,h
 ld l,(hl)
tdmTop:
 ld a,0
 out (c),a
 pop af
 and l
 pop bc
 pop hl
 ret
tdmEnd:
 ASSERT $<=#6c70
 ENT

setBoost:
 ; Bind the extended template only when BOTH display signatures pass.
 ld bc,#cbe7
 ld iy,#58
 call tag18t
 dd #6cd3ef5f
 jr nz,.plain
 ld bc,#d61c
 ld iy,#2d
 call tag18t
 dd #5a03b441
 jr nz,.plain
 ld hl,flyRow18x
 ld (#7107),hl
 ld hl,flyConst18w
 ld (#733f),hl
 ld hl,flyColour18w
 ld (#7202),hl
 ld hl,srcFly18w
 ld de,#6609
 ld bc,flyEnd18w-#6609
 ldir
 ld hl,srcBoost
 ld bc,boostEnd-#6800
 jr .install
.plain:
 ld hl,steady18w.srcBoost
 ld bc,steady18w.boostEnd-#6800
.install:
 ld de,#6800
 ldir
 ld hl,boostStart
 ld (#7327),hl
 ld hl,#8880
 ld (#56a4),hl
 ret
 ; Keep the 18v inner loop on non-display players. The display variant
 ; moves rare branches out of line and materializes the final selector
 ; at the batch boundary. Hardware OUTs and guest timing are identical.
 MACRO boostImage18w displayLoop
srcBoost:
 DISP #6800
 ; #5D3A stores the biased slice high byte. Undo the first fetch,
 ; divide remaining T by 290 and keep the remainder in the VM.
 ; IX is private to the host only for this batch. The guest index
 ; stays on the host stack. An FF restart subtracts four M1 below.
boostStart:
 live18t #b98a,#7f51
 ld a,(#5d3a)
 cp 3
 jp c,#7f51
 exx
 ld a,c
 cp #fd
 jp nz,boostSkip
 ld a,b
 IF displayLoop
 cp #ff
 ELSE
 inc a
 ENDIF
 jp nz,boostSkip
 exx
 ld a,(#4513)
 IF displayLoop
 cp #ff
 ELSE
 inc a
 ENDIF
 jp nz,#7f51
 ld a,(#4521)
 cp #c3
 jp nz,#7f51
 ld a,(#0e10)
 cp #fe
 jp z,#7f51
 ld a,(#470b)
 or a
 jp nz,#7f51
 ; Check all immutable opcodes in RAM. The six strides and the
 ; three restart addresses are read fresh below, never hard-coded.
 push de
 ld de,#b989
 ld hl,.pattern
 ld b,#53
.check:
 IF !displayLoop
 ld a,(hl)
 inc a
 jr z,.skip
 ENDIF
 ld a,(de)
 cp (hl)
 IF displayLoop
 jr z,.skip
 ld a,(hl)
 inc a
 ENDIF
 jr nz,.miss
.skip:
 ; E runs #89..#DB, L addresses only the 83-byte template.
 ; Preserve the complete byte check and all wildcard positions.
 IF displayLoop
 inc l
 inc e
 ELSE
 inc hl
 inc de
 ENDIF
 djnz .check
 pop de
 jr .matched
.miss:
 pop de
 jp #7f51
.pattern:
 db #26,8,#ed,#61,#d9,#7c,#c6,#ff,#67,#1a,#d3,#fd,#3c,#28,#35
 db #7b,#ce,#ff,#5f,#8a,#93,#57,#d9,#24,#ed,#61,#d9,#7d,#c6,#ff
 db #6f,#0a,#d3,#fd,#3c,#28,#24,#79,#ce,#ff,#4f,#88,#91,#47,#d9
 db #24,#ed,#61,#7d,#c6,#ff,#6f,#1a,#d3,#fd,#3c,#28,#14,#7b,#ce
 db #ff,#5f,#8a,#93,#57,#c3,#89,#f9,#11,#ff,#ff,#18,#cd,#01,#ff
 db #ff,#18,#de,#11,#ff,#ff,#18,#ee
 ASSERT $-.pattern==#53
 ASSERT (.pattern & 255)+#53<=256
.matched:
 ld a,(#00cb)
 push af
 ld a,(#780a)
 rst #20
 ld a,(#780b)
 rst #28
 push ix
 ld a,(#f990)
 ld (boost_f990+1),a
 ld a,(#f99a)
 ld (boost_f99a+1),a
 ld a,(#f9a6)
 ld (boost_f9a6+1),a
 ld a,(#f9b0)
 ld (boost_f9b0+1),a
 ld a,(#f9bb)
 ld (boost_f9bb+1),a
 ld a,(#f9c5)
 ld (boost_f9c5+1),a
 ld hl,(#f9ce)
 ld (restartD+1),hl
 ld hl,(#f9d3)
 ld (restartB+1),hl
 ld hl,(#f9d8)
 ld (restartY+1),hl
 ld a,(#7808)
 ld (boostBase+1),a
 ld a,(#780b)
 ld (boostTop+1),a
 ld a,(#5d3a)
 dec a
 ld h,a
 ld a,iyh
 ld l,a
 ld bc,7
 add hl,bc
 xor a
 ld bc,-2320
.oct:
 add hl,bc
 jr nc,.tail
 add a,8
 jr .oct
.tail:
 ld bc,2320
 add hl,bc
 ld bc,-290
.one:
 add hl,bc
 jr nc,.rest
 inc a
 jr .one
.rest:
 ld bc,290
 add hl,bc
 ld ixl,a
 ld b,a
 ld a,l
 ld iyh,a
 ld a,b
 add a,a
 add a,b
 add a,a
 add a,a
 add a,b
 add a,a
 add a,a
 add a,b
 dec a
 add a,iyl
 ld iyl,a
 inc h
 ld a,h
 ld (#5d3a),a
 ld a,1
 ld (#70f6),a
 ld ixh,0
 ; A whole batch may use a shared Q1 mapping only if every cursor
 ; and its restart remains inside its window. At most 128 advances
 ; of at most 3 bytes, with a 512-byte margin for each pointer.
 ld a,ixl
 cp 129
 jr nc,.all
 ld a,(#f99a)
 ld b,a
 ld a,(#f9b0)
 or b
 ld b,a
 ld a,(#f9c5)
 or b
 cp 3
 jr nc,.all
 ld a,(#53b4)
 call .low
 jr nc,.all
 ld a,(#53b2)
 call .low
 jr nc,.all
 ld a,(#f9cf)
 call .low
 jr nc,.all
 ld a,(#f9d4)
 call .low
 jr nc,.all
 ld a,(#f9d9)
 call .mid
 jr nc,.all
 exx
 ld a,d
 exx
 call .mid
 jr nc,.all
 ld hl,restartD+2
 set 7,(hl)
 ld hl,restartB+2
 set 7,(hl)
 ld a,(#7809)
 rst #28
 inc ixh
.all:
 ld bc,(#53b1)
 ld de,(#53b3)
 ld hl,(#53b5)
 ld a,ixh
 or a
 jr z,.enter
 set 7,b
 set 7,d
.enter:
 exx
 jr boostLoop
.low:
 sub #40
 cp #3e
 ret
.mid:
 sub #80
 cp #3e
 ret
boostSkip:
 exx
 jp #7f51
 IF displayLoop
mapped18v0:
 call boostLowDE
 jr read18v0
ctrl18v0:
 inc a
 jr nz,inc18v0
 call boostReload
restartD:
 ld de,0
 jr advance18v0
mapped18v1:
 call boostLowBC
 jr read18v1
ctrl18v1:
 inc a
 jr nz,inc18v1
 call boostReload
restartB:
 ld bc,0
 jr advance18v1
 ENDIF
boostLoop:
 IF !displayLoop
 ld h,8
 ENDIF
 exx
sample18v0:
 ld a,h
boost_f990:
 add a,0
 ld h,a
 bit 7,d
 jr z,mapped18v0
 ld a,(de)
read18v0:
 bit 7,a
 jr z,inc18v0
 bit 6,a
 jr nz,ctrl18v0
 exx
 IF displayLoop
 ld h,8
 ENDIF
 ld (#4576),a
 out (c),b
 out (c),h
 ld b,#bf
 out (c),a
 ld b,#ff
 exx
inc18v0:
 ld a,e
boost_f99a:
 adc a,0
 ld e,a
 adc a,d
 sub e
 ld d,a
 IF !displayLoop
 jr advance18v0
mapped18v0:
 call boostLowDE
 jr read18v0
ctrl18v0:
 inc a
 jr nz,inc18v0
 call boostReload
restartD:
 ld de,0
 ENDIF
advance18v0:
 IF !displayLoop
 exx
 inc h
 exx
 ENDIF
sample18v1:
 ld a,l
boost_f9a6:
 add a,0
 ld l,a
 bit 7,b
 jr z,mapped18v1
 ld a,(bc)
read18v1:
 bit 7,a
 jr z,inc18v1
 bit 6,a
 jr nz,ctrl18v1
 exx
 IF displayLoop
 ld h,9
 ENDIF
 ld (#4577),a
 out (c),b
 out (c),h
 ld b,#bf
 out (c),a
 ld b,#ff
 exx
inc18v1:
 ld a,c
boost_f9b0:
 adc a,0
 ld c,a
 adc a,b
 sub c
 ld b,a
 IF !displayLoop
 jr advance18v1
mapped18v1:
 call boostLowBC
 jr read18v1
ctrl18v1:
 inc a
 jr nz,inc18v1
 call boostReload
restartB:
 ld bc,0
 ENDIF
advance18v1:
 exx
 IF displayLoop
 ld h,10
 ELSE
 inc h
 ld a,h
 ld (#456c),a
 ENDIF
sample18v2:
 ld a,l
boost_f9bb:
 add a,0
 ld l,a
 bit 7,d
 jr z,mapped18v2
 ld a,(de)
read18v2:
 bit 7,a
 jr z,inc18v2
 bit 6,a
 jr nz,ctrl18v2
 ld (#4578),a
 out (c),b
 out (c),h
 ld b,#bf
 out (c),a
 ld b,#ff
inc18v2:
 ld a,e
boost_f9c5:
 adc a,0
 ld e,a
 adc a,d
 sub e
 ld d,a
 IF !displayLoop
 jr advance18v2
mapped18v2:
 call boostLowDE
 jr read18v2
ctrl18v2:
 inc a
 jr z,.reload
 dec a
 ld (#456c),a
 jr inc18v2
.reload:
 ex af,af'
 call boostReload
 ex af,af'
restartY:
 ld de,0
 ENDIF
advance18v2:
 ex af,af'
 dec ixl
 jp nz,boostLoop
boostDone:
 IF displayLoop
 ld a,h
 ld (#456c),a
 ld h,10
 ENDIF
 exx
 ld a,ixh
 or a
 jr z,.save
 res 7,b
 res 7,d
.save:
 pop ix
 ld (#53b1),bc
 ld (#53b3),de
 ld (#53b5),hl
 pop af
 rst #28
 ld a,(#780b)
 rst #20
 ld de,#b989
 jp #4715
 IF displayLoop
mapped18v2:
 call boostLowDE
 jr read18v2
ctrl18v2:
 inc a
 jr z,.reload
 dec a
 ld h,a
 jr inc18v2
.reload:
 ex af,af'
 call boostReload
 ex af,af'
restartY:
 ld de,0
 jr advance18v2
 ENDIF
boostLowDE:
 push hl
 ld h,d
 ld l,e
 jr boostMap
boostLowBC:
 push hl
 ld h,b
 ld l,c
boostMap:
 ; Quadrants 0,1 are data only. Restore window 3 before returning,
 ; including the TS page previously selected by the outer routine.
 push bc
 ex af,af'
 ld a,h
 rlca
 rlca
 and 1
boostBase:
 add a,0
 ld bc,#13af
 out (c),a
 set 7,h
 set 6,h
 ld l,(hl)
boostTop:
 ld a,0
 out (c),a
 ex af,af'
 ld a,l
 pop bc
 pop hl
 ret
 IF displayLoop
 ; Firefly. Only two fully checked display loops. A POP reads guest
 ; data through Q3, never through the physical Z80 stack.
draw18v:
 call flyCheck18w
 jp nz,#57c5
 ld a,(#5d3a)
 cp 10
 jp c,#57c5
 ld hl,#8be8
 or a
 sbc hl,de
 jp nz,sprite18v
 ld hl,(#53b7)
 ld bc,#cfa9
 or a
 sbc hl,bc
 jp nz,#57c5
 push de
 ld hl,.rowPattern
 ld b,2
 call equal18v
 jr nz,.fail
 ld c,13
.repeat:
 ld hl,.rowPattern+2
 ld b,6
 call equal18v
 jr nz,.fail
 dec c
 jr nz,.repeat
 ld b,7
 call equal18v
 jr nz,.fail
 ld hl,.table
 ld de,#8fa9
 ld b,10
 call equal18v
.fail:
 pop de
 jp nz,#57c5
 ld hl,#5a08
 call #44c0
 ld d,5
.row:
 ld b,14
.col:
 ld a,(hl)
 inc a
 and 7
 ld (hl),a
 inc l
 djnz .col
 dec d
 jr z,.end
 ld a,l
 add a,18
 ld l,a
 jr .row
.end:
 and 7
 ex af,af'
 exx
 ld b,0
 ld hl,#5a95
 exx
 ld hl,#cfb3
 ld (#53b7),hl
 debit18t 2120,99
 ld de,#8c3f
 jp #4715
.table:
 dw #5a08,#5a28,#5a48,#5a68,#5a88
.rowPattern:
 db 5,#e1
 db #7e,#3c,#e6,7,#77,#2c
 db #7e,#3c,#e6,7,#77,#10,#aa
equal18v:
 ld a,(de)
 cp (hl)
 ret nz
 inc de
 inc hl
 djnz equal18v
 ret
sprite18v:
 ld hl,#961d
 or a
 sbc hl,de
 jp nz,#57c5
 ld hl,(#53b7)
 ld a,h
 sub #c0
 cp #3f
 jp nc,#57c5
 push de
 ld hl,.code
 ld b,44
 call equal18v
 pop de
 jp nz,#57c5
 ld hl,#50ac
 call #44c0
 ex de,hl
 ld hl,(#53b7)
 res 6,h
 ld b,8
.line:
 push bc
 ld bc,6
 ldir
 pop bc
 ld e,#ac
 inc d
 djnz .line
 set 6,h
 ld (#53b7),hl
 res 6,h
 dec hl
 ld d,(hl)
 dec hl
 ld e,(hl)
 push de
 exx
 pop de
 ld bc,#00ac
 ld hl,#50cc
 exx
 ld a,#58
 sub 8
 ex af,af'
 debit18t 1349,224
 ld de,#9649
 jp #4715
.code:
 db 8,#21,#ac,#50,#4d,#d1,#7b,#77,#2c,#7a,#77,#2c
 db #d1,#7b,#77,#2c,#7a,#77,#2c,#d1,#7b,#77,#2c,#7a,#77,#69
 db #24,#7c,#e6,7,#20,10,#7d,#c6,#20,#6f,#38,4,#7c,#d6,8,#67,#10,#d8
 ELSE
 ; Keep the same retired reader span as 18v in the other variant.
 ds #6c3f-$,0
 ENDIF
boostReload:
 ; Only the third voice needs the INC flags after the reload.
 ld a,#ff
 ld (#0e10),a
 ld a,iyl
 sub 4
 ld iyl,a
 ret
 IF displayLoop
flyFlags18w:
 ex af,af'
 ld a,1
 dec a
 ex af,af'
 ret
flyCheck18w:
 ld a,(#44b1)
 cp #c0
 ret nz
 ld a,(#4715)
 cp #fd
 ret nz
 ld a,(#470b)
 or a
 ret
flyEqual18w:
 push de
 call equal18v
 pop de
 ret
flyDebit18w:
 add a,iyl
 ld iyl,a
 ld a,iyh
 sub c
 ld iyh,a
 ld a,(#5d3a)
 sbc a,b
 ld (#5d3a),a
 jp #4715
 ENDIF
boostEnd:
 ASSERT $<=#6c70
 ENT
 ENDM
 boostImage18w 1
 MODULE steady18w
 boostImage18w 0
 ENDMODULE

 ; Common instruction-only waits. Verify both the loaded code and the
 ; live instructions before collapsing any loop without guest I/O.
tryWait:
 ld bc,#fc80
 ld iy,#14
 call tag18t
 dd #d9c5b024
 jp z,setBox
 ld bc,#c254
 ld iy,7
 call tag18t
 dd #701794db
 ld de,#8255
 ld a,#c0
 jp z,setShort6
 ld bc,#c259
 ld iy,7
 call tag18t
 dd #3ddf35d0
 ld de,#825a
 ld a,#c0
 jp z,setShort4
 ld bc,#de30
 ld iy,5
 call tag18t
 dd #6f109c51
 jp z,setFlag
 ld a,(#780a)
 rst #28
 ld bc,#ee4f
 ld iy,7
 call tag18t
 dd #701794db
 ld de,#ae50
 ld a,#80
 jp z,setShort6
 ld bc,#c943
 ld iy,6
 call tag18t
 dd #173c825c
 jp z,setWide
 ld a,(#7809)
 rst #28
 ld bc,#cfd8
 ld iy,5
 call tag18t
 dd #77489d6e
 jp z,setDjnz
 ld a,(#780a)
 rst #28
 call extra18x
 jp testTim18x
setShort6:
 call copyWait
 ld hl,srcRB
 ld a,d
 cp #ae
 call z,bindBurst
 ld hl,wait6
 jr bindShort
setShort4:
 call copyWait
 ld hl,srcKD
 call bindBurst
 ld hl,waitK
bindShort:
 ld (#730f),hl
 ret
setWide:
 ld de,#8944
 ld a,#80
 call copyWait
 ld hl,waitWide
 ld (#722c),hl
 ret
setDjnz:
 ld de,#8fd9
 ld a,#40
 call copyWait
 ld hl,wait256
 ld (#7211),hl
 ret
setBox:
 ld de,#bc88
 ld a,#c0
 call copyWait
 ld hl,srcBX
 call bindBurst
 ld hl,waitBox
 ld (#7107),hl
 ret
setFlag:
 ld de,#9e31
 ld a,#c0
 call copyWait
 ld hl,waitFlag
 ld (#733f),hl
 ld hl,waitBc
 ld (#730c),hl
 ret
copyWait:
 push af
 push de
 ld hl,srcWait
 ld de,#6800
 ld bc,waitEnd-#6800
 ldir
 pop de
 ld (waitAddr+1),de
 pop af
 ld (waitTag+1),a
 ret
srcWait:
 DISP #6800
checkWait:
 ld a,(#4715)
 cp #fd
 ret nz
 ld a,(#44b1)
waitTag:
 cp 0
 ret nz
waitAddr:
 ld hl,0
 or a
 sbc hl,de
 ret nz
 ld hl,#8880
 ld (#56a4),hl
 ret
waitBox:
 call checkWait
 jp nz,#57c5
 ld hl,(#bc88)
 ld bc,#0032
 or a
 sbc hl,bc
 jp nz,#57c5
 ld hl,(#bc8a)
 ld bc,#fd10
 or a
 sbc hl,bc
 jp nz,#57c5
 ld hl,(#bc8c)
 ld bc,#203c
 or a
 sbc hl,bc
 jp nz,#57c5
 ld a,(#bc8e)
 cp #f8
 jp nz,#57c5
 ld a,(#5d3a)
 cp 5
 jp c,boxPartial18x
.loop:
 exx
 ld b,0
 ex af,af'
 inc a
 jr z,.last
 ex af,af'
 exx
 ; 50 x NOP / DJNZ, INC A / JR NZ, next LD B,50.
 debit18t 868,103
 cp 5
 jp nc,.loop
 jp boxPartial18x
.last:
 ex af,af'
 exx
 debit18t 856,102
 ld de,#bc8f
 jp #4715
waitFlag:
 call checkWait
 jp nz,#7f67
 ld hl,(#9e31)
 ld bc,#b700
 or a
 sbc hl,bc
 jp nz,#7f67
 ld hl,(#9e33)
 ld bc,#fb28
 or a
 sbc hl,bc
 jp nz,#7f67
.loop:
 ld a,(#5d3a)
 cp 2
 jp c,#7f67
 debit18t 253,33
 jp .loop
waitBc:
 live18t #9e44,#7b4a
 ld hl,(#9e44)
 ld bc,#b178
 or a
 sbc hl,bc
 jp nz,#7b4a
 ld hl,(#9e46)
 ld bc,#fb20
 or a
 sbc hl,bc
 jp nz,#7b4a
.loop:
 ld a,(#5d3a)
 cp 3
 jp c,#7b4a
 exx
 ld a,b
 or a
 jr nz,.sub
 ld a,c
 cp 17
 jr c,.out
.sub:
 ld a,c
 sub 16
 ld c,a
 jr nc,.high
 dec b
.high:
 ex af,af'
 ld a,b
 or c
 ex af,af'
 exx
 debit18t 416,64
 jr .loop
.out:
 exx
 jp #7b4a
waitWide:
 call checkWait
 jp nz,#7bda
 ld hl,(#8944)
 ld bc,#b57c
 or a
 sbc hl,bc
 jp nz,#7bda
 ld hl,(#8946)
 ld bc,#43c2
 or a
 sbc hl,bc
 jp nz,#7bda
 ld a,(#8948)
 cp #89
 jp nz,#7bda
.loop:
 ld a,(#5d3a)
 cp 3
 jp c,#7bda
 exx
 ld a,h
 or a
 jr nz,.sub
 ld a,l
 cp 17
 jr c,.out
.sub:
 ld a,l
 sub 16
 ld l,a
 jr nc,.high
 dec h
.high:
 ex af,af'
 ld a,h
 or l
 ex af,af'
 exx
 debit18t 384,64
 jr .loop
.out:
 exx
 jp #7bda
wait256:
 call checkWait
 jp nz,#49a5
 ld a,(de)
 cp #fe
 jp nz,#49a5
 ld a,(#5d3a)
 cp 14
 jr c,.loop
 exx
 ld a,b
 exx
 or a
 jr nz,.loop
 debit18t 3315,255
 inc de
 jp #4715
.loop:
 ld a,(#5d3a)
 cp 2
 jp c,#49a5
 exx
 ld a,b
 dec a
 cp 16
 jr c,.few
 sub 15
 ld b,a
 exx
 debit18t 208,16
 jr .loop
.few:
 ; A = B-1. Retire the last 1..16 DJNZ including the short last one.
 ld b,0
 exx
 ld c,a
 ld b,0
 ld a,iyl
 add a,c
 ld iyl,a
 ld l,c
 ld h,b
 add hl,hl
 add hl,bc
 add hl,hl
 add hl,hl
 add hl,bc
 ld a,iyh
 sub l
 ld iyh,a
 jr nc,.done
 ld hl,#5d3a
 dec (hl)
.done:
 inc de
 jp #4715
 ; LD C,n / DEC C / JR NZ / DJNZ. Leave the last pass and its
 ; untaken branch to the VM. Carry survives LD and all decrements.
 MACRO waitShort num,clocks,fetches
 call checkWait
 jp nz,#7f2d
 ld h,d
 ld l,e
 ld a,(hl)
 cp num
 jp nz,#7f2d
 inc hl
 ld a,(hl)
 cp #0d
 jp nz,#7f2d
 inc hl
 ld a,(hl)
 cp #20
 jp nz,#7f2d
 inc hl
 ld a,(hl)
 cp #fd
 jp nz,#7f2d
 inc hl
 ld a,(hl)
 cp #10
 jp nz,#7f2d
 inc hl
 ld a,(hl)
 cp #f9
 jp nz,#7f2d
.loop:
 ld a,(#5d3a)
 cp 8
 jr c,.few
 exx
 ld a,b
 dec a
 cp 16
 jr c,.small
 sub 15
 ld b,a
 ld c,1
 ex af,af'
 dec c
 ex af,af'
 exx
 debit18t clocks*16,fetches*16
 jr .loop
.small:
 exx
.few:
 ld a,(#5d3a)
 cp 2
 jp c,#7f2d
 exx
 ld a,b
 dec a
 jr z,.out
 ld b,a
 ld c,1
 ex af,af'
 dec c
 ex af,af'
 exx
 debit18t clocks,fetches
 jr .loop
.out:
 exx
 jp #7f2d
 ENDM
wait6:
 waitShort 6,111,14
waitK:
 ld a,(de)
 cp 5
 jp z,wait5
 cp 6
 jp z,wait6
wait4:
 waitShort 4,79,10
wait5:
 waitShort 5,95,12
 ; Complete only whole NOP / DJNZ pairs at the end of a slice.
 ; For the 12 T last pair, finish on the INC or use original dispatch.
boxPartial18x:
 ld a,(#5d3a)
 dec a
 ld h,a
 ld a,iyh
 ld l,a
 ld de,#bc89
 ld bc,17
 exx
 ld b,50
 exx
 ld a,iyl
.partial:
 or a
 sbc hl,bc
 jr c,.low
 add a,2
 exx
 djnz .next
 exx
 ld bc,5
 add hl,bc
 ld de,#bc8c
 jr .done
.next:
 exx
 jr .partial
.low:
 add hl,bc
.done:
 ld iyl,a
 ld a,h
 inc a
 ld (#5d3a),a
 ld a,l
 ld iyh,a
 jp #4715
waitEnd:
 ASSERT $<=#6c70
 ENT
 ; Three common register output loops. Recheck both the caller and the
 ; subroutine on entry. Only the fixed table, original stack quadrant
 ; and first register qualify. Other or modified programs run as usual.
 ; Overlays only the helpers for unrelated waits, never the active one.
bindBurst:
 push de
 ld de,waitFlag
 ld bc,burstLimit-waitFlag
 ldir
 pop de
 ld hl,burst
 ld (#725f),hl
 ret
 MACRO emitBurst origin,pc,subr,tab,stk,regs,clocks,mode
origin:
 DISP waitFlag
 ld a,d
 cp high (((pc) & #3fff)+#8000)
 jp nz,.vm
 ld a,e
 cp low ((pc)+1)
 jp nz,.vm
 ld a,(#44b1)
 cp high ((pc) & #c000)
 jp nz,.vm
 ld a,(#4715)
 cp #fd
 jp nz,.vm
 ld a,(#5d3a)
 cp 2
 jp c,.vm
 ld a,(#470b)
 or a
 jp nz,.vm
 ; No index aliases, alternate ports, mapping changes or wrap.
 ld hl,(#53b7)
 ld a,h
 cp stk
 jp nz,.vm
 ld a,l
 cp 4
 jp c,.vm
 exx
 ld a,d
 or a
 jp nz,.reject
 ld a,b
 cp regs
 jp nz,.reject
 ld a,h
 cp high (tab)
 jp nz,.reject
 ld a,l
 cp low (tab)
 jp nz,.reject
 exx
 push de
 ld hl,((pc) & #3fff)+#8000
 ld de,.caller
 ld b,7
 call .match
 jp nz,.no
 ld hl,((subr) & #3fff)+#8000
 ld b,.end-.callee
 call .match
 jp nz,.no
 pop de
 ld hl,(#53b7)
 dec hl
 dec hl
 dec hl
 dec hl
 call #44c0
 ld (.stack+1),hl
 ld a,1
 ld (#70f6),a
 ; LD E,(HL) has already been paid. Each whole pass includes a
 ; taken DJNZ. The final short branch is reimbursed in .done.
 ld a,iyh
 add a,7
 ld iyh,a
 jr nc,.first
 ld hl,#5d3a
 inc (hl)
.first:
 dec iyl
.loop:
 exx
 IF ((tab) & #4000)
 res 6,h
 ENDIF
 ld e,(hl)
 IF ((tab) & #4000)
 set 6,h
 ENDIF
 inc hl
 ld a,d
 ld (#456c),a
 ld a,e
 call #569b
 ex af,af'
 inc d
 ex af,af'
 dec b
 exx
 debit18t clocks,14
 exx
 ld a,b
 exx
 or a
 jr z,.done
 ld a,(#5d3a)
 cp 2
 jr nc,.loop
 ld de,((pc) & #3fff)+#8000
 jr .leave
.done:
 ld a,iyh
 add a,5
 ld iyh,a
 jr nc,.next
 ld hl,#5d3a
 inc (hl)
.next:
 ld de,((pc) & #3fff)+#8007
.leave:
 ; Residual bytes below virtual SP must match PUSH BC and CALL
 ; from the last iteration, even though the stack is balanced.
 exx
 push bc
 exx
 pop bc
.stack:
 ld hl,0
 inc b
 ld (hl),c
 inc hl
 ld (hl),b
 inc hl
 ld (hl),low ((pc)+5)
 inc hl
 ld (hl),high (pc)
 jp #4715
.reject:
 exx
.vm:
 ld a,#5e
 jp #4c59
.no:
 pop de
 jr .vm
.match:
 ld a,(de)
 cp (hl)
 ret nz
 inc hl
 inc de
 djnz .match
 ret
.caller:
 db #5e,#23,#cd
 dw subr
 db #10,#f9
.callee:
 db #c5,#01,#fd,#ff,#ed,#51
 IF mode==0
 db #01,#fd,#bf
 ELSE
 db #06,#bf
 ENDIF
 db #ed,#59
 IF mode==1
 db #14,#c1,#c9
 ELSE
 db #c1,#14,#c9
 ENDIF
.end:
 ASSERT $<=wait6
 ds wait6-$,0
 ENT
 ENDM
burst EQU waitFlag
burstLimit EQU wait6
 emitBurst srcBX,#fdcd,#fdb8,#fa12,#ff,14,122,0
 emitBurst srcRB,#ae46,#ae32,#aea3,#ab,11,119,1
 emitBurst srcKD,#c250,#c011,#c390,#bf,11,119,2
 ; Private Z80 slot, after the last block of a Spectrum image was read.
 ; #6609 and #67f4 are the tail of the same retired reader as #6800.
 ; Only Firefly binds these paths. No extra banks or display writes.
srcFly18w:
 ; Retired file arithmetic only, immediately above the 65EB helper.
 ; CE21 performs 19 glyph copies to Q3, with stack in Q3 and sources
 ; in Q1. Reject a wrap, font mode change, sentinel or unexpected SP.
 DISP #6609
flyRow18x:
 call flyCheck18w
 jp nz,#57c5
 ld hl,#8e22
 sbc hl,de
 jp nz,draw18v
 ld a,(#5d3a)
 cp 37
 jp c,#57c5
 ld hl,(#53b7)
 ld a,h
 cp #ff
 jp nz,#57c5
 ld a,l
 cp 2
 jp c,#57c5
 ld hl,(#8e25)
 ld a,h
 sub #d6
 cp 7
 jp nc,#57c5
 push de
 ld hl,.row
 ld b,3
 call equal18v
 jr nz,.bad
 inc de
 inc de
 ld b,.end-.row-3
 call equal18v
 jr nz,.bad
 ld hl,(#8e25)
 res 6,h
 ld b,19
.verify:
 inc hl
 ld a,(hl)
 inc a
 jr z,.bad
 djnz .verify
 set 6,h
 ld (.final+1),hl
 ld hl,#610c
 call #44c0
 ld de,#9100
 ld b,19
 ld hl,(#8e25)
 res 6,h
.loop:
 inc hl
 push bc
 push hl
 ld l,(hl)
 ld h,0
 add hl,hl
 add hl,hl
 add hl,hl
 ld bc,#e10c
 add hl,bc
 ; Exactly eight glyph bytes. No repeats, BC is restored below.
 DUP 8
 ldi
 EDUP
 pop hl
 pop bc
 djnz .loop
.final:
 ld hl,0
 ld (#8e25),hl
 ld hl,#d198
 ld (#8e3b),hl
 ld hl,(#53b7)
 res 6,h
 dec hl
 ld (hl),1
 dec hl
 exx
 ld a,c
 ld hl,#d198
 ld de,8
 ld b,0
 exx
 ld (hl),a
 xor a
 add a,a
 ex af,af'
 pop de
 ld de,#8e51
 ld bc,8982
 ld a,2
 jp flyDebit18w
.bad:
 pop de
 jp #57c5
.row:
 db #13,#c5,#21
 db #23,#22,#25,#ce,#7e,#fe,#ff,#28,#28,#6f,#26,0,#29,#29,#29,#11,#0c,#61
 db #19,#11,0,#d1,#3e,8,#ed,#a0,#3d,#20,#fb,#2a,#3b,#ce,#11,8,0,#19
 db #22,#3b,#ce,#c1,#10,#d2
.end:
flyConst18w:
 call flyCheck18w
 jp nz,#7f67
 ld hl,#8da4
 sbc hl,de
 jp nz,#7f67
 jr .scatter
.bad:
 exx
 jp #7f67
.scatter:
 ld a,(#5d3a)
 cp 25
 jp c,#7f67
 ld hl,.program
 ld b,8
 call flyEqual18w
 jp nz,#7f67
 ld hl,(#53b7)
 ld bc,#ce61
 or a
 sbc hl,bc
 jp nz,#7f67
 exx
 ld a,h
 cp #d1
 jr nz,.bad
 ld a,l
 or a
 jr nz,.bad
 exx
 ; Check all 152 destinations before committing anything. The virtual
 ; POP DE addresses are data, not executable, and host SP never moves.
 ld hl,#8e62
 ld b,152
.check:
 ld a,(hl)
 and #c0
 cp #40
 jp nz,#7f67
 inc hl
 inc hl
 djnz .check
 ld hl,#4000
 call #44c0
 ld hl,#8e61
 ld bc,#9100
.loop:
 ld e,(hl)
 inc hl
 ld d,(hl)
 inc hl
 set 7,d
 ld a,(bc)
 ld (de),a
 inc c
 ld a,c
 cp 152
 jr nz,.loop
 res 7,d
 inc de
 push de
 ld hl,#cf91
 ld (#53b7),hl
 exx
 pop de
 ld hl,#d198
 ld a,c
 sub 152
 ld c,a
 jr nc,.done
 dec b
.done:
 exx
 call flyFlags18w
 ld de,#8dac
 ld bc,6080
 ld a,248
 jp flyDebit18w
.program: db #98,#d1,#ed,#a0,#3d,#c2,#a5,#cd
flyColour18w:
 ld a,#3c
 ld hl,#8dbe
 or a
 sbc hl,de
 jr z,.common
 ld hl,#8e02
 or a
 sbc hl,de
 jp nz,#4a1f
 inc a
.common:
 ld (.pattern+3),a
 ld (.op),a
 call flyCheck18w
 jp nz,#4a1f
 ld a,(#5d3a)
 cp 6
 jp c,#4a1f
 ld hl,.pattern
 ld b,13
 call flyEqual18w
 jp nz,#4a1f
 exx
 ld a,h
 sub #40
 cp #3f
 jr c,.safe
 exx
 jp #4a1f
.safe:
 push hl
 exx
 pop hl
 push de
 call #44c0
 ld b,19
.loop:
 ld a,(hl)
.op:
 inc a
 and 7
 ld (hl),a
 inc hl
 djnz .loop
 res 7,h
 push hl
 exx
 pop hl
 ld bc,0
 exx
 pop de
 ld hl,13
 add hl,de
 ex de,hl
 xor a
 ex af,af'
 ld bc,1078
 ld a,171
 jp flyDebit18w
.pattern: db 19,0,#7e,#3c,#e6,7,#77,#23,#0b,#78,#b1,#20,#f5
flyEnd18w:
 ASSERT $<=#6800
 ENT
 ASSERT $<=#af89
 ds #b000-$,0
srcThan:
 DISP #6800
thanPush:
 live18t #b8cf,#48af
 ld a,(#5d3a)
 cp 5
 jp c,#48af
 ld a,(#476a)
 cp #dd
 jp nz,#48af
 ld a,ixh
 cp #63
 jp nz,#48af
 ld a,ixl
 sub #21
 cp 3
 jp nc,#48af
 ld hl,(#53b7)
 ld a,h
 sub #41
 cp #3f
 jp nc,#48af
 ld a,(#00cb)
 push af
 ld a,(#7809)
 rst #28
 ld a,ixl
 add a,15
 ld e,a
 ld d,#e3
 ld a,(de)
 and 8
 jr z,.normal
 ld a,e
 add a,48
 ld e,a
 ld a,(de)
 dec a
 jr z,.slow
 ld (de),a
 debit18t 30,3
.normal:
 ld hl,(#53b7)
 set 7,h
 exx
 push bc
 exx
 pop bc
 dec hl
 ld (hl),b
 dec hl
 ld (hl),c
 dec hl
 ld (hl),#f8
 dec hl
 ld (hl),#ee
 pop af
 rst #28
 inc ix
 exx
 push bc
 ld c,1
 ex af,af'
 dec c
 ex af,af'
 pop bc
 djnz .again
 exx
 debit18t 904,112
 ld de,#b8f3
 jp #4715
.again:
 exx
 debit18t 909,112
 ld de,#b8ce
 jp #4715
.slow:
 pop af
 rst #28
 ld de,#b8cf
 jp #48af
thanDec:
 live18t #b8ff,#7b5a
 ; DEC C / JR NZ backwards. Keep the final conditional branch, DJNZ,
 ; guest flags including carry, and the original crossing instruction.
 ld a,(#5d3a)
 cp 2
 jp c,#7b5a
 dec a
 ld h,a
 ld a,iyh
 ld l,a
 exx
 ld a,c
 exx
 dec a
 ld c,a
 ld b,0
 push de
 ex de,hl
 ld l,c
 ld h,b
 add hl,hl
 add hl,hl
 add hl,hl
 add hl,hl
 ex de,hl
 or a
 sbc hl,de
 jr nc,.full
 add hl,de
 ; Budget smaller than the loop. Leave the final JR to the VM.
 ld a,l
 and 15
 ld e,a
 add hl,hl
 add hl,hl
 add hl,hl
 add hl,hl
 ld c,h
 ld l,e
 ld h,0
.full:
 pop de
 ld a,l
 ld iyh,a
 ld a,h
 inc a
 ld (#5d3a),a
 ld a,iyl
 add a,c
 add a,c
 ld iyl,a
 ld a,c
 exx
 neg
 add a,c
 ld c,a
 ex af,af'
 dec c
 ex af,af'
 exx
 jp #4715
 ; #F8C7. If all three timers are still counting, the entire outer
 ; iteration has no device access. Otherwise use the existing single
 ; voice handler, so that the live note update still runs on the VM.
thanBlock18x:
 ld a,e
 cp #c8
 jp nz,thanPush
 ld a,d
 cp #b8
 jp nz,#48af
 ld a,(#44b1)
 cp #c0
 jp nz,#48af
 ld a,(#4715)
 cp #fd
 jp nz,#48af
 ld a,(#476a)
 cp #dd
 jp nz,#48af
 ld a,(#5d3a)
 cp 18
 jp c,#48af
 ld hl,(#53b7)
 ld a,h
 cp #5f
 jp nz,#48af
 push de
 ld hl,.program
 ld b,.end-.program
.verify:
 ld a,(de)
 cp (hl)
 jp nz,.reject
 inc l
 inc de
 djnz .verify
 pop de
.resume:
 ld a,(#00cb)
 push af
 ld a,(#7809)
 rst #28
 ld hl,#e330
 ld de,#e360
 ld b,3
.scan:
 bit 3,(hl)
 jr z,.pass
 ld a,(de)
 dec a
 jp z,.bail
.pass:
 ; Three bytes, starting at #e330 and #e360 respectively.
 inc l
 inc e
 djnz .scan
 ld bc,4123
 ld d,253
 ld hl,#e362
 ld a,(#e332)
 call .voice
 dec hl
 ld a,(#e331)
 call .voice
 dec hl
 ld a,(#e330)
 call .voice
 ld a,d
 add a,iyl
 ld iyl,a
 ld hl,(#53b7)
 set 7,h
 exx
 push bc
 ld c,1
 ex af,af'
 dec c
 ex af,af'
 pop bc
 push bc
 exx
 pop de
 dec hl
 ld (hl),d
 dec hl
 ld (hl),e
 dec hl
 ld (hl),#f8
 dec hl
 ld (hl),#f9
 dec hl
 ld (hl),#f8
 dec hl
 ld (hl),#ee
 pop af
 rst #28
 ld ix,#6324
 ld de,#b8c7
 exx
 djnz .again
 exx
 ld de,#b8fc
 dec bc
 dec bc
 dec bc
 dec bc
 dec bc
 call .pay
 jp #4715
.again:
 exx
 call .pay
 cp 18
 jp c,#4715
 debit18t 11,1
 jp .resume
.pay:
 ld a,iyh
 sub c
 ld iyh,a
 ld a,(#5d3a)
 sbc a,b
 ld (#5d3a),a
 ret
.voice:
 and 8
 ret z
 dec (hl)
 ld a,c
 add a,30
 ld c,a
 ; C starts at 27. At most three additions of 30, so B stays 16.
 inc d
 inc d
 inc d
 ret
 ds 3,0
.reject:
 pop de
 jp #48af
.bail:
 pop af
 rst #28
 ld de,#b8c8
 jp #48af
.program:
 db #dd,#21,#21,#63,6,3,#c5,#dd,#cb,15,#5e,#28,#13,#dd,#35,#3f,#20,14
 db #dd,#7e,#42,#dd,#77,#3f,#dd,#7e,#33,#cd,#ac,#f7,#18,6
 db 1,50,0,#cd,#fd,#f8,#c1,#dd,#23,#10,#db,1,80,0,#cd,#fd,#f8
 db #c1,#10,#cb,#c9,4,#0d,#20,#fd,#10,#fb,#c9
.end:
 ASSERT .end-.program==60
 ASSERT (.program & 255)+(.end-.program)<=256
 ; Guest pitch math from LD B,FF through the last octave shift.
 ; The note and table words are live. Leave the actual register
 ; selection, OUT, return and the next voice to the original VM.
pitch18x:
 live18t #b7d3,#57c5
 ld a,(#5d3a)
 cp 6
 jp c,#57c5
 ld hl,(#53b7)
 ld a,h
 cp #5f
 jp nz,#57c5
 push de
 ld hl,.sig
 ld b,.end-.sig
.check:
 ld a,(de)
 cp (hl)
 jr nz,.bad
 inc l
 inc de
 djnz .check
 jr .ok
.bad:
 pop de
 jp #57c5
.ok:
 pop de
 ; Slot 13 leaves the guest stack word under the restored SP.
 call .stack
 ld hl,246
 ld e,37
 exx
 ex af,af'
 ld bc,#ff18
.div:
 inc b
 sub c
 jr c,.mod
 exx
 ld bc,20
 add hl,bc
 inc e
 inc e
 inc e
 exx
 jr .div
.mod:
 add a,c
 add a,a
 ld e,a
 ld d,0
 ld hl,#b90c
 add hl,de
 ld a,b
 push af
 ld e,(hl)
 inc hl
 ld d,(hl)
 inc hl
 ld c,(hl)
 inc hl
 ld b,(hl)
 push de
.old:
 ld hl,0
 push hl
 ld hl,(#53b7)
 set 7,h
 dec hl
 ld (hl),d
 dec hl
 ld (hl),e
 pop hl
 ex de,hl
 or a
 sbc hl,bc
 ex de,hl
 ld a,l
 ld b,h
 ld hl,0
 and 7
 jr z,.zero
 exx
 ld bc,38
 add hl,bc
 ex af,af'
 ld a,e
 add a,12
 ld e,a
 ex af,af'
 ld bc,27
 exx
.mul:
 exx
 add hl,bc
 inc e
 inc e
 inc e
 exx
 add hl,de
 dec a
 jr nz,.mul
 dup 3
 srl h
 rr l
 edup
.zero:
 pop de
 add hl,de
 push af
 exx
 pop bc
 ld (#53af),bc
 exx
 pop af
 ld b,a
 or a
 jr z,.finish
 exx
 inc hl
 inc hl
 inc e
 ld bc,29
 exx
.shift:
 exx
 add hl,bc
 inc e
 inc e
 inc e
 inc e
 inc e
 exx
 srl h
 rr l
 djnz .shift
 jr nc,.finish
 inc hl
 exx
 inc e
 inc hl
 exx
.finish:
 ex af,af'
 exx
 ld a,iyl
 add a,e
 ld iyl,a
 ld a,iyh
 sub l
 ld iyh,a
 ld a,(#5d3a)
 sbc a,h
 ld (#5d3a),a
 ld de,#b81c
 jp #4715
.stack:
 ld hl,(#53b7)
 call #44c0
 ld e,(hl)
 inc hl
 ld d,(hl)
 inc hl
 res 7,h
 ld (#53b7),hl
 ld (.old+1),de
 ret
.sig:
 db #ff,#0e,#18,#04,#91,#30,#fc,#81,#87,#5f,#16,0,#21,#0c,#f9,#19
 db #78,#08,#5e,#23,#56,#23,#4e,#23,#46,#e1,#eb,#e5,#b7,#ed,#42,#eb
 db #7d,#44,#21,0,0,#e6,7,#28,#10,#19,#3d,#20,#fc,#cb,#3c,#cb,#1d
 db #cb,#3c,#cb,#1d,#cb,#3c,#cb,#1d,#d1,#19,#08,#47,#b7,#28,9,#cb
 db #3c,#cb,#1d,#10,#fa,#30,1,#23
.end:
 ASSERT .end-.sig==73
 ASSERT (.sig & 255)+(.end-.sig)<=256
 ; Remaining delay after a real note. Restore outer BC and leave
 ; the CALL return address below guest SP even when DJNZ falls through.
thanRest18x:
 live18t #b8f4,#4a1f
 ld a,(#5d3a)
 cp 7
 jp c,#4a1f
 ld hl,(#53b7)
 ld a,h
 cp #5f
 jp nz,#4a1f
 push de
 ld hl,.pattern
 ld b,16
.check:
 ld a,(de)
 cp (hl)
 jr nz,.bad
 inc l
 inc de
 djnz .check
 pop de
 ld hl,(#53b7)
 call #44c0
 dec hl
 ld (hl),#f8
 dec hl
 ld (hl),#f9
 inc hl
 inc hl
 ld c,(hl)
 inc hl
 ld b,(hl)
 inc hl
 res 7,h
 ld (#53b7),hl
 push bc
 exx
 ld c,1
 ex af,af'
 dec c
 ex af,af'
 pop bc
 djnz .again
 exx
 ld de,#b8fc
 ld bc,1332
 jr .pay
.again:
 exx
 ld de,#b8c7
 ld bc,1337
.pay:
 ld a,iyl
 add a,166
 ld iyl,a
 call thanBlock18x.pay
 jp #4715
.bad:
 pop de
 jp #4a1f
.pattern:
 db #50,0,#cd,#fd,#f8,#c1,#10,#cb,#c9,4,#0d,#20,#fd,#10,#fb,#c9
 ASSERT $-.pattern==16
 ASSERT (.pattern & 255)+16<=256
thanLimit:
 ASSERT $<=#6c70
 ENT

 INCLUDE "tim18x.inc"
end18x:
 ASSERT $<=#c000
 ds #c000-$,0
