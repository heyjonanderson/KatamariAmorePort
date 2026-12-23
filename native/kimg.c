#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static void die(const char *msg)
{
    printf("ERR %s\n", msg);
    exit(1);
}

/* big endian readers, byte by byte (header fields are not 4 byte aligned) */
static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static uint32_t be16(const uint8_t *p)
{
    return ((uint32_t)p[0] << 8) | (uint32_t)p[1];
}

static uint8_t *slurp(const char *path, size_t *outlen)
{
    FILE *f;
    long n;
    uint8_t *b;
    size_t rd;

    f = fopen(path, "rb");
    if (!f) die("cannot open file");
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); die("seek failed"); }
    n = ftell(f);
    if (n < 0) { fclose(f); die("ftell failed"); }
    rewind(f);
    b = (uint8_t *)malloc((size_t)n + 1u);
    if (!b) { fclose(f); die("out of memory"); }
    rd = fread(b, 1, (size_t)n, f);
    fclose(f);
    if (rd != (size_t)n) { free(b); die("short read"); }
    *outlen = rd;
    return b;
}

/* trims trailing spaces and NULs, like the JS name.replace(/[ \0]+$/, '') */
static void trimname(char *dst, const uint8_t *src, size_t len)
{
    if (len > 8) len = 8;
    memcpy(dst, src, len);
    while (len > 0 && (dst[len - 1] == ' ' || dst[len - 1] == '\0')) len--;
    dst[len] = '\0';
}

static uint64_t fnv1a(const uint8_t *p, size_t n)
{
    uint64_t h = 14695981039346656037ULL;
    size_t i;
    for (i = 0; i < n; i++) { h ^= (uint64_t)p[i]; h *= 1099511628211ULL; }
    return h;
}

static void imageDecode(const uint8_t *pl, size_t plen, unsigned *W, unsigned *H, uint8_t **out)
{
    unsigned flags, cnt, w, h, n, i;
    int alpha, idx8, direct;
    size_t npix, p, need;
    uint8_t *rgba;

    if (plen < 8) die("chunk too small");
    flags = pl[1];
    cnt = be16(pl + 2);
    w = be16(pl + 4);
    h = be16(pl + 6);
    alpha = (int)(flags & 1u);
    idx8 = (int)((flags & 8u) != 0);
    direct = (int)((flags & 0x10u) != 0);
    npix = (size_t)w * (size_t)h;
    rgba = (uint8_t *)malloc(npix * 4u + 1u);
    if (!rgba) die("out of memory");
    p = 8;

    if (direct) {
        size_t bpp = alpha ? 4u : 3u;
        if (plen - p < npix * bpp) { free(rgba); die("truncated pixel data"); }
        for (i = 0; i < npix; i++) {
            rgba[(size_t)i * 4 + 0] = pl[p + 0];
            rgba[(size_t)i * 4 + 1] = pl[p + 1];
            rgba[(size_t)i * 4 + 2] = pl[p + 2];
            rgba[(size_t)i * 4 + 3] = alpha ? pl[p + 3] : 255;
            p += bpp;
        }
    } else {
        uint8_t pal[1024];
        size_t ps = alpha ? 4u : 3u;
        memset(pal, 0, sizeof pal);
        n = cnt ? cnt : 256u;
        if (plen - p < (size_t)n * ps) { free(rgba); die("truncated palette"); }
        for (i = 0; i < n; i++) {
            pal[(size_t)i * 4 + 0] = pl[p + 0];
            pal[(size_t)i * 4 + 1] = pl[p + 1];
            pal[(size_t)i * 4 + 2] = pl[p + 2];
            pal[(size_t)i * 4 + 3] = alpha ? pl[p + 3] : 255;
            p += ps;
        }
        need = idx8 ? npix : ((npix + 1u) / 2u);
        if (plen - p < need) { free(rgba); die("truncated indices"); }
        for (i = 0; i < npix; i++) {
            unsigned ix;
            if (idx8) ix = pl[p + i];
            else if (i & 1u) ix = pl[p + (i >> 1)] & 15u;
            else ix = pl[p + (i >> 1)] >> 4;
            rgba[(size_t)i * 4 + 0] = pal[(size_t)ix * 4 + 0];
            rgba[(size_t)i * 4 + 1] = pal[(size_t)ix * 4 + 1];
            rgba[(size_t)i * 4 + 2] = pal[(size_t)ix * 4 + 2];
            rgba[(size_t)i * 4 + 3] = pal[(size_t)ix * 4 + 3];
        }
    }
    *W = w;
    *H = h;
    *out = rgba;
}

int main(int argc, char **argv)
{
    uint8_t *buf;
    size_t len, base, o, i;
    uint32_t tsize, count;
    uint8_t *types;
    uint32_t *offs;
    char (*names)[9];
    int found = -1;

    if (argc != 3) die("usage: kimg FILE NAME");
    buf = slurp(argv[1], &len);
    if (len < 5) die("bad .dat table");
    tsize = be32(buf);
    count = (uint32_t)buf[4];
    if ((uint64_t)tsize != (uint64_t)1 + 13ull * (uint64_t)count) die("bad .dat table");
    base = 4ull + (size_t)tsize;
    if (base > len) die("bad .dat table");

    types = (uint8_t *)malloc((size_t)count + 1u);
    offs = (uint32_t *)malloc(((size_t)count + 1u) * sizeof(uint32_t));
    names = (char (*)[9])malloc(((size_t)count + 1u) * 9u);
    if (count && (!types || !offs || !names)) die("out of memory");

    for (i = 0; i < count; i++) {
        o = 5ull + i * 13ull;
        if (o + 13ull > len) die("bad .dat table");
        types[i] = buf[o];
        trimname(names[i], buf + o + 1, 8);
        offs[i] = be32(buf + o + 9);
    }

    for (i = 0; i < count; i++) {
        size_t end, size, pstart, plen;
        unsigned w, h;
        uint8_t *rgba;
        uint64_t hash;
        if (types[i] != 1) continue;
        if (strcmp(names[i], argv[2]) != 0) continue;
        end = (i + 1ull < count) ? (size_t)offs[i + 1] : len - base;
        if (end < (size_t)offs[i]) die("bad .dat offsets");
        size = end - (size_t)offs[i];
        if (size < 4) die("bad chunk length");
        pstart = base + (size_t)offs[i] + 4ull;
        if (pstart > len) die("chunk out of file");
        plen = len - pstart;
        if (plen > size - 4ull) plen = size - 4ull;
        imageDecode(buf + pstart, plen, &w, &h, &rgba);
        hash = fnv1a(rgba, (size_t)w * (size_t)h * 4u);
        printf("%u %u %016llx\n", w, h, (unsigned long long)hash);
        free(rgba);
        found = 1;
        break;
    }
    if (found < 0) die("chunk not found");
    free(buf);
    free(types);
    free(offs);
    free(names);
    return 0;
}
