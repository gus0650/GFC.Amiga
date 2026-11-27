#include "iff.h"
#include "file.h"
#include "sys.h"

static ULONG iff_be32(const UBYTE *p)
{
    return ((ULONG)p[0] << 24) | ((ULONG)p[1] << 16) | ((ULONG)p[2] << 8) | p[3];
}

static UWORD iff_be16(const UBYTE *p) { return (UWORD)((p[0] << 8) | p[1]); }

static BOOL iff_id(const UBYTE *p, const char *id)
{
    return p[0] == (UBYTE)id[0] && p[1] == (UBYTE)id[1] &&
           p[2] == (UBYTE)id[2] && p[3] == (UBYTE)id[3];
}

/* ByteRun1: unpack exactly n bytes; returns new source pointer or NULL */
static const UBYTE *iff_unpack(const UBYTE *src, const UBYTE *end, UBYTE *dst, UWORD n)
{
    while (n) {
        BYTE c;
        UWORD k;
        if (src >= end) return NULL;
        c = (BYTE)*src++;
        if (c >= 0) {                     /* copy c+1 bytes */
            k = (UWORD)(c + 1);
            if (k > n || src + k > end) return NULL;
            n = (UWORD)(n - k);
            while (k--) *dst++ = *src++;
        } else if (c != -128) {           /* repeat next byte -c+1 times */
            k = (UWORD)(1 - c);
            if (k > n || src >= end) return NULL;
            n = (UWORD)(n - k);
            while (k--) *dst++ = *src;
            src++;
        }
    }
    return src;
}

BOOL iff_load(const char *name, Bitmap *bm, UWORD *palette, UWORD *ncolours)
{
    ULONG size;
    UBYTE *file = (UBYTE *)file_load(name, &size, MEM_ANY);
    const UBYTE *p, *end, *body = NULL;
    ULONG body_len = 0;
    UWORD w = 0, h = 0, depth = 0, masking = 0, compression = 0, y, pl;
    BOOL ok = 0;

    if (ncolours) *ncolours = 0;
    if (!file) return 0;
    if (size < 12 || !iff_id(file, "FORM") || !iff_id(file + 8, "ILBM"))
        goto done;

    end = file + size;
    p = file + 12;
    while (p + 8 <= end) {
        ULONG len = iff_be32(p + 4);
        const UBYTE *data = p + 8;
        if (data + len > end) break;
        if (iff_id(p, "BMHD") && len >= 20) {
            w = iff_be16(data);
            h = iff_be16(data + 2);
            depth = data[8];
            masking = data[9];
            compression = data[10];
        } else if (iff_id(p, "CMAP")) {
            UWORD i, n = (UWORD)(len / 3);
            if (n > 32) n = 32;
            for (i = 0; i < n && palette; i++) {
                const UBYTE *c = data + i * 3;
                palette[i] = (UWORD)(((c[0] >> 4) << 8) | ((c[1] >> 4) << 4) | (c[2] >> 4));
            }
            if (ncolours) *ncolours = n;
        } else if (iff_id(p, "BODY")) {
            body = data;
            body_len = len;
        }
        p = data + len + (len & 1);
    }

    if (!body || !w || !h || depth < 1 || depth > 5 || compression > 1)
        goto done;

    {
        ULONG bytes = BM_BYTES(w, h, depth);
        void *mem = sys_alloc(bytes, MEM_CHIP);
        const UBYTE *src = body, *bend = body + body_len;
        UBYTE skip[128];
        if (!mem) goto done;
        bm_init(bm, mem, w, h, depth);
        for (y = 0; y < h && src; y++) {
            for (pl = 0; pl < depth + (masking == 1 ? 1 : 0) && src; pl++) {
                UBYTE *dst = (pl < depth) ? bm_row(bm, y, pl) : skip;
                if (pl >= depth && bm->bpr > sizeof(skip)) { src = NULL; break; }
                if (compression) {
                    src = iff_unpack(src, bend, dst, bm->bpr);
                } else {
                    UWORD k;
                    if (src + bm->bpr > bend) { src = NULL; break; }
                    for (k = 0; k < bm->bpr; k++) *dst++ = *src++;
                }
            }
        }
        if (src) ok = 1;
        else sys_free(mem);
    }
done:
    sys_free(file);
    return ok;
}
