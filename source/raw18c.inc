; Overlay #1b only. e5 normally reads every raw 16 KiB block into a new
; page. Above 47 pages both copies would no longer fit the 95-page pool.
; Reuse the exact allocation order. Do not treat gzip as resident output.
resident18c: db 0
pool18c:
    xor a
    ld (resident18c),a
    ld a,(rt_format)
    cp 35
    jp nz,pool6
    ld hl,prefs6+6
    ld a,(rt_bottom5)
    cp (hl)
    jp nz,rt_abort
    cp #30
    jr z,.arena
    cp #74
    jp nz,rt_abort
.arena:
    ld b,a
    ld a,(prefs6+7)
    sub b
    cp 48
    jp c,pool6
    cp 96
    jp nc,rt_abort
    ld c,a
    ; Independently check the staged page count using the full file size.
    ld hl,(rt_files5+3)
    ld a,(rt_files5+5)
    cp 24
    jp nc,rt_abort
    ld de,1
    or a
    sbc hl,de
    sbc a,0
    add hl,hl
    rla
    add hl,hl
    rla
    inc a
    cp c
    jp nz,rt_abort
    ld a,b
    call rt_map2
    ld hl,(#8000)
    ld de,#6756
    or a
    sbc hl,de
    jr nz,.other
    ld hl,(#8002)
    ld de,#206d
    or a
    sbc hl,de
    jr nz,.other
    ld a,c
    ld (resident18c),a
    ld a,b
    ld (prefs6+7),a             ; make staged banks available in order
    jr .restore
.other:
    ld a,c
    cp 65
    jp nc,rt_abort              ; no linear input beyond the old window
.restore:
    ld a,#d1
    call rt_map2
    jp pool6

; Called from rt_read5 AFTER normal EOF, truncation and 24-bit cursor
; handling. Accept the page only when the raw reader requests that same
; aligned block into its allocated bank. rt_src5 is logical, never map it.
copy18c:
    ld a,(resident18c)
    or a
    jr nz,.raw
    ld a,(rt_src5)
    bit 7,d
    jp z,rt_read.low
    jp rt_read.bank
.raw:
    ld a,h
    cp #40
    jp nz,rt_abort
    ld a,d
    cp #80
    jp nz,rt_abort
    ld a,e
    or l
    jp nz,rt_abort
    ld a,b
    cp #40
    jr c,.count
    jp nz,rt_abort
    ld a,c
    or a
    jp nz,rt_abort
.count:
    ld hl,rt_files5
    ld a,(rt_src5)
    sub (hl)
    ld hl,resident18c
    cp (hl)
    jp nc,rt_abort
    ld hl,#44bd                 ; e5 page count before this read
    cp (hl)
    jp nz,rt_abort
    ld l,a
    ld h,0
    push de
    ld de,rt_owner5
    add hl,de
    pop de
    ld a,(rt_pg2)
    cp (hl)
    jp nz,rt_abort
    ex de,hl
    add hl,bc
    ex de,hl
    jp rt_read.done
