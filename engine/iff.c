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
    ULONG camg = 0;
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
        } else if (iff_id(p, "CAMG") && len >= 4) {
            camg = iff_be32(data);
        } else if (iff_id(p, "BODY")) {
            body = data;
            body_len = len;
        }
        p = data + len + (len & 1);
    }

    if (!body || !w || !h || depth < 1 || depth > 6 || compression > 1)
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
        if (src) {
            ok = 1;
            bm->flags = (UWORD)(camg & (BM_HAM | BM_EHB));
        } else sys_free(mem);
    }
done:
    sys_free(file);
    return ok;
}

static const BYTE iff_fib[16] = { -34, -21, -13, -8, -5, -3, -2, -1, 0, 1, 2, 3, 5, 8, 13, 21 };

BOOL iff_load_sound(const char *name, Sound *snd)
{
    ULONG size, one = 0, rep = 0, body_len = 0, n, i, vol = 0x10000UL;
    UBYTE *file = (UBYTE *)file_load(name, &size, MEM_ANY);
    const UBYTE *p, *end, *body = NULL;
    UWORD rate = 0, comp = 0;
    BYTE *out;
    BOOL have_vhdr = 0;

    if (!file) return 0;
    if (size < 12 || !iff_id(file, "FORM") || !iff_id(file + 8, "8SVX")) {
        sys_free(file);
        return 0;
    }
    end = file + size;
    p = file + 12;
    while (p + 8 <= end) {
        ULONG len = iff_be32(p + 4);
        const UBYTE *data = p + 8;
        if (data + len > end) break;
        if (iff_id(p, "VHDR") && len >= 20) {
            one  = iff_be32(data);
            rep  = iff_be32(data + 4);
            rate = iff_be16(data + 12);
            comp = data[15];
            vol  = iff_be32(data + 16);
            have_vhdr = 1;
        } else if (iff_id(p, "BODY")) {
            body = data;
            body_len = len;
        }
        p = data + len + (len & 1);
    }
    if (!have_vhdr || !body || !rate || comp > 1) {
        sys_free(file);
        return 0;
    }

    n = comp ? (body_len >= 2 ? (body_len - 2) * 2 : 0) : body_len;  /* decoded samples */
    if (one + rep > 0 && one + rep < n) n = one + rep;               /* first octave */
    n &= ~1UL;                                                        /* Paula plays words */
    if (n > 131070UL) n = 131070UL;
    if (one > n) one = n;
    if (one + rep > n) rep = n - one;
    out = n ? (BYTE *)sys_alloc(n, MEM_CHIP) : NULL;
    if (!out) { sys_free(file); return 0; }

    if (comp) {                                  /* Fibonacci delta */
        BYTE x = (BYTE)body[1];
        for (i = 0; i < n; i++) {
            UBYTE b = body[2 + (i >> 1)];
            x = (BYTE)(x + iff_fib[(i & 1) ? (b & 15) : (b >> 4)]);
            out[i] = x;
        }
    } else {
        for (i = 0; i < n; i++) out[i] = (BYTE)body[i];
    }
    sys_free(file);

    snd->data = out;
    snd->len = (UWORD)(n / 2);
    snd->loop_start = (UWORD)((one & ~1UL) / 2);
    snd->loop_len = (UWORD)((rep & ~1UL) / 2);
    if (snd->loop_start + snd->loop_len > snd->len) snd->loop_len = 0;
    {
        ULONG per = 3546895UL / rate;
        snd->period = (UWORD)(per < 124 ? 124 : (per > 65535UL ? 65535UL : per));
    }
    vol >>= 10;                                  /* Fixed 16.16, 1.0 -> 64 */
    snd->volume = (UBYTE)(vol > 64 ? 64 : vol);
    snd->rate = rate;
    return 1;
}

BOOL iff_load_palette(const char *name, UWORD *palette, UWORD *ncolours)
{
    ULONG size;
    UBYTE *file = (UBYTE *)file_load(name, &size, MEM_ANY);
    const UBYTE *p, *end;
    BOOL ok = 0;

    if (ncolours) *ncolours = 0;
    if (!file) return 0;
    if (size >= 12 && iff_id(file, "FORM") && iff_id(file + 8, "ILBM")) {
        end = file + size;
        p = file + 12;
        while (p + 8 <= end) {
            ULONG len = iff_be32(p + 4);
            const UBYTE *data = p + 8;
            if (data + len > end) break;
            if (iff_id(p, "CMAP")) {
                UWORD i, n = (UWORD)(len / 3);
                if (n > 32) n = 32;
                for (i = 0; i < n; i++) {
                    const UBYTE *c = data + i * 3;
                    palette[i] = (UWORD)(((c[0] >> 4) << 8) | ((c[1] >> 4) << 4) | (c[2] >> 4));
                }
                if (ncolours) *ncolours = n;
                ok = n > 0;
                break;
            }
            p = data + len + (len & 1);
        }
    }
    sys_free(file);
    return ok;
}
