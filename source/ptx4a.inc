; Bounded PT3 order walker from duration_remaining/candidate8/metadata/ts.asm.
; Independent members only, no OS, checked windows and native end convention.

tsMember
 ld (tsSize),bc
 ld h,b
 ld l,c
 ld de,202
 or a
 sbc hl,de
 jp c,tsUnknown
 ld hl,tsClear
 ld de,tsClear+1
 ld bc,tsClearEnd-tsClear-1
 ld (hl),0
 ldir
 ld hl,#8000
 ld (tsReadBudget),hl
 ld hl,0
 ld (tsTotal),hl
 ld hl,100
 call tsByte
 or a
 jp z,tsUnknown
 ld (tsTempo),a
 ld hl,102
 call tsByte
 ld (tsLoopIndex),a
 call tsWord
 ld (tsTable),de
 ld hl,201
 ld (tsOrder),hl
tsNext
 ld hl,(tsOrder)
 call tsByte
 ld (tsOrder),hl
 cp 255
 jp z,tsDone
 ld c,a
 ; Compiled PT3 order bytes are pattern indices multiplied by3.
.div3
 sub 3
 jr nc,.div3
 add a,3
 jp nz,tsUnknown
 ld hl,(tsOrders)
 inc hl
 ld (tsOrders),hl
 ld a,h
 or a
 jr z,.orderOk
 dec a
 or l
 jp nz,tsUnknown
.orderOk
 IFDEF PAIR_WALK
 ld a,(alco_last)
 sub c
 jp c,tsUnknown
 push af
 ld ix,tsChannels
 ld a,c
 call .member
 pop af
 call .member
 jr tsRow
.member
 ld c,a
 ENDIF
 ld l,c
 ld h,0
 add hl,hl
 ld de,(tsTable)
 add hl,de
 jp c,tsUnknown
 IFNDEF PAIR_WALK
 ld ix,tsChannels
 ENDIF
 ld b,3
.pointers
 call tsWord
 ld (ix),e
 ld (ix+1),d
 ld de,4
 add ix,de
 djnz .pointers
 IFDEF PAIR_WALK
 ret
 ENDIF
tsRow
 ld a,(tsChannels+2)
 or a
 jr nz,.channels
 ld hl,(tsChannels)
 call tsByte
 or a
 jp z,tsNext
.channels
 ld hl,(tsRows)
 inc hl
 ld (tsRows),hl
 ld a,h
 cp #20
 jp nc,tsUnknown
 ld ix,tsChannels
 IFDEF PAIR_WALK
 ld b,6
 ELSE
 ld b,3
 ENDIF
.channel
 push bc
 ld a,(ix+2)
 or a
 jr z,.parse
 dec (ix+2)
 jr .next
.parse
 ld l,(ix)
 ld h,(ix+1)
 call tsLine
 ld (ix),l
 ld (ix+1),h
 ld a,(ix+3)
 ld (ix+2),a
.next
 ld de,4
 add ix,de
 pop bc
 djnz .channel
 ld a,(tsTempo)
 ld c,a
 ld b,0
 ld hl,(tsTotal)
 add hl,bc
 ld (tsTotal),hl
 jp nc,tsRow
 ld hl,(tsTotal+2)
 inc hl
 ld (tsTotal+2),hl
 ld a,h
 cp 4
 jp nc,tsUnknown
 jp tsRow

tsLine
 xor a
 ld (tsEffectCount),a
 ld b,0
.command
 push bc
 call tsByte
 cp 16
 jr nc,.normal
 ld e,a
 ld a,(tsEffectCount)
 cp 16
 jp nc,tsUnknown
 push hl
 ld l,a
 ld h,0
 ld bc,tsEffects
 add hl,bc
 ld (hl),e
 pop hl
 inc a
 ld (tsEffectCount),a
 jr .next
.normal
 cp 32
 jr c,.combined
 cp #f0
 jr nc,.combined
 cp #b2
 jr c,.basic
 cp #c0
 jr c,.combined
.basic
 cp #50
 jr c,.next
 cp #b0
 jr c,.done
 cp #c0
 jr z,.done
 cp #d0
 jr z,.done
 cp #b1
 jr nz,.next
 call tsByte
 dec a
 ld (ix+3),a
 jr .next
.combined
 ld c,a
 cp #11
 jr c,.sample
 cp #c0
 jr nc,.sample
 call tsByte
 call tsByte
.sample
 ld a,c
 cp #b2
 jr c,.sampleByte
 cp #c0
 jr c,.next
.sampleByte
 call tsByte
.next
 pop bc
 djnz .command
 jp tsUnknown
.done
 pop bc
.effects
 ld a,(tsEffectCount)
 or a
 ret z
 dec a
 ld (tsEffectCount),a
 push hl
 ld e,a
 ld d,0
 ld hl,tsEffects
 add hl,de
 ld a,(hl)
 pop hl
 cp 9
 jr nz,.skip
 call tsByte
 or a
 jp z,tsUnknown
 ld (tsTempo),a
 jr .effects
.skip
 push hl
 ld e,a
 ld d,0
 ld hl,tsEffectLengths
 add hl,de
 ld a,(hl)
 pop hl
 or a
 jr z,.effects
 ld b,a
.bytes
 call tsByte
 djnz .bytes
 jr .effects

tsByte
 push de
 push hl
 ld de,(tsSize)
 or a
 sbc hl,de
 jp nc,tsUnknown
 ld hl,(tsReadBudget)
 ld a,h
 or l
 jr nz,.dec
 jp tsUnknown
.dec
 dec hl
 ld (tsReadBudget),hl
 pop hl
 push hl
tsReadBase
 IFDEF PAIR_WALK
 ld de,#c000
 ELSE
 ld de,0
 ENDIF
 add hl,de
 jp c,tsUnknown
 ld a,(hl)
 pop hl
 inc hl
 pop de
 ret
tsWord
 call tsByte
 ld e,a
 call tsByte
 ld d,a
 ret
tsDone
 ld hl,(tsOrders)
 ld a,h
 or l
 jp z,tsUnknown
 ld hl,(tsTotal)
 ld de,(tsTotal+2)
 IFDEF PAIR_WALK
 ld a,(#c065)
 ld bc,(tsOrders)
 cp c
 jp nz,tsUnknown
 ld a,h
 or l
 or e
 jp z,tsUnknown
 ld (alco_len),hl
 ld a,e
 ld (alco_len+2),a
 ld a,#bc
 call map8
 ld a,1
 ld (#c000+pair_pt),a
 jp home8
 ELSE
 jp rt_store_length
 ENDIF
tsUnknown
 ld sp,(tsReturnSP)
 IFDEF PAIR_WALK
 jp alco_bad
 ELSE
 ret
 ENDIF
tsReturnSP dw 0

tsEffectLengths db 0,3,5,1,1,2,0,0,3,1,0,0,0,0,0,0

tsSize dw 0
tsClear
tsReadBudget ds 2
tsTotal dd 0
tsTempo db 0
tsLoopIndex db 0
tsTable dw 0
tsOrder dw 0
tsOrders dw 0
tsRows dw 0
tsEffectCount db 0
tsEffects ds 16
tsChannels ds 12
 IFDEF PAIR_WALK
 ds 12
 ENDIF
tsClearEnd