/* hw.h - Amiga OCS hardware definitions, no NDK needed.
 * Register offsets are relative to $DFF000 and can be used directly in
 * copper lists (cop_move(BPLCON0, ...)) or with REGW()/REGL().
 */
#ifndef HW_H
#define HW_H

/* Lets host compilers / IntelliSense parse vbcc-specific keywords. */
#ifndef __VBCC__
#define __chip
#define __reg(x)
#endif

typedef unsigned char  UBYTE;
typedef signed char    BYTE;
typedef unsigned short UWORD;
typedef signed short   WORD;
typedef unsigned long  ULONG;
typedef signed long    LONG;
typedef int            BOOL;
#ifndef NULL
#define NULL ((void *)0)
#endif

#define CUSTOM_BASE 0xdff000UL
#define REGW(o) (*(volatile UWORD *)(CUSTOM_BASE + (o)))
#define REGL(o) (*(volatile ULONG *)(CUSTOM_BASE + (o)))

/* --- custom chip registers (offsets) --- */
#define DMACONR  0x002
#define VPOSR    0x004
#define VHPOSR   0x006
#define JOY0DAT  0x00a
#define JOY1DAT  0x00c
#define CLXDAT   0x00e
#define POTGOR   0x016
#define POTGO    0x034
#define INTENAR  0x01c
#define INTREQR  0x01e
#define BLTCON0  0x040
#define BLTCON1  0x042
#define BLTAFWM  0x044
#define BLTALWM  0x046
#define BLTCPT   0x048
#define BLTBPT   0x04c
#define BLTAPT   0x050
#define BLTDPT   0x054
#define BLTSIZE  0x058
#define BLTCMOD  0x060
#define BLTBMOD  0x062
#define BLTAMOD  0x064
#define BLTDMOD  0x066
#define BLTADAT  0x074
#define COP1LC   0x080
#define COP2LC   0x084
#define COPJMP1  0x088
#define COPJMP2  0x08a
#define DIWSTRT  0x08e
#define DIWSTOP  0x090
#define DDFSTRT  0x092
#define DDFSTOP  0x094
#define DMACON   0x096
#define CLXCON   0x098
#define INTENA   0x09a
#define INTREQ   0x09c
#define ADKCON   0x09e
#define BPL1PTH  0x0e0          /* BPLxPTH = BPL1PTH + 4*(x-1) */
#define BPLCON0  0x100
#define BPLCON1  0x102
#define BPLCON2  0x104
#define BPL1MOD  0x108
#define BPL2MOD  0x10a
#define SPR0PTH  0x120          /* SPRxPTH = SPR0PTH + 4*x */
#define COLOR00  0x180          /* COLORxx = COLOR00 + 2*xx */

/* DMACON bits */
#define DMAF_SETCLR  0x8000
#define DMAF_BBUSY   0x4000
#define DMAF_BZERO   0x2000   /* DMACONR: the last blit was all zero */
#define DMAF_BLTPRI  0x0400
#define DMAF_MASTER  0x0200
#define DMAF_RASTER  0x0100
#define DMAF_COPPER  0x0080
#define DMAF_BLITTER 0x0040
#define DMAF_SPRITE  0x0020
#define DMAF_AUDIO   0x000f

/* INTENA/INTREQ bits */
#define INTF_SETCLR  0x8000
#define INTF_INTEN   0x4000
#define INTF_EXTER   0x2000
#define INTF_BLIT    0x0040
#define INTF_VERTB   0x0020
#define INTF_COPER   0x0010
#define INTF_PORTS   0x0008

/* CIA-A */
#define CIAA_PRA (*(volatile UBYTE *)0xbfe001)

/* lowres display: 320 wide; 256 lines on PAL, 200 on NTSC (set by sys_init) */
#define SCREEN_W 320
extern UWORD display_height;
#define SCREEN_H display_height

/* 16 x 16 = 32 bit, one 68000 instruction. For addresses use this instead of
   (ULONG)a * b: the 68000 has no 32 bit multiplication, vbcc builds it from
   three of these plus additions. */
#ifdef __VBCC__
ULONG __mul16(__reg("d0") UWORD a, __reg("d1") UWORD b) = "\tmulu.w\td1,d0";
#define mul16(a, b) __mul16((UWORD)(a), (UWORD)(b))
/* the same with sign, and 32 bit / 16 bit = 16 bit. The quotient must fit. */
LONG __smul16(__reg("d0") WORD a, __reg("d1") WORD b) = "\tmuls.w\td1,d0";
WORD __sdiv16(__reg("d0") LONG a, __reg("d1") WORD b) = "\tdivs.w\td1,d0";
#define smul16(a, b) __smul16((WORD)(a), (WORD)(b))
#define sdiv16(a, b) __sdiv16((LONG)(a), (WORD)(b))
#else
#define mul16(a, b) ((ULONG)(UWORD)(a) * (UWORD)(b))
#define smul16(a, b) ((LONG)(WORD)(a) * (WORD)(b))
#define sdiv16(a, b) ((WORD)((LONG)(a) / (WORD)(b)))
#endif

#endif
