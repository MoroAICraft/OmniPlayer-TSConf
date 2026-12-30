; ZX matrix plus TS-Conf AVR PS/2 set 2. Only select the keyboard
; extension. No CMOS settings or disk control registers are written.
lastkey: db 0
repeatwait: db 0
psheld: db 0
extended: db 0
breaking: db 0
searching: db 0
ps_init:
    xor a
    ld (psheld),a
    ld (extended),a
    ld (breaking),a
    ld bc,#eff7
    ld a,#80
    out (c),a
    ld b,#df
    ld a,#f0
    out (c),a
    ld b,#bf
    ld a,2
    out (c),a
    ret
pskey:
    ld bc,#bff7
    ld d,24
.loop:
    in a,(c)
    or a
    jr z,.held
    cp 255
    jr z,.bad
    cp #e0
    jr z,.prefix
    cp #f0
    jr z,.break
    ld e,a
    ld a,(extended)
    or a
    jr z,.plain
    ld hl,ps2map
.find:
    ld a,(hl)
    or a
    jr z,.clear
    cp e
    inc hl
    jr z,.get
    inc hl
    jr .find
.get:
    ld e,(hl)
    jr .control
.plain:
    ld a,e
    ld e,'X'
    cp #76
    jr z,.control
    ld e,'B'
    cp #66
    jr z,.control
    ld e,'['
    cp #54
    jr z,.control
    ld e,']'
    cp #5b
    jr z,.control
    ld e,'T'
    cp #0d
    jr nz,.clear
.control:
    ld a,(breaking)
    or a
    jr nz,.release
    ld a,e
    ld (psheld),a
    xor a
    ld (extended),a
    ; Expose a make even if its break is queued during a long operation.
    ld a,e
    ret
.release:
    ld a,(psheld)
    cp e
    jr nz,.clear
    xor a
    ld (psheld),a
.clear:
    xor a
    ld (breaking),a
.prefix:
    ld (extended),a
    dec d
    jr nz,.loop
.held:
    ld a,(psheld)
    or a
    ret
.break:
    ld (breaking),a
    dec d
    jr nz,.loop
    jr .held
.bad:
    call ps_init
    xor a
    ret
ps2map:
    db #6c,'H',#69,'Z',#7d,'L',#7a,'N',#75,'U',#72,'D',#6b,'L',#74,'N',#5a,'E',0

readkey:
    call key
    ld hl,lastkey
    cp (hl)
    jr nz,.fresh
    cp 'U'
    jr z,.held
    cp 'D'
    jr z,.held
    cp 'L'
    jr z,.held
    cp 'N'
    jr nz,.none
.held:
    ld hl,repeatwait
    dec (hl)
    jr nz,.none
    ld (hl),4
    or a
    ret
.fresh:
    ld (hl),a
    ld a,17
    ld (repeatwait),a
    ld a,(hl)
    or a
    ret
.none:
    xor a
    ret
key:
    call pskey
    or a
    ret nz
.matrix18o:
    ld a,#fe
    in a,(#fe)
    rra
    jr c,.normal
    ld a,#7f
    in a,(#fe)
    bit 1,a
    jp z,key_tab
    ld a,#f7
    in a,(#fe)
    rra
    ld a,'X'
    ret nc
    ld a,#ef
    in a,(#fe)
    rra
    ld a,'B'
    ret nc
    jr .arrows
.normal:
    ld a,(searching)
    or a
    jp nz,letter
.arrows:
    ld a,#fe
    in a,(#fe)
    bit 3,a
    ld a,'C'
    ret z
    ld a,#bf
    in a,(#fe)
    bit 4,a
    jp z,key_help
    rra
    ld a,'E'
    ret nc
    ld a,#df
    in a,(#fe)
    bit 4,a
    jp z,key_yes
    bit 1,a
    jp z,key_opt
    rra
    ld a,'P'
    ret nc
    ld a,#fb
    in a,(#fe)
    bit 4,a
    jr nz,.not_tempo
    ld a,'t'
    ret
.not_tempo:
    bit 3,a
    ld a,'R'
    ret z
    ld a,#fd
    in a,(#fe)
    bit 0,a
    jp z,layout_key
    bit 2,a
    jp z,key_drive
    bit 1,a
    jp z,key_save
    bit 3,a
    ld a,'F'
    ret z
    ld a,#ef
    call matrix_filter18n
    bit 4,a
    jr z,.down
    bit 3,a
    jr z,.up
    bit 2,a
    jr z,.next
    ld a,#f7
    in a,(#fe)
    bit 4,a
    ld a,'L'
    ret z
    ld a,#7f
    in a,(#fe)
    bit 3,a
    jr z,key_no
    rra
    ld a,'S'
    ret nc
    xor a
    ret
.down:
    ld a,'D'
    ret
.up:
    ld a,'U'
    ret
.next:
    ld a,'N'
    ret
; Letters are delivered with bit 7 set. Command keys have bit 7 clear.
letter:
    ld hl,keyrows
    ld bc,#fefe
.row:
    in a,(c)
    ld d,5
.next:
    rra
    jr nc,.found
    inc hl
    dec d
    jr nz,.next
    rlc b
    jr c,.row
    xor a
    ret
.found:
    ld a,(hl)
    cp 13
    ld a,'E'
    ret z
    ld a,(hl)
    or a
    ret z
    or 128
    ret
keyrows:
    db 0,"zxcvasdfgqwert1234509876poiuy",13,"lkjh ",0,"mnb"

key_opt: ld a,'O'
    ret
key_drive: ld a,'I'
    ret
key_save: ld a,'W'
    ret
key_tab: ld a,'T'
    ret

key_help: ld a,'?'
    ret
key_yes: ld a,'Y'
    ret
key_no: ld a,'Q'
    ret

layout_key: ld a,'A'
    ret
