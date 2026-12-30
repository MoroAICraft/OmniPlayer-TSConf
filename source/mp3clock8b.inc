; Parse only bytes already read by the host. A header may cross a 4K read.
; The ring is indexed by the LAST byte of each complete MPEG audio frame.
; Nothing in this routine changes the decoder argument or the data buffer.
read8b:
    call #528a
    ret nz
    push af
    push bc
    push de
    push hl
    ld a,h
    or l
    jr z,.done
    ld de,(#56dc)
    add hl,de
    ld (blockEnd8),hl
    ex de,hl
    ld a,(broken8)
    or a
    jr nz,.end
    call scan8
.end:
    ld a,(origin8)
    add a,16
    ld (origin8),a
    ld hl,(io7_pos)
    ld de,(#56d4)
    or a
    sbc hl,de
    jr nz,.done
    ld hl,(io7_pos+2)
    ld de,(#56d6)
    sbc hl,de
    jr nz,.done
    ld a,(final8)
    cp 2
    jr z,.length
    ld a,(origin8)
    sub 16
    ld b,a
    ld hl,(blockEnd8)
    ld a,h
    sub #80
    add a,b
    ld (finalPage8),a
    ld a,1
    ld (final8),a
.length:
    ld a,(broken8)
    cp 2
    jr nc,.done
    ld a,1
    ld (exact8),a
.done:
    pop hl
    pop de
    pop bc
    pop af
    ret
scan8:
    ; Before the first audio frame, skip even a multi-bank ID3v2 tag.
    ld de,(gap8+2)
    ld a,d
    or e
    jr z,.loop
    ld hl,(gap8)
    ld bc,4096
    or a
    sbc hl,bc
    ld (gap8),hl
    ret nc
    dec de
    ld (gap8+2),de
    ret
.loop:
    ld de,(blockEnd8)
    ex de,hl
    or a
    sbc hl,de
    ex de,hl                     ; DE = available
    ld bc,(gap8)
    ex de,hl
    or a
    sbc hl,bc
    jr nc,.fits
    ld hl,(gap8)
    ld bc,(blockEnd8)
    add hl,de
    or a
    sbc hl,bc
    ld (gap8),hl
    ret
.fits:
    ex de,hl
    add hl,bc
    ld bc,0
    ld (gap8),bc
    ld a,(pending8)
    or a
    jr z,.gather
    xor a
    ld (pending8),a
    ld a,(skipTag8)
    or a
    jr z,.audio
    xor a
    ld (skipTag8),a
    jr .gather
.audio:
    push hl
    push de
    dec hl
    call frameEnd8
    pop de
    pop hl
.gather:
    ld a,(part8)
    ld c,a
    ld b,0
    push hl
    ld hl,header8
    add hl,bc
    ex de,hl
    pop hl
    ; HL is the current input, DE the position in the 4-byte header.
.byte:
    push de
    ld de,(blockEnd8)
    ld a,h
    cp d
    jr nz,.copy
    ld a,l
    cp e
    jr nz,.copy
    pop de
    ld a,c
    ld (part8),a
    ret
.copy:
    pop de
    ld a,(hl)
    ld (de),a
    inc hl
    inc de
    inc c
    ld a,c
    cp 4
    jr nz,.byte
    xor a
    ld (part8),a
    push hl
    call parseHead8
    pop hl
    jp nc,.loop
    ld a,2
    ld (broken8),a
    ld hl,(header8)
    ld de,#594c                   ; Lyrics3
    or a
    sbc hl,de
    jr nz,.ape
    ld hl,(header8+2)
    ld de,#4952
    jr .tail
.ape:
    ld hl,(header8)
    ld de,#5041
    or a
    sbc hl,de
    jr nz,.id3
    ld hl,(header8+2)
    ld de,#5445                   ; APE tag
.tail:
    or a
    sbc hl,de
    ret nz
    jr .tag
.id3:
    ld hl,(header8)
    ld de,#4154                   ; common 128-byte ID3v1 footer
    or a
    sbc hl,de
    ret nz
    ld a,(header8+2)
    cp 'G'
    ret nz
.tag:
    ld a,1
    ld (broken8),a
    ret
parseHead8:
    ld a,(header8)
    cp #ff
    jr nz,.bad
    ld a,(header8+1)
    and #fe
    ld hl,spec8
    cp (hl)
    jr nz,.bad
    ld a,(header8+2)
    and 12
    ld b,a
    ld a,(index8)
.mod3:
    cp 3
    jr c,.sr
    sub 3
    jr .mod3
.sr:
    add a,a
    add a,a
    cp b
    jr nz,.bad
    ld a,(header8+2)
    and #f0
    rrca
    rrca
    rrca
    ld e,a
    ld d,0
    ld hl,(row8)
    add hl,de
    ld a,(hl)
    inc hl
    ld h,(hl)
    ld l,a
    or h
    jr z,.bad
    ld a,(header8+2)
    bit 1,a
    jr z,.size
    inc hl
.size:
    ld de,4
    or a
    sbc hl,de
    ld (gap8),hl
    ld a,1
    ld (pending8),a
    or a
    ret
.bad:
    scf
    ret

frameEnd8:
    ld a,(origin8)
    add a,h
    xor #80                     ; buffer at #8000
    ld c,a
    ld b,high pageFrames8
    push bc
    call observe8
    pop bc
    ld hl,(partTick8)
    ld de,(inc8)
    add hl,de
    ld de,(sr8)
    jr c,.sub
.next:
    or a
    sbc hl,de
    jr c,.rem
    jr .tick
.sub:
    or a
    sbc hl,de
.tick:
    ld a,(bc)
    inc a
    ld (bc),a
    push hl
    ld hl,sumTick8
    inc (hl)
    jr nz,.ok
    inc hl
    inc (hl)
    jr nz,.ok
    inc hl
    inc (hl)
.ok:
    pop hl
    jr .next
.rem:
    add hl,de
    ld (partTick8),hl
    ret

; Called in the same 50 Hz key loop with #20/#02 mapped. Never gate
; commands on a change in decoder position. No synthetic ticks on pause.
progress8b:
    push de
    ld a,(changed8)
    or a
    jr z,.total
    call update15
    ds 3,0 ; preserve scanner and MOD offsets
.total:
    ld a,(exact8)
    or a
    call nz,refine8
    pop de
    call audioTime8
    ld hl,lead8
    ld a,(hl)
    sub e
    jp pe,.clamp
    jp p,.ok
    cp -50 & 255
    jr nc,.ok
.clamp:
    ld a,-50 & 255
.ok:
    ld (hl),a
    ret
    include "mp3gs8b.inc"

; Return DE=kbps and A=the bitrate index. The two high MPEG1 rates
; use a ninth bit. Rate zero is a free-format stream without a table entry.
getRate8:
    and #f0
    rrca
    rrca
    rrca
    rrca
    ld c,a
    ld a,(index8)
    cp 3
    ld a,c
    jr c,.mpeg1
    add a,16
.mpeg1:
    ld e,a
    ld d,0
    ld hl,bitrates8
    add hl,de
    ld e,(hl)
    cp 13
    jr z,.high
    cp 14
    jr nz,.done
.high:
    inc d
.done:
    ld a,c
    ret
setRate8:
    call getRate8
    ld (baseRate8),a
    ld (rate8b),de
    ret
observe8:
    ld a,(header8+2)
    call getRate8
    ld b,a
    ld a,(baseRate8)
    or a
    jr nz,.compare
    ld a,b
    ld (baseRate8),a
    ld (rate8b),de
    ld a,(header8+3)
    rlca
    rlca
    and 3
    ld (mode8),a
    jr .change
.compare:
    cp b
    jr z,.sum
    ld a,(variable8)
    or a
    jr nz,.sum
    inc a
    ld (variable8),a
.change:
    ld a,1
    ld (changed8),a
.sum:
    ld hl,(rateSum8)
    add hl,de
    ld (rateSum8),hl
    jr nc,.count
    ld hl,(rateSum8+2)
    inc hl
    ld (rateSum8+2),hl
.count:
    ld hl,frameCount8
    inc (hl)
    jr nz,.first
    inc hl
    inc (hl)
    jr nz,.dirty
    inc hl
    inc (hl)
    jr .dirty
.first:
    ld a,(hl)
    cp 16
    ret nz
    inc hl
    ld a,(hl)
    inc hl
    or (hl)
    ret nz
.dirty:
    ld a,(variable8)
    or a
    ret z
    ld (changed8),a
    ret

; The last data block gives an exact complete-frame duration. Rebase the
; progress bar using the same numerator (70*played), leaving playback alone.
refine8:
    xor a
    ld (exact8),a
    ld a,(variable8)
    or a
    jr z,.known
    call makeInfo8
    call rt_info
.known:
    ld hl,(sumTick8)
    ld a,(sumTick8+2)
    cp 44
    ret nc
    or h
    or l
    ret z
    ld a,(sumTick8+2)
    ld (ticks),hl
    ld (tick_hi4),a
    xor a
    ld (approx8),a
    labelat 53,16,5,lengthlabel
.repaint:
    ld hl,#503e
    ld bc,#060f
    ld a,32
    call fill
    call total_time
    ld de,#503e
    ld c,15
    call minutes
    ld hl,#530a
    ld bc,#4602
    xor a
    call fill
    ld bc,(played)
    ld hl,0
    ld de,0
    ld a,70
.mul:
    add hl,bc
    push af
    ld a,(play_hi4)
    adc a,e
    ld e,a
    jr nc,.fits
    inc d
.fits:
    pop af
    dec a
    jr nz,.mul
    ld bc,(ticks)
    ld a,(tick_hi4)
    ld (.high+1),a
    ld a,0
.div:
    push af
    or a
    sbc hl,bc
    ld a,e
.high:
    sbc a,0
    ld e,a
    ld a,d
    sbc a,0
    jr c,.done
    ld d,a
    pop af
    inc a
    cp 70
    jr c,.div
    push af
    jr .draw
.done:
    add hl,bc
    ld a,(tick_hi4)
    adc a,e
    ld e,a
.draw:
    ld (barrem),hl
    ld a,e
    ld (bar_hi4),a
    pop af
    ld hl,#530a
    or a
    jr z,.set
    ld b,a
    ld c,11
    xor a
    call fill
.set:
    ld (barptr),hl
    ret
