# Running a game in an emulator

How to set up an Amiga 500 in an emulator and start a game from its HDF
(or ADF). The HDF comes from `make hdf` (see [disk images](disk-images.md)).
For a web page that starts a game without booting, see the
[web player](web-player.md).

| Emulator | Runs on | Config in this repo |
|---|---|---|
| [vAmigaWeb](https://vamigaweb.github.io) | any browser, also on phones | `vamiga/GFC-A500.zip` |
| WinUAE | Windows | `uae/a500.uae` |

## The machine

| Setting | With the AROS ROM | With a real Kickstart 1.3 |
|---|---|---|
| Model | A500, 68000, OCS, PAL | the same |
| Chip RAM | 512 KB | 512 KB |
| Slow RAM | 512 KB | 512 KB |
| Fast RAM | 2 MB | none |

AROS is the free Kickstart replacement. It needs about 900 KB for itself,
so on a plain 1 MB machine most games don't fit next to it. AROS then says
`file is not executable`. The fast RAM only makes room for AROS. It also
makes the CPU a little faster than on a stock A500, so check the speed of a
game with a real Kickstart and no fast RAM.

Kickstart ROMs are copyrighted and never part of this repository.

## vAmigaWeb

### Set it up (once)

1. Open <https://vamigaweb.github.io>. It asks for a system ROM.
2. Press **install free replacements** and choose **AROS**, or drop your own
   Kickstart file on the **kickstart rom** socket. Then press **Close**.
3. Drop `vamiga/GFC-A500.zip` on the page, or click **file slot** in the
   toolbar and pick the file. Nothing visible happens: the configuration is
   now stored in your browser.

### Start a game

1. Press the **snapshot / workspace browser** button in the toolbar, click
   **GFC-A500**, then **load workspace**. This sets up the A500. Do it each
   time you open the page.
2. At the top right, set the **second** port to
   *cursor key (move) space (fire)*, or to *touch joystick* on a phone.
   The games read the joystick in port 2.
3. Drop the game's `.hdf` on the page and choose **dh0:**. For an `.adf`,
   choose **df0:**.
4. The Amiga restarts, boots from the HDF and starts the game by itself.
   With AROS this takes about 10 seconds. The **warp** button (double arrow)
   shortens the wait; press it again when the title shows.

Sound starts after the first click on the page.

### Without the config file

Open the settings (gear), tab **Amiga**, and set *agnus revision* and
*denise revision* to OCS, *chip ram* to 512 KB, *slow ram* to 512 KB and
*fast ram* to 2 MB. With a real Kickstart set *fast ram* to 0.

The configuration itself is a text file:
`vamiga/GFC-A500.vamiga/config.retrosh`. After a change, zip the folder
`GFC-A500.vamiga` (the folder, not only the file) to `GFC-A500.zip` again.

## WinUAE

To build an example and start it in one go, use `make run`. See
[setup on Windows](setup-windows.md).

To start a finished HDF:

1. Start WinUAE and load `uae/a500.uae` under **Configurations**
   (**Load From...**).
2. Under **ROM**, choose *AROS (built-in)* or your Kickstart 1.3 file.
3. Under **RAM**, set *Slow* to 512 KB. With AROS also set *Z2 Fast* to
   2 MB, with Kickstart 1.3 leave it at none.
4. Under **CD & Hard drives**, press **Add Hardfile...** and choose the
   `.hdf`. Keep the suggested geometry and make sure it is bootable.
5. Under **Game ports**, set port 2 to a joystick or a keyboard layout.
6. Press **Start**. The game starts by itself.

## Leaving a game

ESC, or button 2 held for two seconds in the examples, goes back to the
shell. To start the game again from the shell of its own disk, type the name
of the program, e.g. `game`. If you copied it to another drawer, `cd` there
first, because it looks for its `data` drawer in the current directory.

## Troubleshooting

- **`file is not executable`** (AROS): out of memory. Add 2 MB fast RAM.
- **"Waiting for bootable media"**: no disk is mounted. Drop the HDF again
  and choose **dh0:**.
- **The title shows, but fire does nothing**: the joystick is in port 1.
  Set it in the second port.
- **Black or grey screen that stays**: the game couldn't load its files.
  The `data` drawer must be next to the program.

## What was tested

vAmigaWeb with vAmiga core 6.0.1 and AROS 2026-08-20: importing the config,
mounting an HDF or ADF, booting and playing with the keyboard. The WinUAE steps for
a finished HDF and Kickstart 1.3 haven't been tested yet.
