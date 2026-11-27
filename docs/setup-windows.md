# Setup on Windows 11

## 1. vbcc

Download from Frank Wille's vbcc page (http://sun.hasenbraten.de/vbcc/):

- the **Windows x64 binaries** (vbccm68k, vc, vasmm68k_mot, vlink)
- the **m68k-kick13 target** (Kickstart 1.3 C library and startup code)
- the **config files** for your host

Unpack everything into one folder, e.g. `C:\vbcc`, so that you have
`C:\vbcc\bin`, `C:\vbcc\config` and `C:\vbcc\targets\m68k-kick13`.

Then set two environment variables (Settings → System → About →
Advanced system settings → Environment Variables):

- `VBCC` = `C:\vbcc`
- add `C:\vbcc\bin` to `Path`

Test in a new terminal:

```
vc +kick13 -v
```

No NDK is needed: GFC.Amiga declares the few OS calls it uses itself.

## 2. GNU make

```
winget install ezwinports.make
```

(Or use the `make` from MSYS2.) Test with `make --version`.

## 2b. amitools (for ADF/HDF images)

Install Python 3 (`winget install Python.Python.3.12`), then:

```
pip install amitools
```

Test with `xdftool --help`.

## 3. WinUAE

Install WinUAE and note the path to `winuae64.exe`. No Kickstart ROM is
needed: `make run` uses WinUAE's built-in AROS ROM, the same free ROM
the Retro Game Coders IDE runs, and the one the library is tested on.

Set this environment variable so `make run` finds WinUAE:

- `WINUAE` = `C:\Program Files\WinUAE\winuae64.exe`

Note: with the built-in AROS ROM on a 68000 machine without fast RAM,
WinUAE adds some extra RAM for AROS by itself, so free memory is a
little higher than on a stock A500.

## 4. Build and run

```
make EX=02_vsprites
make run
```

`make run` starts WinUAE with `uae/a500.uae` (A500, 68000, OCS, 512 KB
chip + 512 KB slow RAM) and the AROS ROM, and mounts `dh0/` as the boot drive. The
`s/startup-sequence` there starts `game`.

## 5. VS Code (optional)

Open the folder. `Ctrl+Shift+B` runs the **Build** task and asks which
example to build; **Build and run in WinUAE** is under *Terminal → Run Task*.
IntelliSense works without vbcc, because the library hides vbcc-only
keywords from other compilers.

## Troubleshooting

- **`vc: config file not found`** – `VBCC` isn't set, or `config\kick13`
  is missing.
- **WinUAE doesn't boot into the program** – no bootable drive. Check that
  `dh0\s\startup-sequence` exists and the `filesystem2` path in the
  Makefile is right.
- **Crash on exit** – every program must call `sys_exit()` before
  returning from `main()`.
