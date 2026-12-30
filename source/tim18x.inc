 MACRO emit18x counter,reload,level,xoff,yoff,resume,pre,fetch,nextpc
 ex af,af'
 exx
 ld a,(level)
 ld c,a
 ld a,(xoff)
 ld b,a
 ld a,(yoff)
 call pulse
 jr nc,.ok
 ld de,resume
 ld bc,pre
 ld a,fetch
 jp leave
.ok:
 ld a,(reload)
 exx
 ld counter,a
 ex af,af'
 xor a
 inc a
 dec a
 jp nextpc
 ENDM
 ; TS-18x. Two Q2 counters. Match instructions only, omitting the
 ; live periods, pulse levels and durations. Re-test on every entry.
 ; The complete body is in 8000..BFFF. No guest stack tricks or direct
 ; execution. Split pulses, drum exits and small budgets go to slot 13.
 MACRO tim18x raw,site
 DISP #6800
entry:
 ld hl,site+1
 or a
 sbc hl,de
 jp nz,#7b5a
 call active
 jp nz,#7b5a
 push de
 ld hl,site
 ld de,mask
 call inspect
 IF !raw
 jr nz,.failA
 ld hl,#870a
 ld de,percussion
 call inspect
.failA:
 ENDIF
 IF raw
 jr nz,.fail
 ld hl,#a62f
 ld de,tail
 call inspect
.fail:
 ENDIF
 pop de
 jp nz,#7b5a
 ld a,4
 call budget
again:
 ; Eight iterations with no I/O, carry preserved for DEC in the first
 ; kernel. 8*76 or 4*(90+138) T never straddles the slice at H>=4.
 ld a,h
 cp 4
 jr c,scalar
 exx
 ld a,8
 cp b
 jr nc,one
 cp c
 jr nc,one
 cp d
 jr nc,one
 cp e
 jr nc,one
 cp h
 jr nc,one
 IF raw
 ld a,(#a630)
 cp 5
 jr c,one
 ld a,l
 cp 5
 jr c,one
 sub 4
 ld l,a
 ld a,(#a630)
 sub 4
 ld (#a630),a
 ELSE
 cp l
 jr nc,one
 ENDIF
 ld a,c
 sub 8
 ld c,a
 ld a,d
 sub 8
 ld d,a
 ld a,e
 sub 8
 ld e,a
 ld a,h
 sub 8
 ld h,a
 ld a,b
 sub 8
 ld b,a
 IF raw
 ; If last B was odd the last instruction affecting F was AND 1.
 and 1
 jr nz,.ev
 inc a
 and a
 jr .set
.ev:
 ld a,(#a630)
 inc a
 dec a
.set:
 ex af,af'
 exx
 ld bc,912
 ld a,120
 ELSE
 ld a,l
 sub 7
 ld l,a
 ex af,af'
 dec l
 ex af,af'
 exx
 ld bc,608
 ld a,104
 ENDIF
 or a
 sbc hl,bc
 add a,iyl
 ld iyl,a
 ld a,h
 or a
 jp nz,again
 ld de,site
 jp exit
scalar:
 exx
one:
 ex af,af'
 dec c
 jp z,edgeC
decD:
 dec d
 jp z,edgeD
decE:
 dec e
 jp z,edgeE
decH:
 dec h
 jp z,edgeH
next:
 IF raw
 ld a,b
 and 1
 jr z,.even
 djnz .odd
 ex af,af'
 exx
 ld de,#a60f
 ld bc,85
 ld a,12
 jr leave
.odd:
 ex af,af'
 exx
 ld bc,90
 ld a,12
 jr more
.even:
 dec l
 jr z,.drum
 ld a,(#a630)
 dec a
 ld (#a630),a
 jr z,.tick
 dec b
 ; B even implies DJNZ taken. Restore flags of DEC A (carry=0).
 inc a
 dec a
 ex af,af'
 exx
 ld bc,138
 ld a,18
 jr more
.tick:
 ex af,af'
 exx
 ld de,#a638
 ld bc,125
 ld a,17
 jr leave
.drum:
 ex af,af'
 exx
 ld de,#a611
 ld bc,81
 ld a,12
 ELSE
 dec l
 jr z,.drum
 djnz .taken
 ex af,af'
 exx
 ld de,#8753
 ld bc,71
 ld a,13
 jr leave
.taken:
 ex af,af'
 exx
 ld bc,76
 ld a,13
 jr more
.drum:
 ld a,(#870b)
 ld l,a
 ld a,(#870d)
 inc a
 and 3
 ld (#870d),a
 jr z,.hit
 djnz .blank
 ex af,af'
 exx
 ld de,#8753
 ld bc,124
 ld a,19
 jr leave
.blank:
 ex af,af'
 exx
 ld bc,129
 ld a,19
 jr more
.hit:
 ex af,af'
 exx
 ld a,(#8718)
 ld c,a
 ld a,(#871c)
 ld b,a
 ld a,(#8725)
 call pulse
 jr c,.split
 exx
 ex af,af'
 xor a
 inc a
 dec a
 djnz .beat
 ex af,af'
 exx
 ld de,#8753
 ld bc,112
 ld a,18
 jr leave
.beat:
 ex af,af'
 exx
 ld bc,117
 ld a,18
 jr more
.split:
 ld de,#8717
 ld bc,108
 ld a,16
 ENDIF
leave:
 or a
 sbc hl,bc
 add a,iyl
 ld iyl,a
exit:
 ld a,h
 inc a
 ld (#5d3a),a
 ld a,l
 ld iyh,a
 jp #4715
more:
 or a
 sbc hl,bc
 add a,iyl
 ld iyl,a
 ld a,h
 or a
 jp nz,again
 ld de,site
 jr exit
 ; All four countdowns end just after DEC on a split, with the original
 ; flags. Read every self-modified operand from the live window.
 IF raw
edgeC:
 emit18x c,#a5ac,#a5a8,#a5ae,#a5b7,#a5a4,4,1,decD
edgeD:
 emit18x d,#a5c5,#a5c1,#a5c7,#a5d0,#a5bd,18,3,decE
edgeE:
 emit18x e,#a5de,#a5da,#a5e0,#a5e9,#a5d6,32,5,decH
edgeH:
 emit18x h,#a5f7,#a5f3,#a5f9,#a602,#a5ef,46,7,next
 ELSE
edgeC:
 emit18x c,#879d,#879f,#87a3,#87ac,#8741,4,1,decD
edgeD:
 emit18x d,#8785,#8787,#878b,#8794,#8744,15,3,decE
edgeE:
 emit18x e,#876d,#876f,#8773,#877c,#8747,26,5,decH
edgeH:
 emit18x h,#8755,#8757,#875b,#8764,#874a,37,7,next
 ENDIF
pulse:
 ; A=Y B=X C=level. Y or X=0 means 256. Leave long/split
 ; pulses to the VM. Extra charge = 14*(X+Y)+54 or +69.
 or a
 jr z,.reject
 ld e,a
 ld a,b
 or a
 jr z,.reject
 add a,e
 ret c
 ld d,0
 ld e,a
 push bc
 push hl
 ld l,e
 ld h,d
 add hl,hl
 ld b,h
 ld c,l
 add hl,hl
 add hl,hl
 add hl,hl
 or a
 sbc hl,bc
 IF raw
 ld de,54+138
 ld a,7
 ELSE
 ld de,69+138
 ld a,8
 ENDIF
 add hl,de
 add a,c
 ex de,hl
 pop hl
 or a
 sbc hl,de
 pop bc
 jr c,.low
 ld de,138
 add hl,de
 add a,iyl
 ld iyl,a
 ; Same FE mask as rt_ay_out. Keep a real high interval proportional
 ; to the live width, not two back-to-back OUT instructions.
 ld a,c
 and #10
 out (#fe),a
.delay:
 dup 10
 nop
 edup
 djnz .delay
 xor a
 out (#fe),a
 ret
.low:
 add hl,de
.reject:
 scf
 ret
active:
 ld a,(#470b)
 or a
 ret nz
 ld a,(#44b1)
 cp #80
 ret nz
 ld a,(#4715)
 cp #fd
 ret nz
 ld a,(#5d3a)
 cp 2
 jr c,.small
 xor a
 ret
.small:
 or 1
 ret
inspect:
 ld a,(de)
 inc de
 or a
 ret z
 ld b,a
.byte:
 ld a,(de)
 cp (hl)
 ret nz
 inc hl
 inc de
 djnz .byte
 inc hl
 jr inspect
budget:
 ld c,a
 ld b,0
 ld a,(#5d3a)
 dec a
 ld h,a
 ld a,iyh
 ld l,a
 add hl,bc
 dec iyl
 ret
 ; Common secondary delays, only for this binding and inside Q2.
decA:
 call eligible
 jp nz,#7c0a
 ld a,(hl)
 cp #c2
 jp nz,#7c0a
 call backward
 jp nz,#7c0a
 ld a,4
 call budget
 dec de
 ld bc,14
.loop:
 or a
 sbc hl,bc
 jr c,split
 inc iyl
 inc iyl
 ex af,af'
 dec a
 jr z,.end
 ex af,af'
 jr .loop
.end:
 ex af,af'
 inc de
 inc de
 inc de
 inc de
 jp exit
split:
 add hl,bc
 jp exit
decBC:
 call eligible
 jp nz,#7b4a
 ld a,(hl)
 cp #78
 jp nz,#7b4a
 inc hl
 ld a,(hl)
 cp #b1
 jp nz,#7b4a
 inc hl
 ld a,(hl)
 cp #c2
 jp nz,#7b4a
 call backward
 jp nz,#7b4a
 ld a,6
 call budget
 dec de
 ld bc,24
.loopBC:
 or a
 sbc hl,bc
 jr c,split
 ld a,iyl
 add a,4
 ld iyl,a
 ex af,af'
 exx
 dec bc
 ld a,b
 or c
 exx
 jr z,.endBC
 ex af,af'
 jr .loopBC
.endBC:
 ex af,af'
 ld bc,6
 ex de,hl
 add hl,bc
 ex de,hl
 jp exit
shortB:
 call eligible
 jp nz,#49a5
 ld a,(hl)
 cp #fe
 jp nz,#49a5
 ld a,8
 call budget
 dec de
 ld bc,13
.loopB:
 or a
 sbc hl,bc
 jr c,split
 inc iyl
 exx
 djnz .again
 exx
 ld bc,5
 add hl,bc
 inc de
 inc de
 jp exit
.again:
 exx
 jr .loopB
eligible:
 ld hl,#8001
 or a
 sbc hl,de
 jr z,.lo
 jr nc,.bad
.lo:
 ld hl,#bffa
 or a
 sbc hl,de
 jr c,.bad
 ld h,d
 ld l,e
 jp active
.bad:
 or 1
 ret
backward:
 inc hl
 ld c,(hl)
 inc hl
 ld b,(hl)
 inc bc
 ld h,d
 ld l,e
 or a
 sbc hl,bc
 ret
mask:
 IF raw
 db 5,#0d,#c2,#bc,#a5,#3e
 db 3,#d3,#fe,#0e,1,#3e
 db 8,#3d,#c2,#af,#a5,#af,#d3,#fe,#3e
 db 9,#3d,#c2,#b8,#a5,#15,#c2,#d5,#a5,#3e
 db 3,#d3,#fe,#16,1,#3e
 db 8,#3d,#c2,#c8,#a5,#af,#d3,#fe,#3e
 db 9,#3d,#c2,#d1,#a5,#1d,#c2,#ee,#a5,#3e
 db 3,#d3,#fe,#1e,1,#3e
 db 8,#3d,#c2,#e1,#a5,#af,#d3,#fe,#3e
 db 9,#3d,#c2,#ea,#a5,#25,#c2,#07,#a6,#3e
 db 3,#d3,#fe,#26,1,#3e
 db 8,#3d,#c2,#fa,#a5,#af,#d3,#fe,#3e
 db 17,#3d,#c2,3,#a6,#78,#e6,1,#ca,#10,#a6,#10,#94,#c9,#2d,#c2,#2f,#a6,0
tail:
 db 1,#3e,7,#3d,#32,#30,#a6,#c2,#0d,#a6,0
 ELSE
 db 21,#0d,#28,#59,#15,#28,#3e,#1d,#28,#23,#25,#28,8,#2d,#28,#bb,0,0,#10,#ed,#c9,#26
 db 1,#3e,3,#d3,#fe,#3e,8,#3d,#c2,#5c,#87,#af,#d3,#fe,#3e
 db 8,#3d,#c2,#65,#87,#c3,#4c,#87,#1e
 db 1,#3e,3,#d3,#fe,#3e,8,#3d,#c2,#74,#87,#af,#d3,#fe,#3e
 db 8,#3d,#c2,#7d,#87,#c3,#49,#87,#16
 db 1,#3e,3,#d3,#fe,#3e,8,#3d,#c2,#8c,#87,#af,#d3,#fe,#3e
 db 8,#3d,#c2,#95,#87,#c3,#46,#87,#0e
 db 1,#3e,3,#d3,#fe,#3e,8,#3d,#c2,#a4,#87,#af,#d3,#fe,#3e
 db 7,#3d,#c2,#ad,#87,#c3,#43,#87,0
percussion:
 db 1,#2e,1,#3e,10,#3c,#e6,3,#32,#0d,#87,#c2,#4f,#87,#3e
 db 3,#d3,#fe,#3e,8,#3d,#c2,#1d,#87,#af,#d3,#fe,#3e
 db 7,#3d,#c2,#26,#87,#c3,#4f,#87,0
 ENDIF
limit:
 ASSERT $<=#6c70
 ENT
 ENDM

testTim18x:
 ld hl,#c740
 ld de,imageX18x+X18x.mask-#6800
 call imageX18x+X18x.inspect-#6800
 jr nz,.raw
 ld hl,#c70a
 ld de,imageX18x+X18x.percussion-#6800
 call imageX18x+X18x.inspect-#6800
 ret nz
 ld hl,imageX18x
 ld bc,X18x.limit-#6800
 ld de,X18x.decA
 push de
 ld de,X18x.decBC
 push de
 ld de,X18x.shortB
 jr .bind
.raw:
 ld hl,#e5a3
 ld de,imageR18x+R18x.mask-#6800
 call imageR18x+R18x.inspect-#6800
 ret nz
 ld hl,#e62f
 ld de,imageR18x+R18x.tail-#6800
 call imageR18x+R18x.inspect-#6800
 ret nz
 ld hl,imageR18x
 ld bc,R18x.limit-#6800
 ld de,R18x.decA
 push de
 ld de,R18x.decBC
 push de
 ld de,R18x.shortB
.bind:
 ld (#7211),de
 pop de
 ld (#730c),de
 pop de
 ld (#723e),de
 ld de,#6800
 ld (#720e),de
 ldir
 ld hl,#8880
 ld (#56a4),hl
 ret
imageX18x:
 MODULE X18x
 tim18x 0,#8740
 ENDMODULE
imageR18x:
 MODULE R18x
 tim18x 1,#a5a3
 ENDMODULE
