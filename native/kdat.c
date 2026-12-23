#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static uint64_t fnv1a(const unsigned char *p, size_t n)
{
    uint64_t h = 14695981039346656037ULL;
    for (size_t i = 0; i < n; i++) { h ^= (uint64_t)p[i]; h *= 1099511628211ULL; }
    return h;
}

static uint32_t get32be(const unsigned char *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

int main(int argc, char **argv)
{
    if (argc != 2) { printf("ERR usage: kdat FILE\n"); return 1; }

    FILE *f = fopen(argv[1], "rb");
    if (!f) { printf("ERR cannot open %s\n", argv[1]); return 1; }
    if (fseek(f, 0, SEEK_END) != 0) { printf("ERR cannot seek %s\n", argv[1]); fclose(f); return 1; }
    long flen = ftell(f);
    if (flen < 0) { printf("ERR cannot size %s\n", argv[1]); fclose(f); return 1; }
    rewind(f);

    unsigned char *buf = NULL;
    if (flen > 0) {
        buf = (unsigned char *)malloc((size_t)flen);
        if (!buf) { printf("ERR out of memory\n"); fclose(f); return 1; }
    }
    size_t got = (flen > 0) ? fread(buf, 1, (size_t)flen, f) : 0;
    fclose(f);
    if (got != (size_t)flen) { free(buf); printf("ERR cannot read %s\n", argv[1]); return 1; }

    size_t len = got;
    if (len < 5) { free(buf); printf("ERR bad .dat table\n"); return 1; }

    uint32_t tsize = get32be(buf);
    unsigned count = (unsigned)buf[4];
    if ((uint64_t)tsize != 1ULL + 13ULL * (uint64_t)count) { free(buf); printf("ERR bad .dat table\n"); return 1; }
    size_t base = 4 + (size_t)tsize;

    unsigned char types[256];
    unsigned char names[256][8];
    uint32_t offs[256];

    for (unsigned i = 0; i < count; i++) {
        size_t o = 5 + (size_t)i * 13;
        if (o + 13 > len) { free(buf); printf("ERR bad .dat table\n"); return 1; }
        types[i] = buf[o];
        memcpy(names[i], buf + o + 1, 8);
        offs[i] = get32be(buf + o + 9);
    }

    printf("N %u\n", count);

    for (unsigned i = 0; i < count; i++) {
        long long end;
        if (i + 1 < count) end = (long long)offs[i + 1];
        else end = (long long)len - (long long)base;
        long long size = end - (long long)offs[i];

        long long start = (long long)base + (long long)offs[i] + 4;
        long long stop  = (long long)base + (long long)offs[i] + size;
        if (start < 0) start = 0;
        if (start > (long long)len) start = (long long)len;
        if (stop < start) stop = start;
        if (stop > (long long)len) stop = (long long)len;
        size_t plen = (size_t)(stop - start);

        int nl = 8;
        while (nl > 0 && (names[i][nl - 1] == ' ' || names[i][nl - 1] == 0)) nl--;

        uint64_t h = fnv1a(buf + start, plen);
        printf("%u %.*s %u %lld %016llx\n",
               (unsigned)types[i], nl, (const char *)names[i],
               (unsigned)offs[i], size, (unsigned long long)h);
    }

    free(buf);
    return 0;
}
