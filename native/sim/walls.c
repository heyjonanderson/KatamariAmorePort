#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>

#define PIVAL 3.141592653589793

static double GRID;
static double WALL_NY, FLAT_NY;

static double *TRIS;
static int NTRIS;
static int *BIG;
static int NBIG;
static float *NY;
static int *SEEN;
static int SEEN_GEN;

static double *OX, *OY, *OZ;
static int ON, OCAP;

static double gR, gRiser, gY;
static int gSteep, gRiserDef;
static double *gPos;
static int *gCeil, *gRamp;

typedef struct { int64_t key; int *idx; int n, cap; int used; } Cell;
static Cell *TBL;
static size_t TCAP, TN;

static size_t hkey(int64_t k)
{
    uint64_t u = (uint64_t)k;
    u *= 0x9E3779B97F4A7C15ULL;
    u ^= u >> 29;
    u *= 0xBF58476D1CE4E5B9ULL;
    u ^= u >> 32;
    return (size_t)u;
}

static void tbl_grow(void)
{
    size_t ncap = TCAP ? TCAP * 2 : 4096;
    Cell *nt = (Cell *)calloc(ncap, sizeof(Cell));
    if (!nt) { fprintf(stderr, "oom\n"); exit(1); }
    for (size_t i = 0; i < TCAP; i++) {
        if (TBL[i].used) {
            size_t j = hkey(TBL[i].key) & (ncap - 1);
            while (nt[j].used) j = (j + 1) & (ncap - 1);
            nt[j] = TBL[i];
            TBL[i].used = 0; TBL[i].idx = NULL; TBL[i].n = 0; TBL[i].cap = 0;
        }
    }
    free(TBL); TBL = nt; TCAP = ncap;
}

static Cell *cell_add(int64_t key)
{
    if ((TN + 1) * 4 >= TCAP * 3) tbl_grow();
    size_t j = hkey(key) & (TCAP - 1);
    while (TBL[j].used) {
        if (TBL[j].key == key) return &TBL[j];
        j = (j + 1) & (TCAP - 1);
    }
    TBL[j].used = 1; TBL[j].key = key; TBL[j].idx = NULL; TBL[j].n = 0; TBL[j].cap = 0;
    TN++;
    return &TBL[j];
}

static Cell *cell_find(int64_t key)
{
    if (!TCAP) return NULL;
    size_t j = hkey(key) & (TCAP - 1);
    while (TBL[j].used) {
        if (TBL[j].key == key) return &TBL[j];
        j = (j + 1) & (TCAP - 1);
    }
    return NULL;
}

static void cell_push(Cell *c, int t)
{
    if (c->n == c->cap) {
        c->cap = c->cap ? c->cap * 2 : 8;
        c->idx = (int *)realloc(c->idx, (size_t)c->cap * sizeof(int));
        if (!c->idx) { fprintf(stderr, "oom\n"); exit(1); }
    }
    c->idx[c->n++] = t;
}

static void build_ground(void)
{
    BIG = NULL; NBIG = 0;
    int capb = 0;
    int *bigtmp = NULL;
    for (int t = 0; t < NTRIS; t++) {
        int o = t * 9;
        double x0 = 1e9, x1 = -1e9, z0 = 1e9, z1 = -1e9;
        for (int k = 0; k < 3; k++) {
            double x = TRIS[o + k * 3], z = TRIS[o + k * 3 + 2];
            if (x < x0) x0 = x;
            if (x > x1) x1 = x;
            if (z < z0) z0 = z;
            if (z > z1) z1 = z;
        }
        double fx0 = floor(x0 / GRID), fx1 = floor(x1 / GRID);
        double fz0 = floor(z0 / GRID), fz1 = floor(z1 / GRID);
        double cnt = (fx1 - fx0 + 1.0) * (fz1 - fz0 + 1.0);
        if (cnt > 2500.0) {
            if (NBIG == capb) {
                capb = capb ? capb * 2 : 64;
                bigtmp = (int *)realloc(bigtmp, (size_t)capb * sizeof(int));
                if (!bigtmp) { fprintf(stderr, "oom\n"); exit(1); }
            }
            bigtmp[NBIG++] = t;
            continue;
        }
        for (long long cx = (long long)fx0; cx <= (long long)fx1; cx++)
            for (long long cz = (long long)fz0; cz <= (long long)fz1; cz++)
                cell_push(cell_add(cx * 100003LL + cz), t);
    }
    BIG = bigtmp;
}

static void closest_on_tri(const double *T, int o, double px, double py, double pz, double *r)
{
    double ax = T[o], ay = T[o + 1], az = T[o + 2];
    double bx = T[o + 3], by = T[o + 4], bz = T[o + 5];
    double cx = T[o + 6], cy = T[o + 7], cz = T[o + 8];
    double abx = bx - ax, aby = by - ay, abz = bz - az;
    double acx = cx - ax, acy = cy - ay, acz = cz - az;
    double apx = px - ax, apy = py - ay, apz = pz - az;
    double d1 = abx * apx + aby * apy + abz * apz;
    double d2 = acx * apx + acy * apy + acz * apz;
    if (d1 <= 0.0 && d2 <= 0.0) { r[0] = ax; r[1] = ay; r[2] = az; return; }
    double bpx = px - bx, bpy = py - by, bpz = pz - bz;
    double d3 = abx * bpx + aby * bpy + abz * bpz;
    double d4 = acx * bpx + acy * bpy + acz * bpz;
    if (d3 >= 0.0 && d4 <= d3) { r[0] = bx; r[1] = by; r[2] = bz; return; }
    double vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0 && d1 >= 0.0 && d3 <= 0.0) {
        double v = d1 / (d1 - d3);
        r[0] = ax + v * abx; r[1] = ay + v * aby; r[2] = az + v * abz; return;
    }
    double cpx = px - cx, cpy = py - cy, cpz = pz - cz;
    double d5 = abx * cpx + aby * cpy + abz * cpz;
    double d6 = acx * cpx + acy * cpy + acz * cpz;
    if (d6 >= 0.0 && d5 <= d6) { r[0] = cx; r[1] = cy; r[2] = cz; return; }
    double vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0 && d2 >= 0.0 && d6 <= 0.0) {
        double w = d2 / (d2 - d6);
        r[0] = ax + w * acx; r[1] = ay + w * acy; r[2] = az + w * acz; return;
    }
    double va = d3 * d6 - d5 * d4;
    if (va <= 0.0 && (d4 - d3) >= 0.0 && (d5 - d6) >= 0.0) {
        double w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        r[0] = bx + w * (cx - bx); r[1] = by + w * (cy - by); r[2] = bz + w * (cz - bz); return;
    }
    double dn = 1.0 / (va + vb + vc), v = vb * dn, w = vc * dn;
    r[0] = ax + abx * v + acx * w;
    r[1] = ay + aby * v + acy * w;
    r[2] = az + abz * v + acz * w;
}

static void push_out(double a, double b, int t)
{
    if (ON == OCAP) {
        OCAP = OCAP ? OCAP * 2 : 64;
        OX = (double *)realloc(OX, (size_t)OCAP * sizeof(double));
        OY = (double *)realloc(OY, (size_t)OCAP * sizeof(double));
        OZ = (double *)realloc(OZ, (size_t)OCAP * sizeof(double));
        if (!OX || !OY || !OZ) { fprintf(stderr, "oom\n"); exit(1); }
    }
    OX[ON] = a; OY[ON] = b; OZ[ON] = (double)t; ON++;
}

static int proc_tri(int t)
{
    if (SEEN[t] == SEEN_GEN) return 0;
    SEEN[t] = SEEN_GEN;
    double nyt = (double)NY[t];
    int o = t * 9;
    double c[3], dx, dy, dz, d2, d, m;

    if (fabs(nyt) > WALL_NY) {
        if (nyt > 0.0) {
            if (gSteep == 1) return 0;
            closest_on_tri(TRIS, o, gPos[0], gPos[1], gPos[2], c);
            dx = gPos[0] - c[0]; dy = gPos[1] - c[1]; dz = gPos[2] - c[2];
            d2 = dx * dx + dy * dy + dz * dz;
            if (d2 >= gR * gR || d2 < 1e-10 || dy > 0.05) return 0;
            d = sqrt(d2); m = gR - d;
            gPos[0] += dx / d * m; gPos[1] += dy / d * m; gPos[2] += dz / d * m;
            *gCeil = 1;
            return 1;
        }
        if (gSteep != 0 || fabs(nyt) >= FLAT_NY) return 0;
        closest_on_tri(TRIS, o, gPos[0], gPos[1], gPos[2], c);
        dx = gPos[0] - c[0]; dy = gPos[1] - c[1]; dz = gPos[2] - c[2];
        d2 = dx * dx + dy * dy + dz * dz;
        if (d2 >= gR * gR || d2 < 1e-10 || dy < -0.05) return 0;
        d = sqrt(d2); m = gR - d;
        gPos[0] += dx / d * m; gPos[1] += dy / d * m; gPos[2] += dz / d * m;
        if (dy > 0.0) *gRamp = 1;
        return 1;
    }
    if (gSteep == 2) return 0;

    double lo = TRIS[o + 1], hi = TRIS[o + 1];
    if (TRIS[o + 4] < lo) lo = TRIS[o + 4];
    if (TRIS[o + 7] < lo) lo = TRIS[o + 7];
    if (TRIS[o + 4] > hi) hi = TRIS[o + 4];
    if (TRIS[o + 7] > hi) hi = TRIS[o + 7];
    if (hi < gY - gR || lo > gY + gR) return 0;
    double rs = gRiserDef ? gRiser : fmax(0.5 * gR, 1.0);
    if (hi <= gY - gR + rs) return 0;
    closest_on_tri(TRIS, o, gPos[0], gPos[1], gPos[2], c);
    dx = gPos[0] - c[0]; dy = gPos[1] - c[1]; dz = gPos[2] - c[2];
    if (dx * dx + dy * dy + dz * dz >= gR * gR) return 0;
    if (dy > 0.5 * gR) {
        if (gSteep != 0) return 0;
        d = sqrt(dx * dx + dy * dy + dz * dz);
        m = gR - d;
        if (m <= 0.0 || d < 1e-9) return 0;
        gPos[0] += dx / d * m; gPos[1] += dy / d * m; gPos[2] += dz / d * m;
        *gRamp = 1;
        return 1;
    }
    double hl = sqrt(dx * dx + dz * dz);
    if (hl < 1e-6) return 0;
    m = sqrt(fmax(gR * gR - dy * dy, 0.0)) - hl;
    if (m <= 0.0) return 0;
    gPos[0] += dx / hl * m;
    gPos[2] += dz / hl * m;
    push_out(dx / hl, dz / hl, t);
    return 1;
}

static void hit_walls(double *pos, int *ceilHit, int *rampLift,
                      double R, int steepOnly, double riser, int riserDef)
{
    *rampLift = 0;
    ON = 0;
    gR = R; gSteep = steepOnly; gRiser = riser; gRiserDef = riserDef;
    gPos = pos; gCeil = ceilHit; gRamp = rampLift;
    for (int it = 0; it < 3; it++) {
        int moved = 0;
        SEEN_GEN++;
        double x = pos[0], y = pos[1], z = pos[2];
        gY = y;
        long long cx0 = (long long)floor((x - R) / GRID);
        long long cx1 = (long long)floor((x + R) / GRID);
        long long cz0 = (long long)floor((z - R) / GRID);
        long long cz1 = (long long)floor((z + R) / GRID);
        for (long long cx = cx0; cx <= cx1; cx++) {
            for (long long cz = cz0; cz <= cz1; cz++) {
                Cell *c = cell_find(cx * 100003LL + cz);
                if (c) {
                    for (int i = 0; i < c->n; i++)
                        if (proc_tri(c->idx[i])) moved = 1;
                }
                for (int i = 0; i < NBIG; i++)
                    if (proc_tri(BIG[i])) moved = 1;
            }
        }
        if (!moved) break;
    }
}

static int read_line(char *buf, size_t cap)
{
    int c, n = 0;
    while ((c = getchar()) != EOF) {
        if (c == '\n') break;
        if ((size_t)n < cap - 1) buf[n++] = (char)c;
    }
    if (c == EOF && n == 0) return 0;
    while (n > 0 && (buf[n - 1] == '\r' || buf[n - 1] == '\n')) n--;
    buf[n] = 0;
    return n;
}

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "usage: %s MESHFILE GRID\n", argv[0]); return 1; }
    GRID = strtod(argv[2], NULL);
    WALL_NY = cos(0.74 * PIVAL / 2.0);
    FLAT_NY = cos(0.0453 * PIVAL / 2.0);

    FILE *f = fopen(argv[1], "rb");
    if (!f) { perror(argv[1]); return 1; }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz < 0) sz = 0;
    unsigned char *buf = (unsigned char *)malloc((size_t)sz + 1u);
    if (!buf) { fprintf(stderr, "oom\n"); return 1; }
    if (sz > 0) { size_t rd = fread(buf, 1, (size_t)sz, f); (void)rd; }
    fclose(f);

    NTRIS = (int)((size_t)sz / 36u);
    TRIS = (double *)malloc((size_t)(NTRIS > 0 ? NTRIS : 1) * 9 * sizeof(double));
    if (!TRIS) { fprintf(stderr, "oom\n"); return 1; }
    for (int i = 0; i < NTRIS * 9; i++) {
        const unsigned char *p = buf + (size_t)4 * (size_t)i;
        uint32_t u = (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
        float fv;
        memcpy(&fv, &u, 4);
        TRIS[i] = (double)fv;
    }
    free(buf);

    NY = (float *)malloc((size_t)(NTRIS > 0 ? NTRIS : 1) * sizeof(float));
    if (!NY) { fprintf(stderr, "oom\n"); return 1; }
    for (int t = 0; t < NTRIS; t++) {
        int o = t * 9;
        double ux = TRIS[o + 3] - TRIS[o], uy = TRIS[o + 4] - TRIS[o + 1], uz = TRIS[o + 5] - TRIS[o + 2];
        double vx = TRIS[o + 6] - TRIS[o], vy = TRIS[o + 7] - TRIS[o + 1], vz = TRIS[o + 8] - TRIS[o + 2];
        double nx = uy * vz - uz * vy;
        double nyy = uz * vx - ux * vz;
        double nz = ux * vy - uy * vx;
        double l = sqrt(nx * nx + nyy * nyy + nz * nz);
        if (l == 0.0 || l != l) l = 1.0;
        NY[t] = (float)(nyy / l);
    }

    build_ground();

    SEEN = (int *)calloc((size_t)(NTRIS > 0 ? NTRIS : 1), sizeof(int));
    if (!SEEN) { fprintf(stderr, "oom\n"); return 1; }
    SEEN_GEN = 0;

    char *line = (char *)malloc(65536);
    if (!line) { fprintf(stderr, "oom\n"); return 1; }

    for (;;) {
        int n = read_line(line, 65536);
        if (n == 0) break;
        char *tok = strtok(line, " \t");
        if (!tok) continue;
        if (strcmp(tok, "hitWalls") != 0) continue;
        double v[6];
        int k = 0;
        while (k < 6) {
            tok = strtok(NULL, " \t");
            if (!tok) break;
            v[k++] = strtod(tok, NULL);
        }
        while (k < 6) v[k++] = 0.0;
        double pos[3];
        pos[0] = v[0]; pos[1] = v[1]; pos[2] = v[2];
        int ceilHit = 0, rampLift = 0;
        hit_walls(pos, &ceilHit, &rampLift, v[3], (int)v[4], v[5], v[5] >= 0.0);
        printf("%.17g %.17g %.17g %d %d %d", pos[0], pos[1], pos[2], rampLift, ceilHit, ON);
        for (int i = 0; i < ON; i++)
            printf(" %.17g %.17g %.17g", OX[i], OY[i], OZ[i]);
        printf("\n");
    }

    free(line);
    return 0;
}
