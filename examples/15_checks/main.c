/* 15_checks - automatic checks of functions that show no picture of their
   own. Each line says OK or FAIL:
   file_save + file_size, iff_load_palette (data/pal.iff), sys_srand,
   sys_alloc(MEM_ANY), rect_overlap / rect_contains, blit_clear,
   scroll_reset. Also sys_frame_rate, the palette loaded from pal.iff
   and text_glyph drawn 4x size. ESC or fire: quit. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define VERSION "V0.2"

#define C_TEXT 1
#define C_DIM  2
#define C_OK   3
#define C_FAIL 4
#define C_BOX  6

static const UWORD palette[8] = { 0x000, 0xfff, 0x888, 0x2d2, 0xe22, 0xfd2, 0x24c, 0xf82 };
static UBYTE scroll_map[40];

static void result(Bitmap *bm, UWORD y, const char *name, BOOL ok)
{
    text_draw(bm, 8, y, name, C_TEXT, 0);
    text_draw(bm, 160, y, ok ? "OK  " : "FAIL", ok ? C_OK : C_FAIL, 0);
}

static void big_glyph(Bitmap *bm, WORD x0, WORD y0, char c)
{
    const UBYTE *g = text_glyph(c);
    WORD r, b, dx, dy;
    for (r = 0; r < 8; r++)
        for (b = 0; b < 8; b++)
            if (g[r] & (0x80 >> b))
                for (dy = 0; dy < 4; dy++)
                    for (dx = 0; dx < 4; dx++)
                        bm_plot(bm, (WORD)(x0 + b * 4 + dx), (WORD)(y0 + r * 4 + dy), C_BOX);
}

int main(void)
{
    Bitmap screen, sbm, stiles;
    Bitmap *sbufs[1];
    Tilemap stm;
    Scroller sc;
    Rect ra, rb;
    UWORD pal[32], npal = 0, i;
    UBYTE save[100];
    BOOL size_ok, pal_ok, srand_ok, alloc_ok, reset_ok, clear_ok, rect_ok;
    void *mem;

    /* --- checks that need the OS: before sys_init --- */
    for (i = 0; i < 100; i++) save[i] = (UBYTE)i;
    size_ok = file_save("PROGDIR:size.tmp", save, 100) && file_size("PROGDIR:size.tmp") == 100
              && file_size("PROGDIR:does-not-exist") == -1;
    pal_ok = iff_load_palette(DATA_PATH("pal.iff"), pal, &npal) && npal == 16;

    if (!sys_init()) return 20;
    mem = sys_alloc_chip(BM_BYTES(320, 256, 4));
    if (!mem) { sys_exit(); return 20; }
    bm_init(&screen, mem, 320, 256, 4);
    display_init(&screen, 0);
    pal_set(0, palette, 8);
    if (pal_ok) pal_set(8, pal + 8, 8);            /* colours 8-15 from pal.iff */
    display_on();

    /* --- automatic checks --- */
    {   /* sys_srand: the same seed gives the same numbers */
        UWORD a[4], b[4];
        sys_srand(1234); for (i = 0; i < 4; i++) a[i] = sys_rand();
        sys_srand(1234); for (i = 0; i < 4; i++) b[i] = sys_rand();
        srand_ok = a[0] == b[0] && a[3] == b[3] && a[0] != a[1];
    }
    {   /* sys_alloc in any RAM: write, read back, free */
        UBYTE *p = (UBYTE *)sys_alloc(4096, MEM_ANY);
        alloc_ok = p != NULL;
        if (p) {
            for (i = 0; i < 4096; i++) p[i] = (UBYTE)(i * 7);
            for (i = 0; i < 4096; i++) if (p[i] != (UBYTE)(i * 7)) alloc_ok = 0;
            sys_free(p);
        }
    }
    {   /* rect_overlap / rect_contains */
        ra.x = 10; ra.y = 10; ra.w = 20; ra.h = 20;
        rb.x = 25; rb.y = 25; rb.w = 10; rb.h = 10;
        rect_ok = rect_overlap(&ra, &rb) && rect_contains(&ra, 10, 29) && !rect_contains(&ra, 30, 10);
        rb.x = 30;
        rect_ok = rect_ok && !rect_overlap(&ra, &rb);
    }
    {   /* blit_clear: fill a box, clear a hole in it, check the hole is 0 */
        UWORD y, x, p;
        for (y = 120; y < 152; y++) for (x = 28; x < 32; x++) bm_row(&screen, y, 1)[x] = 0xff;
        blit_clear(&screen, 240, 128, 16, 16);
        blit_wait();
        clear_ok = 1;
        for (y = 128; y < 144; y++) for (p = 0; p < 4; p++)
            if (bm_row(&screen, y, p)[30] || bm_row(&screen, y, p)[31]) clear_ok = 0;
        if (bm_row(&screen, 120, 1)[30] != 0xff) clear_ok = 0;    /* outside stays */
    }
    {   /* scroll_reset: after a reset the scroller holds no columns */
        void *sm = sys_alloc_chip(BM_BYTES(SCROLL_BM_WIDTH, 16, 1));
        void *tmem = sys_alloc_chip(BM_BYTES(16, 16, 1));
        reset_ok = 0;
        if (sm && tmem) {
            bm_init(&sbm, sm, SCROLL_BM_WIDTH, 16, 1);
            bm_init(&stiles, tmem, 16, 16, 1);
            tilemap_init(&stm, &stiles, scroll_map, 40, 1);
            sbufs[0] = &sbm;
            scroll_init(&sc, &stm, sbufs, 1);
            scroll_update(&sc, 0);
            reset_ok = sc.lo[0] <= sc.hi[0];
            scroll_reset(&sc);
            reset_ok = reset_ok && sc.lo[0] > sc.hi[0];
            scroll_update(&sc, 0);
            reset_ok = reset_ok && sc.lo[0] == 0 && sc.hi[0] == 19;
            blit_wait();
        }
    }

    text_draw(&screen, 8, 0, "GFC.AMIGA CHECKS " VERSION, C_OK, 0);
    result(&screen, 12, "FILE_SIZE", size_ok);
    result(&screen, 22, "IFF_LOAD_PALETTE", pal_ok);
    result(&screen, 32, "SYS_SRAND", srand_ok);
    result(&screen, 42, "SYS_ALLOC MEM_ANY", alloc_ok);
    result(&screen, 52, "RECT_OVERLAP/CONT", rect_ok);
    result(&screen, 62, "BLIT_CLEAR", clear_ok);
    result(&screen, 72, "SCROLL_RESET", reset_ok);
    text_draw(&screen, 8, 82, "SYS_FRAME_RATE", C_TEXT, 0);
    text_number(&screen, 160, 82, sys_frame_rate(), 2, C_OK, 0);
    text_draw(&screen, 184, 82, "HZ", C_OK, 0);
    text_draw(&screen, 8, 92, "PALETTE FROM PAL.IFF:", C_DIM, 0);
    for (i = 0; i < 8; i++) {                       /* bar in colours 8-15 */
        UWORD y, x;
        for (y = 102; y < 110; y++) for (x = 0; x < 2; x++) {
            UWORD p, c = (UWORD)(8 + i);
            for (p = 0; p < 4; p++) bm_row(&screen, y, p)[1 + i * 2 + x] = (UBYTE)((c & (1 << p)) ? 0xff : 0);
        }
    }
    text_draw(&screen, 232, 92, "TEXT_GLYPH", C_DIM, 0);
    big_glyph(&screen, 256, 24, 'G');
    text_draw(&screen, 208, 152, "CLEARED", C_DIM, 0);

    text_draw(&screen, 8, 240, "ESC, FIRE OR HOLD B2: QUIT", C_DIM, 0);
    while (!key_hit(KEY_ESC) && !joy_quit() && !(joy_read(1) & JOY_FIRE))
        sys_wait_vbl();
    sys_exit();
    return 0;
}
