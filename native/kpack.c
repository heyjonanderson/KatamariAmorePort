// Reading side of the KPK1 data pack (docs/NATIVE_PLAN.md, step 1).
//
//   gcc -O2 -Wall -Wextra -o packread packread.c
//
//   packread PACK list        one line per entry, in index order: NAME <tab> SIZE
//   packread PACK cat NAME    write the bytes of that entry to stdout, unchanged
//
// Layout, every number little endian:
//   "KPK1" | u32 count | u32 index byte length | index | data
//   index: count * ( u16 name length | name (UTF-8, not zero terminated) | u32 offset | u32 size )
//   offsets are counted from the start of the data section, which begins right after the index.
//
// Only the C standard library is used.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const unsigned char *name; /* UTF-8, not zero terminated */
    size_t namelen;
    unsigned off;              /* from the start of the data section */
    unsigned size;
} Entry;

static const char *packname = "?";

static void die(const char *msg)
{
    fprintf(stderr, "packread: %s: %s\n", packname, msg);
    exit(1);
}

static void usage(void)
{
    fprintf(stderr, "usage: packread PACK list\n       packread PACK cat NAME\n");
    exit(1);
}

// Little endian, combined byte by byte: no pointer casting, no alignment or byte order assumptions.
static unsigned rd_u16(const unsigned char *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static unsigned rd_u32(const unsigned char *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8) |
           ((unsigned)p[2] << 16) | ((unsigned)p[3] << 24);
}

static unsigned char *load_file(const char *path, size_t *len_out)
{
    FILE *f;
    long end;
    unsigned char *buf;
    size_t got;

    f = fopen(path, "rb");
    if (!f) die("cannot open");
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); die("cannot seek"); }
    end = ftell(f);
    if (end < 0) { fclose(f); die("cannot size"); }
    rewind(f);
    buf = malloc((size_t)end + 1u);
    if (!buf) { fclose(f); die("out of memory"); }
    got = end > 0 ? fread(buf, 1u, (size_t)end, f) : 0u;
    fclose(f);
    if (got != (size_t)end) die("cannot read");
    *len_out = got;
    return buf;
}

// Checks the magic, that the index fits in the file and that every entry (name, offset, size)
// stays inside it. Returns the entries in index order; *base_out is where the data section starts.
static Entry *parse_index(const unsigned char *buf, size_t len, size_t *count_out, size_t *base_out)
{
    unsigned count, idxlen;
    size_t idxend, datalen, p, i;
    Entry *ent;

    if (len < 12u) die("file is shorter than the KPK1 header");
    if (buf[0] != 'K' || buf[1] != 'P' || buf[2] != 'K' || buf[3] != '1') die("not a KPK1 pack");
    count = rd_u32(buf + 4);
    idxlen = rd_u32(buf + 8);
    if ((size_t)idxlen > len - 12u) die("pack index is cut off");
    idxend = 12u + (size_t)idxlen;
    datalen = len - idxend;
    // every entry takes at least 2 + 0 + 8 bytes, so this bounds the count before allocating
    if ((size_t)count > (size_t)idxlen / 10u) die("entry count does not fit in the index");
    *count_out = count;
    *base_out = idxend;
    if (count == 0u) return NULL;
    ent = malloc((size_t)count * sizeof *ent);
    if (!ent) die("out of memory");
    p = 12u;
    for (i = 0; i < (size_t)count; i++) {
        unsigned nl, off, size;
        const unsigned char *name;
        if (idxend - p < 2u) die("pack index is cut off");
        nl = rd_u16(buf + p);
        p += 2u;
        if (idxend - p < (size_t)nl + 8u) die("pack index is cut off");
        name = buf + p;
        p += nl;
        off = rd_u32(buf + p);
        size = rd_u32(buf + p + 4);
        p += 8u;
        if ((size_t)off > datalen || (size_t)size > datalen - (size_t)off)
            die("entry runs past the end of the pack");
        ent[i].name = name;
        ent[i].namelen = nl;
        ent[i].off = off;
        ent[i].size = size;
    }
    return ent;
}

static void write_bytes(const void *p, size_t n)
{
    if (n == 0u) return;
    if (fwrite(p, 1u, n, stdout) != n) die("short write on stdout");
}

static void do_list(const Entry *ent, size_t count)
{
    size_t i;
    for (i = 0; i < count; i++) {
        write_bytes(ent[i].name, ent[i].namelen);
        if (putchar('\t') == EOF) die("short write on stdout");
        if (printf("%u\n", ent[i].size) < 0) die("short write on stdout");
    }
    if (fflush(stdout) == EOF) die("short write on stdout");
}

static void do_cat(const unsigned char *buf, const Entry *ent, size_t count, size_t base, const char *want)
{
    size_t wl = strlen(want), i;
    for (i = 0; i < count; i++) {
        if (ent[i].namelen != wl) continue;
        if (wl != 0u && memcmp(ent[i].name, want, wl) != 0) continue;
        write_bytes(buf + base + ent[i].off, ent[i].size);
        if (fflush(stdout) == EOF) die("short write on stdout");
        return;
    }
    fprintf(stderr, "packread: not in pack: %s\n", want);
    exit(1);
}

int main(int argc, char **argv)
{
    const char *cmd;
    unsigned char *buf;
    size_t len = 0, count = 0, base = 0;
    Entry *ent;

    if (argc < 3 || argc > 4) usage();
    packname = argv[1];
    cmd = argv[2];
    buf = load_file(argv[1], &len);
    ent = parse_index(buf, len, &count, &base);
    if (strcmp(cmd, "list") == 0) {
        if (argc != 3) usage();
        do_list(ent, count);
    } else if (strcmp(cmd, "cat") == 0) {
        if (argc != 4) usage();
        do_cat(buf, ent, count, base, argv[3]);
    } else {
        fprintf(stderr, "packread: unknown command: %s\n", cmd);
        return 1;
    }
    free(ent);
    free(buf);
    return 0;
}
