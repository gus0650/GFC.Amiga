/* 00_menu - start any of the demos from one disk.
   Joystick or cursor keys up/down: choose. Fire or RETURN: start.
   Button 2 held for 2 s (or ESC) in a demo brings you back here; ESC in the menu goes to the shell.
   The menu gives the machine back to the OS (sys_exit), runs the demo as
   a normal program with dos.library Execute(), then takes over again.
   The demos sit next to the menu on the disk and share its data
   drawer. Built with "make menu".
   The list itself is the library's menu_run(): see docs/api.md. */
#define GFC_IMPLEMENTATION
#include "gfc.h"

#define VERSION "V0.6"
#define DRAWER "GFCDemos:"

#ifdef __VBCC__
LONG menu_Execute(__reg("a6") void *, __reg("d1") const char *cmd,
                  __reg("d2") LONG in, __reg("d3") LONG out) = "\tjsr\t-222(a6)";
#endif

typedef struct { const char *exe, *title; } Demo;

static const Demo demos[] = {
    { "01_copper",     "COPPER BARS" },
    { "02_vsprites",   "VSPRITES" },
    { "03_tilemap",    "TILEMAP" },
    { "04_bobs",       "BOBS" },
    { "05_sound",      "SOUND FROM CODE" },
    { "06_files",      "FILES, LEVELS, SAVE/LOAD" },
    { "07_text",       "TEXT AND NUMBERS" },
    { "08_scroll",     "SCROLLING MAP" },
    { "09_sounds",     "IFF SOUNDS" },
    { "10_dualpf",     "DUAL PLAYFIELD PARALLAX" },
    { "11_modes",      "EHB AND HAM" },
    { "12_joystick",   "JOYSTICK AND KEYS" },
    { "13_collision",  "COLLISION" },
    { "14_sound",      "4 SOUND CHANNELS" },
    { "15_checks",     "AUTOMATIC CHECKS" },
    { "16_timing",     "TIMING, RASTER BARS" },
    { "17_os",         "OS AND FILE_LOAD" },
    { "18_copperlist", "OWN COPPER LIST" },
    { "19_playfields", "TWO PLAYFIELDS" },
    { "20_particles",  "PARTICLES" },
    { "21_mouse",      "MOUSE" },
    { "22_walls",      "WALLS" },
    { "23_circles",    "CIRCLES" },
    { "12_misc",       "MISC (ALL IN ONE)" },
};
#define NDEMOS (sizeof(demos) / sizeof(demos[0]))

static const char *titles[NDEMOS];

static const UWORD palette[4] = { 0x000, 0xfff, 0x777, 0x2d2 };

/* shows the menu until a demo is chosen (returns its index) or it is
   cancelled (-1). sel: entry selected at the start and at the end. */
static WORD choose(UWORD *sel, BOOL failed)
{
    Bitmap screen;
    void *mem;
    Menu m;
    WORD r;

    if (!sys_init()) return -1;
    mem = sys_alloc_chip(BM_BYTES(320, 256, 2));
    if (!mem) { sys_exit(); return -1; }
    bm_init(&screen, mem, 320, 256, 2);
    display_init(&screen, 0);
    pal_set(0, palette, 4);
    display_on();

    m.title = "GFC.AMIGA DEMOS " VERSION;
    m.items = titles;
    m.count = NDEMOS;
    m.x = 16; m.y = 4;
    m.rows = (UWORD)((SCREEN_H - 24 - 20) / 10);       /* down to the help lines: 21 PAL, 15 NTSC */
    m.numbers = 1;
    m.fg = 1; m.sel = 3; m.dim = 2; m.bg = 0;
    if (failed) text_draw(&screen, 176, 4, "COULD NOT START", 1, 0);
    text_draw(&screen, 16, (UWORD)(SCREEN_H - 20), "UP/DOWN: CHOOSE  FIRE/RETURN: START", 2, 0);
    text_draw(&screen, 16, (UWORD)(SCREEN_H - 10), "HOLD B2 (2 S) IN A DEMO: BACK HERE", 2, 0);

    r = menu_run(&screen, &m, sel);
    sys_exit();
    return r;
}

int main(void)
{
    UWORD sel = 0, i;
    BOOL failed = 0;
    char cmd[64];
    for (i = 0; i < NDEMOS; i++) titles[i] = demos[i].title;
    for (;;) {
        WORD d = choose(&sel, failed);
        const char *s = DRAWER, *e;
        UWORD n = 0;
        if (d < 0) break;
        while (*s && n < sizeof(cmd) - 1) cmd[n++] = *s++;
        for (e = demos[d].exe; *e && n < sizeof(cmd) - 1; e++) cmd[n++] = *e;
        cmd[n] = 0;
        failed = !menu_Execute(sys_dosbase(), cmd, 0, 0);
    }
    return 0;
}
