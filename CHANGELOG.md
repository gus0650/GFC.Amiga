# Changelog

## Unreleased
- `make adf` / `make hdf`: bootable ADF floppy and 2 MB HDF hardfile (OFS)
  with s/startup-sequence and a game drawer with a default icon. Needs
  amitools (xdftool). Both boot on the AROS ROM.
- Testing is done against the AROS ROM only. `make run` uses WinUAE's
  built-in AROS ROM, so no Kickstart file is needed.
- Work in progress: file loading (`file_load`, `iff_load`, `tilemap_load`)
  and memory functions `sys_alloc` / `sys_free`, `sys_os_resume` /
  `sys_os_pause`. Not tested yet.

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
- Single-header `a500lib.h` for vbcc projects and the Retro Game Coders IDE.
- Examples 01–05.
- Builds cleanly with vbcc 0.9i (`+kick13`, 68000). Not yet run on WinUAE,
  real hardware or AROS.
