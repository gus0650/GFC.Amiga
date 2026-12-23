# API reference

All functions come from `gfc.h`. Types: `UBYTE`/`BYTE` (8 bit),
`UWORD`/`WORD` (16), `ULONG`/`LONG` (32), `BOOL`. Colours are 12-bit
`0xRGB` values.

**Chip RAM.** Anything the custom chips read (bitmaps, bobs, copper
lists, samples) must be in chip RAM: either `sys_alloc_chip()` or a static
array declared with vbcc's `__chip` keyword. Vsprite images can be anywhere,
because the multiplexer copies them.

---

## sys

```c
BOOL  sys_init(void);
void  sys_exit(void);
```
`sys_init()` opens graphics.library, saves the screen, takes the blitter,
calls `Forbid()`, installs vertical-blank and keyboard interrupt servers and
switches off all DMA channels. Returns 0 on failure. `sys_exit()` undoes
everything and frees memory from `sys_alloc_chip()`. Call it before
`main()` returns. The OS stays frozen in between: no DOS, no file loading.
Load files before `sys_init()`.

```c
void  sys_wait_vbl(void);
void  sys_wait_line(UWORD line);
extern volatile ULONG sys_frame_count;
extern void (*sys_vbl_hook)(void);
```
```c
BOOL  sys_is_pal(void);
BOOL  sys_is_ntsc(void);
UWORD sys_frame_rate(void);     /* 50 or 60 */
```
PAL or NTSC, detected by `sys_init()` from graphics.library. `SCREEN_H` is
256 on PAL and 200 on NTSC; design games so that the important part fits
in 200 lines, or adapt to `SCREEN_H`.

`sys_wait_vbl()` waits for the next vertical blank (50 Hz PAL, 60 Hz NTSC). A good frame loop:

```c
while (running) {
    /* read input, move things, draw into the back buffer */
    display_show(back, 0, 0);   /* new bitplane pointers ...      */
    spr_mux_update();           /* ... and sprites ...            */
    sys_wait_vbl();             /* ... are on screen from here on */
    /* swap buffers */
}
``` `sys_wait_line()`
busy-waits until the beam has reached a raster line (0–312); if it is
already past it, it returns at once. `sys_vbl_hook`, if set, is called
inside the interrupt: keep it short.

```c
void *sys_alloc(ULONG bytes, UWORD where);   /* MEM_ANY or MEM_CHIP */
void *sys_alloc_chip(ULONG bytes);
void  sys_free(void *p);
```
Cleared memory. Works before `sys_init()` too. Everything still allocated
is freed by `sys_exit()`. Up to 64 allocations.

```c
void  sys_os_resume(void);
void  sys_os_pause(void);
BOOL  sys_is_taken(void);
void *sys_dosbase(void);         /* dos.library base for your own OS calls (e.g. Execute in 00_menu) */
```
Hand the machine back to AmigaOS for a moment and take it again. The file
functions do this themselves; you rarely need it.

```c
UWORD sys_rand(void);
void  sys_srand(UWORD seed);
```

---

## copper

```c
void   cop_begin(UWORD *chipbuf);
void   cop_move(UWORD reg, UWORD val);
void   cop_wait(UWORD y, UWORD x);
void   cop_end(void);
void   cop_jump(const UWORD *list);
UWORD *cop_pos(void);
void   cop_start(UWORD *list);
#define COP_SCREEN_Y(s)
```
Writes copper instructions into a buffer. Register names come from `hw.h`
(`COLOR00`, `BPLCON1`, …). `cop_wait()` takes a raster line and inserts the
extra wait needed past line 255. `COP_SCREEN_Y(s)` turns screen line `s` into a
raster line. Remember `cop_pos() + 1` before a `cop_move()` to change that
value later without rebuilding the list (see `01_copper`).

You normally don't call `cop_start()`: `display_init()` builds the main list
and leaves room for your effects. See `display_cop_user()`.

`cop_jump()` continues in another list, which ends with `cop_end()`. Use it when
your effect needs more room than `display_cop_user()` has.

---

## aga: 24-bit colours and wide sprites (A1200, A4000)

```c
BOOL aga_present(void);
void aga_init(void);
void aga_cop_colors(UWORD first, const ULONG *rgb, UWORD count);
BOOL aga_spr_init(AgaSprite *s, UWORD h);
void aga_spr_pos(AgaSprite *s, WORD x, WORD y);
void aga_spr_show(UWORD channel, const AgaSprite *s);
void aga_spr_clear(void);
```
Everything else in the library works on all chipsets, these functions need AGA.
Check `aga_present()` before `sys_init()`, call `aga_init()` after it.

`aga_cop_colors()` writes `count` colours `0xRRGGBB` into the copper list,
`count * 4 + 4` words.

An `AgaSprite` is 64 pixels wide and `h` high, with 3 colours. Draw into its
`bm` with the normal functions, for example `text_draw()`. Channel `n` uses the
colours `16 + n / 2 * 4 + 1` to `+ 3`. Call `aga_spr_clear()` after every
`display_init…()`. After `aga_init()` all sprites are 64 pixels wide, so the
vsprites and `display_set_sprite_ptr()` can't be used with it.

---

## display

```c
typedef struct { UBYTE *data; UWORD w, h, depth, bpr; } Bitmap;
#define BM_BYTES(w, h, depth)
void   bm_init(Bitmap *bm, void *chipmem, UWORD w, UWORD h, UWORD depth);
void   bm_plot(Bitmap *bm, WORD x, WORD y, UBYTE colour);
void   bm_make_mask(Bitmap *mask, const Bitmap *src);
UBYTE *bm_row(const Bitmap *bm, UWORD y, UWORD plane);
```
Bitmaps are **interleaved**: each row holds plane 0, then plane 1, and so
on. One blit then covers all planes. `bpr` = bytes per row of one plane.
`bm_plot()` is a slow CPU plot for setup work. `bm_make_mask()` turns a
picture into a mask with 1 plane of the same size (every pixel that is not
colour 0 is set), for `blit_hit()` and `tilemap_hit()`.

```c
void   display_init(const Bitmap *bm, UWORD flags);
void   display_on(void);
void   display_show(const Bitmap *bm, UWORD x, UWORD y);
```
`display_init()` builds the copper list for a 320 × `SCREEN_H` screen (or
the bitmap's height, if smaller) with `bm->depth` planes and starts it.
1–5 planes: 2–32 colours. 6 planes: Extra Half-Brite (64 colours: 32 +
half-bright copies) unless the bitmap is a HAM picture (`bm->flags`
`BM_HAM`, set by `iff_load` from the CAMG chunk) or `DISPLAY_HAM` is given;
`DISPLAY_EHB` forces EHB. 6 planes are lowres only and slow the CPU and
blitter down noticeably. `display_on()` turns on bitplane,
sprite, copper and blitter DMA. `display_show()` shows `bm` from pixel
`(x, y)`: use it for double buffering and scrolling. It changes the copper
list, so it takes effect at the **next** vertical blank. With double
buffering, call it, then `sys_wait_vbl()`, then draw into the other buffer.

```c
BOOL display_init_dual(const Bitmap *pf1, const Bitmap *pf2, UWORD flags);
void display_show_pf(UWORD pf, const Bitmap *bm, UWORD x, UWORD y);
```
Dual playfield: playfield 1 in front (colours 0–7), playfield 2 behind
(colours 8–15), each with its own bitmap and scroll position. Colour 0 of
each playfield is transparent; where both are, `COLOR00` shows. Depth
pairs: pf1 = pf2 or pf2 + 1 (1+1, 2+1, 2+2, 3+2, 3+3); returns 0 otherwise.
Bobs, text and tiles work on either bitmap as usual.

Flag `DISPLAY_HSCROLL` enables smooth x scrolling. The bitmap must be at
least `x + 336` pixels wide, and hardware sprite 7 is lost.

```c
void   pal_set(UWORD first, const UWORD *rgb4, UWORD count);
void   display_set_sprite_ptr(UWORD n, const UWORD *chipdata);
UWORD *display_cop_user(void);
```
`display_cop_user()` returns where the copper list ends. Add raster
effects there with `cop_begin()` … `cop_end()` (about 900 words free).
`display_set_sprite_ptr()` sets raw hardware sprite data. Don't use it on
channels the multiplexer owns.

---

## blit

```c
typedef struct { const UWORD *img, *mask; UWORD w, h, depth; } Bob;
void blit_wait(void);
void blit_clear(Bitmap *dst, UWORD x, UWORD y, UWORD w, UWORD h);
void blit_copy(const Bitmap *src, UWORD sx, UWORD sy,
               Bitmap *dst, UWORD dx, UWORD dy, UWORD w, UWORD h);
void blit_bob(Bitmap *dst, const Bob *bob, WORD x, WORD y);
void blit_restore(const Bitmap *bg, Bitmap *dst, const Bob *bob, WORD x, WORD y);
BOOL blit_hit(const Bob *bob, const Bitmap *mask, WORD x, WORD y);
void bob_make_mask(const UWORD *img, UWORD *mask, UWORD w, UWORD h, UWORD depth);
```
- `blit_clear` / `blit_copy` work in whole 16-pixel words. `blit_copy`
  needs `sx & 15 == dx & 15` and equal depths.
- `blit_bob` draws a masked bob at any x (cookie cut). The bob's `img` is
  interleaved like a bitmap, and `w` is a multiple of 16. The mask is the
  OR of all planes, repeated per plane: `bob_make_mask()` builds it. A bob
  not fully inside the bitmap is skipped, so leave 16 pixels at the right.
- `blit_restore` copies the area under a bob back from a clean background.
- `blit_hit` tells whether a bob would touch a set pixel of a 1-plane mask,
  pixel-exact. The blitter does the test and draws nothing. It returns 0 if
  the bob is not fully inside the mask: test the edges yourself.
- Blits run in the background. Functions wait for the previous blit
  before starting. Call `blit_wait()` before the CPU touches blitted memory.
- One blit handles at most 1024 rows, counting `h × depth` (e.g. 204
  lines at 5 planes). Split bigger copies (see `04_bobs`).

---

## sprite: vsprites and multiplexer

```c
typedef struct {
    const UWORD *data;   /* h lines x 2 words (plane 0, plane 1) */
    WORD  x, y;          /* screen position */
    UWORD h;
    UBYTE visible;
    UBYTE channel;       /* set by spr_mux_update, SPR_NONE if not shown */
} VSprite;

void  vspr_init(VSprite *vs, const UWORD *data, UWORD h);
void  spr_mux_init(UBYTE first, UBYTE count);
BOOL  spr_mux_add(VSprite *vs);
void  spr_mux_remove(VSprite *vs);
UWORD spr_mux_update(void);
```
A vsprite is a 16-pixel-wide image in 3 colours plus transparency, any
height. Register up to `SPR_MAX_VSPRITES` (32, define it larger before the
include for more) with `spr_mux_add()`. Call `spr_mux_update()` once per
frame right after `sys_wait_vbl()`. It sorts the vsprites by y, packs them onto the
hardware channels, and returns how many didn't fit.

`spr_mux_init(0, 8)` uses all channels. Use `(0, 7)` with
`DISPLAY_HSCROLL`. Reserve channels for other uses by starting higher.

Image format per line: `{ plane0, plane1 }`. Pixel colour = plane1 bit × 2
+ plane0 bit. Colours by channel pair: 0–1 → COLOR17–19, 2–3 → 21–23,
4–5 → 25–27, 6–7 → 29–31. A vsprite can land on any channel, so give
all pairs the same colours, or reserve channels.

Partly off-screen vsprites are clipped. More than 8 (or `count`) on the same
lines → some are dropped that frame. See hardware-notes.md.

---

## collide

```c
typedef struct { WORD x, y, w, h; } Rect;
BOOL  rect_overlap(const Rect *a, const Rect *b);
BOOL  rect_contains(const Rect *r, WORD x, WORD y);
BOOL  vspr_collide(const VSprite *a, const VSprite *b);
BOOL  vspr_rect(const VSprite *a, const Rect *r);
WORD  vspr_collide_any(const VSprite *a, VSprite *const *list, UWORD n);
void  coll_hw_setup(UWORD clxcon);
UWORD coll_hw_read(void);
```
`vspr_collide()` checks bounding boxes, then pixels: a hit needs two
non-transparent pixels on top of each other. It works on positions, so it
works for vsprites that were dropped. `vspr_collide_any()` returns the
index of the first hit or -1.

The hardware register (`CLX_*` bits) sees only what was actually shown, and
it can't tell multiplexed vsprites apart: use it for sprite–background tests.

---

## tilemap

```c
#define TILE_SIZE 16
typedef struct { const Bitmap *tiles; UBYTE *map; UWORD w, h; } Tilemap;

void  tilemap_init(Tilemap *tm, const Bitmap *tiles, UBYTE *map, UWORD w, UWORD h);
UBYTE tilemap_get(const Tilemap *tm, WORD tx, WORD ty);
void  tilemap_set(Tilemap *tm, UWORD tx, UWORD ty, UBYTE tile);
void  tilemap_draw_tile(const Tilemap *tm, Bitmap *dst, UWORD tx, UWORD ty, UWORD dx, UWORD dy);
void  tilemap_draw(const Tilemap *tm, Bitmap *dst, UWORD tx, UWORD ty, UWORD tw, UWORD th);
UBYTE tilemap_at_pixel(const Tilemap *tm, WORD px, WORD py);
BOOL  tilemap_rect_solid(const Tilemap *tm, WORD x, WORD y, WORD w, WORD h, UBYTE solid_from);
BOOL  tilemap_hit(const Tilemap *tm, const Bob *bob, const Bitmap *mask, WORD x, WORD y);
```
The tileset is a 16-pixel-wide bitmap with tile *n* at y = *n*×16, same
depth as the target. Up to 256 tiles. `tilemap_draw()` draws map tiles to the
same tile positions in `dst`. `tilemap_draw_tile()` draws one map tile anywhere
(dx multiple of 16). `tilemap_set()` changes the map only: redraw the tile
yourself. Outside the map, `tilemap_get()` returns 0.

For collision, number the tiles so that all solid ones come last, and test
with `tilemap_rect_solid(…, first_solid)`.

`tilemap_hit()` is the pixel-exact test for bobs and round or sloped tiles.
It needs the whole map as a mask: draw it with `tilemap_draw()`, then call
`bm_make_mask()`. Tile 0 must be empty. Over tiles 0 only it returns at once,
otherwise it calls `blit_hit()` (see `22_walls`).

Scrolling: draw the map into a bitmap wider than the screen and move it
with `display_show(x, y)` + `DISPLAY_HSCROLL` (see `03_tilemap`). A map
larger than a bitmap needs edge redrawing, which isn't part of 0.1.0.

---

## input

```c
BOOL  joy_quit(void);           /* button 2 (joystick port) held for 2 s: a quit that needs no keyboard */
UWORD joy_read(UBYTE port);     /* JOY_UP|JOY_DOWN|JOY_LEFT|JOY_RIGHT|JOY_FIRE|JOY_FIRE2|JOY_FIRE3
                                   FIRE2/FIRE3: 2nd and 3rd button (pins 9 and 5, read via POTGOR) */
BOOL  mouse_left(void);
BOOL  mouse_right(void);
BOOL  mouse_middle(void);
extern WORD mouse_x, mouse_y, mouse_dx, mouse_dy;
void  mouse_update(void);          /* once per frame */
void  mouse_set(WORD x, WORD y);
void  mouse_bounds(WORD x0, WORD y0, WORD x1, WORD y1);
BOOL  key_down(UBYTE rawkey);
BOOL  key_hit(UBYTE rawkey);
```
Mouse in port 1. `mouse_update()` reads the mouse counters once per frame:
`mouse_dx` / `mouse_dy` are the movement since the last call (mouse
counts, about one per pixel), `mouse_x` / `mouse_y` a position kept inside
the `mouse_bounds()` box (default: the whole screen, start in the middle).
`mouse_set()` moves it. Right and middle button are read from the pot
lines like `JOY_FIRE2` / `JOY_FIRE3`; many mice have no middle button.

Port 1 is the joystick port, 0 the mouse port. Raw key constants:
`KEY_ESC`, `KEY_SPACE`, `KEY_RETURN`, `KEY_UP/DOWN/LEFT/RIGHT`, `KEY_F1`,
`KEY_P`, `KEY_Q`, `KEY_A`, `KEY_Z`. Other keys use raw keycodes (0x00–0x67).
`key_hit()` is true once for every press, even a tap shorter than a frame
(the keyboard interrupt latches it). Use it for actions, `key_down()` for
keys that are held.

---

## audio

```c
#define AUDIO_PERIOD(hz)
void sfx_play(UBYTE ch, const BYTE *sample, UWORD len_words, UWORD period, UBYTE volume);
void sfx_loop(UBYTE ch, const BYTE *sample, UWORD len_words, UWORD period, UBYTE volume);
void sfx_stop(UBYTE ch);
void sfx_volume(UBYTE ch, UBYTE volume);
```
8-bit signed samples in chip RAM, length in **words** (bytes / 2, max
65535), volume 0–64, period from `AUDIO_PERIOD(rate)` (PAL; at most about
28 kHz). Starting a sound waits until Paula has stopped the old one on
this channel (two of its periods) and has fetched the new address: 6 to 8 raster
lines at 8 kHz, more for lower rates.
No music.

```c
typedef struct { BYTE *data; UWORD len, loop_start, loop_len, period; UBYTE volume; UWORD rate; } Sound;
void sound_play(UBYTE ch, const Sound *s);
void sound_loop(UBYTE ch, const Sound *s);
```
A `Sound` carries its own settings (lengths in words), usually from
`iff_load_sound`. `sound_play` plays it once; `sound_loop` plays it and
then repeats its loop part (or the whole sound if it has none) until
`sfx_stop`.

---

## file – loading and saving

```c
#define DATA_PATH(f)   /* "data/" f */
LONG  file_size(const char *name);
void *file_load(const char *name, ULONG *size, UWORD where);
LONG  file_read(const char *name, void *buf, ULONG max);
BOOL  file_save(const char *name, const void *data, ULONG size);
```
Files are read and written with AmigaDOS. Data files go in a `data`
drawer next to the program: `DATA_PATH("tiles.iff")`.

File names are relative to the current directory. That is the program's own
drawer when it is started from its icon or by the startup-sequence of the
ADF/HDF images. In the shell, `cd` to the drawer first. `PROGDIR:` isn't
used, because Kickstart 1.3 doesn't have it.

- `file_load` puts the whole file in new memory (`MEM_ANY` or `MEM_CHIP`).
  Free it with `sys_free()`, or leave it to `sys_exit()`.
- `file_read` reads into your buffer, `file_save` writes a raw block, and
  replaces an existing file. What's in the block is up to your game
  (e.g. a struct with a magic word, as in `06_files`).
- **During the game** each call hands the machine back to the OS while it
  runs: the display keeps going, but the game loop stops until the disk
  is done. Load before `sys_init()` where you can.
- `file_save` fails on a write-protected floppy or a full disk. Saving
  inside the Retro Game Coders IDE probably isn't kept.

---

## iff – pictures

```c
BOOL iff_load(const char *name, Bitmap *bm, UWORD *palette, UWORD *ncolours);
```
Loads an IFF ILBM into new chip RAM as an interleaved `Bitmap`. 1–5
planes, uncompressed or ByteRun1, a mask plane is skipped. `palette`
(may be NULL) gets up to 32 colours as `0xRGB`, `ncolours` how many.
Free with `sys_free(bm->data)`.

```c
BOOL iff_load_palette(const char *name, UWORD *palette, UWORD *ncolours);
```
Reads only the palette (CMAP) of an IFF ILBM: from a picture, or from a
palette file without picture data. Up to 32 colours as `0xRGB`; set them
with `pal_set(0, palette, n)`.

```c
BOOL iff_load_sound(const char *name, Sound *snd);
```
Loads an IFF 8SVX sound into chip RAM: uncompressed or Fibonacci-delta,
first octave only for multi-octave instruments. The one-shot and loop
(repeat) parts, the sample rate (as `period`, at most about 28 kHz) and
the volume come from the file. Up to 128 KB of samples. Free with
`sys_free(snd->data)`.

## tilemap – loading

```c
BOOL tilemap_load(Tilemap *tm, const Bitmap *tiles, const char *name, UWORD w, UWORD h);
BOOL tiles_from_sheet(Bitmap *strip, const Bitmap *sheet, UWORD count);
```
- Map files are **raw**: one byte per tile, row by row, no header, exactly
  `w * h` bytes. Width and height come from your code.
- Tile pictures are **sheets**: 16×16 tiles side by side in rows, numbered
  left to right, then the next row. `tiles_from_sheet` turns a sheet (e.g.
  from `iff_load`) into the tile column a `Tilemap` uses. `count` = 0
  takes all. Needs the blitter, so call it after `sys_init()` +
  `display_on()`.

---

## scroll – horizontal scrolling

```c
#define SCROLL_BM_WIDTH 720
void scroll_init(Scroller *s, const Tilemap *tm, Bitmap **bufs, UWORD nbuf);
void scroll_set(Scroller *s, WORD camx);
void scroll_update(Scroller *s, UWORD b);
void scroll_show(Scroller *s, UWORD b);
WORD scroll_bm_x(const Scroller *s, WORD worldx);
void scroll_redraw_rect(Scroller *s, UWORD b, WORD wx, WORD wy, UWORD w, UWORD h);
void scroll_reset(Scroller *s);
```
Scrolls a tile map of any width. The bitmap holds a ring of 22 tile
columns twice side by side, so only columns entering the view are drawn,
at most one per frame up to 16 pixels of movement.

- Bitmaps: `SCROLL_BM_WIDTH` (720) wide, map height × 16 high, display with
  `DISPLAY_HSCROLL` (7 sprite channels). 4 planes = 92 KB chip RAM each.
- Pass 1 or 2 buffers. Each frame: erase bobs with `scroll_redraw_rect`,
  `scroll_set` the camera, `scroll_update` the back buffer, draw bobs at
  `scroll_bm_x(world x)`, `scroll_show`, `sys_wait_vbl`, swap.
- Sprites use screen coordinates: world x − `s->camx`.
- After loading another level call `scroll_reset`.
- Dual playfield: `scroll_use_playfield(s, 1 or 2)`, one scroller per
  playfield, each with its own map and bitmap (see `10_dualpf`).

---

## text – 8×8 font

```c
void text_draw(Bitmap *bm, UWORD x, UWORD y, const char *s, UBYTE fg, UBYTE bg);
void text_number(Bitmap *bm, UWORD x, UWORD y, ULONG value, UWORD digits, UBYTE fg, UBYTE bg);
const UBYTE *text_glyph(char c);
```
Built-in original font, ASCII 32–95 (capitals, digits, punctuation);
lower case is drawn as upper case. x is rounded down to a multiple of 8.
With a `bg` colour the cells are filled, so new text overwrites old text;
`TEXT_TRANSPARENT` draws the letters only. `text_number` pads with zeros.

---

## particle

```c
typedef struct { WORD x, y, dx, dy; UWORD life, life0; ... } Particle;
typedef struct { ...; WORD gravity; ... } ParticleSys;
#define PART_FIX 16
void      part_init(ParticleSys *ps, Particle *pool, UWORD max, const UBYTE *ramp, UWORD nramp);
void      part_bounds(ParticleSys *ps, WORD x0, WORD y0, WORD x1, WORD y1);
Particle *part_emit(ParticleSys *ps, WORD x, WORD y, WORD dx, WORD dy, UWORD life);
void      part_burst(ParticleSys *ps, WORD x, WORD y, UWORD count, UWORD speed, UWORD life);
void      part_update(ParticleSys *ps);
void      part_erase(ParticleSys *ps, Bitmap *bm, UWORD buf);
void      part_draw(ParticleSys *ps, Bitmap *bm, UWORD buf);
UWORD     part_count(const ParticleSys *ps);
```
Single-pixel particles drawn by the CPU. The game owns the pool (an array
of `Particle`), so nothing is allocated during play. Positions and speeds
are in 1/16 pixel (`PART_FIX`); `x`, `y` passed to `part_emit` and
`part_burst` are pixels. `ps->gravity` is added to every particle's
vertical speed each frame. The colour comes from `ramp`, from the first
entry (new) to the last (about to die). Particles leaving the
`part_bounds` box (default: anywhere) or the bitmap die.

`part_draw` remembers the colour under each pixel and `part_erase`
puts it back, so particles fly over any background without trails. With
double buffering pass the buffer number (0 or 1): each buffer keeps its
own record. Frame loop:

```c
part_erase(&ps, back, b);    /* what this buffer showed two frames ago */
part_update(&ps);
part_draw(&ps, back, b);
display_show(back, 0, 0);
sys_wait_vbl();
b ^= 1;
```
About 200 particles on 3 planes fit in one frame on a 7 MHz 68000
(see `20_particles`).

---

## physics

```c
#define PHYS_FIX   16      /* 1 pixel = 16 units */
#define PHYS_FIXED 0       /* mass of an object nothing can move */
typedef struct {
    WORD x, y;             /* centre */
    WORD dx, dy;           /* speed per frame */
    UWORD r;               /* radius, 0 = not there */
    UWORD mass;            /* 1-255 or PHYS_FIXED */
} Body;
void  phys_move(Body *b);
BOOL  phys_hit(const Body *a, const Body *b);
BOOL  phys_bounce(Body *a, Body *b);
UWORD phys_bounce_all(Body *list, UWORD n, void (*hit)(Body *a, Body *b));
```
Circle colliders. Position, speed and radius are in 1/16 pixel. Two radii
together may be at most 181 pixels, positions from -1000 to 1000 pixels.

`phys_hit` only asks whether two circles overlap. `phys_bounce` also gives
them new speeds, but only while they move towards each other, so objects
that still overlap after a hit separate by themselves. `phys_bounce_all`
does this for every pair of a list and calls `hit` for each pair that
bounced (points, sound, damage). Use it instead of your own loop: 28 pairs
take 8 raster lines, with `phys_bounce` in a loop 52.

```c
static Body body[8];

static void on_hit(Body *a, Body *b) { ... }

for (i = 0; i < 8; i++) phys_move(&body[i]);
phys_bounce_all(body, 8, on_hit);
```

No square root is needed: `sqrt(dx*dx + dy*dy) < r` is the same as
`dx*dx + dy*dy < r*r`. For the new speeds the direction between the centres
is divided by the distance twice, which is the same as dividing by the
squared distance once.

Fast, small objects can jump past each other between two frames. Keep the
speed below the sum of the radii. For long objects use several circles.
See `23_circles`.

---

## menu

```c
typedef struct {
    const char *title;  const char * const *items;  UWORD count;
    UWORD x, y;  UWORD rows;  BOOL numbers;
    UBYTE fg, sel, dim, bg;
} Menu;
#define MENU_CANCEL (-1)
#define MENU_NONE   (-2)
WORD menu_run(Bitmap *bm, const Menu *m, UWORD *sel);
void menu_start(const Menu *m, MenuState *st, UWORD sel);
void menu_draw(Bitmap *bm, const Menu *m, const MenuState *st);
WORD menu_step(Bitmap *bm, const Menu *m, MenuState *st);
```
A list of text entries for title screens, options or level select.
Joystick (port 2) or cursor keys up/down move the selection (held: repeats),
fire or RETURN chooses, ESC or `joy_quit()` cancels. Longer lists scroll;
`rows = 0` shows as many as fit below `y` (title: two lines above the
list). `numbers` puts 01, 02, ... in front. Colours: `fg` entries, `sel`
selected entry, the `>` marker and the title, `dim` numbers, `bg` behind
the text.

`menu_run` draws the menu and waits (its own `sys_wait_vbl` loop) until an
entry is chosen (returns its index) or the menu is cancelled
(`MENU_CANCEL`). `*sel` sets the entry selected at the start and gets the
last one; pass NULL if you don't need it.

```c
static const char * const items[] = { "START GAME", "OPTIONS", "QUIT" };
Menu m = { "MY GAME", items, 3, 120, 100, 0, 0, 1, 3, 2, 0 };
switch (menu_run(&screen, &m, NULL)) { case 0: play(); break; ... }
```

To keep animating while the menu is shown, use the building blocks in
your own loop: `menu_start` once, `menu_draw` once, then `menu_step`
every frame. It returns the chosen index, `MENU_CANCEL`, or `MENU_NONE`
while nothing is chosen. See `00_menu`.

