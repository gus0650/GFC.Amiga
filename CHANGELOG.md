# Changelog

## Unreleased
- Fixed lost and broken sounds when a channel is restarted: `sfx_play`,
  `sfx_loop`, `sound_play` and `sound_loop` now wait until Paula has really
  stopped (two periods of the old sound, 5 lines at 8 kHz), before it was
  only 1 to 2 lines.
- `make lib`: linker library `lib/gfc.lib`, one object per module; with
  `LIB=1` programs link against it and contain only the modules they use
  (examples: 8–17 KB instead of about 25 KB). `gfc.h` with
  `GFC_IMPLEMENTATION` keeps working as before.
- `sys_dosbase()` is now public (declared in `sys.h`), for own OS calls.
- `make manual`: the documentation as one PDF with a screenshot of every
  example (`tools/make_manual.py`, pandoc + Chrome).
- `physics`: round objects that bounce off each other like billiard balls
  (`Body`, `phys_move`, `phys_hit`, `phys_bounce`, `phys_bounce_all`), with
  mass, without square root or tables. 8 objects (28 pairs) take 8 raster
  lines on an A500. Example `23_circles`.
- `smul16()` and `sdiv16()`: one `muls.w` / `divs.w`, like `mul16()`.
- `aga`: 24 bit colours in copper lists and 64 pixel wide sprites for the
  AGA chips (`aga_present`, `aga_init`, `aga_cop_colors`, `aga_spr_*`).
  Programs that do not use it still run on every Amiga.
- `cop_jump`: continue in another copper list, for lists that are too long
  for the one of the display.
- Fixed lost keys on the A1200 with Kickstart 3.1: the OS sometimes took a
  key code before `kbd_server` saw it. The vertical blank interrupt now picks
  up what was missed.
- Pixel-exact collision of bobs with walls: `bm_make_mask` turns a picture
  into a 1-plane mask, `blit_hit` tests a bob against it with the blitter,
  `tilemap_hit` looks at the tiles first and only blits near a wall.
  Example `22_walls`.
- Faster drawing: addresses are calculated with `mul16()` (one `mulu.w`)
  instead of 32 bit multiplications. Used by the blitter, display, text and
  particle functions; results are unchanged.
- Web player: `make web` (or `tools/make_player.py`) turns an HDF into a page
  that starts the game from a save state, without booting. See
  `docs/web-player.md`.
- `docs/emulator.md`: how to set up an emulator and start a game, with a
  vAmigaWeb config (`vamiga/GFC-A500.zip`).
- `DATA_PATH()` is now `data/` instead of `PROGDIR:data/`, so loading no
  longer needs Kickstart 2.0. File names are relative to the current
  directory. The ADF/HDF images and the demo menu disk therefore hold the
  program and its `data` drawer in the root, without a game drawer.
- `menu`: ready-made menu (`menu_run`, or `menu_start` / `menu_draw` /
  `menu_step` inside your own loop): joystick or cursor keys, scrolling,
  optional numbers, cancel with ESC or `joy_quit()`. `00_menu` uses it.
- Mouse: `mouse_update()`, `mouse_x` / `mouse_y` (kept inside
  `mouse_bounds()`), `mouse_dx` / `mouse_dy`, `mouse_set()`, `mouse_right()`,
  `mouse_middle()`. Example `21_mouse`.
- `particle`: CPU pixel particles (`part_init`, `part_emit`, `part_burst`,
  `part_update`, `part_erase`, `part_draw`) with gravity, lifetime,
  colour ramp and exact background restore. Example `20_particles`.
- `joy_quit()`: button 2 held for 2 s; every example quits with it, so no
  keyboard is needed. `17_os` moved its OS pause to joystick down.
- `make menu`: one bootable HDF with every example and a menu (`00_menu`)
  to start them; ESC in a demo returns to the menu.
- `joy_read` also reports the 2nd and 3rd button (`JOY_FIRE2`, `JOY_FIRE3`),
  read from the pot lines (pins 9 and 5); no CD32 pad needed.
- `sys_wait_line` now waits until the beam has *reached* the line instead
  of waiting for exactly that line (one missed line used to cost a frame).
- Examples `12_joystick`, `13_collision`, `14_sound`, `15_checks`,
  `16_timing`, `17_os`, `18_copperlist`, `19_playfields`: one small demo per
  feature; every public function is now used by at least one example.
- PAL/NTSC detected at start: `sys_is_pal`, `sys_is_ntsc`, `sys_frame_rate`;
  `SCREEN_H` is 256 or 200. The display window is never taller than the
  bitmap.
- Dual playfield: `display_init_dual`, `display_show_pf`, per-playfield
  depths 1+1 to 3+3, `scroll_use_playfield`. Example `10_dualpf`.
- 6 planes: EHB (default) and HAM; `iff_load` reads 6-plane pictures and
  the CAMG chunk (`bm->flags`). Example `11_modes`.
- `iff_load_palette`: load only the palette (CMAP) of an IFF ILBM, also
  from palette files without picture data.
- Renamed from a500lib to **GFC.Amiga**. The header is now `gfc.h`, the
  switch `GFC_IMPLEMENTATION`. Function names are unchanged.
- `iff_load_sound`: IFF 8SVX sounds (uncompressed, Fibonacci-delta), with
  `Sound`, `sound_play`, `sound_loop` (one-shot part, then loop part).
  Example `09_sounds`.
- `scroll`: horizontal scrolling over maps of any width (ring of 22 columns
  in a 720 px bitmap), 1 or 2 buffers, bob erase by redrawing tiles.
  Example `08_scroll`.
- `text`: built-in 8×8 font (ASCII 32–95), `text_draw`, `text_number`.
  Example `07_text`.
- `make adf` / `make hdf`: bootable ADF floppy and 2 MB HDF hardfile (OFS)
  with s/startup-sequence and a game drawer with a default icon. Needs
  amitools (xdftool). Both boot on the AROS ROM.
- Testing is done against the AROS ROM only. `make run` uses WinUAE's
  built-in AROS ROM, so no Kickstart file is needed.
- Loading and saving from disk: `file_load`, `file_read`, `file_save`,
  `file_size`, `DATA_PATH()`. Works during the game: the
  machine is handed back to the OS for each call.
- `iff_load`: IFF ILBM pictures with palette (uncompressed / ByteRun1).
- `tilemap_load` (raw maps, one byte per tile) and `tiles_from_sheet`.
- `sys_alloc` / `sys_free` (any or chip RAM), `sys_os_resume` /
  `sys_os_pause`.
- Example `06_files`; images get a `data` drawer from `examples/<EX>/data/`.
- Tested from ADF and HDF on AROS, including saving to the HDF.

## 0.1.1
- Fix: short key taps were missed. Key presses are now latched in the
  keyboard interrupt, and `key_hit()` reads the latch.
- Fix: 04_bobs drew into the buffer still on screen (tearing).
  `display_show()` takes effect at the next vertical blank. The examples
  now call it before `sys_wait_vbl()`. The docs say so.
- Tested in FS-UAE (A500, 68000, OCS) on the AROS ROM.

## 0.1.0
- First version: system takeover, copper, interleaved bitmaps and display
  (with optional fine horizontal scrolling), blitter (clear, copy, bobs),
  vsprites with sprite multiplexer, collisions (rectangles, pixel-exact
  vsprites, hardware CLXDAT), 16x16 tile maps, joystick/mouse/keyboard,
  sound effects.
- Single-header `gfc.h` for vbcc projects and the Retro Game Coders IDE.
- Examples 01–05.
- Builds cleanly with vbcc 0.9i (`+kick13`, 68000). Not yet run on WinUAE,
  real hardware or AROS.
