# ADF and HDF images

A game built with GFC.Amiga ships as two images:

- **ADF** – a bootable AmigaDOS floppy (880 KB, OFS).
- **HDF** – a bootable 2 MB hardfile (OFS, partitionless), for WinUAE,
  FS-UAE or a real Amiga with a hard drive.

Both have the same content:

```
s/startup-sequence     starts the game: <GAME>/<EXE>
<GAME>/                drawer named after the game
<GAME>/<EXE>           the program
<GAME>/<EXE>.info      its Workbench icon
<GAME>/data/           data files (if examples/<EX>/data/ exists)
```

Everything in `examples/<EX>/data/` is copied into the `data` drawer; the
game reads it as `PROGDIR:data/<name>`. Save files written with
`file_save("PROGDIR:...")` end up in the game drawer. On a floppy that
only works if the disk isn't write-protected.

Booting either image starts the game directly. The game can also be
started from the shell, or from Workbench by its icon.

## Building

Needs `xdftool` from amitools (`pip install amitools`, Python 3).

```
make adf EX=03_tilemap GAME=Tilemap        # dist/Tilemap.adf
make hdf EX=03_tilemap GAME=Tilemap        # dist/Tilemap.hdf
```

- `GAME` – volume and drawer name (default `Game`). No spaces.
- `EXE`  – program name on the disk (default `game`).
- `EX`   – which program to build (an example now; your game later).

## All examples on one disk

```
make menu                                  # dist/GFCDemos.hdf
```

Builds every example plus `00_menu` into one bootable hardfile. It boots
into the menu: joystick or cursor keys choose, fire or RETURN starts the
demo, ESC in a demo comes back to the menu, ESC in the menu goes to the
shell. All programs sit in the drawer `GFCDemos` and share one `data`
drawer; data files with the same name in several examples must be the
same file.

## The icon

`assets/icons/game.info` is one fixed Workbench 1.x tool icon (2 planes,
32×16 joystick, 8 KB stack). It's used for every game. Replace the file
to change the icon.

## Notes

- There is no drawer icon, so in Workbench the drawer only shows with
  "Show all files". Ask if you want one.
- WHDLoad isn't supported yet.
