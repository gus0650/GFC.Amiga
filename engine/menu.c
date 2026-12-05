#include "menu.h"
#include "sys.h"
#include "blit.h"
#include "text.h"
#include "input.h"

#define MENU_LINE 10

static UWORD menu_rows(const Menu *m)
{
    UWORD top = (UWORD)(m->y + (m->title ? 2 * MENU_LINE : 0)), r = m->rows;
    if (!r)
        r = (UWORD)(top < SCREEN_H ? (SCREEN_H - top) / MENU_LINE : 1);
    if (r > m->count) r = m->count;
    return r ? r : 1;
}

static UWORD menu_top(const Menu *m)
{
    return (UWORD)(m->y + (m->title ? 2 * MENU_LINE : 0));
}

static void menu_line(Bitmap *bm, const Menu *m, const MenuState *st, UWORD i)
{
    UWORD x = m->x, y;
    BOOL s = (BOOL)(i == st->sel);
    if (i < st->first || i >= st->first + menu_rows(m)) return;
    y = (UWORD)(menu_top(m) + (i - st->first) * MENU_LINE);
    text_draw(bm, x, y, s ? ">" : " ", m->sel, m->bg);
    x += 16;
    if (m->numbers) {
        text_number(bm, x, y, i + 1, m->count > 99 ? 3 : 2, s ? m->sel : m->dim, m->bg);
        x = (UWORD)(x + (m->count > 99 ? 32 : 24));
    }
    text_draw(bm, x, y, m->items[i], s ? m->sel : m->fg, m->bg);
}

void menu_start(const Menu *m, MenuState *st, UWORD sel)
{
    UWORD rows = menu_rows(m);
    st->sel = (UWORD)(sel < m->count ? sel : 0);
    st->first = 0;
    if (st->sel >= rows) st->first = (UWORD)(st->sel - rows + 1);
    st->prev = joy_read(1);            /* a fire still held from before doesn't count */
    st->delay = 0;
}

void menu_draw(Bitmap *bm, const Menu *m, const MenuState *st)
{
    UWORD i;
    if (m->title) text_draw(bm, m->x, m->y, m->title, m->sel, m->bg);
    for (i = st->first; i < st->first + menu_rows(m); i++)
        menu_line(bm, m, st, i);
}

WORD menu_step(Bitmap *bm, const Menu *m, MenuState *st)
{
    UWORD j = joy_read(1), old = st->sel, rows = menu_rows(m);
    if (key_down(KEY_UP))   j |= JOY_UP;
    if (key_down(KEY_DOWN)) j |= JOY_DOWN;
    if (key_hit(KEY_ESC) || joy_quit()) return MENU_CANCEL;
    if ((j & JOY_FIRE & ~st->prev) || key_hit(KEY_RETURN)) {
        st->prev = j;
        return (WORD)st->sel;
    }
    st->prev = j;
    if (!(j & (JOY_UP | JOY_DOWN))) st->delay = 0;
    else if (st->delay) st->delay--;
    else {                             /* move, then repeat every 8 frames while held */
        if (j & JOY_UP)   st->sel = (UWORD)(st->sel ? st->sel - 1 : m->count - 1);
        if (j & JOY_DOWN) st->sel = (UWORD)(st->sel + 1 < m->count ? st->sel + 1 : 0);
        st->delay = 8;
    }
    if (st->sel != old) {
        UWORD f = st->first;
        if (st->sel < st->first) st->first = st->sel;
        if (st->sel >= st->first + rows) st->first = (UWORD)(st->sel - rows + 1);
        if (st->first != f) {          /* scrolled: redraw the whole list */
            UWORD i;
            for (i = st->first; i < st->first + rows; i++) {
                UWORD y = (UWORD)(menu_top(m) + (i - st->first) * MENU_LINE);
                UWORD x0 = (UWORD)(m->x & ~15u);
                blit_clear(bm, x0, y, (UWORD)(bm->w - x0), 8);   /* old, longer text goes */
            }
            blit_wait();
            if (m->bg)                 /* blit_clear leaves colour 0 */
                for (i = st->first; i < st->first + rows; i++) {
                    char blank[41]; UWORD k, n = (UWORD)((bm->w - m->x) / 8);
                    if (n > 40) n = 40;
                    for (k = 0; k < n; k++) blank[k] = ' ';
                    blank[n] = 0;
                    text_draw(bm, m->x, (UWORD)(menu_top(m) + (i - st->first) * MENU_LINE), blank, m->bg, m->bg);
                }
            for (f = st->first; f < st->first + rows; f++) menu_line(bm, m, st, f);
        } else {
            menu_line(bm, m, st, old);
            menu_line(bm, m, st, st->sel);
        }
    }
    return MENU_NONE;
}

WORD menu_run(Bitmap *bm, const Menu *m, UWORD *sel)
{
    MenuState st;
    WORD r;
    menu_start(m, &st, sel ? *sel : 0);
    menu_draw(bm, m, &st);
    while ((r = menu_step(bm, m, &st)) == MENU_NONE)
        sys_wait_vbl();
    if (sel) *sel = st.sel;
    return r;
}
