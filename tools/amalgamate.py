#!/usr/bin/env python3
"""Builds the single-header a500lib.h from engine/*.h and engine/*.c.

Usage: python tools/amalgamate.py   (run from the repository root)
"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ENGINE = ROOT / "engine"
OUT = ROOT / "a500lib.h"

# order matters: dependencies first
HEADERS = ["hw.h", "sys.h", "file.h", "copper.h", "display.h", "audio.h", "iff.h",
           "blit.h", "sprite.h", "collide.h", "tilemap.h", "scroll.h", "text.h", "input.h"]
INTERNAL = ["os.h"]
SOURCES = ["sys.c", "file.c", "copper.c", "display.c", "iff.c", "blit.c",
           "sprite.c", "collide.c", "tilemap.c", "scroll.c", "text.c", "input.c", "audio.c"]

LOCAL_INCLUDE = re.compile(r'^\s*#\s*include\s+"[^"]+"\s*$', re.M)


def body(name):
    text = (ENGINE / name).read_text(encoding="utf-8")
    text = LOCAL_INCLUDE.sub("", text)
    return f"/* ---- {name} ---- */\n{text.strip()}\n\n"


def main():
    version = (ROOT / "VERSION").read_text().strip()
    out = [f"""/* a500lib.h {version} - single-header Amiga 500 (OCS) game library for vbcc
 *
 * GENERATED from engine/ by tools/amalgamate.py - edit the files in engine/.
 *
 * In exactly ONE .c file:
 *     #define A500LIB_IMPLEMENTATION
 *     #include "a500lib.h"
 * Everywhere else just #include "a500lib.h".
 */
#ifndef A500LIB_H
#define A500LIB_H
#define A500LIB_VERSION "{version}"

"""]
    out += [body(h) for h in HEADERS]
    out.append("#endif /* A500LIB_H */\n\n")
    out.append("#if defined(A500LIB_IMPLEMENTATION) && !defined(A500LIB_IMPLEMENTED)\n"
               "#define A500LIB_IMPLEMENTED\n\n")
    out += [body(h) for h in INTERNAL]
    out += [body(c) for c in SOURCES]
    out.append("#endif /* A500LIB_IMPLEMENTATION */\n")
    OUT.write_text("".join(out), encoding="utf-8", newline="\n")
    print(f"wrote {OUT.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
