# Changing the library

The library is developed as separate modules in `engine/` (one `.h` and
`.c` per module). `a500lib.h` is generated from them:

```
make header        # or: python tools/amalgamate.py
```

Commit the regenerated `a500lib.h` with your change, so people without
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
