# Changelog

## 0.1.1
- Fix: short key taps were missed. Key presses are now latched in the
  keyboard interrupt, and `key_hit()` reads the latch.
- Fix: 04_bobs drew into the buffer still on screen (tearing).
  `display_show()` takes effect at the next vertical blank. The examples
  now call it before `sys_wait_vbl()`. The docs say so.
- Tested in FS-UAE (A500, 68000, OCS) with Kickstart 1.3 and 1.2.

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
