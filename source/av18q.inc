; Avenger Title. Match the loaded image, including shared songs, never
; the filename. The virtual machine is still the only code executor.
; Routine at 8800 is in the existing temporary page. CRC table at 8400.
av_check18q:
 ld hl,(#782b)
 ld de,#c003
 or a
 sbc hl,de
 ret nz
 ld hl,(#782d)
 ld de,#c000
 or a
 sbc hl,de
 ret nz
 ld hl,(#7829)
 ld de,#7fff
 or a
 sbc hl,de
 ret nz
 ld hl,(#7827)
 ld a,h
 or l
 ret nz
 ld a,(#470b)
 or a
 ret nz
 ld hl,(#780a)
 ld a,l
 cp #d7
 ret nz
 ld a,h
 cp #d8
 ret nz
 rst #28
 ld l,#ff
 ld d,l
 ld e,l
 ld ixh,#ff
 ld bc,#c000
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
 cp #cb
 jr nz,.crc
 ld a,c
 cp #70
 jr nz,.crc
 ld a,(#7808)
 rst #28
 ; complement of CD18E688 over C000..CB6F
 ld a,ixh
 cp #32
 ret nz
 ld a,d
 cp #e7
 ret nz
 ld a,e
 cp #19
 ret nz
 ld a,l
 cp #77
 ret nz
 ; At #40E7 the VM file reader has already returned. Its private D0
 ; buffer is recreated from the unmodified slot on every new song.
 ld hl,av_code18q
 ld de,#6800
 ld bc,av_limit18q-#6800
 ldir
 ld hl,av_call18q
 ld (#72ce),hl
 ld hl,av_dd18q
 ld (#73de),hl
 ret
av_code18q:
 DISP #6800
 ; In this player IX is not a marker for a CPC output loop. Retain the
 ; index register, opcode cost and DD/FD exchange in the ordinary VM.
av_dd18q:
 ld a,(#476a)
 cp #dd
 jp nz,#47c3
 ld a,#7f
 ld (#53c5),a
 inc iyl
 ; C17C..C1A6 writes both tone bytes then the amplitude. Verify
 ; this fixed path on each entry. Guest code is never executed here.
 ld a,d
 cp #81
 jp nz,#477a
 ld a,e
 cp #a8
 jp z,.bits
 cp #7d
 jp nz,#477a
 ld a,(#44b1)
 cp #c0
 jp nz,#477a
 ld a,(#4715)
 cp #fd
 jp nz,#477a
 ld a,(#5d3a)
 cp 4
 jp c,#477a
 ld a,ixh
 sub #c6
 cp 2
 jp nc,#477a
 ld a,(#863b)
 cp 3
 jp nc,#477a
 ld hl,(#53b7)
 ld a,h
 cp #7f
 jp nz,#477a
 ld a,l
 cp 12
 jp c,#477a
 ld hl,.line
 push de
 ld b,42
.match:
 ld a,(de)
 cp (hl)
 jr nz,.normal
 inc de
 inc hl
 djnz .match
 pop de
 ld a,ixh
 sub #40
 ld ixh,a
 ld a,(ix+40)
 ld b,45
 exx
 ld c,0
 bit 7,a
 jr z,.pos
 dec c
 inc iyl
 exx
 ld b,47
 exx
.pos:
 add a,l
 ld l,a
 ld a,h
 adc a,c
 ld h,a
 ld a,1
 ld (#70f6),a
 ld a,(#863b)
 add a,a
 ld e,a
 ld (#456c),a
 ld a,l
 call #569b
 ld a,e
 inc a
 ld (#456c),a
 ld a,h
 call #569b
 ld c,(ix+6)
 ld a,ixh
 add a,#40
 ld ixh,a
 ld a,(#863b)
 add a,8
 ex af,af'
 exx
 ; Through the third CALL (including 2*182 and both DD pairs)
 ; 743 or 745 T, 92 or 93 fetches in total. The prefix fetched
 ; two bytes, charged 4T. Tail below still owes 182T / 22 M1.
 ld a,iyl
 add a,68
 ld iyl,a
 ld a,iyh
 sub b
 ld iyh,a
 ld a,(#5d3a)
 sbc a,2
 ld (#5d3a),a
 ld hl,(#53b7)
 ld de,#81a5
 jp av_call18q.full
.normal:
 pop de
 jp #477a
.line:
 db #7e,#28,#cb,#7f,#0e,0,#28,2,#0e,#ff,#85,#6f
 db #7c,#89,#67,#3a,#3b,#c6,#87,#5f,#4d,#cd,#19,#c0
 db #7b,#3c,#4c,#cd,#19,#c0,#dd,#7e,6,#4f
 db #3a,#3b,#c6,#c6,8,#cd,#19,#c0
 ; Fast mixer tail only if both optional noise/envelope paths
 ; are skipped. Verify all executed bytes, including both jumps.
.bits:
 ld a,(#44b1)
 cp #c0
 jp nz,#477a
 ld a,(#4715)
 cp #fd
 jp nz,#477a
 ld a,(#5d3a)
 cp 3
 jp c,#477a
 ld hl,(#53b7)
 ld a,h
 cp #7f
 jp nz,#477a
 ld a,l
 cp 12
 jp c,#477a
 ld a,ixh
 sub #c6
 cp 2
 jp nc,#477a
 ld a,ixh
 sub #40
 ld ixh,a
 ld c,(ix+2)
 add a,#40
 ld ixh,a
 ld a,c
 and #44
 jp nz,#477a
 push de
 ld hl,.tail
 ld b,5
 call .same
 jr nz,.fallback
 ld de,#81b5
 ld b,6
 call .same
 jr nz,.fallback
 ld de,#81e1
 ld b,11
 call .same
 jr nz,.fallback
 pop de
 ld a,#7e
 ld (#53c5),a           ; DDCB decoder state after BIT 6,(IX+2)
 ld a,(#863a)
 or #80
 exx
 ld c,a
 exx
 ld a,7
 ex af,af'
 ; Two BIT/JR pairs and mixer setup through the CALL.
 ; 112 T, 11 M1 less the prefix already accounted for.
 ld a,iyl
 add a,9
 ld iyl,a
 ld a,iyh
 sub 108
 ld iyh,a
 call c,#5d00
 ld hl,(#53b7)
 ld de,#81ea
 jp av_call18q.full
.fallback:
 pop de
 jp #477a
.same:
 ld a,(de)
 cp (hl)
 ret nz
 inc de
 inc hl
 djnz .same
 ret
.tail:
 db #cb,2,#56,#28,8
 db #dd,#cb,2,#76,#28,#26
 db #3a,#3a,#c6,#f6,#80,#4f,#3e,7,#cd,#19,#c0
 ; CALL C019 wraps a single indexed write (A=index, C=data).
 ; Route through the VM output gate and preserve both guest register sets.
av_call18q:
 ld a,(de)
 cp #19
 jp nz,av_mix18u
 ld a,d
 cp #bf
 jr nz,.addr
 ld a,e
 cp #fe
 jp nc,#4938
.addr:
 inc de
 ld a,(de)
 dec de
 cp #c0
 jp nz,#4938
 ld a,(#44b1)
 cp #c0
 jp nz,#4938
 ; CALL C019 and its nested C009 leave six words below SP.
 ; Keep them visible to the guest just as in an interpreted call.
 ; Only accept the original stack page, no wrap and no code alias.
 ld hl,(#53b7)
 ld a,h
 cp #7f
 jp nz,#4938
 ld a,l
 cp 12
 jp c,#4938
 ld a,(#4715)
 cp #fd
 jp nz,#4938
 ld a,(#5d3a)
 cp 2
 jr nc,.full
 ld a,iyh
 cp 182
 jp c,#4938
.full:
 inc de
 inc de
 push de
 call #44c0
 ld a,d
 or #40
 dec hl
 ld (hl),a
 dec hl
 ld (hl),e
 exx
 push de
 push bc
 exx
 pop bc
 dec hl
 ld (hl),b
 dec hl
 ld (hl),c
 ex af,af'
 push af
 ex af,af'
 pop de
 dec hl
 ld (hl),d
 dec hl
 ld (hl),e
 dec hl
 ld (hl),#c0
 dec hl
 ld (hl),#21
 dec hl
 ld (hl),d
 dec hl
 ld (hl),d
 pop de
 dec hl
 ld (hl),d
 dec hl
 ld (hl),e
 ld d,c
 ex af,af'
 ld (#456c),a
 ex af,af'
 ld a,d
 ld bc,#bffd
 call #44de
 pop de
 ld a,iyl
 add a,22                ; 20 following instructions, two ED prefixes
 ld iyl,a
 ld a,iyh
 sub 182                 ; both returns, two OUTs, inner call and saves
 ld iyh,a
 call c,#5d00
 jp #4715
 ; C1ED calls the mix mask calculation for channels 0..2.
 ; Retain the guest return address, DE, AF, R and exact slice.
av_mix18u:
 cp #26
 jp nz,#4938
 ld a,d
 cp #81
 jp nz,#4938
 ld a,e
 cp #ee
 jp nz,#4938
 ld a,(#81ef)
 cp #c2
 jp nz,#4938
 ld a,(#44b1)
 cp #c0
 jp nz,#4938
 ld a,(#4715)
 cp #fd
 jp nz,#4938
 ld a,(#863b)
 cp 3
 jp nc,#4938
 ld hl,(#53b7)
 ld a,h
 cp #7f
 jp nz,#4938
 ld a,l
 cp 2
 jp c,#4938
 ld a,(#5d3a)
 cp 2
 jr nc,.go
 ld a,iyh
 cp 188
 jp c,#4938
.go:
 push de
 ld hl,.target
 ld de,#8226
 ld b,30
 call av_dd18q.same
 pop de
 jp nz,#4938
 ld hl,(#53b7)
 call #44c0
 dec hl
 ld (hl),#c1
 dec hl
 ld (hl),#f0
 ld a,(#863b)
 ld hl,.lookup
 add a,a
 add a,a
 add a,l
 ld l,a
 jr nc,.ok
 inc h
.ok:
 ld a,(hl)
 inc hl
 exx
 ld d,a
 exx
 ld a,(hl)
 inc hl
 exx
 ld e,a
 ld a,(#863a)
 and e
 or d
 ld (#863a),a
 ex af,af'
 exx
 ld a,iyl
 add a,(hl)
 ld iyl,a
 inc hl
 ld a,iyh
 sub (hl)
 ld iyh,a
 call c,#5d00
 ld de,#81f0
 jp #4715
.lookup:
 db 8,#fe,13,102
 db 16,#fd,21,145
 db 32,#fb,29,188
.target:
 db #3a,#3b,#c6,#16,8,#1e,1,#b7,#28,7,#3d,#cb,2,#cb,3
 db #18,#f6,#7b,#ee,#ff,#5f,#3a,#3a,#c6,#a3,#b2,#32,#3a,#c6,#c9
av_limit18q:
 ASSERT $<=#6d00
 ENT
 ASSERT $<=#8f00
