; Bounded FAT32 writer. SD1 only, no IDE writes. The input is staged
; in the inactive playlist bank. The index and live list never move.
staging equ #c000
dir_copy equ #e000
fat_copy equ #e200
write_check equ #e400
writing: db 0
w_src: dw 0
w_size: dw 0
w_n: db 0
w_name: dw 0
w_offset: dw 0
w_directory: dd 0
w_fat: dd 0
w_first: dd 0
w_entries: db 0
w_slot: dw 0
w_i: dd 0
w_next: dd 0
w_mirror: dd 0
w_saved: dd 0
lock_card: db 0
; Check before prompting and again just before starting the write.
w_can_save16:
    ld a,(lock_card)
    or a
    ld de,restart_msg
    jp nz,write_stop
    ld a,(disk_id)
    or a
    jp nz,write_ro
    call partial19
    or a
    ret z
    ld de,partial16
    jp write_stop
partial16: db "Partial list. Save disabled.",0
w_beg:
    call w_can_save16
    call verify_volume
    ld a,(bootid+16)
    cp 2
    jp nz,write_ro
    ld hl,(bootid+40)
    ld de,(bootid+42)
    ld a,h
    or l
    or d
    or e
    jp nz,write_ro
    ld hl,(bootid+14)
    ld de,2
    or a
    sbc hl,de
    jp c,write_ro
    ld hl,(device_end)
    ld de,(device_end+2)
    ld ix,part_end
    call sub32
    jp c,write_ro
    ld a,(clusters+3)
    cp 16
    jp nc,write_ro
    ld hl,(bootid+36)
    ld de,(bootid+38)
    ld b,7
.size:
    add hl,hl
    rl e
    rl d
    jp c,write_ro
    djnz .size
    ld ix,clusters
    call sub32
    jp c,write_ro
    ld a,d
    or e
    or h
    jr nz,.ok
    ld a,l
    cp 2
    jp c,write_ro
.ok:
    ld a,1
    ld (writing),a
    ret

; The caller supplies DE:HL = directory, BC = 11-byte SFN. A missing
; target can be appended only at a clean end marker with room for a
; new marker, never at a deleted entry or in an unmapped cluster.
new_file:
    ld (w_name),bc
    ld a,1
    ld (name_lock),a
    call fs_find
    ld a,0
    ld (name_lock),a
    jp z,write_exists
    ld a,(slot_ok)
    or a
    jp z,write_space
    ld a,(lfnpart)
    or a
    jp nz,write_space
    push ix
    pop hl
    ld de,blk+480
    or a
    sbc hl,de
    jp nc,write_space
    ld a,(ix+32)
    or a
    jp nz,write_space
    ld hl,(lastlba)
    ld de,(lastlba+2)
    ld (w_directory),hl
    ld (w_directory+2),de
    push ix
    pop hl
    ld de,dir_copy-blk
    add hl,de
    ld (w_offset),hl
    ld hl,blk
    ld de,dir_copy
    ld bc,512
    ldir
    ; Check space in both FATs. A file never crosses FAT sector
    ; boundaries. Try FAT[0] first, then scan backwards from the last
    ; real cluster. HostFolder packs all used clusters at the front.
    ld a,(spc)
    ld b,a
    ld a,(w_n)
    ld c,0
.need:
    inc c
    sub b
    jr z,.got
    jr nc,.need
.got:
    ld a,c
    ld (w_entries),a
    ld hl,(clusters)
    ld de,(clusters+2)
    inc hl
    ld a,h
    or l
    jr nz,.divide
    inc de
.divide:
    ld b,7
.shr:
    srl d
    rr e
    rr h
    rr l
    djnz .shr
    ld (w_next),hl
    ld (w_next+2),de
    ld hl,0
    ld de,0
.find:
    ld (w_i),hl
    ld (w_i+2),de
    ld ix,bootid+36
    call sub32
    jp nc,write_space
    ld hl,(w_i)
    ld de,(w_i+2)
    ld ix,fatbase
    call add32
    ld (w_fat),hl
    ld (w_fat+2),de
    ld ix,bootid+36
    call add32
    ld (w_mirror),hl
    ld (w_mirror+2),de
    ld bc,fat_copy
    call readsector
    ld hl,(w_fat)
    ld de,(w_fat+2)
    call readblk
    ld hl,fat_copy
    ld de,blk
    call compare_sector
    jp nz,write_ro
    ld hl,(w_i)
    ld de,(w_i+2)
    ld a,h
    or l
    or d
    or e
    ld hl,fat_copy
    ld c,0
    jr nz,.start
    ld a,(fat_copy+7)
    and 12
    cp 12
    jp nz,write_ro
    ld hl,fat_copy+8
    ld c,2
.start:
    ld b,0
.scan:
    ld a,(hl)
    inc hl
    or (hl)
    inc hl
    or (hl)
    inc hl
    or (hl)
    inc hl
    jr z,.free
    ld b,0
    jr .more
.free:
    inc b
    ld a,(w_entries)
    cp b
    jr z,.space
.more:
    inc c
    bit 7,c
    jr z,.scan
.advance:
    ld hl,(w_next)
    ld de,(w_next+2)
    ld a,d
    or e
    or h
    or l
    jp z,write_space
    push hl
    push de
    ld a,h
    or l
    jr nz,.dec
    dec de
.dec:
    dec hl
    ld (w_next),hl
    ld (w_next+2),de
    call key
    cp 88
    jr nz,.cont
    ld (lastkey),a
    call write_done
    jp cancel_write19
.cont:
    pop de
    pop hl
    jp .find
.space:
    ld a,c
    sub b
    inc a
    ld c,a
    ld b,0
    ld hl,(w_i)
    ld de,(w_i+2)
    ld a,7
.scale:
    add hl,hl
    rl e
    rl d
    dec a
    jr nz,.scale
    add hl,bc
    jr nc,.fits
    inc de
.fits:
    ld (w_first),hl
    ld (w_first+2),de
    push bc
    ld a,(w_entries)
    dec a
    ld c,a
    add hl,bc
    jr nc,.last
    inc de
.last:
    ; A zero entry beyond the last data cluster is FAT padding.
    push hl
    push de
    ld bc,2
    or a
    sbc hl,bc
    jr nc,.check_end
    dec de
.check_end:
    ld ix,clusters
    call sub32
    pop de
    pop hl
    jr c,.in_range
    pop bc
    jp .advance
.in_range:
    call open_cluster
    pop hl
    add hl,hl
    add hl,hl
    ld bc,fat_copy
    add hl,bc
    ld (w_slot),hl
    ld hl,(w_first)
    ld de,(w_first+2)
    call open_cluster
    call write_data
    ; Re-read both FATs and the directory. Abort on any disagreement.
    ld hl,(w_fat)
    ld de,(w_fat+2)
    call readblk
    ld hl,(w_mirror)
    ld de,(w_mirror+2)
    ld bc,write_check
    call readsector
    ld hl,blk
    ld de,write_check
    call compare_sector
    jp nz,write_error
    ld hl,fat_copy
    ld de,blk
    call compare_sector
    jp nz,write_error
    ; Rebuild the proposed chain in the identical sector.
    ld hl,(w_slot)
    ld de,(w_first)
    ld bc,(w_first+2)
    ld a,(w_entries)
.links:
    dec a
    jr z,.lastone
    inc de
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    ld (hl),c
    inc hl
    ld (hl),b
    inc hl
    jr .links
.lastone:
    ld (hl),255
    inc hl
    ld (hl),255
    inc hl
    ld (hl),255
    inc hl
    ld (hl),15
    call check_directory
    call forget_free_count
    ld hl,(w_mirror)
    ld de,(w_mirror+2)
    ld bc,fat_copy
    call write_one
    ld hl,(w_fat)
    ld de,(w_fat+2)
    ld bc,fat_copy
    call write_one
    call check_directory
    ld de,(w_offset)
    push de
    pop ix
    ld hl,(w_name)
    ld bc,11
    ldir
    xor a
    ld b,21
.zero:
    ld (de),a
    inc de
    djnz .zero
    ld (ix+11),32
    ld (ix+24),#91
    ld (ix+25),#5d
    ld hl,(w_first)
    ld (ix+26),l
    ld (ix+27),h
    ld hl,(w_first+2)
    ld (ix+20),l
    ld (ix+21),h
    ld hl,(w_size)
    ld (ix+28),l
    ld (ix+29),h
    ld hl,(w_directory)
    ld de,(w_directory+2)
    ld bc,dir_copy
    call write_one
    jp write_done
check_directory:
    ld hl,(w_directory)
    ld de,(w_directory+2)
    call readblk
    ld hl,blk
    ld de,dir_copy
    call compare_sector
    jp nz,write_error
    ret
write_data:
    ld hl,staging
    ld (w_src),hl
    ld a,(w_n)
.loop:
    push af
    ld hl,(lba)
    ld de,(lba+2)
    ld bc,(w_src)
    call write_one
    ld hl,(w_src)
    inc h
    inc h
    ld (w_src),hl
    ld hl,(lba)
    inc hl
    ld (lba),hl
    ld a,h
    or l
    jr nz,.next
    ld hl,(lba+2)
    inc hl
    ld (lba+2),hl
.next:
    pop af
    dec a
    jr nz,.loop
    ret
compare_sector:
    ld b,0
    call compare
    ret nz
    ld b,0
    jp compare

; Every sector is bounded, checked against the mounted BPB and read back.
write_one:
    ld (w_saved),hl
    ld (w_saved+2),de
    push bc
    ld ix,part_end
    call sub32
    jp nc,write_error
    ld hl,(w_saved)
    ld de,(w_saved+2)
    ld ix,fatbase
    call sub32
    jr nc,.safe
    ld a,(fsinfo_only)
    or a
    jp z,write_error
.safe:
    call verify_volume
    ld hl,(w_saved)
    ld de,(w_saved+2)
    ld a,(block_mode)
    or a
    jr nz,.raw
    ld b,9
.scale:
    add hl,hl
    rl e
    rl d
    jp c,write_error
    djnz .scale
.raw:
    ld b,#58
    call command
    or a
    jp nz,write_error
    ld a,#ff
    out (#57),a
    ld a,#fe
    out (#57),a
    pop hl
    push hl
    ld bc,#0057
    otir
    otir
    ld a,255
    out (#57),a
    out (#57),a
    ld b,64
.wait:
    in a,(#57)
    cp #ff
    jr nz,.reply
    djnz .wait
    jp write_error
.reply:
    and 31
    cp 5
    jp nz,write_error
    ld de,0
.busy:
    in a,(#57)
    cp #ff
    jr z,.check
    dec de
    ld a,e
    or d
    jr nz,.busy
    jp write_error
.check:
    call release_sd
    ld hl,(w_saved)
    ld de,(w_saved+2)
    ld bc,write_check
    call readsector
    pop hl
    ld de,write_check
    call compare_sector
    jp nz,write_error
    ret
write_done:
    xor a
    ld (writing),a
    ret
write_error:
    ld a,1
    ld (lock_card),a
    call release_sd
    ld de,io_msg
    jr write_stop
write_ro:
    ld de,ro_msg
    jr write_stop
write_space:
    ld de,space_msg
    jr write_stop
write_exists:
    ld de,exists_msg
write_stop:
    xor a
    ld (name_lock),a
    ld (fsinfo_only),a
    ld (writing),a
    ld a,(cd8_io)
    or a
    jp nz,#e821
    jp panel_notice
io_msg: db "SD write failed. Check card and restart.",0
; Esc precedes any writes. writing=0 prevents a lock for a cancelled
; search. CDPlay owns the stack and the saved mount until cd_done.
cancel_write19:
    ld a,(cd8_io)
    or a
    jp nz,#e821
    jp redraw_pair
    assert $-io_msg == 51
ro_msg: db "Read only. Use writable SD1 with two FATs.",0
space_msg: db "No safe space in this directory or in the FAT.",0
exists_msg: db "Name already in use. Existing file left intact.",0

; Suppress new names shadowing an existing long name or noncanonical SFN.
name_lock: db 0
check_alias:
    ld a,(name_lock)
    or a
    ret z
    push ix
    call get_name
    pop ix
    ld hl,namebuf
    ld (ref_path),hl
    call to_sfn
    ret nz
    ld de,(w_name)
    ld hl,fs_name
    ld b,11
    call compare
    jp z,write_exists
    ret

; Invalidate hints in the primary FAT32 FSInfo only when all signatures
; match. Never treat a boot record or a copy of it as an FSInfo sector.
fsinfo_only: db 0
info_lba: dd 0
info_buf equ #e600
forget_free_count:
    ld hl,(bootid+48)
    ld a,h
    or l
    ret z
    inc hl
    ld a,h
    or l
    ret z
    dec hl
    ld de,(bootid+14)
    or a
    sbc hl,de
    ret nc
    add hl,de
    ld de,(bootid+50)
    or a
    sbc hl,de
    ret z
    add hl,de
    ld de,0
    ld ix,partition
    call add32
    ld (info_lba),hl
    ld (info_lba+2),de
    ld bc,info_buf
    call readsector
    ld hl,info_buf
    ld de,.sig
    ld b,4
    call compare
    ret nz
    ld hl,info_buf+484
    ld b,4
    call compare
    ret nz
    ld hl,info_buf+508
    ld b,4
    call compare
    ret nz
    ld hl,info_buf+488
    ld a,255
    ld b,8
.test:
    and (hl)
    inc hl
    djnz .test
    inc a
    ret z
    ld b,8
.reset:
    dec hl
    ld (hl),255
    djnz .reset
    ld a,1
    ld (fsinfo_only),a
    ld hl,(info_lba)
    ld de,(info_lba+2)
    ld bc,info_buf
    call write_one
    xor a
    ld (fsinfo_only),a
    ret
.sig: db "RRaArrAa",0,0,#55,#aa
restart_msg: db "Writes stopped. Check the card and restart OmniPlayer.",0
