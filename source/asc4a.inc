; Based on the ASC115 row decoder from lc3r1/source/tracker_duration.asm.
; Staged bytes are already at 8000, not opened again through NedoOS.
; Do not publish an initial delay for the final stop-only callback.
asc_scan4a:
 ld hl,(rt_size)
 ld de,#8000
 add hl,de
 ld (trackerEndLC3),hl
 xor a
 ld (trackerErrorLC3),a
 ld hl,0
 ld (durationTotalLC3),hl
 ld (durationTotalLC3+2),hl
 ld hl,#8000
 ld (ascBudget4a),hl
trackerAscInitLC3
 ld a,(#8000)
 ld (trackerTempoLC3),a
 ld a,1
 call trackerAscHeaderLC3
 jr nc,trackerOrderLC3
 xor a
 call trackerAscHeaderLC3
 ret c
 jr trackerOrderLC3
trackerAscHeaderLC3
 ld e,a
 ld d,0
 ld hl,#8007
 add hl,de
 ld a,(hl)
 or a
 scf
 ret z
 cp 101
 ccf
 ret c
 ld (trackerOrdersLeftLC3),a
 xor a
 ld (trackerOrdersLeftLC3+1),a
 inc hl
 ld (trackerOrderPtrLC3),hl
 push hl
 ld a,(trackerOrdersLeftLC3)
 ld c,a
 ld b,0
 add hl,bc
 ld (trackerHeaderEndLC3),hl
 ld hl,#8001
 add hl,de
 call trackerWordLC3
 ld hl,#8000
 add hl,de
 ld (trackerPatternsLC3),hl
 ld de,(trackerHeaderEndLC3)
 or a
 sbc hl,de
 pop hl
 ret c
 ld hl,(trackerPatternsLC3)
 ld de,(trackerEndLC3)
 or a
 sbc hl,de
 ccf
 ret

trackerOrderLC3
 ld a,(trackerOrdersLeftLC3)
 or a
 jp z,trackerSuccessLC3
 ld hl,(trackerOrderPtrLC3)
 call trackerByteLC3
 ld (trackerOrderPtrLC3),hl
 cp 32
 ret nc
 ld l,a
 ld h,0
 add hl,hl
 ld e,l
 ld d,h
 add hl,hl
 add hl,de
.table
 push hl
 ld hl,(trackerOrdersLeftLC3)
 ld a,h
 or l
 pop hl
 ret z
 push hl
 ld hl,(trackerOrdersLeftLC3)
 dec hl
 ld (trackerOrdersLeftLC3),hl
 pop hl
 ld de,(trackerPatternsLC3)
 add hl,de
 ret c
 ld ix,trackerChannelsLC3
 ld b,3
.pointers
 call trackerWordLC3
 push hl
 ld hl,(trackerPatternsLC3)
.absolute
 add hl,de
 ld (ix),l
 ld (ix+1),h
 xor a
 ld (ix+2),a
 ld (ix+3),a
 ld (ix+4),a
.keepSkip
 ld de,5
 add ix,de
 pop hl
 djnz .pointers
 ld a,64
.rows
 ld (trackerRowsLeftLC3),a
trackerRowLC3
 ld ix,trackerChannelsLC3
 ld b,3
.ascEnds
 ld a,(ix+2)
 or a
 jr nz,.channels
 ld l,(ix)
 ld h,(ix+1)
 call trackerByteLC3
 cp 255
 jr nz,.channels
 ld de,5
 add ix,de
 djnz .ascEnds
 jp trackerOrderLC3
.channels
 ld ix,trackerChannelsLC3
 ld b,3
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
 call trackerAscLineLC3
 ld (ix),l
 ld (ix+1),h
 ld a,(ix+3)
 ld (ix+2),a
.next
 ld de,5
 add ix,de
 pop bc
 djnz .channel
 ld a,(trackerErrorLC3)
 or a
 ret nz
 ld a,(trackerTempoLC3)
 or a
 ret z
 ld e,a
 ld d,0
 ld hl,(durationTotalLC3)
 add hl,de
 ld (durationTotalLC3),hl
 jr nc,.rowEnd
 ld hl,(durationTotalLC3+2)
 inc hl
 ld (durationTotalLC3+2),hl
.rowEnd
 ld hl,trackerRowsLeftLC3
 dec (hl)
 jp nz,trackerRowLC3
 jp trackerOrderLC3

trackerAscLineLC3
 ld b,0
.command
 call trackerByteLC3
 cp 255
 jr nz,.notEnd
 dec hl
 xor a
 ld (ix+3),a
 ret
.notEnd
 cp #56
 jr c,.note
 cp #60
 ret c
 cp #a0
 jr nc,.other
 sub #60
 ld (ix+3),a
 jr .next
.other
 cp #e0
 jr c,.next
 jr nz,.noenv
 ld (ix+4),1
 jr .next
.noenv
 cp #f0
 jr nc,.effect
 ld (ix+4),0
 jr .next
.effect
 cp #f4
 jr nz,.parameter
 call trackerByteLC3
 ld (trackerTempoLC3),a
 jr .next
.parameter
 cp #f0
 jr z,.read
 cp #f5
 jr c,.next
 cp #f8
 jr c,.read
 cp #f9
 jr z,.read
 cp #fb
 jr nz,.next
.read
 call trackerByteLC3
.next
 djnz .command
 ld a,1
 ld (trackerErrorLC3),a
 ret
.note
 ld a,(ix+4)
 or a
 ret z
 jp trackerByteLC3

trackerByteLC3
 push de
 ld de,(ascBudget4a)
 ld a,d
 or e
 jr z,.bad
 dec de
 ld (ascBudget4a),de
 ld a,h
 cp #80
 jr c,.bad
 push hl
 ld de,(trackerEndLC3)
 or a
 sbc hl,de
 pop hl
 jr nc,.bad
 ld a,(hl)
 inc hl
 pop de
 ret
.bad
 ld a,1
 ld (trackerErrorLC3),a
 pop de
 xor a
 ret
trackerWordLC3
 call trackerByteLC3
 ld e,a
 call trackerByteLC3
 ld d,a
 ret
trackerSuccessLC3
 ld a,(trackerErrorLC3)
 or a
 ret nz
 ld hl,(durationTotalLC3)
 ld de,(durationTotalLC3+2)
 jp rt_store_length
durationTotalLC3: ds 4
ascBudget4a: dw 0
trackerErrorLC3 db 0
trackerEndLC3 dw 0
trackerHeaderEndLC3 dw 0
trackerTempoLC3 db 0
trackerPatternsLC3 dw 0
trackerOrderPtrLC3 dw 0
trackerOrdersLeftLC3 dw 0
trackerRowsLeftLC3 db 0
trackerChannelsLC3 ds 15
