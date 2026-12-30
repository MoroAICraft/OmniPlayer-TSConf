; Bounded timing readers from duration_remaining_20261102/source.
; Adapted for direct RAM staging, raw musical ticks and the TS stack.
; Sequential decoder skips register payload in bulk. All state crossing a
; 16-K boundary is explicit; no system calls on the analysis stack.
fmStreamScan
.header
 ld a,(fmHeader)
 cp 7
 jp nc,.pending
 call fmStreamByte
 jp c,fmStreamMore
 ld e,a
 ld a,(fmHeader)
 cp 4
 jp nc,.string
 push hl
 ld hl,fmMagic
 add a,l
 ld l,a
 jp nc,.signature
 inc h
.signature
 ld a,e
 cp (hl)
 pop hl
 jp nz,fmStreamBad
 jp .headerNext
.string
 ld a,e
 or a
 jp nz,.header
.headerNext
 push hl
 ld hl,fmHeader
 inc (hl)
 pop hl
 jp .header
.pending
 ld a,(fmPending)
 or a
 jp z,fmStreamMain
 bit 7,a
 jp nz,fmStreamWait
 jp fmStreamConsume
fmStreamByte
 ld a,b
 or c
 scf
 ret z
 ld a,(hl)
 inc hl
 dec bc
 or a
 ret
fmStreamMore
 or a
 ret
fmStreamBad
 scf
 ret
fmStreamMain
 ld a,(durKind)
 cp 11
 jp z,fmScanTFD
 jp fmScanTFM
fmScanTFD
 ld a,b
 or c
 ret z
 ld a,(hl)
 inc hl
 dec bc
 cp #ff
 jp z,fmStreamOne
 cp #fe
 jp z,fmStreamWait
 cp #fb
 jp z,fmStreamEnd
 cp #fa
 jp z,.loop
 cp #fc
 jp nc,fmScanTFD
 ld a,b
 or c
 jp z,fmStreamPendingOne
 inc hl
 dec bc
 jp fmScanTFD
.loop
 ld a,2
 ld (fmFlags),a
 jp fmScanTFD
fmScanTFM
 ld a,b
 or c
 ret z
 ld a,(hl)
 inc hl
 dec bc
 cp #ff
 jp z,fmStreamOne
 cp #fe
 jp z,fmStreamWait
 cp #fc
 jp z,fmStreamTfmEnd
 cp #c0
 jp nc,fmScanTFM
 cp #14
 jp z,.loop
 cp #2a
 jp c,.low
 cp #30
 jp c,fmScanTFM
 cp #a4
 jp c,.skipOne
 cp #a7
 jp nc,.skipOne
 ld a,2
 jp fmStreamConsume
.low
 cp #0e
 jp c,.skipOne
 cp #14
 jp c,fmScanTFM
.skipOne
 ld a,b
 or c
 jp z,fmStreamPendingOne
 inc hl
 dec bc
 jp fmScanTFM
.loop
 push hl
 ld hl,(fmTicks)
 ld (fmLoopTicks),hl
 ld hl,(fmTicks+2)
 ld (fmLoopTicks+2),hl
 pop hl
 jp fmScanTFM
fmStreamPendingOne
 ld a,1
 ld (fmPending),a
 or a
 ret
fmStreamConsume
 ld e,a
.next
 ld a,b
 or c
 jp z,.more
 inc hl
 dec bc
 dec e
 jp nz,.next
 xor a
 ld (fmPending),a
 jp fmStreamMain
.more
 ld a,e
 ld (fmPending),a
 or a
 ret
fmStreamWait
 call fmStreamByte
 jp c,.pending
 ld e,a
 xor a
 ld (fmPending),a
 push hl
 ld a,(durKind)
 cp 11
 ld a,e
 jp z,.tfd
 add a,2
 ld l,a
 ld h,0
 inc hl
 jp .add
.tfd
 ld l,a
 ld h,0
 inc hl
 inc hl
 inc hl
.add
 call fmAddTicks
 pop hl
 ret c
 jp fmStreamMain
.pending
 ld a,#80
 ld (fmPending),a
 or a
 ret
fmStreamTfmEnd
 push hl
 ld hl,(fmTicks)
 ld de,(fmLoopTicks)
 or a
 sbc hl,de
 jp nz,.good
 ld hl,(fmTicks+2)
 ld de,(fmLoopTicks+2)
 or a
 sbc hl,de
 jp nz,.good
 pop hl
 scf
 ret
.good
 pop hl
fmStreamEnd
 ld a,1
 ld (fmDone),a
fmStreamOne
 push hl
 ld hl,1
 call fmAddTicks
 pop hl
 ret c
 ld a,(fmDone)
 or a
 ret nz
 jp fmStreamMain

fmAddTicks
 ld de,(fmTicks)
 add hl,de
 ld (fmTicks),hl
 ld hl,(fmTicks+2)
 jp nc,.high
 inc hl
.high
 ld (fmTicks+2),hl
 ld a,h
 or a
 jp nz,.bad
 ld a,l
 cp 4
 ccf
 ret
.bad
 scf
 ret

; Six independent native TFC command streams. Time jumps over skip commands;
; block counts follow decoder invocations, not the skipped musical frames.
fmTfc
 ld hl,(fmFileSize)
 ld de,22
 or a
 sbc hl,de
 ret c
 ld hl,#8000
 ld de,fmTfcMagic
 ld b,6
.signature
 ld a,(de)
 cp (hl)
 jp nz,.bad
 inc hl
 inc de
 djnz .signature
 ld a,2
 ld (fmFlags),a
 ld a,(#8009)
 cp 50
 jp z,.rate
 cp 60
 jp nz,.bad
 ld a,#42
 ld (fmFlags),a
.rate
 ld a,4
 ld (fmBudget+2),a
 xor a
 ld (fmBudget),a
 ld (fmBudget+1),a
 ld (fmChannel),a
.channel
 ld a,(fmChannel)
 add a,a
 add a,10
 ld l,a
 ld h,0
 ld (fmPos),hl
 call fmByte
 ret c
 ld e,a
 call fmByte
 ret c
 ld d,a
 ld (fmPos),de
 xor a
 ld (fmBlock),a
 ld (fmDone),a
 ld (fmDepth),a
 ld hl,fmTicks
 ld b,8
.zero
 ld (hl),a
 inc hl
 djnz .zero
 ld hl,#ffff
 ld (fmLoopAddress),hl
.frame
 ld a,(fmBlock)
 or a
 jp z,.decode
 dec a
 ld (fmBlock),a
 jp nz,.decode
 ld hl,(fmBlockReturn)
 ld (fmPos),hl
.decode
 ld hl,1
 ld (fmWait),hl
 call fmTfcFrame
 ret c
 ld hl,(fmWait)
 call fmAddTicks
 ret c
 ld a,(fmDone)
 or a
 jp z,.frame
 ld hl,(fmTicks)
 ld de,(fmMaxTicks)
 or a
 sbc hl,de
 ld hl,(fmTicks+2)
 ld de,(fmMaxTicks+2)
 sbc hl,de
 jp c,.nextChannel
 ld hl,(fmTicks)
 ld (fmMaxTicks),hl
 ld hl,(fmTicks+2)
 ld (fmMaxTicks+2),hl
.nextChannel
 ld hl,fmChannel
 inc (hl)
 ld a,(hl)
 cp 6
 jp c,.channel
 ld hl,(fmMaxTicks)
 ld (fmTicks),hl
 ld hl,(fmMaxTicks+2)
 ld (fmTicks+2),hl
 or a
 ret
.bad
 scf
 ret

fmTfcFrame
 ld hl,fmDepth
 inc (hl)
 ld a,(hl)
 cp 17
 jp nc,fmTfcBad
.command
 call fmByte
 jp c,fmTfcExit
 cp #7e
 jp z,.begin
 cp #7f
 jp z,.end
 cp #bf
 jp z,.far
 cp #ff
 jp z,.near
 cp #d0
 jp z,.block
 cp #e0
 jp nc,.skip
 cp #c0
 jp nc,fmTfcGood
 ld b,a
 and #3e
 ld c,a
 ld a,b
 and 1
 add a,a
 add a,c
 ; Payload values do not affect timing. Validate and advance once.
 ld e,a
 ld d,0
 ld hl,(fmPos)
 add hl,de
 ld (fmPos),hl
 ld de,(fmFileSize)
 or a
 sbc hl,de
 jp c,fmTfcGood
 jp nz,fmTfcBad
 jp fmTfcGood
.begin
 ld hl,(fmPos)
 ld (fmLoopAddress),hl
 ld hl,(fmTicks)
 ld (fmLoopTicks),hl
 ld hl,(fmTicks+2)
 ld (fmLoopTicks+2),hl
 jp .command
.end
 ld hl,(fmLoopAddress)
 bit 7,h
 jp nz,fmTfcBad
 ld hl,(fmTicks)
 ld de,(fmLoopTicks)
 or a
 sbc hl,de
 jp nz,.ended
 ld hl,(fmTicks+2)
 ld de,(fmLoopTicks+2)
 or a
 sbc hl,de
 jp z,fmTfcBad
.ended
 ld a,1
 ld (fmDone),a
 jp fmTfcGood
.far
 call fmByte
 jp c,fmTfcExit
 ld b,a
 jp .reference
.near
 ld b,#ff
.reference
 call fmByte
 jp c,fmTfcExit
 ld c,a
 ld hl,(fmPos)
 push hl
 add hl,bc
 ld (fmPos),hl
 call fmTfcFrame
 pop hl
 ld (fmPos),hl
 jp fmTfcExit
.block
 call fmByte
 jp c,fmTfcExit
 ld (fmBlock),a
 call fmByte
 jp c,fmTfcExit
 ld b,a
 call fmByte
 jp c,fmTfcExit
 ld c,a
 ld hl,(fmPos)
 ld (fmBlockReturn),hl
 add hl,bc
 ld (fmPos),hl
 jp .command
.skip
 neg
 ld l,a
 ld h,0
 ld (fmWait),hl
fmTfcGood
 or a
 jp fmTfcExit
fmTfcBad
 scf
fmTfcExit
 push af
 ld hl,fmDepth
 dec (hl)
 pop af
 ret

fmByte
 ; CF=error, A=byte. Preserve BC/DE/HL. Only owned page IDs can be mapped.
 push bc,de,hl
 ld hl,fmBudget
 ld a,(hl)
 sub 1
 ld (hl),a
 jp nc,.budgetOK
 inc hl
 ld a,(hl)
 sub 1
 ld (hl),a
 jp nc,.budgetOK
 inc hl
 ld a,(hl)
 sub 1
 ld (hl),a
 jp c,.bad
.budgetOK
 ld hl,(fmPos)
 ld de,(fmFileSize)
 or a
 sbc hl,de
 jp nc,.bad
 ld hl,(fmPos)
 ld a,h
 and #40
 rlca
 rlca
 ld e,a
 ld a,(fmMapped)
 cp e
 jp z,.read
 ld a,e
 ld (fmMapped),a
 ld hl,fmPages
 add a,l
 ld l,a
 jp nc,.page
 inc h
.page
 ld a,(hl)
 call rt_map2
.read
 ld hl,(fmPos)
 inc hl
 ld (fmPos),hl
 dec hl
 ld a,h
 and #3f
 or #80
 ld h,a
 ld a,(hl)
 or a
 pop hl,de,bc
 ret
.bad
 pop hl,de,bc
 scf
 ret
fmTfcMagic db 'TFMcom'
fmMagic db 'TFMD'
fmStateStart
fmPageCount db 0
fmPages ds 2,0
fmMapped db 0
fmFileSize dw 0
fmRemaining dd 0
fmChunkSize dw 0
fmTicks dd 0
fmLoopTicks dd 0
fmQuot dd 0
fmFlags db 0
fmHeader db 0
fmPending db 0
fmDone db 0
fmBridgeSP dw 0
fmPos dw 0
fmDepth db 0
fmBudget ds 3,0
fmBlock db 0
fmBlockReturn dw 0
fmLoopAddress dw 0
fmMaxTicks dd 0
fmChannel db 0
fmWait dw 0
fmStateEnd
 ASSERT $<=#fc00

sdScan
 ; Any failed bounded read unwinds only this private parse invocation.
 ld (sdParseSP),sp
 ld a,4
 ld (fmBudget+2),a
 ld hl,10
 ld (sdSignature),hl
.search
 ld hl,(sdSignature)
 ld de,(fmFileSize)
 push hl
 ld bc,19
 add hl,bc
 or a
 sbc hl,de
 pop hl
 jp c,.signature
 jp nz,sdAbort
.signature
 ld (fmPos),hl
 ld de,sdMagicSpaced
 ld b,19
 call sdCompare
 jp z,.found
 ld hl,(sdSignature)
 ld (fmPos),hl
 ld de,sdMagicCompact
 ld b,18
 call sdCompare
 jp z,.found
.next
 ld hl,(sdSignature)
 inc hl
 ld (sdSignature),hl
 jp .search
.found
 ld hl,(sdSignature)
 ld de,10
 or a
 sbc hl,de
 ld (sdBase),hl
 ld (fmPos),hl
 ld de,(fmFileSize)
 ex de,hl
 or a
 sbc hl,de
 ld (sdSize),hl
 ld ix,sdTables
 ld b,5
.heads
 call sdWord
 ld a,d
 or a
 jp nz,.minOK
 ld a,e
 cp 10
 jp c,.next
.minOK
 ld hl,(sdSize)
 or a
 sbc hl,de
 jp c,.next
 jp z,.next
 ld hl,(sdBase)
 add hl,de
 ld (ix+0),l
 ld (ix+1),h
 inc ix
 inc ix
 djnz .heads
 ; Match native normalization: bounded order list with a musical position.
 ld hl,(sdTables)
 ld (fmPos),hl
 ld c,0
.validateOrders
 call sdByte
 cp #ff
 jp z,.ordersEnd
 cp #60
 jp nc,.validateOrders
 ld c,1
 jp .validateOrders
.ordersEnd
 ld a,c
 or a
 jp z,.next
 ld hl,(sdTables)
 ld (sdOrder),hl
 ld hl,1
 ld (fmTicks),hl
 ld a,6
 ld (sdSpeed),a
 call sdPosition
 ld a,1
 ld (sdReady),a
.row
 ld iy,sdChannels
 ld b,6
.channel
 push bc
 dec (iy+2)
 jp p,.channelDone
.reload
 ld l,(iy+0)
 ld h,(iy+1)
 ld (fmPos),hl
.command
 call sdByte
 cp #d2
 jp nc,.wait
 cp #51
 jp z,.nextOrder
 cp 15
 jp nc,.command
 inc a
 ld (sdSpeed),a
 jp .command
.nextOrder
 call sdPosition
 jp .reload
.wait
 sub #d2
 ld (iy+2),a
 ld hl,(fmPos)
 ld (iy+0),l
 ld (iy+1),h
.channelDone
 ld de,4
 add iy,de
 pop bc
 djnz .channel
 ld a,(sdSpeed)
 ld l,a
 ld h,0
 call fmAddTicks
 jp c,sdAbort
 jp .row

sdPosition
 ld hl,(sdOrder)
 ld (fmPos),hl
.order
 call sdByte
 cp #ff
 jp z,.end
 cp #fe
 jp z,.loop
 cp #60
 jp nc,.order
 ld hl,(fmPos)
 ld (sdOrder),hl
 ld l,a
 ld h,0
 add hl,hl
 add hl,hl
 ld de,(sdTables+2)
 add hl,de
 ld (fmPos),hl
 ld ix,sdChannels
 ld b,6
.pointers
 call sdWord
 ld hl,(sdBase)
 add hl,de
 jp c,sdAbort
 ld (ix+0),l
 ld (ix+1),h
 ld de,4
 add ix,de
 djnz .pointers
 ret
.loop
 ld a,1
 ld (sdHasLoop),a
 ; Require a completed row in the loop even when FE was seen in Init.
 ; An all-control zero-time loop never returns from the native callback.
 ld hl,(fmTicks)
 ld (sdLoopTicks),hl
 ld hl,(fmTicks+2)
 ld (sdLoopTicks+2),hl
 jp .order
.end
 ld a,(sdReady)
 or a
 jp z,sdAbort
 ld a,(sdHasLoop)
 or a
 jp z,sdAbort
 ld hl,(fmTicks)
 ld de,(sdLoopTicks)
 or a
 sbc hl,de
 jp nz,.done
 ld hl,(fmTicks+2)
 ld de,(sdLoopTicks+2)
 or a
 sbc hl,de
 jp z,sdAbort
.done
 ld sp,(sdParseSP)
 or a
 ret

sdCompare
 call sdByte
 ld c,a
 ld a,(de)
 cp c
 ret nz
 inc de
 djnz sdCompare
 ret
sdWord
 call sdByte
 ld e,a
 call sdByte
 ld d,a
 ret
sdByte
 call fmByte
 ret nc
sdAbort
 ld sp,(sdParseSP)
 scf
 ret
sdMagicSpaced db 'ETracker (C) BY ESI'
sdMagicCompact db 'ETracker(C) BY ESI'
sdStateStart
sdParseSP dw 0
sdSignature dw 0
sdBase dw 0
sdSize dw 0
sdTables ds 10,0
sdOrder dw 0
sdSpeed db 0
sdReady db 0
sdHasLoop db 0
sdLoopTicks dd 0
sdChannels ds 24,0
sdStateEnd
 ASSERT $<=#fc00
; Bounded single-bank MWM first-pass timing; no engine/file writes or I/O.
; HL=raw file base, BC=size<=16384. CF=1 unknown; NC DEHL=ticks50,A=1/2.
; Presets xhzequal=0/1 only. Base-frequency commands remain unknown.
mwScan
 ld (mwReturnSP),sp
 ld (mwBase),hl
 ld a,b
 cp #40
 jp c,.size
 jp nz,mwUnknown
 ld a,c
 or a
 jp nz,mwUnknown
.size
 push hl
 ld h,b
 ld l,c
 ld de,293
 or a
 sbc hl,de
 pop hl
 jp c,mwUnknown
 ld (mwPos),hl
 add hl,bc
 jp c,mwUnknown
 ld (mwEnd),hl
 ld (mwFileEnd),hl
 ld ix,mwMagic
 ld b,6
.magic
 call mwByte
 cp (ix+0)
 jp nz,mwUnknown
 inc ix
 djnz .magic
 call mwByte
 inc a
 jp z,mwUnknown
 ld (mwOrderCount),a
 ld (mwOrdersLeft),a
 ld c,a
 call mwByte
 cp #ff
 ld a,1
 jr z,.loopReady
 ld hl,(mwBase)
 ld de,7
 add hl,de
 ld a,(hl)
 cp c
 jp nc,mwUnknown
 ld a,2
.loopReady
 ld (mwStatus),a
 ld hl,(mwBase)
 ld de,32
 add hl,de
 ld a,(hl)
 cp 3
 jp c,mwUnknown
 cp 26
 jp nc,mwUnknown
 ld (mwSpeed),a
 inc hl
 ld a,(hl)
 cp 2
 jp nc,mwUnknown
 ld (mwRate),a
 ld hl,(mwBase)
 ld de,284
 add hl,de
 ld (mwOrder),hl
 ld (mwPos),hl
 ld a,(mwOrderCount)
 ld b,a
 ld c,0
.maxPattern
 call mwByte
 cp c
 jr c,.notMax
 ld c,a
.notMax
 djnz .maxPattern
 ld a,c
 cp 127
 jp nc,mwUnknown
 inc a
 add a,a
 ld e,a
 ld d,0
 ld hl,(mwPos)
 ld (mwTable),hl
 add hl,de
 ld (mwPos),hl
 ld de,(mwBase)
 or a
 sbc hl,de
 ld de,6
 sbc hl,de
 ld (mwLogicalStart),hl
 call mwByte
 ld c,a
 call mwByte
 ld b,a
 call mwByte
 or a
 jp z,mwUnknown
 ld a,b
 or c
 jp z,mwUnknown
 ld hl,(mwPos)
 ld (mwData),hl
 add hl,bc
 jp c,mwUnknown
 ld (mwDataEnd),hl
 ld (mwPos),hl
 ; Only one loaded bank is accepted; require canonical end block.
 call mwByte
 or a
 jp nz,mwUnknown
 call mwByte
 or a
 jp nz,mwUnknown
 call mwByte
 or a
 jp nz,mwUnknown
 ld hl,(mwLogicalStart)
 add hl,bc
 ld de,#4001
 or a
 sbc hl,de
 jp nc,mwUnknown
 ld hl,(mwData)
 ld de,(mwLogicalStart)
 or a
 sbc hl,de
 ld (mwBias),hl
 ld hl,(mwDataEnd)
 ld (mwEnd),hl
 ld hl,1
 ld (mwTicks),hl
 ld hl,0
 ld (mwTicks+2),hl

mwNextOrder
 ld hl,mwOrdersLeft
 dec (hl)
 ld hl,(mwOrder)
 ld a,(hl)
 inc hl
 ld (mwOrder),hl
 add a,a
 ld e,a
 ld d,0
 ld hl,(mwTable)
 add hl,de
 ld e,(hl)
 inc hl
 ld d,(hl)
 ex de,hl
 ld de,(mwLogicalStart)
 or a
 sbc hl,de
 jp c,mwUnknown
 add hl,de
 ld de,(mwBias)
 add hl,de
 jp c,mwUnknown
 ld (mwPos),hl
 ld a,16
 ld (mwRowsLeft),a
mwRow
 call mwByte
 cp #ff
 jr z,mwRowNoCommand
 ; Skip all 24 sparse event bytes after the three masks. The final
 ; mask's low bit selects the command byte, which is last in the row.
 ld c,0
 call mwByte
 call mwBits
 add a,c
 ld c,a
 call mwByte
 call mwBits
 add a,c
 ld c,a
 call mwByte
 ld (mwLastMask),a
 call mwBits
 add a,c
 ld e,a
 ld d,0
 ld hl,(mwPos)
 add hl,de
 jp c,mwUnknown
 ld (mwPos),hl
 ld de,(mwEnd)
 or a
 sbc hl,de
 jp c,.within
 jp nz,mwUnknown
.within
 ld a,(mwLastMask)
 and 1
 jr z,mwRowNoCommand
 ld hl,(mwPos)
 dec hl
 ld a,(hl)
 or a
 jr z,mwRowNoCommand
 cp 23
 jr c,.tempo
 jp z,mwUnknown ; tempo=2 never reaches the prefetch stage
 cp 24
 jr z,.patternEnd
 cp 77
 jr c,mwRowNoCommand
 cp 211
 jp c,mwUnknown ; changing timer reload/phase needs a separate contract
 jr mwRowNoCommand
.tempo
 neg
 add a,25
 ld (mwSpeed),a
 jr mwRowNoCommand
.patternEnd
 ld a,1
 ld (mwRowsLeft),a
mwRowNoCommand
 ; Initial prefetch is callback 1. The next prefetch is one current
 ; speed later, including a tempo command applied at this row's emit.
 ld a,(mwSpeed)
 ld e,a
 ld d,0
 ld hl,(mwTicks)
 add hl,de
 ld (mwTicks),hl
 jr nc,.noCarry
 ld hl,(mwTicks+2)
 inc hl
 ld (mwTicks+2),hl
.noCarry
 ld hl,mwRowsLeft
 dec (hl)
 jp nz,mwRow
 ld a,(mwOrdersLeft)
 or a
 jp nz,mwNextOrder
 ld hl,(mwTicks)
 ld de,(mwTicks+2)
 ld a,(mwStatus)
 or a
 ret

mwByte
 ld hl,(mwPos)
 ld de,(mwEnd)
 or a
 sbc hl,de
 jp nc,mwUnknown
 add hl,de
 ld a,(hl)
 inc hl
 ld (mwPos),hl
 ret
mwBits
 ld e,a
 ld d,0
 ld hl,mwBitCount
 add hl,de
 ld a,(hl)
 ret
mwUnknown
 ld sp,(mwReturnSP)
 scf
 ret
mwMagic db 'MBMS',#10,8
mwBitCount
 DUP 256, mwValue
 db ((mwValue>>0)&1)+((mwValue>>1)&1)+((mwValue>>2)&1)+((mwValue>>3)&1)+((mwValue>>4)&1)+((mwValue>>5)&1)+((mwValue>>6)&1)+((mwValue>>7)&1)
 EDUP
mwReturnSP dw 0
mwBase dw 0
mwPos dw 0
mwEnd dw 0
mwFileEnd dw 0
mwOrder dw 0
mwTable dw 0
mwLogicalStart dw 0
mwData dw 0
mwDataEnd dw 0
mwBias dw 0
mwTicks dd 0
mwNumerator dd 0
mwDivisor dw 0
mwOrderCount db 0
mwOrdersLeft db 0
mwRowsLeft db 0
mwStatus db 0
mwRate db 0
mwSpeed db 0
mwLastMask db 0
mwScannerEnd
