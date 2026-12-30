; TS host ABI. sdcccall(0) for legacy stack arguments only.
.module tshost
.globl _disable_interrupt, _enable_interrupt, _input, _output
.globl _time, _OS_SETXY, _OS_SETCOLOR, _OS_CLS, _YIELD, _OS_GETKEY
.globl _putchar, _pref_load, _pref_save, _modes_down
.area _CODE
_disable_interrupt:
_enable_interrupt:
 ; Host owns the bus continuously. Interrupts only run in wait_frame.
 ret
_input:
 ld hl,#2
 add hl,sp
 ld c,(hl)
 inc hl
 ld b,(hl)
 in l,(c)
 ret
_output:
 ld hl,#2
 add hl,sp
 ld c,(hl)
 inc hl
 ld b,(hl)
 inc hl
 ld a,(hl)
 out (c),a
 ret
_YIELD:
 jp 0xe803
_time:
 jp 0xe806
_OS_CLS:
 jp 0xe809
_OS_SETXY:
 ld hl,#2
 add hl,sp
 ld e,(hl)
 inc hl
 ld d,(hl)
 jp 0xe80c
_OS_SETCOLOR:
 ld hl,#2
 add hl,sp
 ld a,(hl)
 jp 0xe80f
_putchar:
 jp 0xe812
_OS_GETKEY:
 jp 0xe815
_pref_load:
 jp 0xe818
_pref_save:
 jp 0xe81b
_modes_down:
 jp 0xe81e
