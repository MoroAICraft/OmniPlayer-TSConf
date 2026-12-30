rt_pcm_label12:
    ld de,.ymt
    cp 3
    jr z,.go
    ld de,.mix
.go:
    ld hl,#5013
    ld c,15
    jp print
.ymt: db "YMT1 / Atari ST PCM",0
.mix: db "MIX1 / Atari ST PCM",0
rt_pcm_info12:
    ld de,.ymt
    cp 3
    jr z,.go
    ld de,.mix
.go:
    ld hl,#5511
    ld c,7
    jp print
.ymt: db "YMT1 | 3 voices | 50 Hz | AY DAC 8000 Hz",0
.mix: db "MIX1 | Mono PCM | AY DAC 15625 Hz",0
