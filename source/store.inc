; Portable GPL v1. A listing is committed only after all its paths resolve.
reset_volume:
    call to_left
    xor a
    ld (importing),a
    ret
after_mount:
    call read_config
    ld a,(font_id)
    call font_install
    jp set_palette
root_exit:
    jp session_exit
close_options:
    call ps_init
    jp save_config
is_gpl:
    ld a,(current+9)
    cp 4
    jr c,not_gpl
    ld l,a
    ld h,0
    ld de,selected_name-1
    add hl,de
gpl_suffix:
    ld a,(hl)
    and #df
    cp 'L'
    ret nz
    dec hl
    ld a,(hl)
    and #df
    cp 'P'
    ret nz
    dec hl
    ld a,(hl)
    and #df
    cp 'G'
    ret nz
    dec hl
    ld a,(hl)
    cp '.'
    ret
not_gpl:
    ld a,1
    or a
    ret
index_kind:
    push de
    ld a,(namelen)
    dec a
    ld l,a
    ld h,high namebuf
    call gpl_suffix
    pop de
    ld a,1
    ret z
    ld hl,(files)
    inc hl
    ld (files),hl
    inc a
    ret
check_open:
    ld hl,(count)
    ld a,l
    or h
    jp z,panel_idle
    ld a,(right)
    or a
    jr z,.left
    call check_volume
    jr .go
.left:
    ld a,(current)
    bit 4,a
    jr nz,.go
    call is_gpl
    jp z,open_gpl
.go:
    ld a,'E'
    ret

check_volume:
    ld a,(right)
    or a
    jr nz,.there
    ld a,(pl_count)
    or a
    ret z
.there:
    ld a,(disk_id)
    ld hl,pl_disk
    cp (hl)
    jr nz,.bad
    ld hl,bootid
    ld de,pl_volume
    ld b,90
    call compare
    ret z
.bad:
    ld de,wrong_disk
    jp panel_notice
wrong_disk: db "Playlist belongs to another drive. Choose it with D.",0

; SFNs are independent of screen abbreviations and case folding.
make_path:
    push ix
    pop hl
    ld (file_ix),hl
    push de
    ex de,hl
    ld (hl),0
    ld d,h
    ld e,l
    inc de
    ld bc,50
    ldir
    ld a,255
    ld (de),a
    pop de
    ld c,50
    call drive_letter
    call append_byte
    ld a,':'
    call append_byte
    ld hl,dir_names
    ld a,(dir_level)
    or a
    jr z,.file
    ld b,a
.path:
    push bc
    push hl
    call append_name
    pop hl
    ld a,c
    ld bc,11
    add hl,bc
    pop bc
    ld c,a
    djnz .path
.file:
    ld hl,(file_ix)
    jp append_name
file_ix: dw 0
append_name:
    ld a,'/'
    call append_byte
    push hl
    ld b,8
    call .bytes
    pop hl
    push bc
    ld bc,8
    add hl,bc
    pop bc
    ld a,(hl)
    cp 32
    ret z
    ld a,'.'
    call append_byte
    ld b,3
.bytes:
    ld a,(hl)
    cp 32
    ret z
    call append_byte
    inc hl
    djnz .bytes
    ret
append_byte:
    dec c
    jp m,path_over
    ld (de),a
    inc de
    ret
path_over:
    ld de,too_long
    jp panel_notice
too_long: db "GPL path exceeds 50 bytes. Choose a shorter path.",0

; Read an exact short directory entry in a FAT32 chain. Return NZ for
; missing files, Z with IX and lastlba matching the target on success.
fs_name: ds 11
fs_ptr: dw 0
fs_limit: dw 0
fs_root:
    ld hl,(root)
    ld de,(root+2)
    ret
fs_here:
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
    ret
fs_cluster:
    ld l,(ix+26)
    ld h,(ix+27)
    ld e,(ix+20)
    ld a,(ix+21)
    and 15
    ld d,a
    ret
fs_find:
    ld (fs_ptr),bc
    call start_cluster
    ld hl,0
    ld (fs_limit),hl
    xor a
    ld (lfnpart),a
    ld (slot_ok),a
.sector:
    ld hl,(fs_limit)
    dec hl
    ld (fs_limit),hl
    ld a,h
    or l
    jp z,io_error
    call nextsector
    jr c,.missing
    ld ix,blk
.row:
    ld a,(ix+0)
    or a
    jr z,.end
    cp #e5
    jr z,.skip
    ld a,(ix+11)
    cp 15
    jr nz,.short
    call lfn
    jr .next
.short:
    and 8
    jr nz,.skip
    ld de,(fs_ptr)
    push ix
    pop hl
    ld b,11
    call compare
    ret z
    call check_alias
.skip:
    xor a
    ld (lfnpart),a
.next:
    ld bc,32
    add ix,bc
    ld a,ixh
    cp high (blk+512)
    jr c,.row
    jr .sector
.end:
    ld a,1
    ld (slot_ok),a
.missing:
    ld a,1
    or a
    ret
slot_ok: db 0
open_gpl:
    ld sp,#7fff
    ld a,(pl_count)
    or a
    jr z,.load
    ld de,msg_replace
    call confirm
    jp nz,redraw_pair
.load:
    call verify_entry
    ld de,2086
    call check_size
    jp nz,bad_gpl
    call fs_cluster
    call start_cluster
    call other_bank
    ld de,plbuf
    ld b,5
.sector:
    push bc
    push de
    call nextsector
    jp c,bad_gpl
    ld hl,blk
    ld bc,512
    pop de
    ldir
    pop bc
    djnz .sector
    call load_gpl
    jp nz,bad_gpl
    call to_right
    jp redraw_pair
check_size:
    ld a,(ix+30)
    or (ix+31)
    ret nz
    ld a,(ix+29)
    cp d
    ret nz
    ld a,(ix+28)
    cp e
    ret
other_bank:
    ld a,(pl_active)
    xor 1
    ld bc,#13af
    out (c),a
    ret
load_gpl:
    ld hl,(plbuf)
    dec hl
    ld a,h
    or l
    ret nz
    ld a,(plbuf+2)
    cp 41
    jp nc,invalid_gpl
    ld b,a
    ld a,(plbuf+3)
    cp b
    jr c,.valid
    or b
    ret nz
.valid:
    ld d,a
    ld a,(plbuf+4)
    cp d
    jr c,.top
    ret nz
.top:
    ld e,a
    ld a,d
    sub e
    cp 25
    jp nc,invalid_gpl
    ld a,(plbuf+5)
    cp 2
    jp nc,invalid_gpl
    xor a
    ld (importing),a
.next:
    ld a,(importing)
    ld hl,plbuf+2
    cp (hl)
    jr z,.commit
    call pl_path
    push hl
    ld de,51
    add hl,de
    ld a,(hl)
    pop hl
    cp 255
    ret nz
    call resolve
    ret nz
    call get_name
    call accepted_track
    ret nz
    call import_entry
    ld hl,importing
    inc (hl)
    jr .next
.commit:
    ld a,(pl_active)
    xor 1
    ld (pl_active),a
    ld a,(plbuf+2)
    call pl_set_size
    ld a,(plbuf+3)
    ld l,a
    ld (pl_cursor),hl
    ld a,(plbuf+4)
    ld l,a
    ld (pl_top),hl
    ld hl,bootid
    ld de,pl_volume
    ld bc,90
    ldir
    ld a,(disk_id)
    ld (pl_disk),a
    xor a
    ld (pl_dirty),a
    ret
importing: db 0
invalid_gpl:
    ld a,1
    or a
    ret
bad_gpl:
    ld de,msg_invalid
    jp panel_notice
msg_replace: db "Replace this playlist with the selected GPL?",0
msg_invalid: db "Invalid GPL or missing track. Previous list kept.",0
resolve:
    ; HL -> terminated M:/... or E:/... or I:/... short path.
    push hl
    ld bc,51
    xor a
    cpir
    pop hl
    ret nz
    call drive_letter
    ld b,a
    ld a,(hl)
    and #df
    cp b
    ret nz
    inc hl
    ld a,(hl)
    cp ':'
    ret nz
    inc hl
    ld a,(hl)
    call slash
    ret nz
    inc hl
    ld (ref_path),hl
    call fs_root
.part:
    push hl
    push de
    call to_sfn
    pop de
    pop hl
    ret nz
    ld (parent6),hl
    ld (parent6+2),de
    ld bc,fs_name
    call fs_find
    ret nz
    ld a,(ref_more)
    or a
    jr z,.file
    bit 4,(ix+11)
    jp z,invalid_gpl
    call fs_cluster
    jr .part
.file:
    bit 4,(ix+11)
    ret
ref_path: dw 0
ref_more: db 0
slash:
    cp '/'
    ret z
    cp 92
    ret
to_sfn:
    ld hl,fs_name
    ld de,fs_name+1
    ld bc,10
    ld (hl),32
    ldir
    ld hl,(ref_path)
    ld de,fs_name
    ld bc,#0800
    ld a,(hl)
    cp '.'
    jp z,invalid_gpl
.loop:
    ld a,(hl)
    inc hl
    or a
    jr z,.end
    call slash
    jr z,.end
    cp '.'
    jr nz,.normal
    ld a,c
    or a
    ret nz
    inc c
    ld b,3
    ld de,fs_name+8
    jr .loop
.normal:
    cp 33
    jp c,invalid_gpl
    cp 'a'
    jr c,.copy
    cp 'z'+1
    jr nc,.copy
    sub 32
.copy:
    dec b
    jp m,invalid_gpl
    ld (de),a
    inc de
    jr .loop
.end:
    ld (ref_path),hl
    ld (ref_more),a
    ld a,(fs_name)
    cp 32
    jp z,invalid_gpl
    xor a
    ret
import_entry:
    ld a,(importing)
    ld l,a
    ld h,0
    push ix
    call pl_record
    push hl
    call other_bank
    pop hl
    ld de,-8
    add hl,de
    ex de,hl
    ld hl,lastlba
    ld bc,4
    ldir
    pop ix
    push ix
    pop hl
    ld a,l
    ld (de),a
    inc de
    ld a,h
    ld (de),a
    inc de
    push de
    call fingerprint
    ex de,hl
    pop de
    ld a,l
    ld (de),a
    inc de
    ld a,h
    ld (de),a
    inc de
    ld a,(ix+11)
    ld (de),a
    inc de
    push de
    call fs_cluster
    pop bc
    ld a,l
    ld (bc),a
    inc bc
    ld a,h
    ld (bc),a
    inc bc
    ld a,e
    ld (bc),a
    inc bc
    ld a,d
    ld (bc),a
    inc bc
    push ix
    pop hl
    ld de,28
    add hl,de
    ld d,b
    ld e,c
    ld bc,4
    ldir
    ld a,(namelen)
    ld (de),a
    inc de
    ld c,a
    inc bc
    ld hl,namebuf
    ldir
    ret
