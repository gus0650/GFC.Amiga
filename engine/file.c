#include "file.h"
#include "sys.h"
#include "os.h"

/* run DOS with the OS awake; returns whether we have to pause again */
static BOOL file_os_begin(void)
{
    if (!sys_is_taken())
        return 0;
    sys_os_resume();
    return 1;
}

static void file_os_end(BOOL was_taken)
{
    if (was_taken)
        sys_os_pause();
}

static LONG file_open(const char *name, LONG *size)
{
    void *dos = sys_dosbase();
    LONG fh;
    if (!dos)
        return 0;
    fh = __os_Open(dos, name, MODE_OLDFILE);
    if (fh && size) {
        __os_Seek(dos, fh, 0, OFFSET_END);
        *size = __os_Seek(dos, fh, 0, OFFSET_BEGINNING);  /* returns old position */
    }
    return fh;
}

LONG file_size(const char *name)
{
    BOOL was = file_os_begin();
    LONG size = -1, fh = file_open(name, &size);
    if (fh)
        __os_Close(sys_dosbase(), fh);
    else
        size = -1;
    file_os_end(was);
    return size;
}

void *file_load(const char *name, ULONG *size, UWORD where)
{
    BOOL was = file_os_begin();
    LONG len = 0, fh = file_open(name, &len);
    void *buf = NULL;

    if (fh) {
        if (len > 0)
            buf = sys_alloc((ULONG)len, where);
        if (buf && __os_Read(sys_dosbase(), fh, buf, len) != len) {
            sys_free(buf);
            buf = NULL;
        }
        __os_Close(sys_dosbase(), fh);
    }
    file_os_end(was);
    if (buf && size)
        *size = (ULONG)len;
    return buf;
}

LONG file_read(const char *name, void *buf, ULONG max)
{
    BOOL was = file_os_begin();
    LONG got = -1, fh = file_open(name, NULL);
    if (fh) {
        got = __os_Read(sys_dosbase(), fh, buf, (LONG)max);
        __os_Close(sys_dosbase(), fh);
    }
    file_os_end(was);
    return got;
}

BOOL file_save(const char *name, const void *data, ULONG size)
{
    BOOL was = file_os_begin();
    void *dos = sys_dosbase();
    BOOL ok = 0;
    LONG fh = dos ? __os_Open(dos, name, MODE_NEWFILE) : 0;
    if (fh) {
        ok = __os_Write(dos, fh, data, (LONG)size) == (LONG)size;
        __os_Close(dos, fh);
    }
    file_os_end(was);
    return ok;
}
