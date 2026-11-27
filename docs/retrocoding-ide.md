# Using a500lib in the Retro Game Coders IDE

The [Retro Game Coders IDE](https://retrogamecoders.com/) compiles Amiga C
programs with vbcc in the browser and runs them on an emulated Amiga 500
with the AROS ROM. It compiles **one C file per program**, which is why
a500lib is a single header.

> Compiles with vbcc 0.9i, but not tried in the IDE yet. If something doesn't work, the most likely
> places are the AROS ROM and how the IDE adds extra files.

## Option A – add the header as a project file

If the IDE lets you add a second file to the project:

1. Add a file named `a500lib.h` and paste the contents of
   [`a500lib.h`](../a500lib.h).
2. In your program:

```c
#define A500LIB_IMPLEMENTATION
#include "a500lib.h"
```

## Option B – one file

Paste the whole of `a500lib.h` at the top of your program, put
`#define A500LIB_IMPLEMENTATION` above it, and write your code below.

## Starting point

Any file in `examples/` works as a starting point. Each is one file
and generates its own graphics and sounds.

## Things to know
- Call `sys_init()` first and `sys_exit()` before `main()` returns.
- The OS is frozen while the game runs: no `printf`. Print before
  `sys_init()` or after `sys_exit()`.
