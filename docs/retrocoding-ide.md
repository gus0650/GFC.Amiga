# Using GFC.Amiga in the Retro Game Coders IDE

The [Retro Game Coders IDE](https://retrogamecoders.com/) compiles Amiga C
programs with vbcc in the browser and runs them on an emulated Amiga 500
with the AROS ROM. It compiles **one C file per program**, which is why
GFC.Amiga is a single header.

> Compiles with vbcc 0.9i, but not tried in the IDE yet. If something doesn't work, the most likely
> places are the AROS ROM and how the IDE adds extra files.

## Option A – add the header as a project file

If the IDE lets you add a second file to the project:

1. Add a file named `gfc.h` and paste the contents of
   [`gfc.h`](../gfc.h).
2. In your program:

```c
#define GFC_IMPLEMENTATION
#include "gfc.h"
```

## Option B – one file

Paste the whole of `gfc.h` at the top of your program, put
`#define GFC_IMPLEMENTATION` above it, and write your code below.

## Starting point

Any file in `examples/` works as a starting point. Each is one file
and generates its own graphics and sounds.

## Things to know
- Call `sys_init()` first and `sys_exit()` before `main()` returns.
- The OS is frozen while the game runs: no `printf`. Print before
  `sys_init()` or after `sys_exit()`.
