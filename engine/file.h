/* file.h - load and save files with AmigaDOS. Works before sys_init() and during
   the game: while the machine is taken over, each call hands it back to
   the OS for the duration of the load (the display keeps running, but
   the game loop stops until the load is done). */
#ifndef FILE_H
#define FILE_H
#include "hw.h"

LONG  file_size(const char *name);                       /* -1 if missing */

/* Load a whole file into new memory (MEM_ANY or MEM_CHIP, see sys.h).
   size may be NULL. Returns NULL on error. Free with sys_free(). */
void *file_load(const char *name, ULONG *size, UWORD where);

/* Read up to max bytes into buf. Returns bytes read or -1. */
LONG  file_read(const char *name, void *buf, ULONG max);

/* Write size bytes from data to a new file (replaces an existing one).
   Returns 0 on error, e.g. a write-protected floppy or a full disk. */
BOOL  file_save(const char *name, const void *data, ULONG size);

/* Data files live in a "data" drawer next to the program:
   iff_load(DATA_PATH("tiles.iff"), ...). PROGDIR: needs AROS or
   Kickstart 2.0+. */
#define DATA_PATH(f) "PROGDIR:data/" f
#endif
