; Capture metadata while #4000 belongs to the player. Never inspect a
; decoder via the screen window after the return to the panel.
describe6:
    xor a
    ld (title6),a
    ld (author6),a
    ld hl,empty6
    ld (extra6),hl
    ld a,(rt_format)
    cp 30
    jr c,.saa
    cp 34
    jr c,.turbo
    jp z,.mtc
    cp 37
    jp c,.vgm
    jr z,.mwm
    cp 38
    jr z,.mfm
    ld hl,#6d2d
    call title_copy6
    ld hl,moonfm6
    ld a,(#711c)
    or a
    jr z,.moon
    ld hl,withmbk6
    ld (extra6),hl
    ld hl,moonmix6
    jr .moon
.mfm:
    ld hl,#7042
    call title_copy6
    ld hl,moonfm6
    ld a,(#7221)          ; live PCM voice count from e22, same as Info
    cp '1'
    jr c,.moon
    cp '9'+1
    jr nc,.moon
    ld hl,moonmix6
    jr .moon
.mwm:
    ld hl,#7f56
    call title_copy6
    ld a,(rt_files5+32)
    or a
    jr z,.no_kit
    ld hl,withmwk6
    ld (extra6),hl
.no_kit:
    ld hl,moonwave6
.moon:
    ld de,moon6
    jp .set
.saa:
    ld hl,saa_chip6
    ld a,(rt_conf+41)
    cp 2
    ld de,multi6
    jr z,.set
    ld de,tsfm6
    jp .set
.turbo:
    cp 33
    jr nz,.fm
    ld hl,#70a6
    call title_copy6
    ld hl,#7065
    ld de,author6
    call string6
.fm:
    ld hl,ym6
    ld de,tfm6
.set:
    ld (chip6),hl
    ld (out6),de
    ret
.mtc:
    ld a,(#668e)
    cp 4
    ld hl,psg6
    ld de,ts6
    jr z,.set
    ld de,mixed6
    ld a,(#6676)
    cp 2
    ld hl,nine6
    jr c,.set
    ld hl,twelve6
    jp .set
.vgm:
    ld hl,#7d2c
    call vgm_title18c
    ld hl,#725d
    ld de,source6
    ld bc,26
    ldir
    ; Use the actual chip list selected by the VGM reader, not the
    ; unbounded clock fields following an old, short VGM header.
    ld hl,source6
    ld de,route6
    ld b,26
.loop:
    ld a,(hl)
    or a
    jr z,.found
    cp 'A'
    jr nz,.ym
    inc hl
    ld a,(hl)
    dec hl
    cp 'Y'
    jr nz,.skip
    ld de,ts6
    jr .skip
.ym:
    cp 'Y'
    jr nz,.skip
    inc hl
    ld a,(hl)
    inc hl
    ld c,(hl)
    dec hl
    dec hl
    cp 'M'
    jr nz,.skip
    ld a,c
    cp '2'
    jr nz,.opl
    ld de,tfm6
    jr .skip
.opl:
    ld de,fmport6
    ld a,(rt_conf+30)
    cp 2
    jr nz,.skip
    ld de,moon6
.skip:
    inc hl
    djnz .loop
.found:
    push de
    call vgm_chips12
    pop de
    jp .set
title_copy6:
    ld de,title6
string6:
    ld b,64
.loop:
    ld a,(hl)
    cp 32
    jr c,.end
    cp 127
    jr nc,.end
    ld (de),a
    inc hl
    inc de
    djnz .loop
.end:
    xor a
    ld (de),a
    ret
output6:
    ld hl,#5113
    ld de,(chip6)
    ld bc,#200f
    call print_n
    ld hl,#513e
    ld de,(out6)
    ld bc,#120f
    call print_n
    ld a,(author6)
    cp 33
    jr c,.title
    ld hl,#4d0a
    ld a,(title6)
    cp 33
    jr c,.by
    ld a,32
    ld bc,#460f
    call fill
    labelat 10,13,15,title6
.by:
    labelat 10,14,5,msg_by
    labelat 13,14,7,author6
    ret
.title:
    labelat 10,14,7,title6
    ret
rt_info:
    ld a,(rt_format)
    cp 34
    jr z,mtc_info6
    ld hl,#5511
    ld a,(wave_timer6)
    or a
    ld de,native6
    jr nz,.rate
    ld a,(rt_rate)
    cp 200
    ld de,tick200
    jr z,.rate
    cp 100
    ld de,tick100
    jr z,.rate
    cp 60
    ld de,tick60
    jr z,.rate
    ld de,tick50
.rate:
    ld c,7
    call print
    ld de,(extra6)
    ld a,(rt_format)
    cp 30
    jr nz,.extra
    ld de,tempo6
.extra:
    ld hl,#551f
    ld c,7
    jp print
; Capture used logical voices via the stored description. When displaying
; the UI the decoder itself is no longer mapped at #4000.
mtc_info6:
    ld hl,(chip6)
    ld de,psg6
    or a
    sbc hl,de
    ld de,mtc_six6
    jr z,.describe
    ld hl,(chip6)
    ld de,nine6
    or a
    sbc hl,de
    ld de,mtc_nine6
    jr z,.describe
    ld de,mtc_full6
.describe:
    ld hl,#5511
    ld c,7
    call print
    ld a,(rt_rate)
    ld de,tick200
    cp 200
    jr z,.tick
    ld de,tick60
    cp 60
    jr z,.tick
    ld de,tick100
    cp 100
    jr z,.tick
    ld de,tick50
.tick:
    call print
    ld de,mtc_freq6
    jp print
mtc_six6:  db "MTC | 6 ch / 2 PSG | ",0
mtc_nine6: db "MTC | 9 ch / 2 YM2203 | ",0
mtc_full6: db "MTC | 12 ch / 2 YM2203 | ",0
mtc_freq6: db " | PSG 1.75 MHz",0
chip6: dw 0
out6: dw 0
extra6: dw 0
title6: ds 65
author6: ds 65
source6: ds 29
ym6: db "2 x YM2203",0
tfm6: db "TurboSound FM",0
saa_chip6: db "SAA1099",0
multi6: db "MultiSound",0
tsfm6: db "TSFM",0
psg6: db "2 x AY / YM",0
ts6: db "TurboSound",0
mixed6: db "FM + PSG",0
nine6: db "2 x YM2203 (6 FM + 3 PSG)",0
twelve6: db "2 x YM2203 (6 FM + 6 PSG)",0
moonwave6: db "YMF278B / OPL4 PCM",0
moonfm6: db "YMF278B / OPL4 FM",0
moonmix6: db "YMF278B / FM + PCM",0
moon6: db "MoonSound",0
fmport6: db "OPL3",0
route6: db "VGM",0
native6: db "OPL4 timer",0
tick50: db "Tick 50 Hz",0
tick60: db "Tick 60 Hz",0
tick100: db "Tick 100 Hz",0
tick200: db "Tick 200 Hz",0
withmwk6: db "|  MWK wavekit",0
withmbk6: db "|  MBK sample bank",0
empty6: db 0

tempo6: db "|  T-50/60 Hz",0
rt_swap:
    ld hl,(rt_rate)
    ld a,l
    xor 50 ^ 60
    ld l,a
    ld (rt_rate),hl
    call rt_setrate6
    ld hl,(rt_denom5)
    ld (denom5),hl
    ld (denom4),hl
    ld a,(play_hi4)
    ld hl,(played)
    call total_units6
    ld (fraction),de
    ld (elapsed),hl
    ld de,#4b46
    ld c,9
    call minutes
    ld hl,(ticks)
    ld a,(tick_hi4)
    or h
    or l
    jr z,.info
    call total_time
    ld de,#503e
    ld c,15
    call minutes
.info:
    jp rt_info
