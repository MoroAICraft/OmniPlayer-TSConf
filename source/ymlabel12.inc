rt_ym_label5:
    ld a,(rt_fx5)
    cp 3
    jp nc,rt_pcm_label12
    ld a,(rt_model5)
    cp 'b'
    jr nz,.version
    labelat 21,16,15,.loop
    ret
.version:
    ld hl,#5015
    ld c,15
    call put
    ld a,(rt_fx5)
    or a
    ret z
    cp 1
    jr z,.dig
    labelat 34,16,7,.sid
    ret
.dig:
    labelat 34,16,7,.drum
    ret
.loop: db "3b / Atari ST",0
.sid: db "/ SID",0
.drum: db "/ DigiDrum",0
