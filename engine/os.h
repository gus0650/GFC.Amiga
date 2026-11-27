/* os.h - the few AmigaOS calls the library needs, declared with vbcc
   inline syntax so no NDK headers are required. Internal. */
#ifndef OS_H
#define OS_H
#include "hw.h"

#define MEMF_ANY   0UL
#define MEMF_CHIP  2UL
#define MEMF_CLEAR 0x10000UL

#define INTB_PORTS 3
#define INTB_VERTB 5

/* exec struct Interrupt (layout of struct Node + 2 fields) */
typedef struct OsInterrupt {
    struct OsInterrupt *succ, *pred;
    UBYTE type;           /* NT_INTERRUPT = 2 */
    BYTE  pri;
    const char *name;
    void *data;
    void *code;
} OsInterrupt;

#define OS_SYSBASE (*(void **)4)

#ifdef __VBCC__
void  __os_Forbid(__reg("a6") void *) = "\tjsr\t-132(a6)";
void  __os_Permit(__reg("a6") void *) = "\tjsr\t-138(a6)";
void  __os_AddIntServer(__reg("a6") void *, __reg("d0") ULONG n, __reg("a1") OsInterrupt *i) = "\tjsr\t-168(a6)";
void  __os_RemIntServer(__reg("a6") void *, __reg("d0") ULONG n, __reg("a1") OsInterrupt *i) = "\tjsr\t-174(a6)";
void *__os_AllocMem(__reg("a6") void *, __reg("d0") ULONG size, __reg("d1") ULONG req) = "\tjsr\t-198(a6)";
void  __os_FreeMem(__reg("a6") void *, __reg("a1") void *p, __reg("d0") ULONG size) = "\tjsr\t-210(a6)";
void  __os_CloseLibrary(__reg("a6") void *, __reg("a1") void *lib) = "\tjsr\t-414(a6)";
void *__os_OpenLibrary(__reg("a6") void *, __reg("a1") const char *name, __reg("d0") ULONG ver) = "\tjsr\t-552(a6)";
void  __os_LoadView(__reg("a6") void *, __reg("a1") void *view) = "\tjsr\t-222(a6)";
void  __os_WaitBlit(__reg("a6") void *) = "\tjsr\t-228(a6)";
void  __os_WaitTOF(__reg("a6") void *) = "\tjsr\t-270(a6)";
void  __os_OwnBlitter(__reg("a6") void *) = "\tjsr\t-456(a6)";
void  __os_DisownBlitter(__reg("a6") void *) = "\tjsr\t-462(a6)";
/* dos.library */
LONG  __os_Open(__reg("a6") void *, __reg("d1") const char *name, __reg("d2") LONG mode) = "\tjsr\t-30(a6)";
void  __os_Close(__reg("a6") void *, __reg("d1") LONG fh) = "\tjsr\t-36(a6)";
LONG  __os_Read(__reg("a6") void *, __reg("d1") LONG fh, __reg("d2") void *buf, __reg("d3") LONG len) = "\tjsr\t-42(a6)";
LONG  __os_Seek(__reg("a6") void *, __reg("d1") LONG fh, __reg("d2") LONG pos, __reg("d3") LONG mode) = "\tjsr\t-66(a6)";
LONG  __os_Write(__reg("a6") void *, __reg("d1") LONG fh, __reg("d2") const void *buf, __reg("d3") LONG len) = "\tjsr\t-48(a6)";
#else   /* host compilers: plain prototypes, for syntax checks only */
void  __os_Forbid(void *);
void  __os_Permit(void *);
void  __os_AddIntServer(void *, ULONG, OsInterrupt *);
void  __os_RemIntServer(void *, ULONG, OsInterrupt *);
void *__os_AllocMem(void *, ULONG, ULONG);
void  __os_FreeMem(void *, void *, ULONG);
void  __os_CloseLibrary(void *, void *);
void *__os_OpenLibrary(void *, const char *, ULONG);
void  __os_LoadView(void *, void *);
void  __os_WaitBlit(void *);
void  __os_WaitTOF(void *);
void  __os_OwnBlitter(void *);
void  __os_DisownBlitter(void *);
LONG  __os_Open(void *, const char *, LONG);
void  __os_Close(void *, LONG);
LONG  __os_Read(void *, LONG, void *, LONG);
LONG  __os_Seek(void *, LONG, LONG, LONG);
LONG  __os_Write(void *, LONG, const void *, LONG);
#endif

#define MODE_OLDFILE       1005
#define MODE_NEWFILE       1006
#define OFFSET_BEGINNING   (-1)
#define OFFSET_END         1

void *sys_dosbase(void);       /* opens dos.library on first use */

#endif
