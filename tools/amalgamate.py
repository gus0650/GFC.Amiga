#!/usr/bin/env python3
"""Builds the single-header gfc.h from engine/*.h and engine/*.c.

Usage: python tools/amalgamate.py   (run from the repository root)
"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ENGINE = ROOT / "engine"
OUT = ROOT / "gfc.h"

# order matters: dependencies first
HEADERS = ["hw.h", "sys.h", "file.h", "copper.h", "display.h", "audio.h", "iff.h",
           "blit.h", "sprite.h", "collide.h", "tilemap.h", "scroll.h", "text.h", "particle.h", "physics.h", "input.h", "menu.h", "aga.h"]
INTERNAL = ["os.h"]
SOURCES = ["sys.c", "file.c", "copper.c", "display.c", "iff.c", "blit.c",
           "sprite.c", "collide.c", "tilemap.c", "scroll.c", "text.c", "particle.c", "physics.c", "input.c", "menu.c", "audio.c", "aga.c"]

LOCAL_INCLUDE = re.compile(r'^\s*#\s*include\s+"[^"]+"\s*$', re.M)


def body(name):
    text = (ENGINE / name).read_text(encoding="utf-8")
    text = LOCAL_INCLUDE.sub("", text)
    return f"/* ---- {name} ---- */\n{text.strip()}\n\n"


def main():
    version = (ROOT / "VERSION").read_text().strip()
    out = [f"""/* gfc.h {version} - GFC.Amiga: single-header Amiga 500 (OCS) game library for vbcc
 *
 * GENERATED from engine/ by tools/amalgamate.py - edit the files in engine/.
 *
 * In exactly ONE .c file:
 *     #define GFC_IMPLEMENTATION
 *     #include "gfc.h"
 * Everywhere else just #include "gfc.h".
 */
#ifndef GFC_H
#define GFC_H
#define GFC_VERSION "{version}"

"""]
    out += [body(h) for h in HEADERS]
    out.append("#endif /* GFC_H */\n\n")
    out.append("#if defined(GFC_IMPLEMENTATION) && !defined(GFC_IMPLEMENTED)\n"
               "#define GFC_IMPLEMENTED\n\n")
    out += [body(h) for h in INTERNAL]
    out += [body(c) for c in SOURCES]
    out.append("#endif /* GFC_IMPLEMENTATION */\n")
    OUT.write_text("".join(out), encoding="utf-8", newline="\n")
    print(f"wrote {OUT.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
