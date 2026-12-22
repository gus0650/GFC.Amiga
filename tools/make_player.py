#!/usr/bin/env python3
"""Makes a web page that plays a game from a save state, without booting.

Boots the game's HDF once in vAmigaWeb (in an invisible browser), waits until
the game has loaded, saves the state of the whole Amiga and puts it next to
the player from web/. See docs/web-player.md.

Usage: python tools/make_player.py GAME.hdf --title "My game" --version 0.1
Needs: pip install playwright, then: playwright install chromium
"""
import argparse
import base64
import functools
import gzip
import http.server
import json
import shutil
import tempfile
import threading
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
WEB = ROOT / "web"
EMULATOR = WEB / "emulator"               # downloaded once, not in the repository

# A save state only works with the emulator core that made it, so the version is fixed.
COMMIT = "a527282d106214ee6ae4ea5641b30c70d83f5b1f"     # vAmigaWeb 6.0.1
SOURCE = "https://raw.githubusercontent.com/vamigaweb/vamigaweb.github.io/" + COMMIT + "/"
FILES = {
    "vAmiga.js": "vAmiga.js",
    "vAmiga.wasm": "vAmiga.wasm",
    "rom.bin": "roms/aros-rom-20260820.bin",
    "ext.bin": "roms/aros-ext-20260820.bin",
}

# The same machine as vamiga/GFC-A500.vamiga: the fast RAM is for AROS.
MACHINE = {
    "AGNUS_REVISION": "OCS", "DENISE_REVISION": "OCS", "CPU_REVISION": 0,
    "CHIP_RAM": 512, "SLOW_RAM": 512, "FAST_RAM": 2048,
}

RECORD_PAGE = """<!DOCTYPE html><canvas id="canvas"></canvas><script>
var use_ntsc_pixel, frame = 0, lastRead = 0, ready = false;
function js_set_display() {}
function scaleVMCanvas() {}
function message_handler(msg) { if (msg === 'MSG_HDR_READ') lastRead = frame; }
var Module = {onRuntimeInitialized() { ready = true; }};

async function load(name, url) {
  const data = new Uint8Array(await (await fetch(url)).arrayBuffer());
  const p = Module._malloc(data.length);
  Module.HEAPU8.set(data, p);
  Module.ccall('wasm_loadFile', 'string', ['string', 'number', 'number', 'number'], [name, p, data.length, 0]);
  Module._free(p);
}
async function boot(machine) {
  for (const [key, value] of Object.entries(machine)) {
    const error = Module.ccall('wasm_configure', 'string', ['string', 'string'], [key, String(value)]);
    if (error) throw new Error(key + ': ' + error);
  }
  await load('kick.rom_file', 'rom.bin');
  await load('kick.rom_ext_file', 'ext.bin');
  Module._wasm_run();
  await load('game.hdf', 'game.hdf');
  Module._wasm_reset();
}
/* Runs until the disk has been quiet for a while; returns the frame number. */
function runUntilLoaded(fixed, limit) {
  const done = () => fixed ? frame >= fixed : lastRead > 0 && frame > 300 && frame - lastRead > 75;
  while (!done()) {
    if (frame >= limit) throw new Error('the game was still loading after ' + limit + ' frames');
    Module._wasm_execute();
    frame++;
  }
  return frame;
}
function saveState() {
  const s = JSON.parse(Module.ccall('wasm_take_user_snapshot', 'string', [], []));
  const data = Module.HEAPU8.slice(s.address, s.address + s.size);
  Module.ccall('wasm_delete_user_snapshot', null, [], []);
  let text = '';
  for (let i = 0; i < data.length; i += 8192) text += String.fromCharCode(...data.subarray(i, i + 8192));
  return btoa(text);
}
</script><script src="vAmiga.js"></script>"""


def get_emulator():
    EMULATOR.mkdir(exist_ok=True)
    for name, path in FILES.items():
        target = EMULATOR / name
        if not target.exists():
            print("downloading", name)
            with urllib.request.urlopen(SOURCE + path) as r:
                target.write_bytes(r.read())


def record(hdf, frames):
    """Boots the HDF and returns the save state."""
    from playwright.sync_api import sync_playwright

    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        for name in FILES:
            shutil.copy(EMULATOR / name, folder / name)
        shutil.copy(hdf, folder / "game.hdf")
        (folder / "index.html").write_text(RECORD_PAGE, encoding="utf-8")

        class Handler(http.server.SimpleHTTPRequestHandler):
            def log_message(self, *args):
                pass

        server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Handler, directory=tmp))
        threading.Thread(target=server.serve_forever, daemon=True).start()
        try:
            with sync_playwright() as p:
                browser = p.chromium.launch()
                page = browser.new_page()
                page.goto(f"http://127.0.0.1:{server.server_port}/")
                page.wait_for_function("ready")
                page.evaluate("machine => boot(machine)", MACHINE)
                frame = page.evaluate("([f, l]) => runUntilLoaded(f, l)", [frames, 6000])
                state = base64.b64decode(page.evaluate("saveState()"))
                browser.close()
        finally:
            server.shutdown()
    print(f"save state taken after {frame} frames ({frame / 50:.1f} s of Amiga time)")
    return state


def main():
    a = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    a.add_argument("hdf", type=Path)
    a.add_argument("--title", required=True)
    a.add_argument("--version", required=True, help="e.g. 0.1")
    a.add_argument("--out", type=Path, help="output folder (default dist/NAME-web)")
    a.add_argument("--frames", type=int, default=0,
                   help="take the save state after this many frames instead of when loading ends")
    args = a.parse_args()

    out = args.out or ROOT / "dist" / (args.hdf.stem + "-web")
    get_emulator()
    state = gzip.compress(record(args.hdf, args.frames), 9, mtime=0)

    out.mkdir(parents=True, exist_ok=True)
    for old in out.glob("*.vAmiga.gz"):
        old.unlink()
    name = args.hdf.stem + ".vAmiga.gz"
    (out / name).write_bytes(state)
    game = {"title": args.title, "version": "v" + args.version, "state": name}
    (out / "player.json").write_text(json.dumps(game, indent=2) + "\n", encoding="utf-8")
    for file in (WEB / "index.html", WEB / "sound.js", EMULATOR / "vAmiga.js", EMULATOR / "vAmiga.wasm"):
        shutil.copy(file, out / file.name)
    print(f"wrote {out} (save state {len(state) // 1024} KB)")


if __name__ == "__main__":
    main()
