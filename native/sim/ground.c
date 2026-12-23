#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static double GRID;
static double *tris;
static size_t ntris;
static int *bigArr;
static size_t nbig, bigcap;

typedef struct {
    long long key;
    int *idx;
    size_t n, cap;
} Cell;

static Cell *tab;
static size_t tabsize, tabmask, tabcount;

static size_t hashmix(long long k)
{
    unsigned long long u = (unsigned long long)k;
    u += 0x9E3779B97F4A7C15ULL;
    u = (u ^ (u >> 30)) * 0xBF58476D1CE4E5B9ULL;
    u = (u ^ (u >> 27)) * 0x94D049BB133111EBULL;
    u = u ^ (u >> 31);
    return (size_t)(u & (unsigned long long)tabmask);
}

static void cellPush(Cell *c, int t)
{
    if (c->n == c->cap) {
        c->cap = c->cap ? c->cap * 2 : 4;
        c->idx = (int *)realloc(c->idx, c->cap * sizeof(int));
        if (!c->idx) { fprintf(stderr, "out of memory\n"); exit(1); }
    }
    c->idx[c->n++] = t;
}

static void rehash(void)
{
    size_t os = tabsize;
    Cell *ot = tab;
    size_t ns = os * 2;
    Cell *nt = (Cell *)calloc(ns, sizeof(Cell));
    if (!nt) { fprintf(stderr, "out of memory\n"); exit(1); }
    tab = nt; tabsize = ns; tabmask = ns - 1; tabcount = 0;
    for (size_t i = 0; i < os; i++) {
        if (ot[i].idx) {
            long long k = ot[i].key;
            size_t j = hashmix(k);
            while (tab[j].idx) j = (j + 1) & tabmask;
            tab[j].key = k;
            tab[j].idx = ot[i].idx;
            tab[j].n = ot[i].n;
            tab[j].cap = ot[i].cap;
            tabcount++;
        }
    }
    free(ot);
}

static Cell *cellFind(long long key)
{
    if (!tab) return NULL;
    size_t i = hashmix(key);
    while (tab[i].idx) {
        if (tab[i].key == key) return &tab[i];
        i = (i + 1) & tabmask;
    }
    return NULL;
}

static void cellAdd(long long key, int t)
{
    size_t i = hashmix(key);
    while (tab[i].idx) {
        if (tab[i].key == key) {
            cellPush(&tab[i], t);
            if (tabcount * 10 > tabsize * 7) rehash();
            return;
        }
        i = (i + 1) & tabmask;
    }
    tab[i].key = key;
    tab[i].idx = NULL;
    tab[i].n = 0;
    tab[i].cap = 0;
    cellPush(&tab[i], t);
    tabcount++;
    if (tabcount * 10 > tabsize * 7) rehash();
}

static int haveBest;
static double bestY;

static void tryTri(int t, double x, double z, double yMax)
{
    size_t o = (size_t)t * 9;
    double ax = tris[o], ay = tris[o + 1], az = tris[o + 2];
    double bx = tris[o + 3], by = tris[o + 4], bz = tris[o + 5];
    double cx = tris[o + 6], cy = tris[o + 7], cz = tris[o + 8];
    double d = (bz - cz) * (ax - cx) + (cx - bx) * (az - cz);
    if (fabs(d) < 1e-9) return;
    double l0 = ((bz - cz) * (x - cx) + (cx - bx) * (z - cz)) / d;
    double l1 = ((cz - az) * (x - cx) + (ax - cx) * (z - cz)) / d;
    double l2 = 1.0 - l0 - l1;
    if (l0 < -1e-6 || l1 < -1e-6 || l2 < -1e-6) return;
    double y = l0 * ay + l1 * by + l2 * cy;
    if (y <= yMax && (!haveBest || y > bestY)) { haveBest = 1; bestY = y; }
}

static void groundAt(double x, double z, double yMax)
{
    double fx = floor(x / GRID);
    double fz = floor(z / GRID);
    long long cx = (long long)fx;
    long long cz = (long long)fz;
    long long key = cx * 100003LL + cz;
    Cell *c = cellFind(key);
    haveBest = 0;
    bestY = 0.0;
    if (c) {
        for (size_t i = 0; i < c->n; i++) tryTri(c->idx[i], x, z, yMax);
    }
    for (size_t i = 0; i < nbig; i++) tryTri(bigArr[i], x, z, yMax);
}

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "usage: prog MESHFILE GRID\n"); return 1; }
    GRID = strtod(argv[2], NULL);

    FILE *f = fopen(argv[1], "rb");
    if (!f) { fprintf(stderr, "cannot open mesh\n"); return 1; }
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return 1; }
    long sz = ftell(f);
    if (sz < 0) sz = 0;
    rewind(f);
    size_t cnt = (size_t)sz / 4;
    float *tmp = NULL;
    if (cnt) {
        tmp = (float *)malloc(cnt * sizeof(float));
        if (!tmp) { fclose(f); return 1; }
        if (fread(tmp, 4, cnt, f) != cnt) { /* tolerate short read */ }
    }
    fclose(f);
    ntris = cnt / 9;
    tris = (double *)malloc((ntris * 9 + 1) * sizeof(double));
    if (!tris) return 1;
    for (size_t i = 0; i < ntris * 9; i++) tris[i] = (double)tmp[i];
    free(tmp);

    tabsize = 1 << 12;
    tabmask = tabsize - 1;
    tabcount = 0;
    tab = (Cell *)calloc(tabsize, sizeof(Cell));
    if (!tab) return 1;

    for (size_t t = 0; t < ntris; t++) {
        size_t o = t * 9;
        double x0 = 1e9, x1 = -1e9, z0 = 1e9, z1 = -1e9;
        for (int k = 0; k < 3; k++) {
            double x = tris[o + (size_t)k * 3];
            double z = tris[o + (size_t)k * 3 + 2];
            if (x < x0) x0 = x;
            if (x > x1) x1 = x;
            if (z < z0) z0 = z;
            if (z > z1) z1 = z;
        }
        double ex = floor(x1 / GRID) - floor(x0 / GRID) + 1.0;
        double ez = floor(z1 / GRID) - floor(z0 / GRID) + 1.0;
        if (ex * ez > 2500.0) {
            if (nbig == bigcap) {
                bigcap = bigcap ? bigcap * 2 : 64;
                bigArr = (int *)realloc(bigArr, bigcap * sizeof(int));
                if (!bigArr) return 1;
            }
            bigArr[nbig++] = (int)t;
            continue;
        }
        long long cx0 = (long long)floor(x0 / GRID);
        long long cx1 = (long long)floor(x1 / GRID);
        long long cz0 = (long long)floor(z0 / GRID);
        long long cz1 = (long long)floor(z1 / GRID);
        for (long long cx = cx0; cx <= cx1; cx++)
            for (long long cz = cz0; cz <= cz1; cz++)
                cellAdd(cx * 100003LL + cz, (int)t);
    }

    static char buf[65536];
    while (fgets(buf, sizeof buf, stdin)) {
        size_t len = strlen(buf);
        while (len && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) buf[--len] = '\0';
        char *fields[64];
        int nf = 0;
        char *s = buf;
        while (nf < 64) {
            while (*s == ' ' || *s == '\t') s++;
            if (!*s) break;
            fields[nf++] = s;
            while (*s && *s != ' ' && *s != '\t') s++;
            if (*s) *s++ = '\0';
        }
        if (nf == 0) continue;
        if (strcmp(fields[0], "groundAt") == 0) {
            double x = 0.0, z = 0.0, yMax = 0.0;
            if (nf > 1) x = strtod(fields[1], NULL);
            if (nf > 2) z = strtod(fields[2], NULL);
            if (nf > 3) yMax = strtod(fields[3], NULL);
            groundAt(x, z, yMax);
            if (haveBest) printf("%.17g\n", bestY);
            else printf("null\n");
        }
    }
    return 0;
}
