#include "sys.h"
#include "os.h"

volatile ULONG sys_frame_count;
void (*sys_vbl_hook)(void);
volatile UBYTE key_state[128];
volatile UBYTE key_pressed[128];

static void *gfxbase;
static void *oldview;
static UWORD olddma, oldadk;
static OsInterrupt vbl_int, kbd_int;

#define SYS_MAX_ALLOCS 32
static void *allocs[SYS_MAX_ALLOCS];
static ULONG alloc_size[SYS_MAX_ALLOCS];

/* exec interrupt servers: vbcc __amigainterrupt saves registers and
   returns with the Z flag set from d0 (0 = let other servers run). */
#ifdef __VBCC__
#define SYS_ISR __amigainterrupt
#else
#define SYS_ISR
#endif

static SYS_ISR int vbl_server(void)
{
    sys_frame_count++;
    if (sys_vbl_hook)
        sys_vbl_hook();
    return 0;
}

static SYS_ISR int kbd_server(void)
{
    volatile UBYTE *icr = (volatile UBYTE *)0xbfed01;
    volatile UBYTE *sdr = (volatile UBYTE *)0xbfec01;
    volatile UBYTE *cra = (volatile UBYTE *)0xbfee01;
    UBYTE code, v, nv, n = 3;

    if (!(*icr & 0x08))                   /* reading ICR clears it */
        return 0;
    code = *sdr;
    *cra |= 0x40;                         /* handshake: SP as output, low */
    code = (UBYTE)~code;
    code = (UBYTE)((code >> 1) | (code << 7));   /* bit 7 = key released */
    key_state[code & 0x7f] = (UBYTE)!(code & 0x80);
    if (!(code & 0x80))
        key_pressed[code & 0x7f] = 1;    /* latched: short taps aren't lost */

    v = (UBYTE)(REGW(VHPOSR) >> 8);       /* hold ~3 raster lines (85 us) */
    while (n) {
        nv = (UBYTE)(REGW(VHPOSR) >> 8);
        if (nv != v) { v = nv; n--; }
    }
    *cra &= (UBYTE)~0x40;
    return 0;
}

BOOL sys_init(void)
{
    void *sysbase = OS_SYSBASE;

    gfxbase = __os_OpenLibrary(sysbase, "graphics.library", 0);
    if (!gfxbase)
        return 0;

    oldview = *(void **)((UBYTE *)gfxbase + 34);     /* GfxBase->ActiView */
    __os_LoadView(gfxbase, NULL);
    __os_WaitTOF(gfxbase);
    __os_WaitTOF(gfxbase);
    __os_OwnBlitter(gfxbase);
    __os_WaitBlit(gfxbase);

    vbl_int.type = 2; vbl_int.pri = 0;   vbl_int.name = "a500lib vbl";
    vbl_int.code = (void *)vbl_server;
    kbd_int.type = 2; kbd_int.pri = 127; kbd_int.name = "a500lib kbd";
    kbd_int.code = (void *)kbd_server;
    __os_AddIntServer(sysbase, INTB_VERTB, &vbl_int);
    __os_AddIntServer(sysbase, INTB_PORTS, &kbd_int);

    __os_Forbid(sysbase);
    olddma = REGW(DMACONR);
    oldadk = REGW(0x010);                /* ADKCONR */
    sys_wait_line(303);
    REGW(DMACON) = 0x7fff & ~DMAF_MASTER;  /* all channels off, master stays */
    REGW(DMACON) = DMAF_SETCLR | DMAF_MASTER;
    return 1;
}

void sys_exit(void)
{
    void *sysbase = OS_SYSBASE;
    UWORD i;

    if (!gfxbase)
        return;
    sys_wait_line(303);
    REGW(DMACON) = 0x7fff;
    REGW(ADKCON) = 0x7fff;
    REGW(DMACON) = (UWORD)(DMAF_SETCLR | olddma);
    REGW(ADKCON) = (UWORD)(0x8000 | oldadk);
    REGL(COP1LC) = *(ULONG *)((UBYTE *)gfxbase + 38);  /* GfxBase->copinit */
    REGW(COPJMP1) = 0;
    __os_Permit(sysbase);

    __os_RemIntServer(sysbase, INTB_PORTS, &kbd_int);
    __os_RemIntServer(sysbase, INTB_VERTB, &vbl_int);

    __os_WaitBlit(gfxbase);
    __os_DisownBlitter(gfxbase);
    __os_LoadView(gfxbase, oldview);
    __os_WaitTOF(gfxbase);
    __os_WaitTOF(gfxbase);
    __os_CloseLibrary(sysbase, gfxbase);
    gfxbase = NULL;

    for (i = 0; i < SYS_MAX_ALLOCS; i++) {
        if (allocs[i]) {
            __os_FreeMem(sysbase, allocs[i], alloc_size[i]);
            allocs[i] = NULL;
        }
    }
}

void *sys_alloc_chip(ULONG bytes)
{
    UWORD i;
    for (i = 0; i < SYS_MAX_ALLOCS; i++) {
        if (!allocs[i]) {
            void *p = __os_AllocMem(OS_SYSBASE, bytes, MEMF_CHIP | MEMF_CLEAR);
            if (p) { allocs[i] = p; alloc_size[i] = bytes; }
            return p;
        }
    }
    return NULL;
}

void sys_wait_vbl(void)
{
    ULONG f = sys_frame_count;
    while (sys_frame_count == f)
        ;
}

void sys_wait_line(UWORD line)
{
    while (((REGL(VPOSR) >> 8) & 0x1ff) != line)
        ;
}

static UWORD rnd = 0xace1;

void sys_srand(UWORD seed) { rnd = seed ? seed : 0xace1; }

UWORD sys_rand(void)
{
    rnd ^= (UWORD)(rnd << 7);
    rnd ^= (UWORD)(rnd >> 9);
    rnd ^= (UWORD)(rnd << 8);
    return rnd;
}
