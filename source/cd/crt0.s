; TS-08. Page 06, stack remains on page 20, DI except HALT.
.module crt0
.globl _main, _exit_failure
.area _HEADER (ABS)
.org 0x100
 call init_data
 call _main
 ld a,(_exit_failure)
 ret
.area _HOME
.area _CODE
.area _INITIALIZER
.area _GSINIT
.area _GSFINAL
.area _DATA
.area _INITIALIZED
.area _BSEG
.area _BSS
.area _HEAP
.area _GSINIT
init_data:
 ld bc,#l__DATA
 ld a,b
 or c
 jr z,copy_init
 ld hl,#s__DATA
 ld (hl),#0
 dec bc
 ld a,b
 or c
 jr z,copy_init
 ld d,h
 ld e,l
 inc de
 ldir
copy_init:
 ld bc,#l__INITIALIZER
 ld a,b
 or c
 jr z,done_init
 ld de,#s__INITIALIZED
 ld hl,#s__INITIALIZER
 ldir
done_init:
.area _GSFINAL
 ret
