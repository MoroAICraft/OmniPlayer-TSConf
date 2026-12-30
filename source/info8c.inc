 ; Build one bounded line at entry or TFM rate change. Preserve the A-
; selector, VTX routing, AY parts, MP3 rolling update and the common meter.
describe8:
    ld a,(fmt4)
    cp 43
    jp z,home8
    ld ix,info_buf8
    ld b,63
    cp 22
    jr nz,.ay
    ld b,50
.ay:
    cp 12
    jr nz,.layout
    ld b,43
.layout:
    ld a,(allow4)
    or a
    jr z,.width
    ld a,b
    cp 57
    jr c,.width
    ld b,56
.width:
    ld a,b
    ld (info_width8),a
    ld hl,info_buf8
.pad:
    ld (hl),' '
    inc hl
    djnz .pad
    ld (hl),0
    ld a,#d0
    call map8
    ; Keep the native PCM detail written by api_rt_info. These two
    ; decoders have no PSG tick/clock line to append.
    ld a,(fmt4)
    cp 25
    jr nz,.normal
    ld a,(#cb76)
    or a
    jr z,.normal
    ld a,(#cb89)
    cp 'm'
    jp z,home8
.normal:
    call line8
    ld hl,#5511
    ld de,info_buf8
    ld a,(info_width8)
    ld b,a
    ld c,7
    call print_n
    jp home8
line8:
    ld a,(fmt4)
    cp 40
    jp nc,music7_info8
    cp 28
    jp nc,board_info8
    cp 12
    jr z,ay_info8
    call format8
.channels_auto:
    ld a,(dual4)
    or a
    ld hl,single8
    jr z,.channels
    ld hl,double8
.channels:
    call add8
    call tick8
    ld hl,psg8
    call add8
    ld a,(fmt4)
    cp 15
    jr c,default8
    cp 20
    jr nc,.clock
    ld hl,cpc8
    jp add8
.clock:
    cp 22
    jr z,vtxclock8
    cp 25
    ld hl,#c7b3
    jr z,decoded8
    cp 26
    ld hl,#f17b
    jr z,decoded8
    cp 27
    ld hl,#d4df
    jr z,decoded8
default8:
    ld hl,normal8
    jp add8
decoded8:
    ; The YM, VT2 and FYM drivers format the resolved clock in RAM.
    ld a,(hl)
    cp '1'
    jr c,default8
    cp '9'+1
    jr nc,default8
    ld b,14
    jp limited8
vtxclock8:
    ld hl,(vtxmhz8)
    ld a,h
    or l
    jr z,default8
    jp clock8
ay_info8:
    ld a,(digital4)
    or a
    jr z,line8.channels_auto
    ld hl,digi8
    call add8
    jp tick8
single8: db "3 ch/1 PSG",0
double8: db "6 ch/2 PSG",0
psg8: db " | PSG:",0
normal8: db "1.75 MHz",0
cpc8: db "1 MHz (CPC)",0

digi8: db "FA | 3 PCM ch",0
format8:
    ld a,(fmt4)
    cp 20
    jr nz,.psg
    ld hl,(alco_len)
    ld a,(alco_len+2)
    or h
    or l
    ld hl,alco_name8
    jr nz,.alt
    jr .normal
.psg:
    cp 21
    jr nz,.normal
    ld a,(dual4)
    or a
    ld hl,ts_name8
    jr z,.normal
.alt:
    call add8
    jr .sep
.normal:
    ld a,(fmt4)
    ld e,a
    ld d,0
    ld hl,info_names8
    add hl,de
    add hl,de
    add hl,de
    add hl,de
    ld b,4
    call limited8
.sep:
    ld hl,sep8
    jp add8
alco_name8: db "PT3 AlCo",0
ts_name8: db "PSG TS",0
info_names8:
    db "PT3",0,"PT2",0,"TS",0,0,"ASC",0,"STC",0,"STP",0,"SQT",0,"PT1",0
    db "GTR",0,"FLS",0,"PSC",0,"FTC",0,"AY",0,0,"FXM",0,"FUR",0,"AYC",0
    db "SNG",0,"SND",0,"128",0,"SKS",0,"PT3",0,"PSG",0,"VTX",0,"XPSG"
    db "YPSG","YM",0,0,"FYM",0,"VT2",0,"SAA",0,"COP",0,"TFM",0,"TFC",0
    db "TFD",0,"TFE",0,"MTC",0,"VGM",0,"VGZ",0,"MWM",0,"MFM",0,"MBM",0
    db "MID",0,"MOD",0,"S3M",0
    assert $-info_names8==43*4
; The seconds display and this field read the same denominator. Never
; report a rate inferred from the title, song length or host wall clock.
tick8:
    ld hl,tick_text8
    call add8
    ld hl,(denom4)
    ld de,3125
    or a
    sbc hl,de
    ld a,h
    or l
    jr nz,.fixed
    ld hl,frame8
    jp add8
.fixed:
    add hl,de
    ld b,6
.divide:
    srl h
    rr l
    djnz .divide
    call number8
    ld hl,hz8
    jp add8
sep8: db " | ",0
tick_text8: db " | Tick:",0
hz8: db " Hz",0
frame8: db "48.828 Hz",0
; Small, bounded ASCII formatter. Never copy a filename or command
; from a module to the display without checking its field boundary.
add8:
    ld b,64
limited8:
    ld a,(hl)
    cp 32
    ret c
    cp 127
    ret nc
    call char8
    inc hl
    djnz limited8
    ret
char8:
    ld (ix),a
    inc ix
    ret
byte8:
    ld l,a
    ld h,0
number8:
    ld c,0
    ld de,10000
    call digit8
    ld de,1000
    call digit8
    ld de,100
    call digit8
    ld de,10
    call digit8
    ld a,l
    add a,'0'
    jp char8
digit8:
    ld a,'0'-1
.loop:
    inc a
    or a
    sbc hl,de
    jr nc,.loop
    add hl,de
    cp '0'
    jr nz,.emit
    bit 0,c
    ret z
.emit:
    ld c,1
    jp char8
; Fields from file clocks, in units of 100 Hz.
clock8:
    ld de,10000
    ld c,1
    call digit8
    ld a,'.'
    call char8
    ld de,1000
    call digit8
    ld de,100
    call digit8
    ld a,h
    or l
    jr z,.unit
    ld de,10
    call digit8
    ld a,l
    or a
    jr z,.unit
    add a,'0'
    call char8
.unit:
    ld hl,mhz8
    jp add8
mhz8: db " MHz",0
info_width8: db 0
info_buf8: ds 128
    include "boards8c.inc"
    include "tracks8c.inc"
