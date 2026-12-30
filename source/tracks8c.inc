 ; Read the inactive staging arena before it becomes decoder scratch.
; In the streaming GS path collect only header bytes already read by GS.
headers8:
    ; Do not reuse the previous MOD signature or counts on MOD -> S3M.
    xor a
    ld (mod_header8),a
    ld a,(fmt4)
    cp 22
    jr z,.vtx
    cp 40
    jp z,midi_header8
    cp 41
    ret nz
    ld a,(host6+7)
    ld b,a
    ld a,(host6+6)
    cp b
    ret z
    call map8
    ld hl,#c000
    ld de,mod_data8
    ld bc,950
    ldir
    ld hl,(#c438)
    ld (mod_data8+950),hl
    ld hl,(#c43a)
    ld (mod_data8+952),hl
    ld a,1
    ld (mod_header8),a
    ret
.vtx:
    ld a,#d4
    call map8
    ld hl,(#c005)
    ld a,(#c007)
    cp 96
    jr nc,.bad
    ld de,50
    add hl,de
    adc a,0
    ld bc,0
    ld de,100
.loop:
    or a
    sbc hl,de
    sbc a,0
    jr c,.done
    inc bc
    jr .loop
.done:
    ld hl,60000
    or a
    sbc hl,bc
    jr c,.bad
    jr z,.bad
    ld (vtxmhz8),bc
    ret
.bad:
    ld hl,0
    ld (vtxmhz8),hl
    ret
vtxmhz8: dw 0
midi_header8:
    xor a
    ld (smf_ok8),a
    ld a,(host6+6)
    call map8
    ld hl,#c000
    ld de,smf_sig8
    ld b,4
    call compare
    ret nz
    ld hl,#c008
    ld de,smf_kind8
    ld bc,6
    ldir
    ld a,1
    ld (smf_ok8),a
    ret
music7_info8:
    cp 40
    jp z,smf8
    call format8
    ld a,(mod_header8)
    or a
    jr z,.plain
    ld hl,mod_data8+950
    ld de,tags10
    ld b,2                  ; exact suffix is checked by octInfo18a
    call compare
    jr z,.oct
    ld hl,mod_data8+950
    ld de,tag810
    ld b,4
    call compare
    jr z,.eighttag
    ld hl,mod_data8+950
    ld de,tag612a
    ld b,4
    call compare
    jr nz,.plain
    ld hl,tag612a
.six:
    call add8
    ld a,"6"
    jr gsinfo8.wide
.eighttag:
    ld hl,tag810
    jr .variant
.oct:
    jp octInfo18a
.variant:
    call add8
    ld a,"8"
    jr gsinfo8.wide
.plain:
    ld a,#0f
    call map8
    ld a,(#c0e9)
    cp 11
    jr z,gsinfo8
    ld a,#d0
    call map8
    ; Pinned OPL4 player already measured the installed, nonempty
    ; instruments and sample sizes, including adapted S3M instruments.
    ld hl,#e1a4
    ld b,3
    call limited8
    ld hl,ins8
    ld a,(fmt4)
    cp 42
    jr nz,.normal
    ld hl,#fc60           ; private S3M label in driver page D0
.normal:
    call add8
    ld hl,#e1b5
    ld b,3
    call limited8
    ld hl,smp8
    call add8
    ld hl,#e1c2
    ld b,10
    jp limited8
gsinfo8:
    ld a,(mod_header8)
    or a
    jr nz,.read
    ld a,(#f5bf)
    cp 7
    ld hl,gs_only8
    jp nz,add8
    ld hl,#f5c0
    ld de,mod_data8
    ld bc,954
    ldir
    jr .read
.wide:
    call char8
    ld hl,ins8
    call add8
    jr .long
.read:
    ld a,"4"
    call char8
    ld hl,ins8
    call add8
    ld b,4
    ld de,mod_data8+950
    ld hl,gs_tags8
.tag:
    push bc
    push de
    push hl
    ld b,4
    call compare
    pop hl
    pop de
    pop bc
    jr z,.long
    ld de,4
    add hl,de
    ld de,mod_data8+950
    djnz .tag
    ld b,15
    jr .count
.long:
    ld b,31
.count:
    ld iy,mod_data8+42
    ld hl,0
    ld c,0
    xor a
.loop:
    ld d,(iy)
    ld e,(iy+1)
    push af
    ld a,d
    or e
    jr z,.skip
    inc c
.skip:
    pop af
    add hl,de
    adc a,0
    ld de,30
    add iy,de
    djnz .loop
    ; MOD lengths are words. Round the total up to KiB once on
    ; every GS path, as on MoonSound. Keep the high byte in A.
    ld de,511
    add hl,de
    adc a,0
    ld l,h
    ld h,a
    srl h
    rr l
    push hl
    ld a,c
    call byte8
    ld hl,smp8
    call add8
    pop hl
    call number8
    ld hl,kb8
    jp add8
smf8:
    ld a,(smf_ok8)
    or a
    jr nz,.show
    ; Preserve the original decoder text on a non-standard container.
    ld hl,#5511
    ld b,35
    jp limited8
.show:
    call format8
    ld hl,smf_label8
    call add8
    ld a,(smf_kind8+1)
    call byte8
    ld hl,tracks8
    call add8
    ld hl,(smf_tracks8)
    call big8
    ld hl,(smf_time8)
    bit 7,l
    jr nz,smf8_tc
    ld hl,ppqn8
    call add8
    ld hl,(smf_time8)
big8:
    ld a,h
    ld h,l
    ld l,a
    jp number8
smf8_tc:
    ld hl,tc8
    call add8
    ld a,(smf_time8)
    neg
    call byte8
    ld a,'/'
    call char8
    ld a,(smf_time8+1)
    jp byte8
smf_sig8: db "MThd"
smf_ok8: db 0
smf_kind8: dw 0
smf_tracks8: dw 0
smf_time8: dw 0
smf_label8: db "SMF ",0
tracks8: db " | Tracks:",0
ppqn8: db " | PPQN:",0
tc8: db " | SMPTE:",0
ins8: db " ch | Instruments:",0
gs_only8: db "4 ch | GS",0
tag612a: db "6CHN | ",0
smp8: db " | Samples:",0
kb8: db "KB",0
gs_tags8: db "M.K.M!K!4CHNFLT4"
tag810: db "8CHN | ",0
tags10: db "CD81 | ",0
mod_header8: db 0
mod_data8: ds 954
