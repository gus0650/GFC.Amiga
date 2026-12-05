/* menu.h - a ready-made menu: title screen, options, level select.
   Draws a list of text entries into a bitmap, moves the selection with the
   joystick (port 2) or the cursor keys, scrolls when the list is longer
   than the visible rows, and returns the chosen entry. */
#ifndef MENU_H
#define MENU_H
#include "display.h"

#define MENU_CANCEL (-1)

typedef struct {
    const char         *title;        /* drawn above the list; NULL: none */
    const char * const *items;        /* the entries, upper case and digits */
    UWORD               count;        /* number of entries */
    UWORD               x, y;         /* top left of the list, pixels */
    UWORD               rows;         /* visible rows; 0: as many as fit the screen */
    BOOL                numbers;      /* draw "01", "02", ... before each entry */
    UBYTE               fg, sel, dim; /* colours: entries, selected entry and title, numbers */
    UBYTE               bg;           /* background colour behind the text */
} Menu;

/* Shows the menu and waits until an entry is chosen with fire or RETURN
   (returns its index) or the menu is cancelled with ESC or joy_quit()
   (returns MENU_CANCEL). *sel is the entry selected at the start and the
   last one selected at the end; it may be NULL. Runs its own frame loop
   (sys_wait_vbl), so the display must be on. */
WORD menu_run(Bitmap *bm, const Menu *m, UWORD *sel);

/* Building blocks for a menu inside your own frame loop:
   menu_draw() draws title and the visible part of the list,
   menu_step() reads input once and returns the chosen index,
   MENU_CANCEL, or MENU_NONE when nothing was chosen this frame. */
#define MENU_NONE (-2)
typedef struct {
    UWORD sel, first;                 /* selected entry, first visible entry */
    UWORD prev, delay;                /* input state */
} MenuState;

void menu_start(const Menu *m, MenuState *st, UWORD sel);
void menu_draw(Bitmap *bm, const Menu *m, const MenuState *st);
WORD menu_step(Bitmap *bm, const Menu *m, MenuState *st);
#endif
