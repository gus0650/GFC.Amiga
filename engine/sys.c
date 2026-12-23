#include "sys.h"
#include "os.h"

volatile ULONG sys_frame_count;
void (*sys_vbl_hook)(void);
volatile UBYTE key_state[128];
volatile UBYTE key_pressed[128];
UWORD display_height = 256;

static void *gfxbase;
static void *dosbase;
static void *oldview;
static UWORD olddma, oldadk;
static OsInterrupt vbl_int, kbd_int;
static BOOL taken, resumed, ntsc;
static UWORD vblank_line = 303;           /* a line in the lower border */

#define SYS_MAX_ALLOCS 64
static void *allocs[SYS_MAX_ALLOCS];
static ULONG alloc_size[SYS_MAX_ALLOCS];

#define DMAF_DISK 0x0010

/* exec interrupt servers: vbcc __amigainterrupt saves registers and
   returns with the Z flag set from d0 (0 = let other servers run). */
#ifdef __VBCC__
#define SYS_ISR __amigainterrupt
#else
#define SYS_ISR
#endif

/* CIA-A serial register: holds the last key code until the next one comes */
#define KBD_SDR (*(volatile UBYTE *)0xbfec01)
static UBYTE kbd_last;

static void kbd_code(UBYTE raw)
{
    UBYTE code = (UBYTE)~raw;

    kbd_last = raw;
    code = (UBYTE)((code >> 1) | (code << 7));   /* bit 7 = key released */
    key_state[code & 0x7f] = (UBYTE)!(code & 0x80);
    if (!(code & 0x80))
        key_pressed[code & 0x7f] = 1;    /* latched: short taps aren't lost */
}

static SYS_ISR int vbl_server(void)
{
    UBYTE raw = KBD_SDR;

    sys_frame_count++;
    /* On Kickstart 3.1 kbd_server does not see every key: some are handled
       (and acknowledged) by the OS. Their code is still in the register, and
       two codes in a row are never equal. */
    if (raw != kbd_last)
        kbd_code(raw);
    if (sys_vbl_hook)
        sys_vbl_hook();
    return 0;
}

static SYS_ISR int kbd_server(void)
{
    volatile UBYTE *icr = (volatile UBYTE *)0xbfed01;
    volatile UBYTE *cra = (volatile UBYTE *)0xbfee01;
    UBYTE v, nv, n = 3;

    if (!(*icr & 0x08))                   /* reading ICR clears it */
        return 0;
    kbd_code(KBD_SDR);
    *cra |= 0x40;                         /* handshake: SP as output, low */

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
    {
        UWORD dflags = *(UWORD *)((UBYTE *)gfxbase + 206);   /* GfxBase->DisplayFlags */
        ntsc = (dflags & 1) && !(dflags & 4);                /* NTSC = 1, PAL = 4 */
        display_height = ntsc ? 200 : 256;
        vblank_line = ntsc ? 250 : 303;
    }
    __os_LoadView(gfxbase, NULL);
    __os_WaitTOF(gfxbase);
    __os_WaitTOF(gfxbase);
    __os_OwnBlitter(gfxbase);
    __os_WaitBlit(gfxbase);

    vbl_int.type = 2; vbl_int.pri = 0;   vbl_int.name = "gfc vbl";
    vbl_int.code = (void *)vbl_server;
    kbd_int.type = 2; kbd_int.pri = 127; kbd_int.name = "gfc kbd";
    kbd_int.code = (void *)kbd_server;
    kbd_last = KBD_SDR;
    __os_AddIntServer(sysbase, INTB_VERTB, &vbl_int);
    __os_AddIntServer(sysbase, INTB_PORTS, &kbd_int);

    __os_Forbid(sysbase);
    olddma = REGW(DMACONR);
    oldadk = REGW(0x010);                /* ADKCONR */
    sys_wait_line(vblank_line);
    REGW(DMACON) = 0x7fff & ~DMAF_MASTER;  /* all channels off, master stays */
    REGW(DMACON) = DMAF_SETCLR | DMAF_MASTER;
    taken = 1;
    resumed = 0;
    return 1;
}

BOOL sys_is_taken(void) { return taken && !resumed; }

BOOL sys_is_ntsc(void) { return ntsc; }

BOOL sys_is_pal(void) { return !ntsc; }

UWORD sys_frame_rate(void) { return (UWORD)(ntsc ? 60 : 50); }

void sys_os_resume(void)
{
    void *sysbase = OS_SYSBASE;
    if (!taken || resumed)
        return;
    resumed = 1;
    (void)REGW(DMACONR);
    while (REGW(DMACONR) & DMAF_BBUSY)    /* let our last blit finish */
        ;
    REGW(DMACON) = (UWORD)(DMAF_SETCLR | (olddma & DMAF_DISK));
    __os_RemIntServer(sysbase, INTB_PORTS, &kbd_int);  /* OS keyboard + CIA-A timers */
    __os_DisownBlitter(gfxbase);          /* trackdisk decodes with the blitter */
    __os_Permit(sysbase);
}

void sys_os_pause(void)
{
    void *sysbase = OS_SYSBASE;
    UWORD i;
    if (!taken || !resumed)
        return;
    __os_Forbid(sysbase);
    __os_OwnBlitter(gfxbase);
    __os_WaitBlit(gfxbase);
    REGW(DMACON) = DMAF_DISK;
    for (i = 0; i < 128; i++)             /* keys may have changed meanwhile */
        key_state[i] = key_pressed[i] = 0;
    kbd_last = KBD_SDR;
    __os_AddIntServer(sysbase, INTB_PORTS, &kbd_int);
    resumed = 0;
}

void *sys_dosbase(void)
{
    if (!dosbase)
        dosbase = __os_OpenLibrary(OS_SYSBASE, "dos.library", 0);
    return dosbase;
}

void sys_exit(void)
{
    void *sysbase = OS_SYSBASE;
    UWORD i;

    if (resumed)
        sys_os_pause();
    if (!taken)
        goto free_mem;
    taken = 0;
    sys_wait_line(vblank_line);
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

free_mem:
    if (dosbase) {
        __os_CloseLibrary(sysbase, dosbase);
        dosbase = NULL;
    }
    for (i = 0; i < SYS_MAX_ALLOCS; i++) {
        if (allocs[i]) {
            __os_FreeMem(sysbase, allocs[i], alloc_size[i]);
            allocs[i] = NULL;
        }
    }
}

void *sys_alloc(ULONG bytes, UWORD where)
{
    UWORD i;
    for (i = 0; i < SYS_MAX_ALLOCS; i++) {
        if (!allocs[i]) {
            void *p = __os_AllocMem(OS_SYSBASE, bytes,
                                    (where == MEM_CHIP ? MEMF_CHIP : MEMF_ANY) | MEMF_CLEAR);
            if (p) { allocs[i] = p; alloc_size[i] = bytes; }
            return p;
        }
    }
    return NULL;
}

void *sys_alloc_chip(ULONG bytes) { return sys_alloc(bytes, MEM_CHIP); }

void sys_free(void *p)
{
    UWORD i;
    if (!p)
        return;
    for (i = 0; i < SYS_MAX_ALLOCS; i++) {
        if (allocs[i] == p) {
            __os_FreeMem(OS_SYSBASE, p, alloc_size[i]);
            allocs[i] = NULL;
            return;
        }
    }
}

void sys_wait_vbl(void)
{
    ULONG f = sys_frame_count;
    while (sys_frame_count == f)
        ;
}

void sys_wait_line(UWORD line)
{
    /* until the beam has reached the line; returns at once if it is already
       past it (but not at the top of the next frame) */
    while (((REGL(VPOSR) >> 8) & 0x1ff) < line)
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
