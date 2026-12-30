#ifndef CDPLAY_HOST_H
#define CDPLAY_HOST_H
/* TS adapter in page 07. */
void YIELD(void);
void OS_CLS(unsigned char x) __sdcccall(0);
void OS_SETCOLOR(unsigned char x) __sdcccall(0);
void OS_SETXY(unsigned char x, unsigned char y) __sdcccall(0);
unsigned char OS_GETKEY(void);
unsigned long time(void) __sdcccall(0);
unsigned char input(unsigned int p) __sdcccall(0);
void output(unsigned int p, unsigned char v) __sdcccall(0);
void disable_interrupt(void);
void enable_interrupt(void);
#endif
