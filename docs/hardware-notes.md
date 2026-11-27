# Hardware notes and limits

Things about the A500 that shape how you use the library.

## Memory
- 512 KB chip RAM on a stock A500. A 320×256 screen with 4 planes is 40 KB,
  with 5 planes 50 KB. Double buffering plus a clean background copy for bobs
  = 3 screens.
- The custom chips (copper, blitter, sprites, audio) only see chip RAM.
  Code and plain data can live in slow/fast RAM.

## Display
- Lowres, 320 wide; 256 lines on PAL, 200 on NTSC (detected at start). The
  window starts at raster line 44 ($2C).
- Dual playfield splits the planes: odd ones to playfield 1, even ones to
  playfield 2, so playfield 1 has the same depth as playfield 2 or one more.
- 6 planes (EHB, HAM) are lowres only; display DMA then takes most memory
  cycles, so CPU and blitter are much slower.
- Up to 5 bitplanes (32 colours). 5 planes slow the CPU and blitter down,
  because display DMA steals more memory cycles. 4 planes is a good balance.
- `DISPLAY_HSCROLL` fetches one extra word per line. Starting the fetch
  earlier takes the DMA slot of hardware sprite 7.

## Sprites and the multiplexer
- 8 hardware sprites, each 16 pixels wide, 3 colours + transparent.
  Sprites 0+1, 2+3, 4+5, 6+7 share a palette of 3 colours.
- A channel can show another sprite further down once the previous one has
  ended **plus one empty line** (the line where the next control words
  are fetched). The multiplexer enforces this.
- At most 8 vsprites (7 with HSCROLL) can share a raster line. Extras are
  dropped for that frame. Design formations around this: horizontal rows of
  up to 8 work, columns of any length work.
- Each channel buffer holds `SPR_CHAN_WORDS` (640) words, two buffers per
  channel: 20 KB chip RAM in total.

## Blitter
- A masked bob uses all 4 channels (A, B, C, D), about 4 memory cycles per
  word. A 32×24×4 bob is 3 words × 96 rows ≈ 1150 memory cycles, roughly 5
  raster lines, before display DMA slows it further. The CPU keeps running
  meanwhile.
- One blit is at most 1024 rows × 64 words (OCS).

## Interrupts and the OS
- The library keeps exec's interrupt handling and adds two servers:
  vertical blank (frame counter) and CIA-A (keyboard). The keyboard server
  runs first and takes all CIA-A events, so the OS sees no keys while your
  game runs.
- `Forbid()` is active between `sys_init()` and `sys_exit()`: no
  multitasking, no DOS calls.

## AROS ROM
The library is tested against the AROS ROM only: the free Kickstart
replacement that the Retro Game Coders IDE and WinUAE's built-in ROM use.
The library talks to the hardware directly and uses only a few
exec/graphics calls, so original Kickstart ROMs should work too, but
they aren't part of testing.
