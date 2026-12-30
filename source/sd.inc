;; SD1 (Z-controller). Both entry paths boot from an already initialized SD.
;; Only CMD58 (OCR), CMD16 (512-byte length on SDSC) and CMD17 (read).
blk equ #6400
fatbuf equ #6600
pathstack equ #6800     ; 32 frames, 32 bytes each
namebuf equ #6c00
current equ #6e00
block_mode: db 0
spc: db 0
partition: dd 0
device_end: dd -1
part_end: dd 0
fatbase: dd 0
database: dd 0
clusters: dd 0
root: dd 0
cluster: dd 0
remaining: db 0
lba: dd 0
cached: dd -1
sbuf: dw 0
scan_budget: dw 0
fat_count: db 0
dir_level: db 0
cursor: dw 0
viewtop: dw 0
lfnpart: db 0
lfnsum: db 0
mount_end:

release_sd:
    ld a,3
    out (#77),a
    ld a,#ff
    out (#57),a
    ret
; DE:HL = sector number. B=command byte, including start/transmission bits
command:
    call release_sd
    ld a,1
    out (#77),a
    ld a,#ff
    out (#57),a
    ld a,b
    out (#57),a
    ld a,d
    out (#57),a
    ld a,e
    out (#57),a
    ld a,h
    out (#57),a
    ld a,l
    out (#57),a
    ld a,#ff
    out (#57),a
    ld b,24
.loop:
    in a,(#57)
    bit 7,a
    ret z
    djnz .loop
    jp io_error
readblk:
    ld bc,blk
readsector:
    ld (sbuf),bc
    ld a,(disk_id)
    or a
    jp nz,ide_read
    ld a,(block_mode)
    or a
    jr nz,.read
    ld b,9
.scale:
    add hl,hl
    ex de,hl
    adc hl,hl
    jp c,io_error
    ex de,hl
    djnz .scale
.read:
    ld b,#51
    call command
    or a
    jp nz,io_error
    ld de,0
.token:
    in a,(#57)
    cp #fe
    jr z,.start
    cp #ff
    jp nz,io_error
    dec de
    ld a,d
    or e
    jr nz,.token
    jp io_error
.start:
    ld hl,(sbuf)
    ld bc,#0057
    dup 2

    dup 16
    ini
    edup
    jr nz,$-32
    edup
    in a,(#57)
    in a,(#57)
    jp release_sd

; 32-bit unsigned arithmetic, DE:HL += [IX]
add32:
    ld c,(ix+0)
    ld b,(ix+1)
    add hl,bc
    ex de,hl
    ld c,(ix+2)
    ld b,(ix+3)
    adc hl,bc
    ex de,hl
    jp c,io_error
    ret
sub32:
    ld c,(ix+0)
    ld b,(ix+1)
    or a
    sbc hl,bc
    ex de,hl
    ld c,(ix+2)
    ld b,(ix+3)
    sbc hl,bc
    ex de,hl
    ret
mount:
    ld a,(disk_id)
    or a
    jp nz,ide_mount
    ld hl,0
    ld de,0
    ld b,#7a
    call command
    or a
    jp nz,io_error
    in a,(#57)
    and #40
    ld (block_mode),a
    in a,(#57)
    in a,(#57)
    in a,(#57)
    ld a,(block_mode)
    or a
    jr nz,mount_ready
    ld hl,512
    ld b,#50
    call command
    or a
    jp nz,io_error
mount_ready:
    ld hl,#ffff
    ld (cached),hl
    ld (cached+2),hl
    inc hl
    ld d,h
    ld e,l
    ld (partition),hl
    ld (partition+2),hl
    dec hl
    ld (device_end),hl
    ld (device_end+2),hl
    inc hl
    call readblk
    call signature
    call is_bpb
    jr z,.bpb
    ld ix,blk+446
    ld b,4
.find:
    ld a,(ix+4)
    and #ef
    cp 11
    jr z,.part
    cp 12
    jr z,.part
    ld de,16
    add ix,de
    djnz .find
    jp io_error
.part:
    ld l,(ix+8)
    ld h,(ix+9)
    ld e,(ix+10)
    ld d,(ix+11)
    ld (partition),hl
    ld (partition+2),de
    push hl
    push de
    ld l,(ix+12)
    ld h,(ix+13)
    ld e,(ix+14)
    ld d,(ix+15)
    ld ix,partition
    call add32
    ld (device_end),hl
    ld (device_end+2),de
    pop de
    pop hl
    call readblk
    call signature
    call is_bpb
    jp nz,io_error
.bpb:
    ld hl,blk
    ld de,bootid
    ld bc,90
    ldir
    ld a,(blk+13)
    or a
    jp z,io_error
    ld (spc),a
    ld b,a
    dec a
    and b
    jp nz,io_error
    ld a,(blk+16)
    dec a
    cp 2
    jp nc,io_error
    inc a
    ld (fat_count),a
    ld hl,(blk+32)
    ld de,(blk+34)
    ld ix,partition
    call add32
    ld (part_end),hl
    ld (part_end+2),de
    ld hl,(blk+14)
    ld a,h
    or l
    jp z,io_error
    ld de,0
    call add32
    ld (fatbase),hl
    ld (fatbase+2),de
    ld ix,blk+36
.fats:
    call add32
    ld a,(fat_count)
    dec a
    ld (fat_count),a
    jr nz,.fats
    ld (database),hl
    ld (database+2),de
    ld hl,(part_end)
    ld de,(part_end+2)
    ld ix,database
    call sub32
    jp c,io_error
    ld a,(spc)
.div:
    srl a
    jr z,.limit
    srl d
    rr e
    rr h
    rr l
    jr .div
.limit:
    ld (clusters),hl
    ld (clusters+2),de
    ld hl,(blk+44)
    ld de,(blk+46)
    ld (root),hl
    ld (root+2),de
    ld (pathstack),hl
    ld (pathstack+2),de
    ret
is_bpb:
    ld hl,(blk+11)
    ld de,512
    or a
    sbc hl,de
    ret nz
    ld hl,(blk+17)
    ld a,h
    or l
    ret nz
    ld hl,(blk+22)
    ld a,h
    or l
    ret
signature:
    ld hl,(blk+510)
    ld de,#aa55
    or a
    sbc hl,de
    jp nz,io_error
    ret

; Map one cluster, reject underflow, overflow and reserved cluster ids.
open_cluster:
    ld (cluster),hl
    ld (cluster+2),de
    ld a,d
    cp #10
    jp nc,io_error
    ld bc,2
    or a
    sbc hl,bc
    jr nc,.check
    dec de
.check:
    push hl
    push de
    ld ix,clusters
    call sub32
    jp nc,io_error
    pop de
    pop hl
    ld a,(spc)
    ld (remaining),a
.mul:
    srl a
    jr z,.base
    add hl,hl
    rl e
    rl d
    jr .mul
.base:
    ld ix,database
    call add32
    ld (lba),hl
    ld (lba+2),de
    ret
anchor: dd 0
stride: dw 1
period: dw 0
start_cluster:
    ld bc,1
    ld (stride),bc
    dec bc
    ld (period),bc
    ld (anchor),hl
    ld (anchor+2),de
    jp open_cluster
nextsector:
    ld bc,blk
.direct:
    ; The request, including the default after a failure, sets its own
    ; destination. Only the data sector is redirected, never the FAT.
    ld (.dest+1),bc
    ld a,(remaining)
    or a
    jp nz,.read
    ; Brent cycle detection with four bytes of history.
    ld hl,(period)
    ld de,(stride)
    or a
    sbc hl,de
    jr nz,.keep
    ex de,hl
    add hl,hl
    ld (stride),hl
    ld hl,0
    ld (period),hl
    ld hl,cluster
    ld de,anchor
    ld bc,4
    ldir
.keep:
    ld hl,(period)
    inc hl
    ld (period),hl
    ld hl,(cluster)
    ld de,(cluster+2)
    ld b,7
.shr:
    srl d
    rr e
    rr h
    rr l
    djnz .shr
    ld ix,fatbase
    call add32
    ld bc,(cached)
    ld a,h
    cp b
    jr nz,.fetch
    ld a,l
    cp c
    jr nz,.fetch
    ld bc,(cached+2)
    ld a,d
    cp b
    jr nz,.fetch
    ld a,e
    cp c
    jr z,.cached
.fetch:
    ld (cached),hl
    ld (cached+2),de
    ld bc,fatbuf
    call readsector
.cached:
    ld a,(cluster)
    and 127
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    ld bc,fatbuf
    add hl,bc
    ld c,(hl)
    inc hl
    ld b,(hl)
    inc hl
    ld e,(hl)
    inc hl
    ld a,(hl)
    and 15
    ld d,a
    ld h,b
    ld l,c
    cp 15
    jr nz,.more
    ld a,e
    and h
    cp 255
    jr nz,.more
    ld a,l
    cp #f8
    jr c,.more
    scf
    ret
.more:
    call open_cluster
    ld hl,cluster
    ld de,anchor
    ld b,4
    call compare
    jp z,io_error
.read:
    ld hl,remaining
    dec (hl)
    ld hl,(lba)
    ld de,(lba+2)
    ld (lastlba),hl
    ld (lastlba+2),de
    push de
    push hl
.dest:
    ld bc,blk
    call readsector
    pop hl
    pop de
    inc hl
    ld a,h
    or l
    jr nz,.store
    inc de
.store:
    ld (lba),hl
    ld (lba+2),de
    or a
    ret
pathptr:
    ld a,(dir_level)
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld de,pathstack
    add hl,de
    ret

; 16k logical records can occupy 21504 sectors with max-length LFN.
; Keep a finite budget on damaged chains including deleted slots.
bootid equ #6f20
lastlba: dd 0
verify_volume:
    ld hl,(partition)
    ld de,(partition+2)
    call readblk
    ld hl,bootid
    ld de,blk
    ld b,90
    call compare
    jp nz,io_error
    ld hl,#ffff
    ld (cached),hl
    ld (cached+2),hl
    ret

; The stored physical sector and the short directory entry, not the
; printed or case-folded name, bind a selection to its original target.
verify_entry:
    call verify_volume
    ld hl,(current-8)
    ld de,(current-6)
    call readblk
    ld a,(current-4)
    ld l,a
    ld a,(current-3)
    ld h,a
    push hl
    call fingerprint
    pop ix
    ld hl,(current-2)
    or a
    sbc hl,de
    jp nz,io_error
    ld a,(current)
    cp (ix+11)
    jp nz,io_error
    ld a,(current+3)
    cp (ix+20)
    jp nz,io_error
    ld a,(ix+21)
    and 15
    ld hl,current+4
    cp (hl)
    jp nz,io_error
    push ix
    pop hl
    ld de,26
    add hl,de
    ld de,current+1
    ld b,2
    call compare
    jp nz,io_error
    ld de,current+5
    ld b,4
    call compare
    jp nz,io_error
    ret
fingerprint:
    ld de,#1954
    dup 32
    ld a,(hl)
    xor d
    rrca
    add a,e
    ld d,e
    ld e,a
    inc hl
    edup
    ret
catalog:
    ld (scan_sp),sp
    xor a
    ld (lfnpart),a
    ld (truncated),a
    ld (pollcount),a
    ld (has_content),a
    ld hl,0
    ld (items),hl
    ld (files),hl
    ld (runs),hl
    ld hl,#ffff
    ld (scan_budget),hl
    ld hl,#c000
    ld (freeptr),hl
    ld a,(pool)
    ld (poolpage),a
    call pathptr
    ld c,(hl)
    inc hl
    ld b,(hl)
    inc hl
    ld e,(hl)
    inc hl
    ld d,(hl)
    ld h,b
    ld l,c
    ld (arenaId),hl
    ld (arenaId+2),de
    call start_cluster
    call scan_progress
.sector:
    ld hl,(scan_budget)
    dec hl
    ld (scan_budget),hl
    ld a,h
    or l
    jp z,io_error
    call poll_cancel
    ld a,(scan_budget)
    and 7
    call z,scan_progress
    call nextsector
    jp c,finish_index
    ld ix,blk
.entry:
    ld a,(ix+0)
    or a
    jp z,finish_index
    cp #e5
    jr z,.reset
    ld a,(ix+11)
    cp 15
    jr nz,.short
    call lfn
    jr .advance
.short:
    and 8
    jr nz,.reset
    ld a,(ix+0)
    cp '.'
    jr z,.reset
    ld (has_content),a
    call get_name
    bit 4,(ix+11)
    jr nz,.save
    call accept_media
    jr nz,.reset
.save:
    ld hl,(items)
    ld a,h
    cp #40
    jp nc,too_many
    push ix
    call add_record
    pop ix
.reset:
    xor a
    ld (lfnpart),a
.advance:
    ld bc,32
    add ix,bc
    ld a,ixh
    cp high (blk+512)
    jp nz,.entry
    jp .sector

namelen: db 0
get_name:
    ld a,(lfnpart)
    cp 1
    jr nz,.short
    push ix
    pop hl
    xor a
    dup 11
    rrca
    add a,(hl)
    inc hl
    edup
    ld hl,lfnsum
    cp (hl)
    jr nz,.short
    ld hl,namebuf
    ld bc,256
    xor a
    cpir
    jr nz,.short
    dec hl
    ld a,l
    or a
    jr nz,.len
.short:
    ld de,namebuf
    push ix
    pop hl
    ld b,8
    call .component
    ld a,(ix+8)
    cp 32
    jr z,.end
    ld a,'.'
    ld (de),a
    inc de
    push ix
    pop hl
    ld bc,8
    add hl,bc
    ld b,3
    call .component
.end:
    xor a
    ld (de),a
    ld a,e
.len:
    ld (namelen),a
    ret
.component:
    ld a,(hl)
    cp 32
    ret z
    cp #80
    jr c,.plain
    cp #b0
    jr c,.write
    cp #e0
    jr c,.other
    cp #f0
    jr nc,.yo
    sub #30
    jr .write
.yo:
    cp #f2
    jr nc,.other
    sub #30
    jr .write
.other:
    ld a,'?'
.plain:
    call printable
.write:
    ld (de),a
    inc de
    inc hl
    djnz .component
    ret
printable:
    cp 32
    jr c,.bad
    cp 127
    ret c
.bad:
    ld a,'?'
    ret

; UTF-16LE FAT slots. One cell per code unit. namebuf has 261 bytes,
; including up to five padding cells in the 20th slot and the sentinel.
lfn:
    ld a,(ix+0)
    and #bf
    jp z,.fail
    cp 21
    jp nc,.fail
    ld b,a
    ld a,(ix+12)
    or (ix+26)
    or (ix+27)
    jp nz,.fail
    bit 6,(ix+0)
    jr z,.cont
    ld a,(ix+13)
    ld (lfnsum),a
    jr .put
.cont:
    ld a,(lfnpart)
    dec a
    cp b
    jp nz,.fail
    ld a,(lfnsum)
    cp (ix+13)
    jp nz,.fail
.put:
    ld a,b
    ld (lfnpart),a
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    ld d,h
    ld e,l
    add hl,hl
    add hl,de
    add a,l
    ld l,a
    jr nc,.noc
    inc h
.noc:
    ld de,namebuf
    add hl,de
    bit 6,(ix+0)
    jr z,.nos
    ld (hl),0
.nos:
    ld de,-13
    add hl,de
    ex de,hl
    ; Most continuation slots contain 13 printable ASCII cells.
    ; A wide, padded or invalid slot retries via the full decoder.
    bit 6,(ix+0)
    jp nz,.slow
    push de
    push ix
    pop hl
    inc hl
    xor a
    dup 5
    ldi
    or (hl)
    inc hl
    edup
    inc hl
    inc hl
    inc hl
    dup 6
    ldi
    or (hl)
    inc hl
    edup
    inc hl
    inc hl
    dup 2
    ldi
    or (hl)
    inc hl
    edup
    pop de
    or a
    jr nz,.slow
    ld h,d
    ld l,e
    dup 13
    ld a,(hl)
    sub 32
    cp 95
    jr nc,.slow
    inc hl
    edup
    ret
.slow:
    push ix
    pop hl
    inc hl
    ld b,5
    call .letters
    inc hl
    inc hl
    inc hl
    ld b,6
    call .letters
    inc hl
    inc hl
    ld b,2
.letters:
    ld a,(hl)
    inc hl
    ld c,a
    ld a,(hl)
    inc hl
    or a
    jr nz,.wide
    ld a,c
    or a
    jr z,.keep
    cp 127
    jr nc,.other
    cp 32
    jr c,.other
.keep:
    ld (de),a
    inc de
    djnz .letters
    ret
.wide:
    cp 4
    jr nz,.other
    ld a,c
    sub 16
    cp 64
    jr nc,.extra
    add a,128
    jr .keep
.extra:
    ld a,c
    cp 1
    ld a,192
    jr z,.keep
    ld a,c
    cp #51
    ld a,193
    jr z,.keep
.other:
    ld a,'?'
    jr .keep
.fail:
    xor a
    ld (lfnpart),a
    ret
