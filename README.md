# GFC.Amiga

A small C game library for the **Amiga 500** (68000, OCS, 512 KB chip RAM),
built with **vbcc**. It drives the hardware directly — copper, blitter,
sprites, Paula — and uses the OS only to take over the machine and give it
back cleanly.

It ships as **one header file**, `gfc.h`, so it works in a normal vbcc
project and in single-file environments such as the
[Retro Game Coders online IDE](docs/retrocoding-ide.md).

> **Status: 0.1.1.** Builds with vbcc 0.9i (`+kick13`, 68000). Tested
> against the **AROS** ROM only (the ROM the Retro Game Coders IDE uses),
> in FS-UAE as an A500 (68000, OCS, 512 KB chip + 512 KB slow RAM). See
> [testing](docs/testing.md).

## Features

| Module | What it does |
|---|---|
| `sys` | Takes over and restores the system, vertical-blank sync, frame counter, chip RAM allocation, random numbers |
| `copper` | Build copper lists: `cop_move`, `cop_wait` (handles line 255+) |
| `display` | Interleaved bitmaps, lowres 320 wide on PAL (256 lines) and NTSC (200 lines, detected), 1–5 planes, EHB and HAM (6 planes), dual playfield, smooth horizontal scrolling, copper effects area |
| `blit` | Blitter clear and copy, masked bobs at any x, background restore |
| `sprite` | **Virtual sprites + multiplexer**: any number of 16-px, 3-colour vsprites spread over the 8 hardware sprites |
| `collide` | Rectangle tests, **pixel-exact vsprite collisions**, hardware collision register |
| `physics` | **Circle colliders**: round objects with mass that bounce off each other, 28 pairs in 8 raster lines |
| `aga` | AGA only: 24-bit copper colours, hardware sprites 64 pixels wide |
| `tilemap` | **16×16 tile maps** drawn with the blitter, tile lookup and solid-tile collision |
| `scroll` | Horizontal scrolling over maps of any width, single or double buffered |
| `text` | Built-in 8×8 font: text and numbers into any bitmap |
| `input` | Joysticks, mouse buttons, keyboard (raw keys, held and hit) |
| `audio` | Sound effects on Paula's 4 channels: one-shot, looping, volume |
| `file` | Load and save files from disk (`data/`), also during the game |
| `iff` | Load IFF ILBM pictures and palettes, and IFF 8SVX sounds (uncompressed or Fibonacci-delta) |

Games ship as a bootable **ADF** floppy and a bootable **HDF** hardfile,
built by `make adf` / `make hdf` ([details](docs/disk-images.md)).

## Quick start

```c
#define GFC_IMPLEMENTATION      /* in exactly one .c file */
#include "gfc.h"

int main(void)
{
    Bitmap screen;
    void *mem;

    if (!sys_init()) return 20;
    mem = sys_alloc_chip(BM_BYTES(320, 256, 4));
    bm_init(&screen, mem, 320, 256, 4);
    display_init(&screen, 0);
    display_on();

    while (!key_down(KEY_ESC)) {
        sys_wait_vbl();
        /* game here */
    }
    sys_exit();
    return 0;
}
```

Build with `vc +kick13 -c99 -O2 -cpu=68000 -I. game.c -o game`, or use
the Makefile.

### Two ways to use it

- **One file** (above): `#define GFC_IMPLEMENTATION` compiles the whole
  library into the program. Nothing else needed; each program is about
  25 KB, whatever it uses.
- **Linker library:** `make lib` builds `lib/gfc.lib` (one object per
  module). Compile the program with `-DGFC_IMPLEMENTED` and link with
  `-Llib -lgfc`; only the modules it uses go in, so programs are about half
  the size (8–17 KB for the examples). The Makefile does this with `LIB=1`,
  e.g. `make hdf EX=03_tilemap LIB=1`. The source stays the same:
  `-DGFC_IMPLEMENTED` switches its `GFC_IMPLEMENTATION` off.

```
vc +kick13 -c99 -O2 -cpu=68000 -I. -DGFC_IMPLEMENTED game.c -o game -Llib -lgfc
```

## Examples

| | |
|---|---|
| [`01_copper`](examples/01_copper/main.c) | Copper rainbow, 120 colour changes per frame |
| [`02_vsprites`](examples/02_vsprites/main.c) | 25 sprites on 8 channels with the multiplexer, pixel-exact collisions, a beep on hit |
| [`03_tilemap`](examples/03_tilemap/main.c) | Two-screen tile map, smooth scrolling, platformer player colliding with tiles |
| [`04_bobs`](examples/04_bobs/main.c) | 10 masked 16-colour bobs, double buffered |
| [`05_sound`](examples/05_sound/main.c) | Sound effects generated in code, one per channel |
| [`07_text`](examples/07_text/main.c) | The built-in font: character set, colours, live numbers |
| [`08_scroll`](examples/08_scroll/main.c) | 200-column level scrolling horizontally, double buffered, player + walking bobs |
| [`09_sounds`](examples/09_sounds/main.c) | IFF 8SVX sounds from disk: one-shot, loop part, compressed |
| [`10_dualpf`](examples/10_dualpf/main.c) | Dual playfield parallax: two 3-plane playfields, each with its own map scroller |
| [`11_modes`](examples/11_modes/main.c) | EHB with 64 colours, then a HAM picture loaded from IFF |
| [`00_menu`](examples/00_menu/main.c) | Menu that starts the other examples (`make menu`: all on one HDF) |
| [`12_joystick`](examples/12_joystick/main.c) | Both ports: directions and all three buttons, left mouse button, keys |
| [`13_collision`](examples/13_collision/main.c) | Vsprite vs vsprite, vsprite vs rectangle, hardware sprite collision, tile under the ship |
| [`14_sound`](examples/14_sound/main.c) | Four looping tones, volume and on/off per channel with the joystick |
| [`15_checks`](examples/15_checks/main.c) | Automatic OK/FAIL checks: files, palette from IFF, random, memory, rects, blit_clear, scroll_reset |
| [`16_timing`](examples/16_timing/main.c) | `sys_vbl_hook`, `sys_wait_line` raster bars, frame counter |
| [`17_os`](examples/17_os/main.c) | `file_load` during the game, `sys_os_resume` / `sys_os_pause`, `sys_is_taken` |
| [`18_copperlist`](examples/18_copperlist/main.c) | A complete own copper list, double-buffered, started with `cop_start` |
| [`20_particles`](examples/20_particles/main.c) | CPU pixel particles: explosions and fireworks over a background, double-buffered |
| [`21_mouse`](examples/21_mouse/main.c) | Mouse position, movement and all three buttons; draw with the mouse |
| [`22_walls`](examples/22_walls/main.c) | Pixel-exact collision of bobs with a tile map, tested by the blitter |
| [`23_circles`](examples/23_circles/main.c) | Circle colliders: 8 balls bounce like billiards, push the red one with the joystick |
| [`19_playfields`](examples/19_playfields/main.c) | Dual playfield, each playfield moved with `display_show_pf` |
| [`06_files`](examples/06_files/main.c) | IFF tile sheet + raw maps loaded from disk, level switching during the game, save/load |

Examples 01–05 generate their graphics and sounds in code (single file).
06 loads its data from `examples/06_files/data/`, so build it as an ADF or
HDF: `make adf EX=06_files GAME=Files`. `make EX=03_tilemap run` builds one and starts it in WinUAE.

## Documentation

- [Setup on Windows](docs/setup-windows.md): vbcc, make, WinUAE, VS Code
- [API reference](docs/api.md)
- [Hardware notes and limits](docs/hardware-notes.md)
- [Using it in the Retro Game Coders IDE](docs/retrocoding-ide.md)
- [Running a game in an emulator](docs/emulator.md): vAmigaWeb and WinUAE
- [Web player with save state](docs/web-player.md): a page that starts the game without booting
- [ADF and HDF images](docs/disk-images.md)
- [Testing](docs/testing.md)
- [Changing the library](docs/developing.md)
- **Manual as PDF:** `make manual` builds `dist/GFC.Amiga-Manual-v<version>.pdf` from these pages, with a screenshot of every example (needs pandoc and Chrome)

## Layout

```
gfc.h        the library (generated - edit engine/ instead)
engine/          library sources, one module per file
examples/        example programs
lib/             gfc.lib, built by make lib
tools/           amalgamate.py builds gfc.h, make_player.py makes web players,
                 make_manual.py builds the PDF manual
docs/manual/     manual style sheet and example screenshots
uae/a500.uae     WinUAE config (no ROM inside)
vamiga/          vAmigaWeb config (no ROM inside)
web/             web player, filled by tools/make_player.py
dh0/             emulated hard drive: build output + s/startup-sequence
dist/            built ADF / HDF images
assets/icons/    the default Workbench icon
```

Programs are tested on the free AROS ROM. Kickstart ROMs are never part of
this repository; `.gitignore` blocks them.
