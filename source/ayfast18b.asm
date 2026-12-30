 DEVICE ZXSPECTRUM128
 ; Optional AY preparation overlay. 8000..BFFF belongs to this call only.
 ; The input is the first 16 KiB of the AY VM, read at C000. Never call
 ; guest code on the host. Both decodes must succeed before the first
 ; guest write. The ordinary emulator owns INIT and playback otherwise.
 MACRO bit18b
 add a,a
 call z,refill18b
 ENDM
 MACRO bits18b count
 DUP count
 bit18b
 rl c
 EDUP
 ENDM
 ORG #8000
prepare18b:
 call probe18t
 ld (restore18b+1),sp
 ; TS-only adapter maps the guest at C000, keeping all host code in BC.
 ld hl,(#782b)
 dec l
 ret nz
 ld a,h
 cp 2
 ret nz
 ; Signature comparison is read-only.
 ld hl,#c201
 ld de,sig18b
 ld b,12
 call compare18b
 ret nz
 ld hl,#c34b
 ld b,13
 call compare18b
 ret nz
 ld hl,(#c63e)
 ld de,#04ff
 or a
 sbc hl,de
 ret nz
 ld a,(#c640)
 cp 9
 ret nz
 ld hl,(#c000)
 ld de,#cdf3
 or a
 sbc hl,de
 ret nz
 ld hl,(#c002)
 ld de,#0201
 or a
 sbc hl,de
 ret nz
 ld hl,(#782d)
 ld a,h
 or l
 ret nz
 ld hl,(#7829)
 inc hl
 ld a,h
 or l
 ret nz
 ; fingerprint of all 1088 bytes of INIT, IRQ and packed replay code.
 ; CRC-32 (IEEE) over 0201..0640, in addition to the slot's prefix.
 ; Four byte planes in the scratch output area (only needed once).
 ld l,#ff
 ld d,l
 ld e,l
 ld ixh,#ff
 ld bc,#c201
.crc:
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
 ld a,b
 cp #c6
 jr nz,.crc
 ld a,c
 cp #41
 jr nz,.crc
 ld a,ixh
 cp #f6
 ret nz
 ld a,d
 cp #d0
 ret nz
 ld a,e
 cp #f2
 ret nz
 ld a,l
 cp #c1
 ret nz
 ; Measure packed payload, including two length bytes and depth.
 ld hl,(#c86d)
 ld de,4
 or a
 sbc hl,de
 ret c
 ld de,#c86f+4
 add hl,de
 ret c
 dec hl
 ld a,(hl)
 cp 9
 ret nz
 dec hl
 ld d,(hl)
 dec hl
 ld e,(hl)
 dec hl
 ld (stream18b+1),hl
 ld a,d
 or e
 ret z
 ; Only smaller packed inputs. Neither length nor a copy can wrap.
 push hl
 ld hl,(#c86d)
 or a
 sbc hl,de
 pop hl
 ret nc
 ld (length18b+2),de
 ld hl,#086f+40
 add hl,de
 ret c
 ld bc,#4001
 sbc hl,bc
 ret nc
 ; Decode backwards. Each output interval is private and disjoint.
 ld hl,#c63d
 ld bc,#c36e
 ld de,code18b
 ld ix,#4ff
 call decode18b
stream18b:
 ld hl,0
 ld bc,#c86f
 ld de,music18b
length18b:
 ld ix,0
 call decode18b
 ; The guest's final LDIR shifts the unpacked stream down by two.
 ld hl,code18b
 ld de,#c36e
 ld bc,#4ff
 ldir
 ld bc,(length18b+2)
 ldir
 dec hl
 dec hl
 ldi
 ldi
 ; Resume at the original 0227 prior to IM2, the sound routines
 ; and the first HALT. Same VM stack/selector as DI / LD SP / CP 2.
 ld a,(#53a4)
 cp 2
 jr z,.stereo
 xor a
 ld (#c34d),a
.stereo:
 ld hl,#01ff
 ld (#53b7),hl
 ld hl,#0227
 ld (#53ab),hl
 ret
restore18b:
 ld sp,0
 ret

 ; HL addresses the last input byte, BC the first. DE = output
 ; base, IX = decoded count. No input or output pointer wraps.
decode18b:
 ld (limit18b+1),bc
 push bc
 add ix,de
 ld (ceiling18b+1),ix
 push hl
 exx
 pop hl
 pop de
 exx
 ld a,#80
 ld (floor18b+1),de
 ld (done18b+1),de
 dec ix
 push ix
 pop de
next18b:
 bit18b
 jr c,sequence18b
 ; One byte always fits here. A completed block never re-enters.
 ld l,1
 jr literals18b
sequence18b:
 bit18b
 jr c,two18b
 bit18b
 jr c,four18b
 bit18b
 jp nc,long18b
 ld c,0
 bits18b 4
 ld hl,8
 ld b,0
 add hl,bc
 inc c
 bit 4,c
 jp z,match18b
 ld c,0
 bits18b 5
 ld hl,14
 add hl,bc
literal18b:
 call room18b
literals18b:
.loop:
 call byte18b
 ex de,hl
 ld (hl),c
 ex de,hl
 dec de
 dec l
 jr nz,.loop
 jp done18b
two18b:
 ld c,1
 bits18b 1
 jr short18b
four18b:
 ld c,1
 bits18b 2
short18b:
 ld l,c
 ld h,0
 jr match18b
long18b:
 ld hl,23
.more:
 call byte18b
 ld b,0
 add hl,bc
 jp c,restore18b
 inc c
 jr z,.more
match18b:
 call room18b
 push hl
 bit18b
 jr c,far18b
 bit18b
 jr nc,medium18b
 ld c,0
 bits18b 5
 ld hl,1
 jr offset18b
medium18b:
 ld hl,33
 jr nine18b
far18b:
 ld hl,545
nine18b:
 bit18b
 jr nc,.low
 inc h
.low:
 call byte18b
offset18b:
 ld b,0
 add hl,bc
 add hl,de
 jp c,restore18b
ceiling18b:
 ld bc,0
 or a
 sbc hl,bc
 jp nc,restore18b
 add hl,bc
 pop bc
 lddr
done18b:
 ld hl,0
 or a
 sbc hl,de
 jp c,next18b
 jp z,next18b
 ; Exactly one byte below the low bound. Byte-aligned streams can have one pad byte.
 exx
 inc hl
limit18b:
 ld bc,0
 or a
 sbc hl,bc
 ld a,h
 or a
 jp nz,restore18b
 ld a,l
 cp 2
 exx
 jp nc,restore18b
 ret
room18b:
 push de
 push hl
 ex de,hl
 or a
 sbc hl,de
 jp c,restore18b
 inc hl
floor18b:
 ld bc,0
 or a
 sbc hl,bc
 jp c,restore18b
 pop hl
 pop de
 ret
byte18b:
 bits18b 8
 ret
refill18b:
 exx
 ; Starting at or above the floor, we must visit (floor - 1)
 ; before any lower address. Both packed ranges start inside C000.
 ld a,h
 cp d
 jr nz,.read
 ld a,l
 cp e
 jp c,restore18b
.read:
 ld a,(hl)
 dec hl
 scf
 rla
 exx
 ret
compare18b:
 ld a,(de)
 cp (hl)
 ret nz
 inc de
 inc hl
 djnz compare18b
 ret
sig18b:
 db #f3,#31,#ff,#01,#fe,#02,#28,#04,#af,#32,#4d,#03
 db #3e,#fe,#3c,#32,#4c,#03,#f6,#fe,#01,#fd,#ff,#ed,#79
end18b:
 ASSERT $<=#8380
code18b EQU #8380
music18b EQU code18b+#4ff
 ASSERT music18b+#4000-#086f-40<=#c000
 ds #8400-$,0
 INCBIN "crc18b.dat"
 ASSERT $=#8800
 INCLUDE "av18q.inc"
 INCLUDE "probe18t.inc"
 ASSERT $<=#8f00
 ds #8f00-$,0
 INCLUDE "micro18t.inc"
