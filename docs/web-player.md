# Web player with save state

Puts a finished game on a web page that starts at once. The page doesn't boot
the Amiga. It loads a **save state** (vAmiga calls it a snapshot): the
complete Amiga, taken when the game had just finished loading. After the tap
on **Start** the game is there in well under a second.

To run a game in a normal emulator instead, see
[running a game in an emulator](emulator.md).

## Make a player

Once, on your computer:

```
pip install playwright
playwright install chromium
```

Then, for every new build:

```
make web EX=06_files GAME=Files GAME_VERSION=0.1
```

or for an HDF from another project:

```
python tools/make_player.py MyGame_v0.1.hdf --title "My game" --version 0.1
```

The result is a folder, here `dist/Files-web/`:

| File | What it is |
|---|---|
| `index.html` | the player: picture, sound, touch pad, keyboard |
| `sound.js` | feeds the sound to the browser |
| `player.json` | title, version and the name of the save state |
| `Files.vAmiga.gz` | the save state, compressed |
| `vAmiga.js`, `vAmiga.wasm` | the emulator (vAmigaWeb 6.0.1) |

Put the whole folder on a web server. Opening `index.html` as a file doesn't
work, because browsers don't let such pages load other files. To try it:

```
python -m http.server -d dist/Files-web
```

and open <http://localhost:8000>.

**Make a new save state for every build.** The game inside is the one from the
HDF at the time, so an old save state shows the old game.

## How it works

1. `tools/make_player.py` downloads the emulator and the AROS ROM once to
   `web/emulator/` (not part of the repository).
2. It boots the HDF in an invisible browser: A500, 68000, OCS, 512 KB chip +
   512 KB slow RAM, and 2 MB fast RAM for AROS.
3. When the hard disk has been quiet for 75 frames, the game has loaded. Then
   it saves the state. For a game that keeps loading during its intro, set the
   moment yourself with `--frames` (50 frames = 1 second).
4. The state holds the memory, all chips, the ROM and the hard disk. So the
   game can still load files later, and the page needs neither HDF nor ROM.
   Compressed it is below 1 MB for a small game, because most of the memory is
   empty (about 7 MB unpacked).

In the page:

- Switching the Amiga on resets it. So the page loads the state, switches on,
  and loads the state again.
- **Restart** loads the state once more.

## Limits

- A save state only works with the emulator core that made it. That's why the
  tool uses one fixed vAmigaWeb version and copies it next to the page. If you
  change `COMMIT` in the tool, delete `web/emulator/` and make all players
  again.
- The game always starts from the same state. A random generator that isn't
  seeded from the player's input gives the same numbers every time.
- Files the game saves are gone after **Restart** or closing the page.
- The machine has 2 MB fast RAM for AROS and is a little faster than a stock
  A500. A real Kickstart ROM must not go into a save state you publish.
- The browser needs `DecompressionStream`: Chrome 80, Firefox 113, Safari 16.4
  or newer.

## Controls

Joystick in port 2: the pad and **Fire**, or cursor keys and space. ESC is
passed on to the game.

The emulator is [vAmigaWeb](https://github.com/vAmigaWeb/vAmigaWeb), free
software under its own licence. Keep the link to it in the page when you
publish a player.
