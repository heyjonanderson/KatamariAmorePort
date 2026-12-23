#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define FNV_OFF 14695981039346656037ULL
#define FNV_PRM 1099511628211ULL

static void fail(const char *msg)
{
    printf("ERR %s\n", msg);
    exit(1);
}

static uint64_t fnv_upd(uint64_t h, const unsigned char *p, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++) {
        h ^= (uint64_t)p[i];
        h *= FNV_PRM;
    }
    return h;
}

/* hash big endian file data as the little endian values the game reads: w bytes per value */
static uint64_t fnv_swap(uint64_t h, const unsigned char *p, size_t n, int w)
{
    size_t i;
    int k;
    for (i = 0; i + (size_t)w <= n; i += (size_t)w)
        for (k = w - 1; k >= 0; k--) {
            h ^= (uint64_t)p[i + (size_t)k];
            h *= FNV_PRM;
        }
    return h;
}

static size_t rstrip8(const unsigned char *s)
{
    size_t n = 8;
    while (n > 0 && (s[n - 1] == 0x20 || s[n - 1] == 0x00))
        n--;
    return n;
}

static uint32_t be32(const unsigned char *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

typedef struct {
    const unsigned char *p;
    size_t len;
    size_t o;
    int le;
    int err;
} Rd;

static uint16_t ru16(Rd *r)
{
    unsigned a, b;
    if (r->err) return 0;
    if (r->o + 2 > r->len) { r->err = 1; return 0; }
    a = r->p[r->o];
    b = r->p[r->o + 1];
    r->o += 2;
    if (r->le) return (uint16_t)(a | (b << 8));
    return (uint16_t)((a << 8) | b);
}

static int scan_mdl(const unsigned char *p, size_t len, int le, int doprint)
{
    Rd r;
    uint16_t flags, n, n2, n3, n4, ns;
    size_t posB = 0, nrmB = 0, uvB = 0;
    const unsigned char *pos = NULL, *nrm = NULL, *uv = NULL;
    uint64_t hT = FNV_OFF;
    uint16_t s;

    r.p = p; r.len = len; r.o = 0; r.le = le; r.err = 0;

    flags = ru16(&r);
    if (r.err) return 1;
    if (flags & 0x10) {
        if (r.o + 24 > r.len) return 1;
        r.o += 24;
    }
    n = ru16(&r);
    if (r.err) return 1;
    posB = (size_t)n * 12;
    if (r.o + posB > r.len) return 1;
    pos = p + r.o;
    r.o += posB;

    n2 = ru16(&r);
    if (r.err) return 1;
    nrmB = (size_t)n2 * 12;
    if (r.o + nrmB > r.len) return 1;
    nrm = p + r.o;
    r.o += nrmB;

    n3 = ru16(&r);
    if (r.err) return 1;
    if (n3) {
        if (r.o + (size_t)n3 * 4 > r.len) return 1;
        r.o += (size_t)n3 * 4;
    }

    n4 = ru16(&r);
    if (r.err) return 1;
    uvB = (size_t)n4 * 8;
    if (r.o + uvB > r.len) return 1;
    uv = p + r.o;
    r.o += uvB;

    ns = ru16(&r);
    if (r.err) return 1;

    if (doprint) {
        printf("V %u\n", (unsigned)n);
        printf("S %u\n", (unsigned)ns);
    }

    for (s = 0; s < ns; s++) {
        const unsigned char *snm;
        size_t snl;
        uint16_t nt;
        if (r.o + 11 > r.len) return 1;
        r.o += 3;
        snm = p + r.o;
        snl = rstrip8(snm);
        r.o += 8;
        nt = ru16(&r);
        if (r.err) return 1;
        if (r.o + (size_t)nt * 6 > r.len) return 1;
        if (doprint)
            printf("T %.*s %u\n", (int)snl, (const char *)snm,
                   (unsigned)((uint32_t)nt * 3));
        hT = le ? fnv_upd(hT, p + r.o, (size_t)nt * 6) : fnv_swap(hT, p + r.o, (size_t)nt * 6, 2);
        r.o += (size_t)nt * 6;
    }

    if (doprint) {
        printf("HP %016llx\n", (unsigned long long)(le ? fnv_upd(FNV_OFF, pos, posB) : fnv_swap(FNV_OFF, pos, posB, 4)));
        printf("HN %016llx\n", (unsigned long long)(le ? fnv_upd(FNV_OFF, nrm, nrmB) : fnv_swap(FNV_OFF, nrm, nrmB, 4)));
        printf("HU %016llx\n", (unsigned long long)(le ? fnv_upd(FNV_OFF, uv, uvB) : fnv_swap(FNV_OFF, uv, uvB, 4)));
        printf("HT %016llx\n", (unsigned long long)hT);
    }
    return 0;
}

int main(int argc, char **argv)
{
    const char *path, *want;
    size_t wantLen, len = 0;
    unsigned char *buf = NULL;
    FILE *f;
    long sz;
    uint32_t tableSize, count, i;
    size_t base;
    const unsigned char *payload = NULL;
    size_t payloadLen = 0;
    int found = 0;

    if (argc != 3) fail("usage");
    path = argv[1];
    want = argv[2];
    wantLen = strlen(want);
    while (wantLen > 0 && want[wantLen - 1] == ' ') wantLen--;

    f = fopen(path, "rb");
    if (!f) fail("open");
    if (fseek(f, 0, SEEK_END) != 0) fail("seek");
    sz = ftell(f);
    if (sz < 0) fail("seek");
    if (fseek(f, 0, SEEK_SET) != 0) fail("seek");
    if (sz > 0) {
        buf = (unsigned char *)malloc((size_t)sz);
        if (!buf) fail("oom");
        len = fread(buf, 1, (size_t)sz, f);
    }
    fclose(f);

    if (len < 5) fail("eof");
    tableSize = be32(buf);
    count = buf[4];
    if (tableSize != 1u + 13u * count) fail("bad .dat table");
    base = 4u + (size_t)tableSize;
    if (base > len) fail("eof");

    for (i = 0; i < count; i++) {
        size_t eo = 5 + 13 * (size_t)i;
        uint8_t type;
        const unsigned char *nm;
        size_t nl;
        uint32_t off;
        size_t start, size;
        if (eo + 13 > len) fail("eof");
        type = buf[eo];
        nm = buf + eo + 1;
        nl = rstrip8(nm);
        off = be32(buf + eo + 9);
        if (type == 2 && nl == wantLen &&
            (wantLen == 0 || memcmp(nm, want, wantLen) == 0)) {
            if (i + 1 < count) {
                uint32_t off2 = be32(buf + eo + 22);
                if (off2 < off) fail("eof");
                size = (size_t)(off2 - off);
            } else {
                if ((size_t)off > len - base) fail("eof");
                size = (len - base) - (size_t)off;
            }
            start = base + (size_t)off;
            if (start + 4 > len || size < 4 || start + size > len) fail("eof");
            payload = buf + start + 4;
            payloadLen = size - 4;
            found = 1;
            break;
        }
    }
    if (!found) fail("eof");

    if (scan_mdl(payload, payloadLen, 1, 0) == 0) {
        scan_mdl(payload, payloadLen, 1, 1);
        free(buf);
        return 0;
    }
    if (scan_mdl(payload, payloadLen, 0, 0) == 0) {
        scan_mdl(payload, payloadLen, 0, 1);
        free(buf);
        return 0;
    }
    fail("eof");
    return 1;
}
