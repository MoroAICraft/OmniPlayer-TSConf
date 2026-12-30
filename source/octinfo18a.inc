; PLUS, in the free tail after the AY links. The first two bytes
; matched "CD". Compare left HL exactly at the channel digit.
octInfo18a:
    ld a,(hl)
    inc hl
    ld b,a
    ld a,(hl)
    cp "1"
    jp nz,music7_info8.plain
    ld a,b
    cp "8"
    ld hl,tags10
    jp z,music7_info8.variant
    cp "6"
    jp nz,music7_info8.plain
    ld hl,tag61_18a
    jp music7_info8.six
tag61_18a: db "CD61 | ",0
