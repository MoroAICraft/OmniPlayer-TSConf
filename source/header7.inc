 ; The file arena has not been borrowed yet. Scratch #D1 is private
 ; until the two driver halves have been copied in load7.
header7:
    xor a
    ld (title7),a
    ld a,(rt_format)
    cp 40
    ret z
    call pool6
    ld a,(rt_format)
    cp 43
    jr nc,.stream
    ld b,20
    cp 41
    jr z,.mod
    ld b,28
.mod:
    ld a,(prefs6+6)
    ld hl,prefs6+7
    cp (hl)
    jr z,.measure
    push bc
    call rt_map3
    pop bc
    ld hl,#c000
    ld de,title7
.next:
    ld a,(hl)
    or a
    jr z,.end
    cp 32
    jr c,.space
    cp 127
    jr c,.put
.space:
    ld a,32
.put:
    ld (de),a
    inc de
    inc hl
    djnz .next
.end:
    xor a
    ld (de),a
.measure:
    ld a,(mode10)
    or a
    ret nz
    jp measure13a
.stream:
    call busy_arm
    call .read
    ld hl,#8000
    ld de,id3_7
    ld b,3
    call .compare
    jr nz,.sync
    ; One ID3v2 tag, 28-bit syncsafe size. Skip its footer if present.
    ld ix,#8006
    ld hl,0
    ld de,0
    ld b,4
.tag:
    ld c,7
.bits:
    add hl,hl
    rl e
    rl d
    dec c
    jr nz,.bits
    ld a,(ix)
    bit 7,a
    jp nz,.bad
    or l
    ld l,a
    inc ix
    djnz .tag
    ld bc,10
    ld a,(#8003)
    cp 4
    jr nz,.skip
    ld a,(#8005)
    and 16
    jr z,.skip
    ld c,20
.skip:
    add hl,bc
    jr nc,.notop
    inc de
.notop:
    ld (io7_pos),hl
    ld (io7_pos+2),de
    call .read
.sync:
    ld hl,#8000
    ld a,(hl)
    cp #ff
    jp nz,.bad
    inc hl
    ld a,(hl)
    and #e6
    cp #e2
    jp nz,.type
    ld a,(hl)
    and #18
    cp 8
    jp z,.bad
    inc hl
    ld a,(hl)
    and #0c
    cp #0c
    jp z,.bad
    ld a,(hl)
    and #f0
    cp #f0
    jp z,.bad
.ok:
    call identify8b
    call stream_probe7
    ld hl,0
    ld (io7_pos),hl
    ld (io7_pos+2),hl
    ret
.compare:
    ld a,(de)
    cp (hl)
    ret nz
    inc hl
    inc de
    djnz .compare
    ret
.read:
    ld hl,300
    ld de,#8000
    ld bc,#0148
    call io7_wide
    jr nz,.bad
    ld bc,300
    or a
    sbc hl,bc
    ret z
.bad:
    ld a,9
    jp fail7
.type:
    ld a,11
    jp fail7
id3_7: db "ID3"
title7: ds 29
; These counts are read after a successful init of the corresponding
; locked player. The two MIDI modes have different state layouts.
detail7:
    ld a,(rt_format)
    cp 43
    jp z,detail8b
    cp 40
    jr nz,.module
    ld hl,ntracks7
    ld a,(rt_slot)
    cp 12
    ld a,(#6d12)
    jr z,.track
    ld a,(#647a)
    jr .track
.track:
    cp 1
    jr nz,.format
    ld hl,one_track7
    jr .number
.module:
    ld hl,nchannels7
    ld a,(rt_slot)
    cp 11
    ld a,4
    jr z,.format
    ld a,(rt_format)
    cp 42
    ld a,(#71b1)
    jr nz,.format
    ld a,(#6ff5)
.format:
    or a
    ret z
    cp 100
    ret nc
    ld b,'0'-1
.tens:
    inc b
    sub 10
    jr nc,.tens
    add a,10+'0'
    inc hl
    ld (hl),a
    ld a,b
    cp '0'
    jr z,.number
    dec hl
    ld (hl),a
.number:
    ld (info7),hl
    ret
one_track7: db "1 track | MIDI tempo map",0
ntracks7: db "00 tracks | MIDI tempo map",0
nchannels7: db "00 channels | Tracker tempo",0

; Do not assume that a floating value on F4C1 is a serial adapter.
; A timer response proves OPNA access, not an external MIDI receiver.
opna7:
    ld bc,#f4c1
    in a,(c)
    cp #ff
    jr z,.no
    ld de,#3027
    call .put
    in a,(c)
    and 3
    ret nz
    ld de,#ff24
    call .put
    ld de,#0325
    call .put
    ld de,#0527
    call .put
    call delay6
    in a,(c)
    and 3
    cp 1
    push af
    ld de,#3027
    call .put
    pop af
    ret
.no:
    or 1
    ret
.put:
    out (c),e
    call delay6
    inc b
    out (c),d
    dec b
    jp delay6

; Window 2 now contains the regular FAT reader. Advance only through
; unread contiguous sectors in this cluster, so nextsector still sees
; each FAT edge, bad cluster and cycle. Do not fetch skipped payload.
skip7:
    ld a,(remaining)
    cp 2
    ret c
    ld hl,(io7_pos+1)
    ld de,(io7_idx+1)
    or a
    sbc hl,de
    ld a,(io7_pos+3)
    ld de,io7_idx+3
    ld b,a
    ld a,(de)
    ld c,a
    ld a,b
    sbc a,c
    ret c
    or h
    jr nz,.move
    ld a,l
    cp 2
    ret c
.move:
    ld hl,remaining
    dec (hl)
    ld hl,(lba)
    inc hl
    ld (lba),hl
    ld a,h
    or l
    jr nz,.index
    ld hl,(lba+2)
    inc hl
    ld (lba+2),hl
.index:
    ld hl,io7_idx+1
    inc (hl)
    inc (hl)
    jr nz,skip7
    inc hl
    inc (hl)
    jr nz,skip7
    inc hl
    inc (hl)
    jr skip7

; The GS firmware command #11 reads an internal I/O port. Query
; GSCFG0 like the VS loader's own checkifngs, BEFORE any code upload.
; Read-only hardware test independent of YM, SAA, OPL and board layout.
stream_probe7:
    call busy_stop
    in a,(#bb)
    and #81
    jr nz,.absent
    ld a,#0f
    out (#b3),a
    ld a,#11
    out (#bb),a
    ; Wait for command clear + fresh reply. A busy firmware may be
    ; returning from the last track. A single query, bounded by VBlank.
    call busy_arm
    ld e,250
.next:
    ld bc,1024
.poll:
    in a,(#bb)
    and #81
    cp #80
    jr z,.answer
    dec bc
    ld a,b
    or c
    jr nz,.poll
    halt
    dec e
    jr nz,.next
    call busy_stop
.absent:
    ld a,8
    jp fail7
.answer:
    in a,(#b3)
    call busy_stop
    cp #ff
    ret nz
    jr .absent

; Only the D0 RAM copy, only when sending the existing NeoGS player.
; The original 38-byte handler saved BC even when no data could be
; sent. Keep the 32-byte DREQ protocol and all registers untouched
; while waiting. The entry and the CALL to #40ca stay at the same PC.
mp3_upload7:
    ld a,(rt_format)
    cp 41
    jp z,gs_track7
    cp 43
    ret nz
    ld hl,ngs_irq7
    ld de,#4f2e
    ld bc,38
    ldir
    jp gsPatch8
ngs_irq7:
    push af
    ld a,h
    cp #7f                 ; page limit, or the current H during Pause
    jr z,.skip
    nop
    ld a,d
    sub h
    and #7f
    cp 3
    jr c,.skip
    in a,(#12)
    rrca
    jr nc,.skip
    push bc
    ld b,32
.send:
    ld a,(hl)
    out (#14),a
    inc hl
    djnz .send
    bit 7,h
    call z,#40ca
    pop bc
.skip:
    pop af
    ei
    ret
    assert $-ngs_irq7==38


; Record the two commands as they go to the board. The byte at #5aec
; is owned by the original load routine (zero, or 1 after command 30).
; Enable this only on slot 11/format 41, in the per-track RAM copy.
gs_track7:
    ; The MOD player runs in GS ROM. After its regular reset, skip
    ; the decoder upload/probe. #52d6 is FF in this fresh image, and
    ; #41f3 restores IX and selects the original GS-only init path.
    ld hl,#41f3
    ld (#41db),hl
    ld a,#cd
    ld (#43cb),a
    ld (#43de),a
    ld hl,.close
    ld (#43cc),hl
    ld hl,.start
    ld (#43df),hl
    xor a
    ld (#43ce),a
    ld (#43e1),a
    ret
.close:
    ld a,#d2
    jr .command
.start:
    ld a,#31
.command:
    ; Called in the interruptible MOD prepare phase. An Esc has to
    ; see the state corresponding to the actual last command.
    di
    ld (#5aec),a
    out (#bb),a
    ei
    ret

; Do not ask the ROM to play an interrupted upload. End D1, then
; let the next file do its own init. Use the original F4 recovery
; if the card does not acknowledge the command. No disk handle to close.
cancel_upload7:
    ld a,(rt_cancel)
    or a
    jp z,rt_stop
    ld a,(ready7)
    or a
    jp nz,rt_stop
    ld a,(live6)
    or a
    ret z
    ld a,(rt_slot)
    cp 11
    jp nz,rt_stop
    ld a,(rt_format)
    cp 41
    jp nz,rt_stop
    ld a,(#5aec)
    cp #31
    jp z,rt_stop
    xor a
    ld (live6),a
    ld a,(#5aec)
    cp 1
    jr nz,.done
    call .wait
    jr nz,.cold
    ld a,#d2
    out (#bb),a
    call .wait
    jr z,.done
.cold:
    ld a,#f4
    out (#bb),a
    call .wait
.done:
    ld bc,#20af
    ld a,6
    out (c),a
    ret
.wait:
    ld bc,0
.loop:
    in a,(#bb)
    and #81
    ret z
    dec bc
    ld a,b
    or c
    jr nz,.loop
    inc a
    ret
