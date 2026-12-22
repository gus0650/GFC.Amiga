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
6. `06_files` from its ADF and its HDF: level 1 appears (loaded from disk),
   key 2 loads level 2, S saves (green flash), 1 loads level 1, L brings
   back level 2 at the saved position. After the HDF run, `save.dat` must
   be next to the program (`xdftool Files.hdf list`).
7. Build the ADF and HDF (`make adf hdf`) and boot each one on its own,
   the ADF as the only floppy and the HDF as the only hard drive. The
   game must start by itself and quit back to the shell.
8. A change passes when every example shows the right picture and quits
   back to the shell, and both images boot.

The Workbench icon can't be checked this way, because the AROS ROM alone
has no Workbench.

## Where it runs

- **WinUAE** (Windows): `make run EX=<example>` uses the built-in AROS ROM
  (`kickstart_rom_file=:AROS`) and boots from `dh0/`.
- **FS-UAE** (Linux, headless under Xvfb): used for automated runs. FS-UAE
  needs the AROS ROM as two files (main ROM and extension ROM). They can be
  taken from FS-UAE's open-source code.

Sound can't be checked this way, because the emulator runs without
audio output.
