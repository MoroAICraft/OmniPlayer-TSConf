; Stable natural merge. Names and the original sector identity never move.
; #24..2f three rotating vectors of 4 pages each (old, current, scratch).
; Each tuple is address, page, type. The parent row exists only in fetch.
; #30..73 and #74..b7 two demand-grown arenas. #b8..b9 run boundaries.
fold equ #7000
state:
order: db #24
pool: db #30
items: dw 0
files: dw 0
count: dw 0
firstfile: dw 0
truncated: db 0
arenaId: dd 0
has_content: db 0
level: db 0
state_size equ $-state
backup: db #28,#74
    ds state_size-3
    db #ff
scratch: db #2c
runs: dw 0
poolpage: db 0
freeptr: dw 0
lefthead: dd 0
righthead: dd 0
iLeft: dw 0
iRight: dw 0
iMiddle: dw 0
iEnd: dw 0
destidx: dw 0
r0: dw 0
oldruns: dw 0
numlen: db 0
swap_state:
    ld hl,state
    ld de,backup
    ld b,state_size
.s:
    ld c,(hl)
    ld a,(de)
    ld (hl),a
    ld a,c
    ld (de),a
    inc hl
    inc de
    djnz .s
    ret

init_fold:
    ld hl,fold
.lp:
    ld a,l
    cp 'A'
    jr c,.save
    cp 'Z'+1
    jr c,.lower
    cp 128
    jr c,.save
    cp 160
    jr c,.lower
    cp 192
    jr nz,.save
    inc a
    jr .save
.lower:
    add a,32
.save:
    ld (hl),a
    inc l
    jr nz,.lp
    ret
; A vector base page, HL ordinal, preserve DE
vector:
    ld b,a
    ld a,h
    rrca
    rrca
    rrca
    rrca
    and 3
    add a,b
    ld bc,#13af
    out (c),a
    ld a,h
    or #f0
    ld h,a
    add hl,hl
    add hl,hl
    ret
get_order:
    ld a,(order)
    jp vector
; sorted screen ordinal to paged header
record:
    ld a,(right)
    or a
    jp nz,pl_record
    ld a,(level)
    or a
    jr z,.real
    ld a,h
    or l
    jr nz,.child
    ld hl,up_record+8
    ret
.child:
    dec hl
.real:
    call get_order
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    ld a,(hl)
    out (c),a
    ex de,hl
    ret
up_record:
    ds 8
    db 16
    ds 8
    db 2,"..",0
fetch:
    call record
    ld de,-8
    add hl,de
    ld de,current-8
    ld bc,18
    ldir
    ld a,(current+9)
    ld c,a
    inc bc
    ldir
    ret

; Preserve an entire record in one window. Test before writing any byte.
add_record:
    ld hl,(freeptr)
    ld a,(namelen)
    ld c,a
    ld b,0
    ld de,19
    ex de,hl
    add hl,bc
    add hl,de
    jr nc,.room
    ld a,(poolpage)
    inc a
    ld hl,pool
    sub (hl)
    cp #44
    jp nc,out_space
    add a,(hl)
    ld (poolpage),a
    ld de,#c000
    ld hl,#c013
    add hl,bc
.room:
    ld (freeptr),hl
    ld a,(poolpage)
    ld (righthead+2),a
    ld bc,#13af
    out (c),a
    ld hl,lastlba
    ld bc,4
    ldir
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
    ld (righthead),de
    push de
    pop iy
    ld a,(ix+11)
    ld (iy+0),a
    and 16
    ld a,0
    jr nz,.dir
    call index_kind
.dir:
    ld (righthead+3),a
    ld a,(ix+26)
    ld (iy+1),a
    ld a,(ix+27)
    ld (iy+2),a
    ld a,(ix+20)
    ld (iy+3),a
    ld a,(ix+21)
    and 15
    ld (iy+4),a
    ld hl,5
    add hl,de
    ex de,hl
    push ix
    pop hl
    ld bc,28
    add hl,bc
    ld bc,4
    ldir
    ld a,(namelen)
    ld (de),a
    inc de
    ld c,a
    inc bc
    ld hl,namebuf
    ldir
    ld hl,(items)
    ld a,h
    or l
    jr z,.first
    ld a,l
    cp 1
    jr nz,.compare
    ld hl,8192
    ld (quota),hl
.compare:
    call compare_heads
    jr nc,.append
    call insert_near
    ret nc
.first:
    ld hl,(items)
    ld (runfirst),hl
    ld (destidx),hl
    call mark_run
.append:
    ld hl,(items)
    inc hl
    ld (items),hl
    dec hl
    call get_order
    ex de,hl
    ld hl,righthead
    ld bc,4
    ldir
    ld hl,righthead
    ld de,lefthead
    ld c,4
    ldir
    ret

; Carry only when RIGHT belongs before LEFT. Equal keys keep disk order.
compare_heads:
    ld hl,lefthead+3
    ld a,(righthead+3)
    cp (hl)
    ret nz
    ; Most comparisons happen while consecutive entries share a page.
    ld a,(lefthead+2)
    ld hl,righthead+2
    cp (hl)
    ld hl,(lefthead)
    jr nz,.far
    ld bc,#13af
    out (c),a
    ld bc,10
    add hl,bc
    ld de,(righthead)
    ex de,hl
    add hl,bc
    ex de,hl
.near:
    ld a,(de)
    cp (hl)
    jr nz,.slow
    or a
    ret z
    sub '0'
    cp 10
    jr c,.number
    inc hl
    inc de
    jr .near
.number:
    ; Fast equal-width numeric run. Different widths restart before any
    ; leading zeros, using the general arbitrarily long digit comparator.
    push hl
    push de
    ld b,0
.digit:
    inc hl
    inc de
    ld a,(hl)
    sub '0'
    cp 10
    jr nc,.endLeft
    ld c,a
    ld a,(de)
    sub '0'
    cp 10
    jr nc,.different
    cp c
    jr z,.digit
    inc b
    dec b
    jr nz,.digit
    cp c
    ld b,1
    jr nc,.digit
    inc b
    jr .digit
.endLeft:
    ld a,(de)
    sub '0'
    cp 10
    jr c,.different
    pop af
    pop af
    ld a,b
    or a
    jr z,.near
    dec a
    ret z
    scf
    ret
.different:
    pop de
    pop hl
.slow:
    ld bc,#13af
    exx
    ld h,high fold
    exx
    jr .loop
.far:
    ld de,10
    add hl,de
    ld de,(righthead)
    ex de,hl
    ld bc,10
    add hl,bc
    ex de,hl
    ld bc,#13af
    exx
    ld h,high fold
    exx
.loop:
    ld a,(lefthead+2)
    out (c),a
    ld a,(hl)
    exx
    ld l,a
    ld d,(hl)
    exx
    ld a,(righthead+2)
    out (c),a
    ld a,(de)
    exx
    ld l,a
    ld a,(hl)
    cp '0'
    jr c,.normal
    cp '9'+1
    jr nc,.normal
    ld a,d
    sub '0'
    cp 10
    jr c,.numeric
    ld a,(hl)
.normal:
    cp d
    exx
    ret nz
    or a
    ret z
    inc hl
    inc de
    jr .loop
.numeric:
    exx
    ; Strip leading zeros, compare significant lengths then digits.
    ex de,hl
    call .size
    ld (numlen),a
    ex de,hl
    ld a,(lefthead+2)
    out (c),a
    call .size
    push hl
    ld hl,numlen
    cp (hl)
    pop hl
    jr z,.digits
    ccf
    ret
.digits:
    or a
    jr z,.loop
    exx
    ld e,a
    exx
.numloop:
    ld a,(lefthead+2)
    out (c),a
    ld a,(hl)
    exx
    ld d,a
    exx
    ld a,(righthead+2)
    out (c),a
    ld a,(de)
    exx
    cp d
    exx
    ret nz
    inc hl
    inc de
    exx
    dec e
    exx
    jr nz,.numloop
    jr .loop
.size:
    ld a,(hl)
    cp '0'
    jr nz,.sig
    inc hl
    jr .size
.sig:
    push hl
    push bc
    ld b,0
.sz:
    ld a,(hl)
    sub '0'
    cp 10
    jr nc,.end
    inc b
    inc hl
    jr .sz
.end:
    ld a,b
    pop bc
    pop hl
    ret

; Run boundaries use 2 bytes each, no sentinel needed at 16384.
run_addr:
    add hl,hl
    ld a,h
    rlca
    rlca
    and 1
    add a,#b8
    ld bc,#13af
    out (c),a
    ld a,h
    or #c0
    ld h,a
    ret
mark_run:
    ld hl,(runs)
    inc hl
    ld (runs),hl
    dec hl
    ld a,h
    or l
    ret z              ; run 0 always starts at index 0
    call run_addr
    ld de,(destidx)
    ld (hl),e
    inc hl
    ld (hl),d
    ret
get_bound:
    ld hl,(r0)
    ld de,(oldruns)
    or a
    sbc hl,de
    ld hl,(items)
    ret nc
    ld hl,(r0)
    inc hl
    ld (r0),hl
    dec hl
    call run_addr
    ld e,(hl)
    inc hl
    ld d,(hl)
    ex de,hl
    ret
too_many:
    ld a,1
    jr incomplete
out_space:
    ld a,2
incomplete:
    ld (truncated),a
    ld sp,(scan_sp)
finish_index:
    ld hl,(items)
    ld a,(level)
    or a
    jr z,.root
    inc hl
.root:
    ld (count),hl
    ld de,(files)
    or a
    sbc hl,de
    ld (firstfile),hl
    call scan_progress
.pass:
    ld hl,(runs)
    ld de,2
    or a
    sbc hl,de
    ret c
    add hl,de
    ld (oldruns),hl
    ld hl,1
    ld (r0),hl
    dec hl
    ld (destidx),hl
    ld (runs),hl
    call sort_progress
.pair:
    ld hl,(destidx)
    ld (iLeft),hl
    ld de,(items)
    or a
    sbc hl,de
    jp z,.done
    call get_bound
    ld (iMiddle),hl
    ld (iRight),hl
    call get_bound
    ld (iEnd),hl
    call mark_run
    call .left
    ld hl,(iRight)
    ld de,(iEnd)
    or a
    sbc hl,de
    jr z,.restleft
    call .right
.choose:
    call compare_heads
    jr c,.useR
    ld hl,lefthead
    call .output
    ld hl,(iLeft)
    inc hl
    ld (iLeft),hl
    ld de,(iMiddle)
    or a
    sbc hl,de
    jr z,.restright
    call .left
    jr .choose
.useR:
    ld hl,righthead
    call .output
    ld hl,(iRight)
    inc hl
    ld (iRight),hl
    ld de,(iEnd)
    or a
    sbc hl,de
    jr z,.restleft
    call .right
    jr .choose
.restleft:
    ld hl,lefthead
    call .output
    ld hl,(iLeft)
    inc hl
    ld (iLeft),hl
    ld de,(iMiddle)
    or a
    sbc hl,de
    jp z,.pair
    call .left
    jr .restleft
.restright:
    ld hl,righthead
    call .output
    ld hl,(iRight)
    inc hl
    ld (iRight),hl
    ld de,(iEnd)
    or a
    sbc hl,de
    jp z,.pair
    call .right
    jr .restright
.done:
    ld hl,order
    ld a,(scratch)
    ld b,(hl)
    ld (hl),a
    ld a,b
    ld (scratch),a
    jp .pass
.left:
    ld hl,(iLeft)
    ld de,lefthead
    jr .get
.right:
    ld hl,(iRight)
    ld de,righthead
.get:
    call get_order
    ld bc,4
    ldir
    ret
.output:
    ex de,hl
    ld hl,(destidx)
    inc hl
    ld (destidx),hl
    dec hl
    ld a,(scratch)
    call vector
    ex de,hl
    ld bc,4
    ldir
    ld a,(destidx)
    and 31
    ret nz
    jp poll_cancel
; Keep small local inversions inside a run. At most 1024 neighbours
; (binary upper_bound, one LDDR). Never turn reverse order into n^2.
runfirst: dw 0
lo: dw 0
hi: dw 0
; Inserts are budgeted per group of 256 inputs. Seek backwards by
; doubling the distance, then use an upper bound inside the last bracket.
quota: dw 0
reach: dw 0
insert_near:
    ld hl,(quota)
    ld a,h
    or l
    scf
    ret z
    ld hl,(items)
    dec hl
    ld (hi),hl
    ld hl,1
.gallop:
    add hl,hl
    ld (reach),hl
    ex de,hl
    ld hl,(items)
    ld bc,(runfirst)
    or a
    sbc hl,bc
    or a
    sbc hl,de
    jr c,.whole
    add hl,bc
    push hl
    call .compare
    pop hl
    jr nc,.less
    ld (hi),hl
    ld hl,(reach)
    ld a,h
    cp 4
    jr c,.gallop
    scf
    ret
.less:
    inc hl
    jr .low
.whole:
    ld hl,(runfirst)
.low:
    ld (lo),hl
.search:
    ld de,(lo)
    ld hl,(hi)
    or a
    sbc hl,de
    jr z,.shift
    srl h
    rr l
    add hl,de
    push hl
    call .compare
    pop hl
    jr c,.upper
    inc hl
    ld (lo),hl
    jr .search
.upper:
    ld (hi),hl
    jr .search
.shift:
    ld hl,(items)
    or a
    sbc hl,de
    ld bc,(quota)
    ld a,c
    sub l
    ld c,a
    ld a,b
    sbc a,h
    ret c
    ld b,a
    ld (quota),bc
    ld hl,(items)
    ld a,d
    xor h
    and #f0
    jr nz,.across
    or a
    sbc hl,de
    add hl,hl
    add hl,hl
    push hl
    ld hl,(items)
    call get_order
    ld d,h
    ld e,l
    dec hl
    inc de
    inc de
    inc de
    pop bc
    lddr
    jr .write
.across:
    ; Rare case spanning a 4096-tuple boundary.
    ld hl,(items)
.next:
    push hl
    dec hl
    call get_order
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    ld c,(hl)
    inc hl
    ld b,(hl)
    pop hl
    push hl
    push bc
    call get_order
    pop bc
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    ld (hl),c
    inc hl
    ld (hl),b
    pop hl
    dec hl
    ld de,(lo)
    push hl
    or a
    sbc hl,de
    pop hl
    jr nz,.next
.write:
    ld hl,(lo)
    call get_order
    ex de,hl
    ld hl,righthead
    ld bc,4
    ldir
    ld hl,(items)
    inc hl
    ld (items),hl
    dec hl
    call get_order
    ld de,lefthead
    ld bc,4
    ldir
    or a
    ret
.compare:
    call get_order
    ld de,lefthead
    ld bc,4
    ldir
    jp compare_heads
