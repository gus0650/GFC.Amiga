# Testing

Every change is tested against the **AROS ROM only**, on an emulated
Amiga 500: 68000, OCS, 512 KB chip + 512 KB slow RAM, PAL.

## Procedure

1. Build all examples with vbcc: `make examples`.
2. For each example, boot the A500 with the AROS ROM and a hard-drive
   folder that holds the program and an `s/startup-sequence` starting it.
3. After the program has started, take a screenshot and check it against
   what the example should show.
4. Where the example uses input, drive it (joystick right + fire in
   `03_tilemap`, etc.) and screenshot again.
5. Press ESC once (a short tap) and check that the AROS shell comes back:
   the system must be restored cleanly.
6. A change passes when every example shows the right picture and quits
   back to the shell.

## Where it runs

- **WinUAE** (Windows): `make run EX=<example>` uses the built-in AROS ROM
  (`kickstart_rom_file=:AROS`) and boots from `dh0/`.
- **FS-UAE** (Linux, headless under Xvfb): used for automated runs. FS-UAE
  needs the AROS ROM as two files (main ROM and extension ROM). They can be
  taken from FS-UAE's open-source code.

Sound can't be checked this way, because the emulator runs without
audio output.
