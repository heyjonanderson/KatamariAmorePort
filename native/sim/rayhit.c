#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>

/* ---------------- mesh ---------------- */
static double *T = NULL;   /* triangles: 9 doubles each (float32 widened) */
static size_t ntri = 0;

/* ---------------- grid (hash map cell -> triangle list) ---------------- */
typedef struct Node { int idx; struct Node *next; } Node;
typedef struct Cell { int64_t key; Node *head, *tail; struct Cell *next; } Cell;

static Cell **buckets = NULL;
static size_t nbuckets = 0;
static Cell *celllist = NULL;

static size_t mix64(int64_t k)
{
    uint64_t x = (uint64_t)k;
    x ^= x >> 33;
    x *= 0xff51afd7ed558ccdULL;
    x ^= x >> 33;
    x *= 0xc4ceb9fe1a85ec53ULL;
    x ^= x >> 33;
    return (size_t)x;
}

/* append keeping insertion order */
static void cell_add(int64_t key, int idx)
{
    size_t i = mix64(key) & (nbuckets - 1);
    Cell *c = buckets[i];
    while (c && c->key != key) c = c->next;
    if (!c) {
        c = (Cell *)malloc(sizeof(Cell));
        if (!c) { fprintf(stderr, "out of memory\n"); exit(1); }
        c->key = key; c->head = NULL; c->tail = NULL;
        c->next = buckets[i];
        buckets[i] = c;
        c->next = NULL;
        /* keep a list of cells in creation order */
        (void)celllist;
    }
    Node *n = (Node *)malloc(sizeof(Node));
    if (!n) { fprintf(stderr, "out of memory\n"); exit(1); }
    n->idx = idx; n->next = NULL;
    if (c->tail) c->tail->next = n; else c->head = n;
    c->tail = n;
}

static void build_grid(double g)
{
    if (!(g > 0.0)) g = 1.0;
    nbuckets = (size_t)1 << 14;
    buckets = (Cell **)calloc(nbuckets, sizeof(Cell *));
    if (!buckets) { fprintf(stderr, "out of memory\n"); exit(1); }
    for (size_t t = 0; t < ntri; t++) {
        size_t o = t * 9;
        double cx = (T[o] + T[o+3] + T[o+6]) / 3.0;
        double cy = (T[o+1] + T[o+4] + T[o+7]) / 3.0;
        double cz = (T[o+2] + T[o+5] + T[o+8]) / 3.0;
        int64_t ix = (int64_t)floor(cx / g);
        int64_t iy = (int64_t)floor(cy / g);
        int64_t iz = (int64_t)floor(cz / g);
        int64_t key = ((ix & 0x1FFFFFLL) << 42) | ((iy & 0x1FFFFFLL) << 21) | (iz & 0x1FFFFFLL);
        cell_add(key, (int)t);
    }
}

/* ---------------- rayHit ---------------- */
static int ray_hit(double ox, double oy, double oz,
                   double dx, double dy, double dz,
                   double maxT, double oneSided, double *out)
{
    int have = 0;
    double best = 0.0;
    for (size_t t = 0; t < ntri; t++) {
        size_t o = t * 9;
        double e1x = T[o+3] - T[o],   e1y = T[o+4] - T[o+1], e1z = T[o+5] - T[o+2];
        double e2x = T[o+6] - T[o],   e2y = T[o+7] - T[o+1], e2z = T[o+8] - T[o+2];

        if (oneSided != 0.0) {
            double s = (e1y*e2z - e1z*e2y) * (ox - T[o])
                     + (e1z*e2x - e1x*e2z) * (oy - T[o+1])
                     + (e1x*e2y - e1y*e2x) * (oz - T[o+2]);
            if (s > 0.0) continue;
        }

        double px = dy*e2z - dz*e2y;
        double py = dz*e2x - dx*e2z;
        double pz = dx*e2y - dy*e2x;
        double det = e1x*px + e1y*py + e1z*pz;
        if (fabs(det) < 1e-9) continue;
        double inv = 1.0 / det;

        double tx = ox - T[o], ty = oy - T[o+1], tz = oz - T[o+2];
        double u = (tx*px + ty*py + tz*pz) * inv;
        if (u < 0.0 || u > 1.0) continue;

        double qx = ty*e1z - tz*e1y;
        double qy = tz*e1x - tx*e1z;
        double qz = tx*e1y - ty*e1x;
        double v = (dx*qx + dy*qy + dz*qz) * inv;
        if (v < 0.0 || u + v > 1.0) continue;

        double tt = (e2x*qx + e2y*qy + e2z*qz) * inv;
        if (tt > 1e-4 && tt <= maxT && (!have || tt < best)) { best = tt; have = 1; }
    }
    if (have) { *out = best; return 1; }
    return 0;
}

/* ---------------- io helpers ---------------- */
static char *read_all(FILE *f, size_t *len)
{
    size_t cap = (size_t)1 << 20, n = 0;
    char *buf = (char *)malloc(cap + 1);
    if (!buf) { fprintf(stderr, "out of memory\n"); exit(1); }
    for (;;) {
        if (n + 1 > cap) {
            cap *= 2;
            char *nb = (char *)realloc(buf, cap + 1);
            if (!nb) { fprintf(stderr, "out of memory\n"); exit(1); }
            buf = nb;
        }
        size_t r = fread(buf + n, 1, cap - n, f);
        n += r;
        if (r == 0) break;
    }
    buf[n] = '\0';
    *len = n;
    return buf;
}

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "usage: %s MESHFILE GRID\n", argv[0]);
        return 1;
    }

    /* ---- mesh: raw little endian float32, 9 numbers per triangle ---- */
    FILE *f = fopen(argv[1], "rb");
    if (!f) { perror(argv[1]); return 1; }
    if (fseek(f, 0, SEEK_END) != 0) { perror("fseek"); fclose(f); return 1; }
    long sz = ftell(f);
    if (sz < 0) { perror("ftell"); fclose(f); return 1; }
    rewind(f);
    size_t nf = (size_t)sz / 4;
    float *fb = NULL;
    if (nf > 0) {
        fb = (float *)malloc(nf * sizeof(float));
        if (!fb) { fprintf(stderr, "out of memory\n"); fclose(f); return 1; }
        size_t rd = fread(fb, sizeof(float), nf, f);
        (void)rd;
    }
    fclose(f);
    ntri = nf / 9;
    if (ntri > 0) {
        T = (double *)malloc(ntri * 9 * sizeof(double));
        if (!T) { fprintf(stderr, "out of memory\n"); return 1; }
        for (size_t i = 0; i < ntri * 9; i++) T[i] = (double)fb[i];
    }
    free(fb);

    double grid = strtod(argv[2], NULL);
    build_grid(grid);

    /* ---- queries ---- */
    size_t inlen = 0;
    char *in = read_all(stdin, &inlen);
    size_t pos = 0;

    while (pos < inlen) {
        size_t start = pos;
        while (pos < inlen && in[pos] != '\n') pos++;
        size_t end = pos;
        if (pos < inlen) pos++;              /* consume '\n' */
        while (end > start && (in[end-1] == '\r' || in[end-1] == ' ' || in[end-1] == '\t')) end--;
        if (end == start) continue;

        size_t p = start;
        while (p < end && (in[p] == ' ' || in[p] == '\t')) p++;
        size_t ns = p;
        while (p < end && in[p] != ' ' && in[p] != '\t') p++;
        size_t nl = p - ns;
        char name[64];
        if (nl > 63) nl = 63;
        memcpy(name, in + ns, nl);
        name[nl] = '\0';

        double vals[64];
        int nv = 0;
        while (p < end && nv < 64) {
            while (p < end && (in[p] == ' ' || in[p] == '\t')) p++;
            if (p >= end) break;
            char *e = NULL;
            double d = strtod(in + p, &e);
            if (e == in + p) break;
            vals[nv++] = d;
            p = (size_t)(e - in);
        }

        if (strcmp(name, "rayHit") == 0) {
            double ox = 0, oy = 0, oz = 0, dx = 0, dy = 0, dz = 0, maxT = 0, oneSided = 0;
            if (nv > 0) ox = vals[0];
            if (nv > 1) oy = vals[1];
            if (nv > 2) oz = vals[2];
            if (nv > 3) dx = vals[3];
            if (nv > 4) dy = vals[4];
            if (nv > 5) dz = vals[5];
            if (nv > 6) maxT = vals[6];
            if (nv > 7) oneSided = vals[7];
            double res;
            if (ray_hit(ox, oy, oz, dx, dy, dz, maxT, oneSided, &res))
                printf("%.17g\n", res);
            else
                printf("null\n");
        }
    }

    free(in);
    return 0;
}
