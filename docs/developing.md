# Changing the library

The library is developed as separate modules in `engine/` (one `.h` and
`.c` per module). `gfc.h` is generated from them:

```
make header        # or: python tools/amalgamate.py
```

Commit the regenerated `gfc.h` with your change, so people without
Python can use it.

Rules that keep the single header working:
- Every `static` name must be unique across all modules (they end up in
  one file). Prefix them with the module name.
- Include other modules with `#include "module.h"`. The generator removes
  local includes and orders the headers itself (lists in
  `tools/amalgamate.py`). Add new modules there.
- vbcc-only keywords (`__chip`, `__reg`, `__amigainterrupt`) must be hidden
  from other compilers (see `hw.h`, `os.h`, `sys.c`). A host compiler can
  then check the code:

```
gcc -std=c99 -Wall -fsyntax-only -I. examples/02_vsprites/main.c
```

Bump `VERSION` and add a line to `CHANGELOG.md` for every release.

## The linker library

`make lib` compiles every `engine/*.c` on its own (`build/lib/<module>.o`)
and joins the objects into `lib/gfc.lib`; an Amiga hunk library is just
objects one after another, and vlink takes only those a program needs. So
every module must compile alone with `-Iengine`, and anything a program
may call must be declared in the module's `.h`, not only in a `.c` or in
`os.h`. Check both ways after a change:

```
make examples            # one-file gfc.h
make examples LIB=1      # lib/gfc.lib
```

## The manual

`make manual` builds `dist/GFC.Amiga-Manual-v<VERSION>.pdf` with
`tools/make_manual.py`: pandoc turns README.md, the pages in `docs/` and
CHANGELOG.md into one HTML page (`build/manual/`), and Chrome prints it to
PDF. The order of the chapters is the `CHAPTERS` list in the script. The
examples chapter is made from the examples table in README.md, with the
screenshot `docs/manual/screens/<example>.png` if there is one (640 × 480,
taken on AROS). Install pandoc (`winget install JohnMacFarlane.Pandoc`) and
Chrome; set `CHROME=<path to chrome.exe>` if it isn't found.

After adding an example: add its row to the README table and its screenshot.

