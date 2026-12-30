; A root link does not contain a player. Only the last sector changes
; on an update. Validate every byte of the existing executable first.
link_bytes equ 3584
link_record equ staging+3072
create_shortcut:
    ld sp,#7fff
    ld a,(disk_id)
    or a
    jp nz,write_ro
    call verify_volume
    ld bc,#13af
    ld a,#16
    out (c),a
    jp #d400
; strip pixels are idle in Options. Copy the path before mapping the
; inactive playlist page for the existing verified FAT writer.
link_path9 equ strip_pixels
    assert link_path9+342 <= #73f0
link_submit:
    ld sp,#7fff
    call w_beg
    call other_bank
    ld hl,staging
    ld de,staging+1
    ld (hl),0
    ld bc,link_bytes-1
    ldir
    ld hl,link_spg
    ld de,staging
    ld bc,259
    ldir
    ld hl,link_code
    ld de,staging+1024
    ld bc,2048
    ldir
    ld hl,link_tag
    ld de,link_record
    ld bc,8
    ldir
    ld a,(link_path9)
    ld (de),a
    inc de
    ld hl,link_path9+1
.next:
    ld bc,11
    ldir
    dec a
    jr nz,.next
    ld hl,link_record
    call link_crc
    ld (link_record+510),de
    call fs_root
    ld bc,app_sfn
    call fs_find
    jr z,.exists
    call fs_root
    ld bc,app_sfn
    ld a,7
    ld (w_n),a
    push hl
    ld hl,link_bytes
    ld (w_size),hl
    pop hl
    call new_file
    jr .ok
.exists:
    ld a,(ix+11)
    and #1f
    jp nz,write_exists
    ld de,link_bytes
    call check_size
    jp nz,write_exists
    call fs_cluster
    call start_cluster
    ld hl,staging
    ld b,6
.match:
    push bc
    push hl
    call nextsector
    jp c,write_exists
    pop hl
    ld de,blk
    call compare_sector
    jp nz,write_exists
    pop bc
    djnz .match
    call nextsector
    jp c,write_exists
    ld hl,blk
    ld de,link_tag
    ld b,8
    call compare
    jp nz,write_exists
    ld hl,blk
    call link_crc
    ld hl,(blk+510)
    or a
    sbc hl,de
    jp nz,write_exists
    ld hl,blk
    ld de,link_record
    call compare_sector
    jr z,.finish
    ld hl,(lastlba)
    ld de,(lastlba+2)
    ld bc,link_record
    call write_one
.finish:
    call write_done
.ok:
    ld de,link_ok
    jp panel_notice
link_crc:
    ld de,#ffff
    ld bc,510
    jp crc_record.loop
not_source:
    ld de,link_err
    jp panel_notice
link_ok: db "Root shortcut ready. Keep the original program folder.",0
link_err: db "Place the full player in SD1:/OMNI/ and try again.",0
app_sfn: db "OMNI    SPG"
app_id: db "OmniPlayer TS-07 / MoroAICraft"
    ds 32-($-app_id),0
    db "SpectrumProg"
app_blocks: db 0,31,2,0,31,#23
link_tag: db "OPLINK07"
link_spg: incbin "shorthead.bin"
link_code: incbin "short.bin"
