/* sim.js in C. Every formula keeps the order of the JavaScript, so a run gives the same bits (build with -ffp-contract=off, never -ffast-math).
 * Only the ray mode is here (the live game's). The reasons behind the numbers are in sim.js and ASSUMPTIONS.md, under the same names. */
#define KJSON_LIB
#include "../kjson.c"
#include "jmath.h"
#include "ksim.h"

#define PI JPI
#define F32(x) ((double)(float)(x))
#define TILT 0.2
#define FLY_MIN 5
#define FALL_MIN 9
#define FALL_MAX 70
#define FALL_GRAV_MAX 60
#define REFL 0.55
#define DRAG 0.0352
#define GET_RATIO 0.1
#define CLIMB 0.5
#define IB_FLUID0 19
#define IB_FLUID_N 6
enum { T_TOP = -1, T_LEFT = -2, T_RIGHT = -3, T_LEFTTOP = -4, T_RIGHTTOP = -5, T_BOTTOM = -6, T_FCENTER = -7 };
#define SET3(d, a, b, c) ((d)[0] = (a), (d)[1] = (b), (d)[2] = (c))
#define CP3(d, s) memcpy((d), (s), 3 * sizeof(double))
#define CP9(d, s) memcpy((d), (s), 9 * sizeof(double))
#define H3(v) jhypot3((v)[0], (v)[1], (v)[2])
static const double ID9[9] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 };
static double dmax(double a, double b) { return a > b ? a : b; }
static double dmin(double a, double b) { return a < b ? a : b; }
static double clampd(double v, double a, double b) { return dmax(a, dmin(b, v)); }
static double wallNy(void) { static double v; static int k; if (!k) { v = jcos(0.74 * PI / 2); k = 1; } return v; }

/* ---- small math ---- */
static void mmul(const double *a, const double *b, double *out) { double o[9]; int i, j; for (i = 0; i < 3; i++) for (j = 0; j < 3; j++) o[i*3+j] = a[i*3]*b[j] + a[i*3+1]*b[3+j] + a[i*3+2]*b[6+j]; CP9(out, o); }
static void mvec(const double *a, const double *v, double *out) { double x = a[0]*v[0]+a[1]*v[1]+a[2]*v[2], y = a[3]*v[0]+a[4]*v[1]+a[5]*v[2], z = a[6]*v[0]+a[7]*v[1]+a[8]*v[2]; SET3(out, x, y, z); }
static void mtr(const double *a, double *o) { o[0] = a[0]; o[1] = a[3]; o[2] = a[6]; o[3] = a[1]; o[4] = a[4]; o[5] = a[7]; o[6] = a[2]; o[7] = a[5]; o[8] = a[8]; }
static void eulerView(double x, double y, double z, double *o) {
  const double D = PI / 180; double c, s, a[9], b[9], q[9]; memset(a, 0, sizeof a); memset(b, 0, sizeof b); memset(q, 0, sizeof q);
  c = jcos(z * D); s = jsin(z * D); a[0] = c; a[1] = -s; a[3] = s; a[4] = c; a[8] = 1;
  c = jcos(-y * D); s = jsin(-y * D); b[0] = c; b[2] = s; b[4] = 1; b[6] = -s; b[8] = c;
  c = jcos(-x * D); s = jsin(-x * D); q[0] = 1; q[4] = c; q[5] = -s; q[7] = s; q[8] = c;
  mmul(b, q, b); mmul(a, b, o);
}
static void axisAngle(double x, double y, double z, double ang, double *o) {
  double c = jcos(ang), s = jsin(ang), t = 1 - c;
  o[0] = t*x*x+c; o[1] = t*x*y-s*z; o[2] = t*x*z+s*y; o[3] = t*x*y+s*z; o[4] = t*y*y+c; o[5] = t*y*z-s*x; o[6] = t*x*z-s*y; o[7] = t*y*z+s*x; o[8] = t*z*z+c;
}
/* the engine's own power function, in 32 bit floats (A233) */
static double engLn(double x) {
  const double LN2 = F32(0.6931471824645996); double s = 0, t, q, n; int k; x = F32(x); if (!(x > 0)) return 0;
  while (x >= 2) { x = F32(x * 0.5); s = F32(s + LN2); } while (x < 1) { x = F32(x + x); s = F32(s - LN2); }
  t = F32(F32(x - 1) / F32(x + 1)); q = F32(t * t); t = F32(t + t);
  for (k = 1; ; k += 2) { n = F32(s + F32(t / k)); t = F32(t * q); if (n == s) return n; s = n; }
}
static double engExp(double x) {
  double a, s = 1, t = 1, b = F32(2.7182817459106445), r, m; int k; long n; x = F32(x); a = fabs(x); if (a < 1.1920928955078125e-7) return 1; n = (long)a; r = F32(a - (double)n);
  for (k = 1; ; k++) { t = F32(t * F32(r / k)); m = F32(s + t); if (m == s) break; s = m; }
  for (; n >= 1; n >>= 1) { if (n & 1) s = F32(s * b); b = F32(b * b); }
  return x < 0 ? F32(1 / s) : s;
}
static double engCbrt(double x) { return x > 0 ? engExp(F32(engLn(x) * F32(0.33333334))) : 0; }
static double pi4(void) { return F32(4 * F32(PI)); }
static double diamFromVol(double v) { double r = F32(F32(100 * engCbrt(F32(F32(3 * F32(v)) / pi4()))) + F32(0.01)); return F32(r * 2); }
static double engineCatchMm(const KInfo *i) { double r = F32(engCbrt(F32(F32(F32(F32(F32(i->boxvol) * F32(i->volRatio)) / F32(GET_RATIO)) * 3) / pi4())) * 100); return trunc(F32(F32(r + r) * 10)); }
static double interpRows(const double *t, int n, double x) {   /* rows of [x, y] */
  int i; if (x <= t[0]) return t[1];
  for (i = 1; i < n; i++) if (x < t[i*2]) { const double *a = t + (i-1)*2, *b = t + i*2; double q = (x - a[0]) / (b[0] - a[0]); return a[1] + (b[1] - a[1]) * q; }
  return t[(n-1)*2+1];
}

/* ---- triangle grid ---- */
typedef struct { int64_t key; int *t; int n, cap; } Cell;
struct KGrid { double *T; int n; float *ny; int *kind; Cell *cells; size_t mask, used; int *big; int nbig; int *stamp; int stampNo; double g; };
static size_t khash(int64_t k) { uint64_t x = (uint64_t)k; x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ull; x = (x ^ (x >> 27)) * 0x94d049bb133111ebull; return (size_t)(x ^ (x >> 31)); }
static Cell *cellSlot(Cell *c, size_t mask, int64_t key) { size_t i = khash(key) & mask; while (c[i].cap && c[i].key != key) i = (i + 1) & mask; return &c[i]; }
static const Cell *cellAt(const KGrid *G, double cx, double cz) { const Cell *c = cellSlot(G->cells, G->mask, (int64_t)cx * 100003 + (int64_t)cz); return c->cap ? c : NULL; }
static void cellAdd(KGrid *G, int64_t key, int t) {
  Cell *c; if ((G->used + 1) * 4 > (G->mask + 1) * 3) { size_t i, m = G->mask * 2 + 1; Cell *nc = xmalloc((m + 1) * sizeof(Cell)); memset(nc, 0, (m + 1) * sizeof(Cell)); for (i = 0; i <= G->mask; i++) if (G->cells[i].cap) *cellSlot(nc, m, G->cells[i].key) = G->cells[i]; free(G->cells); G->cells = nc; G->mask = m; }
  c = cellSlot(G->cells, G->mask, key); if (!c->cap) { c->key = key; c->cap = 4; c->t = xmalloc(4 * sizeof(int)); G->used++; }
  if (c->n == c->cap) c->t = xrealloc(c->t, (size_t)(c->cap *= 2) * sizeof(int)); c->t[c->n++] = t;
}
static KGrid *buildGround(double *T, int n9, double g) {
  KGrid *G = xmalloc(sizeof *G); int t, k; memset(G, 0, sizeof *G); G->T = T; G->n = n9 / 9; G->g = g; G->mask = 4095; G->cells = xmalloc(4096 * sizeof(Cell)); memset(G->cells, 0, 4096 * sizeof(Cell)); G->stamp = xmalloc((size_t)(G->n + 1) * sizeof(int)); memset(G->stamp, 0, (size_t)(G->n + 1) * sizeof(int)); G->big = xmalloc((size_t)(G->n + 1) * sizeof(int));
  for (t = 0; t < G->n; t++) {
    double x0 = 1e9, x1 = -1e9, z0 = 1e9, z1 = -1e9, a, b, c, d, cx, cz; for (k = 0; k < 3; k++) { double x = T[t*9+k*3], z = T[t*9+k*3+2]; if (x < x0) x0 = x; if (x > x1) x1 = x; if (z < z0) z0 = z; if (z > z1) z1 = z; }
    a = floor(x0 / g); b = floor(x1 / g); c = floor(z0 / g); d = floor(z1 / g); if ((b - a + 1) * (d - c + 1) > 2500) { G->big[G->nbig++] = t; continue; }
    for (cx = a; cx <= b; cx++) for (cz = c; cz <= d; cz++) cellAdd(G, (int64_t)cx * 100003 + (int64_t)cz, t);
  }
  return G;
}
static void freeGrid(KGrid *G) { size_t i; if (!G) return; for (i = 0; i <= G->mask; i++) free(G->cells[i].t); free(G->cells); free(G->T); free(G->ny); free(G->kind); free(G->big); free(G->stamp); free(G); }
static int groundAt(const KGrid *G, double x, double z, double yMax, double *out) {
  const Cell *c = cellAt(G, floor(x / G->g), floor(z / G->g)); int i, nc = c ? c->n : 0, have = 0; double best = 0;
  for (i = 0; i < nc + G->nbig; i++) {
    const double *o = G->T + (i < nc ? c->t[i] : G->big[i - nc]) * 9; double ax = o[0], ay = o[1], az = o[2], bx = o[3], by = o[4], bz = o[5], cx = o[6], cy = o[7], cz = o[8];
    double d = (bz - cz) * (ax - cx) + (cx - bx) * (az - cz), l0, l1, l2, y; if (fabs(d) < 1e-9) continue;
    l0 = ((bz - cz) * (x - cx) + (cx - bx) * (z - cz)) / d; l1 = ((cz - az) * (x - cx) + (ax - cx) * (z - cz)) / d; l2 = 1 - l0 - l1;
    if (l0 < -1e-6 || l1 < -1e-6 || l2 < -1e-6) continue;
    y = l0 * ay + l1 * by + l2 * cy; if (y <= yMax && (!have || y > best)) { best = y; have = 1; }
  }
  if (have) *out = best; return have;
}
typedef struct { int t; double r, n[3]; } Seg;
static int segHit(const KSim *S, const double *p0, const double *p1, Seg *best) {
  KGrid *H = S->hit; int have = 0, i, cn; double dx, dy, dz, a, b, c, d, cx, cz; const Cell *ce; if (!H) return 0;
  dx = p1[0]-p0[0]; dy = p1[1]-p0[1]; dz = p1[2]-p0[2]; H->stampNo++;
  a = floor(dmin(p0[0], p1[0]) / H->g); b = floor(dmax(p0[0], p1[0]) / H->g); c = floor(dmin(p0[2], p1[2]) / H->g); d = floor(dmax(p0[2], p1[2]) / H->g);
#define TESTTRI(tt) do { int t_ = (tt); const double *o = H->T + t_ * 9; double e1x, e1y, e1z, e2x, e2y, e2z, nx, ny, nz, cl, s0, s1, r, hx, hy, hz, d00, d01, d11, d20, d21, den, v, w; \
    if (H->stamp[t_] == H->stampNo) break; H->stamp[t_] = H->stampNo; if (H->kind && S->erased[H->kind[t_]]) break; \
    e1x = o[3]-o[0]; e1y = o[4]-o[1]; e1z = o[5]-o[2]; e2x = o[6]-o[0]; e2y = o[7]-o[1]; e2z = o[8]-o[2]; nx = e1y*e2z-e1z*e2y; ny = e1z*e2x-e1x*e2z; nz = e1x*e2y-e1y*e2x; cl = jhypot3(nx, ny, nz); if (cl < 1e-12) break; \
    s0 = -(nx*(p0[0]-o[0]) + ny*(p0[1]-o[1]) + nz*(p0[2]-o[2])) / cl; s1 = -(nx*(p1[0]-o[0]) + ny*(p1[1]-o[1]) + nz*(p1[2]-o[2])) / cl; if (s0 < 0 || s1 > 0 || s0 == s1) break; \
    r = s0 / (s0 - s1); if (have && r >= best->r) break; hx = p0[0]+dx*r-o[0]; hy = p0[1]+dy*r-o[1]; hz = p0[2]+dz*r-o[2]; \
    d00 = e1x*e1x+e1y*e1y+e1z*e1z; d01 = e1x*e2x+e1y*e2y+e1z*e2z; d11 = e2x*e2x+e2y*e2y+e2z*e2z; d20 = hx*e1x+hy*e1y+hz*e1z; d21 = hx*e2x+hy*e2y+hz*e2z; den = d00*d11-d01*d01; if (fabs(den) < 1e-18) break; \
    v = (d11*d20-d01*d21)/den; w = (d00*d21-d01*d20)/den; if (v < -1e-6 || w < -1e-6 || v + w > 1 + 1e-6) break; have = 1; best->t = t_; best->r = r; SET3(best->n, -nx/cl, -ny/cl, -nz/cl); } while (0)
  for (cx = a; cx <= b; cx++) for (cz = c; cz <= d; cz++) if ((ce = cellAt(H, cx, cz))) { cn = ce->n; for (i = 0; i < cn; i++) TESTTRI(ce->t[i]); }
  for (i = 0; i < H->nbig; i++) TESTTRI(H->big[i]);
  return have;
}
int ksim_ray(const KSim *S, const double o0[3], const double d[3], double maxT, int oneSided, double *out) {
  const KGrid *H = S->hit; int n, t, k, have = 0; double best = 0; if (!S->camhit && !H) return 0; n = S->camhit ? S->ncamhit : H->n;
  for (t = 0; t < n; t++) {
    double T[9], e1x, e1y, e1z, e2x, e2y, e2z, px, py, pz, det, inv, tx, ty, tz, u, qx, qy, qz, v, tt; if (!S->camhit && H->kind && S->erased[H->kind[t]]) continue;
    for (k = 0; k < 9; k++) T[k] = S->camhit ? (double)S->camhit[t*9+k] : H->T[t*9+k];
    e1x = T[3]-T[0]; e1y = T[4]-T[1]; e1z = T[5]-T[2]; e2x = T[6]-T[0]; e2y = T[7]-T[1]; e2z = T[8]-T[2];
    if (oneSided && (e1y*e2z-e1z*e2y)*(o0[0]-T[0]) + (e1z*e2x-e1x*e2z)*(o0[1]-T[1]) + (e1x*e2y-e1y*e2x)*(o0[2]-T[2]) > 0) continue;
    px = d[1]*e2z-d[2]*e2y; py = d[2]*e2x-d[0]*e2z; pz = d[0]*e2y-d[1]*e2x; det = e1x*px+e1y*py+e1z*pz; if (fabs(det) < 1e-9) continue;
    inv = 1/det; tx = o0[0]-T[0]; ty = o0[1]-T[1]; tz = o0[2]-T[2]; u = (tx*px+ty*py+tz*pz)*inv; if (u < 0 || u > 1) continue;
    qx = ty*e1z-tz*e1y; qy = tz*e1x-tx*e1z; qz = tx*e1y-ty*e1x; v = (d[0]*qx+d[1]*qy+d[2]*qz)*inv; if (v < 0 || u + v > 1) continue;
    tt = (e2x*qx+e2y*qy+e2z*qz)*inv; if (tt > 1e-4 && tt <= maxT && (!have || tt < best)) { best = tt; have = 1; }
  }
  if (have) *out = best; return have;
}

/* ---- state helpers ---- */
static KEvent *event(KSim *S, int type) { KEvent *e; if (S->nev == S->capev) S->ev = xrealloc(S->ev, (size_t)(S->capev = S->capev * 2 + 16) * sizeof(KEvent)); e = &S->ev[S->nev++]; memset(e, 0, sizeof *e); e->type = type; return e; }
static int passes(const KSim *S, const KObj *o) { return S->gatePass && !strcmp(o->info->name, "COLGATE"); }
static double radius(const KSim *S) { return S->diam / 2; }
static void dropFrom(KObj **a, int *n, int i) { memmove(a + i, a + i + 1, (size_t)(--*n - i) * sizeof *a); }
static int indexIn(KObj **a, int n, const KObj *o) { int i; for (i = 0; i < n; i++) if (a[i] == o) return i; return -1; }
void ksim_table(const KSim *S, KTab *q) {
  const double *T = S->tab, *a, *b; int w = S->wtab, i = 2; double d = dmin(S->speedLimit, dmax(S->diam, T[w])), t;
  while (i < S->ntab - 1 && d > T[i*w]) i++; a = T + (i-1)*w; b = T + i*w; t = dmax(0, dmin(1, (d - a[0]) / ((b[0] - a[0]) != 0 ? (b[0] - a[0]) : 1)));
#define L(c) (a[c] + (b[c] - a[c]) * t)
  q->speed = L(1); q->grav = L(2); q->brake[0] = L(3); q->brake[1] = L(4); q->brake[2] = L(5); q->brake[3] = L(6); q->r[0] = L(7); q->r[1] = L(8); q->r[2] = L(9); q->r[3] = L(10); q->acc[0] = L(13); q->acc[1] = L(14); q->acc[2] = L(15); q->acc[3] = L(16); q->oujiZ = L(17);
#undef L
}
static void grow(KSim *S, double add) { double r0 = radius(S); S->volume = F32(S->volume + F32(add)); S->diam = diamFromVol(S->volume + S->vvol); if (S->diam > 99900) S->diam = 99900; S->pos[1] += radius(S) - r0; }
void ksim_set_vvol(KSim *S, double v) { double r0; if (v == S->vvol) return; r0 = radius(S); S->vvol = v; S->diam = diamFromVol(S->volume + v); if (S->diam > 99900) S->diam = 99900; S->pos[1] += radius(S) - r0; }
static void dashCancel(KSim *S, int keepLock) { S->dS.on = S->dS.spin = S->dS.start = S->dS.n = 0; S->dash = S->wheelSpin = 0; if (!keepLock) { S->dashLock = 1; S->lockT = 0; } }
static int stuckAt(const KSim *S, const KObj *o) { return o->state == KO_MAP && !(o->catchMm <= S->diam * 10) && !passes(S, o); }

/* ---- paths ---- */
static double bF(double x) { double a = fabs(x); return a < 0.5 ? 0.75 - a * a : a < 1.5 ? (4 * a * a - 12 * a + 9) / 8 : 0; }
static double bD(double x) { double a = fabs(x), d = a < 0.5 ? -2 * a : a < 1.5 ? a - 1.5 : 0; return x < 0 ? -d : d; }
static void splineAt(const double *P, int n, double t, double *pos, double *tan) {
  double u = t * n, xs[3]; int i, ks[3], q, k; while (n - 0.5 <= u) u -= n; while (u < -0.5) u += n; i = (int)(u + 0.5);
  ks[0] = i - 1 < 0 ? n - 1 : i - 1; ks[1] = i; ks[2] = i + 1 >= n ? 0 : i + 1; xs[0] = u - (i - 1); xs[1] = u - i; xs[2] = u - (i + 1); SET3(pos, 0, 0, 0); SET3(tan, 0, 0, 0);
  for (q = 0; q < 3; q++) for (k = 0; k < 3; k++) { pos[q] += P[ks[k]*3+q] * bF(xs[k]); tan[q] += P[ks[k]*3+q] * bD(xs[k]); }
}
static void pathRot(const double *t, const double *prev, double *o) {
  double L = H3(t), z[3], cx, cz, cl, v0, v2, y[3]; const double *no = prev ? prev : ID9; if (L < 1e-9) { if (o != no) CP9(o, no); return; }
  SET3(z, -t[0] / L, -t[1] / L, -t[2] / L); cx = -z[2]; cz = z[0]; cl = jhypot2(cx, cz); if (cl < 1e-6) { if (o != no) CP9(o, no); return; }
  v0 = cx / cl; v2 = cz / cl; y[0] = 0 * z[2] - v2 * z[1]; y[1] = v2 * z[0] - v0 * z[2]; y[2] = v0 * z[1] - 0 * z[0];
  o[0] = -v0; o[1] = y[0]; o[2] = z[0]; o[3] = 0; o[4] = y[1]; o[5] = z[1]; o[6] = -v2; o[7] = y[2]; o[8] = z[2];
}
static void pathStart(KSim *S, KObj *o) { double t[3]; splineAt(S->spl[o->info->pathNo], S->nspl[o->info->pathNo], 0, o->pos, t); CP3(o->ppos, o->pos); o->hasPpos = 1; pathRot(t, NULL, o->rot); }
void ksim_path_reset(KSim *S) { int i; for (i = 0; i < S->nobjs; i++) { KObj *o = &S->objs[i]; if (!o->hasPath || o->state != KO_MAP) continue; o->pathT = 0; pathStart(S, o); o->top = o->pos[1] + o->hi[1]; o->aph = 0; } }
static void moveMonos(KSim *S) {
  int i; for (i = 0; i < S->nobjs; i++) { KObj *o = &S->objs[i]; double t[3]; if (!o->hasPath || o->state != KO_MAP) continue;
    CP3(o->ppos, o->pos); o->hasPpos = 1; splineAt(S->spl[o->info->pathNo], S->nspl[o->info->pathNo], o->pathT, o->pos, t); o->top = o->pos[1] + o->hi[1]; pathRot(t, o->rot, o->rot); o->pathT += o->info->pathSpeed; if (o->pathT > 1) o->pathT -= 1; }
}

/* ---- solid boxes ---- */
static int boxSeg(const KObj *o, const double *p0, const double *p1, double *rr, double *n) {
  double Rt[9], a[3], b[3], tmin = 0, tmax = 1, sg = 0, nl[3] = { 0, 0, 0 }; int ax = -1, k; mtr(o->rot, Rt);
  SET3(a, p0[0] - o->pos[0], p0[1] - o->pos[1], p0[2] - o->pos[2]); SET3(b, p1[0] - o->pos[0], p1[1] - o->pos[1], p1[2] - o->pos[2]); mvec(Rt, a, a); mvec(Rt, b, b);
  for (k = 0; k < 3; k++) { double d = b[k] - a[k], t1, t2, sn = -1; if (fabs(d) < 1e-12) { if (a[k] < o->lo[k] || a[k] > o->hi[k]) return 0; continue; }
    t1 = (o->lo[k] - a[k]) / d; t2 = (o->hi[k] - a[k]) / d; if (t1 > t2) { double t = t1; t1 = t2; t2 = t; sn = 1; }
    if (t1 > tmin) { tmin = t1; ax = k; sg = sn; } if (t2 < tmax) tmax = t2; if (tmin > tmax) return 0; }
  if (ax < 0) return 0; nl[ax] = sg; *rr = tmin; mvec(o->rot, nl, n); return 1;
}
static int engineHit(const KObj *o, const double *v, double R) {
  double dist = H3(v), mh = 0.5 * dmax(0.1, dmin(dmin(o->hi[0] - o->lo[0], o->hi[1] - o->lo[1]), o->hi[2] - o->lo[2])), Rt[9], p0[3], p1[3], t0 = 0, t1 = 1; int k; if (mh + R >= dist) return 1;
  mtr(o->rot, Rt); SET3(p0, -v[0], -v[1], -v[2]); mvec(Rt, p0, p0); for (k = 0; k < 3; k++) p1[k] = p0[k] - p0[k] / dist * R;
  for (k = 0; k < 3; k++) { double d = p1[k] - p0[k], a, b; if (fabs(d) < 1e-12) { if (p0[k] < o->lo[k] || p0[k] > o->hi[k]) return 0; continue; }
    a = (o->lo[k] - p0[k]) / d; b = (o->hi[k] - p0[k]) / d; if (a > b) { double x = a; a = b; b = x; } if (a > t0) t0 = a; if (b < t1) t1 = b; if (t0 > t1) return 0; }
  return 1;
}
static int supportAt(const KSim *S, double x, double z, double yMap, double yObj, int noMap, double *out) {
  double g = 0, Rt[9], l[3], wy[3], up[3] = { 0, 1, 0 }; int have = !noMap && groundAt(S->G, x, z, yMap, &g), i;
  for (i = 0; i < S->nobjs; i++) { const KObj *o = &S->objs[i]; double t, px, pz; if (!stuckAt(S, o) || o->top > yObj || (have && o->top <= g)) continue;
    if (fabs(x - o->pos[0]) > o->maxlen || fabs(z - o->pos[2]) > o->maxlen) continue;
    mtr(o->rot, Rt); SET3(l, x - o->pos[0], 0, z - o->pos[2]); mvec(Rt, l, l); mvec(Rt, up, wy); if (fabs(wy[1]) < 0.7) continue;
    t = -l[1] / (wy[1] != 0 ? wy[1] : 1); px = l[0] + wy[0] * t; pz = l[2] + wy[2] * t; if (px >= o->lo[0] && px <= o->hi[0] && pz >= o->lo[2] && pz <= o->hi[2]) { g = o->top; have = 1; } }
  if (have) *out = g; return have;
}
int ksim_floor(const KSim *S, double x, double z, double yMax, double *y) { return groundAt(S->G, x, z, yMax, y); }
int ksim_hit_floor(KSim *S, double x, double z, double yMax, double *out) {
  double y = yMax; int k; for (k = 0; k < 12; k++) { double a[3], b[3], hy; Seg h; SET3(a, x, y, z); SET3(b, x, y - 1e5, z); if (!segHit(S, a, b, &h)) return 0; hy = y - 1e5 * h.r; if (h.n[1] >= wallNy()) { *out = hy; return 1; } y = hy - 0.01; } return 0;
}

/* ---- camera table ---- */
int ksim_cam_row(const KSim *S) { double x = floor(S->diam); int i = 0; if (!S->ncam) return -1; while (i < S->ncam - 1 && !(x <= S->cam[i * S->wcam])) i++; return i; }
int ksim_cam_next(const KSim *S, int cur) { double x = floor(S->diam); int i = 0; if (!S->ncam || !(S->cam[cur * S->wcam] < x)) return cur; while (i < S->ncam - 1 && S->cam[(i + 1) * S->wcam] <= x) i++; return i; }
KCam ksim_cam(const KSim *S, int row) { KCam c; const double *r; if (!S->ncam) { c.back = S->diam * 4.5; c.up = S->diam * 1.4; c.ahead = S->diam; c.lookUp = 0; c.far = 800; return c; } r = S->cam + (row < 0 ? ksim_cam_row(S) : row) * S->wcam; c.back = -r[3]; c.up = -r[2]; c.ahead = r[7]; c.lookUp = -r[6]; c.far = r[9]; return c; }

/* ---- sticks ---- */
typedef struct { double turn, power, phi, msr; int dir, mdir, moveTurn; } Ctrl;
static Ctrl pivot(double v) { Ctrl c; memset(&c, 0, sizeof c); c.turn = v; c.mdir = -1; return c; }
static double exT(double p) { return p >= TILT ? (p - TILT) / (1 - TILT) : 0; }
static Ctrl readCtrl(double lx, double lz, double rx, double rz) {
  const double t = TILT, rng = 1 - t, SIDE = 0.3634740, TF = 0.8733223, TB = 2.2702518; double pl = dmin(1, jhypot2(lx, lz)), pr = dmin(1, jhypot2(rx, rz)), ll, rl, l0, l1, r0, r1, ang, sx, sz, sl, th, r1a, r2a, phi, ratio, ratio2, md; int left, back = 0; Ctrl c;
  if (pl < t) { lx = lz = 0; pl = 0; } if (pr < t) { rx = rz = 0; pr = 0; } if (pl == 0 && pr == 0) return pivot(0);
  if (lz >= t && fabs(rz) <= t && pr == 0) return pivot(0.035 * (lz - t) / rng);
  if (rz >= t && fabs(lz) <= t && pl == 0) return pivot(-0.035 * (rz - t) / rng);
  if (lz <= -t && fabs(rz) <= t && pr == 0) return pivot(-0.025 * (fabs(lz) - t) / rng);
  if (rz <= -t && fabs(lz) <= t && pl == 0) return pivot(0.025 * (fabs(rz) - t) / rng);
  if (pl <= 0 || pr <= 0) return pivot(0);
  ll = jhypot2(lx, lz); rl = jhypot2(rx, rz); l0 = lx / ll; l1 = lz / ll; r0 = rx / rl; r1 = rz / rl; ang = jacos(dmax(-1, dmin(1, l0 * r0 + l1 * r1)));
  if (ang >= PI / 2) { double lim = 0.75 * PI; int ok = 0; ratio = 0;
    if (l1 > 0) { if (r1 < 0) { ratio = ang >= lim ? 1 : (ang - PI / 2) / (lim - PI / 2); ok = 1; } } else if (r1 > 0) { ratio = ang >= lim ? -1 : -(ang - PI / 2) / (lim - PI / 2); ok = 1; }
    c = pivot(ok ? 0.055 * ratio : 0); c.moveTurn = 1; return c; }
  c = pivot(0); c.power = (exT(pl) + exT(pr)) * 0.5; sx = l0 * pl + r0 * pr; sz = l1 * pl + r1 * pr; sl = jhypot2(sx, sz); if (sl == 0) sl = 1; sx /= sl; sz /= sl;
  th = jacos(dmax(-1, dmin(1, sz))); r1a = PI / 2 - SIDE; r2a = PI / 2 + SIDE; left = sx < 0; phi = th; if (th > r1a && th < r2a) phi = PI / 2; if (left) phi = -phi;
  if (th <= TF) ratio = th / TF; else if (th <= r1a) ratio = (r1a - th) / (r1a - TF); else if (th <= r2a) ratio = 0; else if (th <= TB) { back = 1; ratio = -(th - r2a) / (TB - r2a); } else { back = 1; ratio = -(PI - th) / (PI - TB); }
  if (left) ratio = -ratio; ratio2 = pl - pr; if (th > PI / 2) ratio2 = -ratio2; md = back ? 0.03 : 0.06; c.turn = md * ratio * 0.5 + md * ratio2 * 0.5; c.phi = phi;
  if (th <= r1a) { double q = (r1a - th) / r1a; c.msr = q >= 0.5 ? 1 : q / 0.5; c.mdir = 0; } else if (th >= r2a) { c.msr = (th - r2a) / r1a; c.mdir = 1; } else { c.msr = 0; c.mdir = 2; }
  c.dir = c.mdir == 1 ? -1 : 1; return c;
}
static void padSticks(double r, double f, double *q) {   /* lx lz rx rz */
  double X = dmax(-1, dmin(1, r)), Y = -dmax(-1, dmin(1, f)), z, x; int near; q[0] = q[1] = q[2] = q[3] = 0;
  if (fabs(X) >= 0.5 && Y >= -0.5 && Y <= 0.75) { q[1] = X > 0 ? 10 : -10; q[3] = -q[1]; return; }
  if (fabs(Y) < 0.05) { if (fabs(4 * X) > 0.3) { q[1] = 4 * X; q[3] = -4 * X; } return; }
  near = fabs(Y) < 0.1; z = (near ? -8 : -12) * Y; x = (near ? 8 : 20) * X; q[1] = q[3] = z; if (X <= 0) q[0] = x; else q[2] = x;
}

/* ---- pickups and crumbling ---- */
static int nearIbitsu(const KSim *S, const KObj *o) {
  double w[3], l, best = -1; int bi = -1, i; mvec(S->R, o->lpos, w); l = H3(w); if (l == 0) l = 1;
  for (i = 0; i < S->ndpts; i++) { const KPoint *q = &S->dpts[i]; double d; if (q->i < 1 || !q->hasN) continue; d = (q->n[0] * w[0] + q->n[1] * w[1] + q->n[2] * w[2]) / l; if (d > best) { best = d; bi = q->i; } } return bi;
}
static void attachMono(KSim *S, KObj *o, const double *v) {
  double Rt[9], add; mtr(S->R, Rt); mvec(Rt, v, o->lpos); o->state = KO_BALL; mmul(Rt, o->rot, o->lrot); o->near = nearIbitsu(S, o); S->attached[S->nattached++] = o; S->picked++; if (o->info->nibi) S->ibi[S->nibi++] = o;
  add = o->info->boxvol * o->info->addRatio * (S->naddv ? interpRows(S->addv, S->naddv, S->diam) : 1); o->addVol = add; o->crumbleVol = o->keep ? 1e15 : add; if (!o->hasHome) { CP9(o->rotHome, o->rot); o->hasHome = 1; } grow(S, add);
  { KEvent *e = event(S, KE_PICKUP); e->o = o; e->v = add; } if (S->target && o->info == S->target && !S->won) { S->won = 1; event(S, KE_WON); }
}
void ksim_attach(KSim *S, KObj *o) { double v[3]; SET3(v, o->pos[0] - S->pos[0], o->pos[1] - S->pos[1], o->pos[2] - S->pos[2]); attachMono(S, o, v); }
static KObj *offBall(KSim *S, int i) { KObj *o = S->attached[i]; int k; dropFrom(S->attached, &S->nattached, i); k = indexIn(S->ibi, S->nibi, o); if (k >= 0) dropFrom(S->ibi, &S->nibi, k); return o; }
void ksim_unstick(KSim *S, KObj *o) { int i = indexIn(S->attached, S->nattached, o); if (i >= 0) offBall(S, i); }
KObj *ksim_take_off(KSim *S, int i) { KObj *o = offBall(S, i); grow(S, -dmin(o->addVol, S->volume * 0.5)); S->picked--; o->hasPpos = 0; o->hasPath = 0; return o; }
void ksim_crumble_one(KSim *S, int i, double power) {
  KObj *o = offBall(S, i); double wp[3], h, spd, a75 = 75 * PI / 180, ca = jcos(a75), sa = jsin(a75); KTab tp; mvec(S->R, o->lpos, wp); mmul(S->R, o->lrot, o->rot); SET3(o->pos, S->pos[0] + wp[0], S->pos[1] + wp[1], S->pos[2] + wp[2]); o->hasPpos = 0; o->bnc = 0;
  { Seg w; int q; if (segHit(S, S->pos, o->pos, &w)) for (q = 0; q < 3; q++) o->pos[q] = S->pos[q] + wp[q] * w.r * 0.9; }
  grow(S, -dmin(o->addVol, S->volume * 0.5)); S->picked--; h = jhypot2(wp[0], wp[2]); if (h == 0) h = 1; ksim_table(S, &tp); spd = tp.speed * tp.r[0] * (0.6 + 0.4 * power) * 1.63;
  SET3(o->vel, wp[0] / h * spd * ca, spd * sa, wp[2] / h * spd * ca); if (o->vel[0] > o->vel[2]) SET3(o->spinAx, 0, 0, 1); else SET3(o->spinAx, 1, 0, 0); o->spinW = 0.2; o->state = KO_FLY; o->flyT = 0; o->hitOff = S->frame + 10; o->crumbleVol = 0; o->hasPath = 0;
}
static void crumbleVol(KSim *S, double vol, double power) {
  int depth = 5, n = 0, i; for (i = S->nattached - 1; i >= 0 && depth > 0; i--) { KObj *o = S->attached[i]; if (o->crumbleVol > vol) o->crumbleVol -= vol; else { ksim_crumble_one(S, i, power); n++; vol -= o->addVol; if (vol <= 0) break; } depth--; }
  if (n) { S->crumbleCool = 15; S->crumbled += n; event(S, KE_CRUMBLE)->n = n; }
}
static void sizeLimit(KSim *S) { static const double L[5][2] = { { 100, 80 }, { 50, 40 }, { 40, 30 }, { 15, 10 }, { 5, 5 } }; int i; for (i = 0; i < 5; i++) if (S->diam >= L[i][0]) { if (L[i][0] >= S->lim[0]) { S->lim[0] = L[i][0]; S->lim[1] = L[i][1]; } return; } }   /* VOLUME_LIMIT (A259) */
static int canCrumble(const KSim *S) { return !(S->lim[0] > 0 && S->diam <= S->lim[1]); }
static void crumbleHit(KSim *S, double total, double vIn, double vmax) {
  double smin, cs, power; if (S->noCrumble || !canCrumble(S) || total <= 0.28 || S->crumbleCool > 0) return; smin = vmax * 0.98; cs = dmax(0, dmin(vIn, vmax) - smin) / (vmax - smin); if (!(cs > 0)) return;
  power = (total - 0.28) / (1 - 0.28); crumbleVol(S, 0.03 * S->volume * power * cs, power);
}
static double impactPower(double vx, double vz, double nx, double nz, double vIn, double vmax) {
  double inner, ref, sp; if (vIn < 1e-6) return 0; inner = (vx * nx + vz * nz) / vIn; if (inner >= 0) return 0; ref = (jacos(dmax(-1, inner)) - PI / 2) / (PI / 2); sp = dmax(0, dmin(1, (dmin(1, vIn / vmax) - 0.25) / 0.25)); return sp * ref;
}
static void holdCrumble(KSim *S) {
  int i; if (S->noCrumble) return; if (S->soft) { if (S->frame < S->holdNext) return; S->holdNext = S->frame + 30; } else crumbleVol(S, 0.008 * 0.03 * S->volume, 0.008);
  for (i = 0; i < S->nibi; i++) { KObj *o = S->ibi[i]; if (o->holdSeen) continue; o->holdSeen = 1; o->crumbleVol -= 0.03 * S->volume * 0.35; if (o->crumbleVol <= 0) { int k = indexIn(S->attached, S->nattached, o); if (k >= 0) { ksim_crumble_one(S, k, 1.0); S->crumbled++; event(S, KE_CRUMBLE)->n = 1; } } break; }
}
typedef struct { double n[2]; KObj *o; } Wall;
static double acosc(double v) { return jacos(dmax(-1, dmin(1, v))); }
static void holdInWall(KSim *S, const Wall *w, int nw, int before) {
  const double A2 = 150 * PI / 180, AF = 138 * PI / 180, AS = 5 * PI / 180; double wn[2] = { 0, 0 }, wl; int i, count = 0;
  for (i = 0; i < nw; i++) { wn[0] += w[i].n[0]; wn[1] += w[i].n[1]; } wl = jhypot2(wn[0], wn[1]); if (wl > 1e-9) { wn[0] /= wl; wn[1] /= wl; } else wn[0] = wn[1] = 0;
  S->hold[2] = S->hold[1]; S->hold[1] = S->hold[0]; S->hold[0].wc = nw; S->hold[0].n[0] = wn[0]; S->hold[0].n[1] = wn[1];
  if (nw > 1) { if (nw >= 3) { holdCrumble(S); count = 1; } else { if (S->holdTime != 0) count = 1; if (acosc(w[0].n[0] * w[1].n[0] + w[0].n[1] * w[1].n[1]) > A2) { holdCrumble(S); count = 1; } } }
#define HD(a, b) acosc(S->hold[a].n[0] * S->hold[b].n[0] + S->hold[a].n[1] * S->hold[b].n[1])
  if (S->hold[0].wc && S->hold[1].wc && S->hold[2].wc && HD(0, 1) >= AF && HD(0, 2) < AS) { count = 1; holdCrumble(S); }
  if (!count) { S->holdTime = 0; S->holdIn = 0; return; } S->holdIn = 1; S->holdTime++;
  if (S->holdTime >= 15) { if (S->crumbled == before && !S->noCrumble && !S->soft && canCrumble(S)) crumbleVol(S, 0.5 * 0.03 * S->volume, 0.5); S->holdTime = 1; }
}
static void landingBounce(KSim *S, double vmax, const double *nrm) {
  double T[3], V, n[3], d[3], inner, refp, r[3], half, spd, l; if (S->flyT < FLY_MIN && !S->forceReflect) return;
  SET3(T, S->v[0], S->vy, S->v[1]); V = H3(T); if (V < 1e-6) return; CP3(n, nrm);
  if (S->hasWallN) { n[0] += S->hitWallN[0]; n[1] += S->hitWallN[1]; n[2] += S->hitWallN[2]; l = H3(n); if (l == 0) l = 1; n[0] /= l; n[1] /= l; n[2] /= l; }
  SET3(d, T[0] / V, T[1] / V, T[2] / V); inner = d[0] * n[0] + d[1] * n[1] + d[2] * n[2]; if (inner >= 0) return; refp = (jacos(dmax(-1, inner)) - PI / 2) / (PI / 2); if (refp <= 0) return;
  SET3(r, d[0] - 2 * inner * n[0], d[1] - 2 * inner * n[1], d[2] - 2 * inner * n[2]); half = S->forceReflect && S->hasWallN ? 0.5 : 1;
  if (S->hasWallN) { S->reflV[0] = r[0] * REFL * V * half; S->reflV[1] = r[2] * REFL * V * half; S->reflVy = r[1] * REFL * V * half; } else { S->reflV[0] = r[0] * 0.95 * V; S->reflV[1] = r[2] * 0.95 * V; S->reflVy = r[1] * REFL * V; }
  S->hasReflV = S->hasReflVy = 1; if (!S->soft || S->flyT > 15) dashCancel(S, 0);
  spd = S->forceReflect ? dmax(0, dmin(1, (dmin(1, V / vmax) - 0.25) / 0.25)) : dmax(0, dmin(1, (double)(S->fallT - FALL_MIN) / (FALL_MAX - FALL_MIN)));
  if (spd * refp > 0 && !(S->forceReflect && !S->hasWallN) && !(S->fastHit && S->ib.st)) crumbleHit(S, spd * refp, V, vmax);
  event(S, KE_BOUNCE)->v = S->reflVy;
}
static double lowOf(const KObj *o) { double m = 0; int k; for (k = 0; k < 3; k++) m += dmin(o->rot[3 + k] * o->lo[k], o->rot[3 + k] * o->hi[k]); return dmax(0, -m); }
static void landMono(KObj *o) { o->state = KO_MAP; CP9(o->rot, o->rotHome); o->top = o->pos[1] + o->hi[1]; o->hasPpos = 0; if (o->stopLand) o->stopped = 1; }
static void flyMonos(KSim *S) {   /* thrown objects bounce off floors and walls, like the original (A256) */
  int i, q; double M[9]; for (i = 0; i < S->nobjs; i++) { KObj *o = &S->objs[i]; double off, len, d[3], e[3], n[3], y = 0, k; int kind = -1; Seg h; if (o->state != KO_FLY) continue;
    CP3(o->ppos, o->pos); o->hasPpos = 1; o->vel[1] -= interpRows(S->grav, S->ngrav, S->diam); o->flyT++; for (q = 0; q < 3; q++) o->pos[q] += o->vel[q]; axisAngle(o->spinAx[0], o->spinAx[1], o->spinAx[2], o->spinW, M); mmul(M, o->rot, o->rot);
    off = lowOf(o); len = H3(o->vel); if (len == 0) len = 1; for (q = 0; q < 3; q++) { d[q] = o->vel[q] / len; e[q] = o->pos[q] + d[q] * off; }
    if (segHit(S, o->ppos, e, &h)) { CP3(n, h.n); kind = n[1] > 0.9998 ? 0 : n[1] > 0.6 ? 1 : 2; y = o->ppos[1] + (o->pos[1] + d[1] * off - o->ppos[1]) * h.r; }
    else if (o->vel[1] <= 0) { double b = o->pos[1] - off, m = b + fabs(o->vel[1]) + 1, sup = 0; if (supportAt(S, o->pos[0], o->pos[2], m, m, 1, &sup) && b <= sup) { SET3(n, 0, 1, 0); kind = 0; y = sup; } }
    if (kind >= 0) { k = 2 * (d[0] * n[0] + d[1] * n[1] + d[2] * n[2]); CP3(o->pos, o->ppos); if (kind == 0) o->pos[1] = y + off; for (q = 0; q < 3; q++) o->vel[q] = (d[q] - k * n[q]) * len * 0.46;
      if (kind < 2) { o->bnc++; o->spinW /= 2; if (o->bnc >= 8) { if (kind == 0) o->pos[1] = y - o->lo[1]; landMono(o); } } }
    else if (o->pos[1] < -5000) o->state = KO_GONE;
    if (o->state == KO_FLY && o->flyT > 600) landMono(o); }
}
static void cullStuck(KSim *S, double R) {
  double lo, thr; int n, i; if (S->noCull || !S->nattached) return; n = S->nattached + S->buried; lo = R * 0.38; thr = lo; if (n > 90) thr += (R - lo) * dmin(1, (double)(n - 90) / 70) * 0.8;
  for (i = S->nattached - 1; i >= 0; i--) { KObj *o = S->attached[i]; if (H3(o->lpos) + o->maxlen >= thr) continue; offBall(S, i); o->state = KO_BURIED; S->buried++; }
}
static void waterStep(KSim *S, double R) {
  int i, t, was, have = 0; double x, z, yLo, yHi, best = 0;
  for (i = S->nripples - 1; i >= 0; i--) { KRipple *r = &S->ripples[i]; int a = r->age; r->alpha = a < 10 ? a / 10.0 : dmax(0, 1 - (a - 10) / 20.0); r->age = a + 1; r->scale = r->sc100 * (0.5 + dmin(1, r->age / 30.0)); if (r->age / 30.0 >= 1) memmove(r, r + 1, (size_t)(--S->nripples - i) * sizeof *r); }
  if (!S->water) return; was = S->hitWater; x = S->pos[0]; z = S->pos[2]; yLo = S->pos[1] - R; yHi = S->pos[1] + 10 * S->diam;
  for (t = 0; t < S->nwater; t++) { const float *B = S->waterBB + t * 4, *T = S->water + t * 9; double ax, ay, az, bx, by, bz, cx, cy, cz, det, px, pz, u, v, y; if (x < B[0] || x > B[1] || z < B[2] || z > B[3]) continue;
    ax = T[0]; ay = T[1]; az = T[2]; bx = T[3] - ax; by = T[4] - ay; bz = T[5] - az; cx = T[6] - ax; cy = T[7] - ay; cz = T[8] - az; det = bx * cz - bz * cx; if (fabs(det) < 1e-9) continue;
    px = x - ax; pz = z - az; u = (px * cz - pz * cx) / det; v = (bx * pz - bz * px) / det; if (u < 0 || v < 0 || u + v > 1) continue; y = ay + u * by + v * cy; if (y >= yLo && y <= yHi && (!have || y > best)) { best = y; have = 1; } }
  S->hitWater = have; if (!have) return; SET3(S->waterPos, x, best, z); if (!was && !S->grounded) event(S, KE_SPLASH);
  if (--S->rippleWait <= 0) { S->rippleWait = 8; if (S->nripples < 10) { KRipple *r = &S->ripples[S->nripples++]; CP3(r->pos, S->waterPos); r->age = 0; r->sc100 = S->diam / 100; r->alpha = 0; r->scale = S->diam / 200; } }
}

/* ---- the ball's rays ---- */
static const double IBI18[18][3] = { {-0.0,-35.35499954223633,34.757999420166016},{35.35499954223633,0.0,34.757999420166016},{-0.0,0.0,49.40299987792969},{-0.0,35.35499954223633,34.757999420166016},{-35.35499954223633,0.0,34.757999420166016},{-35.35499954223633,35.35499954223633,-0.597000002861023},{-50.0,0.0,-0.597000002861023},{-35.35499954223633,0.0,-35.95199966430664},{-35.35499954223633,-35.35499954223633,-0.597000002861023},{-0.0,-35.35499954223633,-35.95199966430664},{-0.0,-50.0,-0.597000002861023},{35.35499954223633,-35.35499954223633,-0.597000002861023},{35.35499954223633,35.35499954223633,-0.597000002861023},{-0.0,50.0,-0.597000002861023},{-0.0,35.35499954223633,-35.95199966430664},{-0.0,0.0,-50.59700012207031},{35.35499954223633,0.0,-35.95199966430664},{50.0,0.0,-0.597000002861023} };
static KPoint *point(KSim *S, int i) { int k; for (k = 0; k < S->ndpts; k++) if (S->dpts[k].i == i) return &S->dpts[k]; return NULL; }
static void distortPoints(KSim *S, double R, const double *pos, double speed, int climbing) {
  KPoint *q = &S->dpts[0]; double gn[3] = { 0, 1, 0 }; int i, j, a; memset(q, 0, sizeof *q); q->len = R; S->ndpts = 1; if (S->grounded) CP3(gn, S->gNorm);
  if (climbing) { double L = S->cw.len != 0 ? S->cw.len : R; SET3(q->p, pos[0] - S->cw.norm[0] * L, pos[1], pos[2] - S->cw.norm[1] * L); } else SET3(q->p, pos[0] - gn[0] * R, pos[1] - gn[1] * R, pos[2] - gn[2] * R);
  for (i = 0; i < 18; i++) { double o[3], l; q = &S->dpts[S->ndpts++]; memset(q, 0, sizeof *q); SET3(o, IBI18[i][0], -IBI18[i][1], -IBI18[i][2]); mvec(S->R, o, o); l = H3(o); if (l == 0) l = 1; q->i = i + 1; q->hasN = 1; q->len = R; for (a = 0; a < 3; a++) { q->n[a] = o[a] / l; q->p[a] = pos[a] + q->n[a] * R; } }
  if (!climbing && !S->wheelSpin && S->nibi) {
    KTab tp; double vN, vD, sr; int depth = 12, k = 0; ksim_table(S, &tp); vN = tp.speed * tp.r[0]; vD = tp.speed * tp.r[3]; sr = speed >= vD ? 0 : speed <= vN ? 1 : 1 - (speed - vN) / dmax(vD - vN, 1e-6);
    for (j = S->nibi - 1; j >= 0 && depth > 0 && k < IB_FLUID_N; j--) { KObj *o = S->ibi[j]; double far = 0, fn[3] = { 0, 0, 0 }, len, fl; int have = 0; if (o->state != KO_BALL) continue; depth--;
      for (i = 0; i < o->info->nibi; i++) { double p[3], l; mvec(o->lrot, o->info->ibi[i], p); for (a = 0; a < 3; a++) p[a] += o->lpos[a]; mvec(S->R, p, p); l = H3(p); if (l > far) { far = l; SET3(fn, p[0] / l, p[1] / l, p[2] / l); have = 1; } }
      if (!have) continue; len = R + (far - R) * sr; fl = far; if (len / R > 2.5) { fl = R * 2.5; len = fl; }
      q = &S->dpts[S->ndpts++]; memset(q, 0, sizeof *q); q->i = IB_FLUID0 + k; q->hasN = 1; CP3(q->n, fn); for (a = 0; a < 3; a++) q->p[a] = pos[a] + fn[a] * len; q->len = fl; q->o = o; k++; }
  }
  if (S->ib.st && S->ib.no >= 0) { double d[3], l; if (!(q = point(S, S->ib.no))) { q = &S->dpts[S->ndpts++]; memset(q, 0, sizeof *q); q->i = S->ib.no; q->len = S->ib.len; } CP3(q->p, S->ib.posi); SET3(d, q->p[0] - pos[0], q->p[1] - pos[1], q->p[2] - pos[2]); l = H3(d); if (l == 0) l = 1; SET3(q->n, d[0] / l, d[1] / l, d[2] / l); q->hasN = 1; }
}
static void reg(KHits *L, const double *n, double k, double r, int tag, int pt, const double *d, const double *p0, const double *off, KObj *mono) {
  double adj[3], len; KHit *h; int i; SET3(adj, n[0]*k, n[1]*k, n[2]*k); len = H3(adj);
  for (i = 0; i < L->n; i++) if (n[0]*L->h[i].n[0] + n[1]*L->h[i].n[1] + n[2]*L->h[i].n[2] >= 0.99998) break;
  if (i < L->n) { if (!(len > L->h[i].len)) return; } else { if (L->n == L->cap) L->h = xrealloc(L->h, (size_t)(L->cap = L->cap * 2 + 16) * sizeof(KHit)); L->n++; }
  h = &L->h[i]; CP3(h->n, n); CP3(h->adj, adj); h->len = len; h->r = r; h->tag = tag; h->pt = pt; h->mono = mono; CP3(h->vec, d); for (i = 0; i < 3; i++) h->hp[i] = p0[i] + d[i]*r - (off ? off[i] : 0);
}
/* one ray, against the map (o NULL) or an object's box. 0 no hit, 2 a hit that is dropped, 1 a registered hit */
static int cast(KSim *S, KObj *o, const double *p0, const double *p1, int tag, const double *off) {
  Seg h; double d[3], sl, inner, k; int wall; if (o) { if (!boxSeg(o, p0, p1, &h.r, h.n)) return 0; h.t = -1; } else if (!segHit(S, p0, p1, &h)) return 0;
  if (tag < 0 && tag != T_FCENTER) S->edgeHit = 1; SET3(d, p1[0]-p0[0], p1[1]-p0[1], p1[2]-p0[2]); sl = H3(d); if (sl < 1e-9) return 0; wall = h.n[1] <= wallNy();
  if (o && indexIn(S->monos, S->nmonos, o) < 0) S->monos[S->nmonos++] = o;
  if (!wall && (tag == T_TOP || tag == T_LEFTTOP || tag == T_RIGHTTOP)) return 2;
  inner = (h.n[0]*d[0] + h.n[1]*d[1] + h.n[2]*d[2]) / sl; k = inner * sl * (1 - h.r - 0.0005); reg(wall ? &S->wall : &S->ground, h.n, k, h.r, tag, h.t, d, p0, off, o); return 1;
}
static int castOff(KSim *S, KObj *o, const double *a, const double *b, const double *off, int tag, int shift) { double p[3], q[3]; int i; for (i = 0; i < 3; i++) { p[i] = a[i] + off[i]; q[i] = b[i] + off[i]; } return cast(S, o, p, q, tag, shift ? off : NULL); }
static void sumAdj(const KHits *L, double *o) { double a[3] = { 0, 0, 0 }, b[3] = { 0, 0, 0 }; int i, k; for (i = 0; i < L->n; i++) for (k = 0; k < 3; k++) { double v = L->h[i].adj[k]; if (v < 0) { if (b[k] > v) b[k] = v; } else if (v > 0) { if (a[k] < v) a[k] = v; } } for (k = 0; k < 3; k++) { o[k] = a[k] + b[k]; if (fabs(o[k]) < 1e-4) o[k] = 0; } }
static void rayContacts(KSim *S, double R, const double *old) {
  static const int FT[5] = { T_FCENTER, T_TOP, T_LEFT, T_RIGHT, T_BOTTOM }, ET[5] = { T_TOP, T_LEFT, T_RIGHT, T_LEFTTOP, T_RIGHTTOP };
  const double *pos = S->pos; double mv[3], mlen, h, dx, dz, zero[3] = { 0, 0, 0 }, up[3], left[3], right[3], bot[3], lu[3], ru[3], rm[3], a0[3], b0[3], tgt[3], adjG[3], wn[3] = { 0, 0, 0 }, l; const double *fo[5], *eo[5]; int fast, i, k, q, useWall = 0;
  S->ground.n = S->wall.n = S->nmonos = 0; S->edgeHit = 0; SET3(mv, pos[0]-old[0], pos[1]-old[1], pos[2]-old[2]); mlen = H3(mv); h = jhypot2(mv[0], mv[2]); dx = h > 1e-9 ? mv[0]/h : 0; dz = h > 1e-9 ? mv[2]/h : 1;
  SET3(left, -dz * R, 0, dx * R); SET3(right, -left[0], 0, -left[2]); SET3(up, 0, R, 0); SET3(bot, 0, -R, 0);
  for (i = 0; i < 3; i++) { lu[i] = left[i] + up[i]; ru[i] = right[i] + up[i]; } l = H3(lu); if (l == 0) l = 1; for (i = 0; i < 3; i++) lu[i] = lu[i]/l*R; l = H3(ru); if (l == 0) l = 1; for (i = 0; i < 3; i++) ru[i] = ru[i]/l*R;
  fo[0] = zero; fo[1] = up; fo[2] = left; fo[3] = right; fo[4] = bot; eo[0] = up; eo[1] = left; eo[2] = right; eo[3] = lu; eo[4] = ru; for (i = 0; i < 3; i++) tgt[i] = pos[i] + (mlen > 1e-9 ? mv[i]/mlen : 0) * R * 0.15;
  fast = mlen >= R; S->fastHit = 0; if (fast) S->fastFrames++;
  if (fast) { for (i = 0; i < 3; i++) { rm[i] = mv[i]/mlen*R; a0[i] = old[i]-rm[i]; b0[i] = pos[i]+rm[i]; } for (k = 0; k < 5; k++) { int hit = castOff(S, NULL, a0, b0, fo[k], FT[k], 1); if (hit) S->fastHit = 1; if (hit == 1) break; } }
  else if (mlen > 1e-6) for (k = 0; k < 5; k++) castOff(S, NULL, old, tgt, eo[k], ET[k], 0);
  for (k = 0; k < S->ndpts; k++) cast(S, NULL, pos, S->dpts[k].p, S->dpts[k].i, NULL);
  for (q = 0; q < S->nobjs; q++) { KObj *o = &S->objs[q]; int ret = 0; if (!stuckAt(S, o) || jhypot3(o->pos[0] - pos[0], o->pos[1] - pos[1], o->pos[2] - pos[2]) - mlen > R + o->maxlen) continue;
    if (fast) { for (k = 0; k < 5; k++) { int hit = castOff(S, o, old, b0, fo[k], FT[k], 1); if (hit) { ret = 1; S->fastHit = 1; } if (hit == 1) break; } }
    else if (mlen > 1e-6) { double r5[3]; for (i = 0; i < 3; i++) r5[i] = pos[i] + mv[i]/mlen*R*0.5; for (k = 0; k < 5; k++) if (castOff(S, o, old, r5, eo[k], ET[k], 1) == 1) break; }
    if (!ret) for (k = 0; k < S->ndpts; k++) cast(S, o, pos, S->dpts[k].p, S->dpts[k].i, NULL); }
  sumAdj(&S->ground, adjG); sumAdj(&S->wall, S->adjW); for (i = 0; i < S->wall.n; i++) for (k = 0; k < 3; k++) wn[k] += S->wall.h[i].n[k];
  if (S->wall.n) { double mh = jhypot2(mv[0], mv[2]), wh = jhypot2(wn[0], wn[2]); if (mh < 1e-9 || wh < 1e-9) useWall = mh < 1e-9; else useWall = (mv[0]*wn[0] + mv[2]*wn[2]) / (mh * wh) <= 0.01; }
  for (k = 0; k < 3; k++) S->total[k] = adjG[k] + (useWall ? S->adjW[k] : 0);
}
static void convergeRay(KSim *S, double vmax) {
  double ratio = dmax(0.5, 1 - jhypot2(S->speed, S->dy) / dmax(vmax, 1e-6) * 0.015 * (S->convMul != 0 ? S->convMul : 1)); int i, j, k, a; if (ratio >= 1 || !S->ground.n) return;
  for (i = 0; i < S->ground.n; i++) { int di = S->ground.h[i].tag; if (di < 1) continue; for (j = 0; j < S->nattached; j++) if (S->attached[j]->near == di) for (a = 0; a < 3; a++) S->attached[j]->lpos[a] *= ratio; }
  for (j = 0; j < IB_FLUID_N && j < S->ground.n; j++) if (S->ground.h[j].tag == IB_FLUID0 + j) for (k = 0; k < S->ground.n; k++) { KPoint *pt = point(S, IB_FLUID0 + j); if (pt && pt->o && pt->o->state == KO_BALL) for (a = 0; a < 3; a++) pt->o->lpos[a] *= ratio; }
}
static double tiltFactor(double p) { if (p < 0.29) return 0.4 * (p / 0.29); if (p < 0.99) return 0.4; return 0.4 + (1 - 0.4 * ((p - 0.99) / (1 - 0.99))); }
static void ibReset(KSim *S, double R) { S->ib.st = 0; S->ib.no = -1; S->ib.len = R; SET3(S->ib.vec, 0, 0, 0); CP9(S->ib.rot, ID9); }
static void addWall(Wall *w, int *n, double nx, double nz, KObj *o) { int i; for (i = 0; i < *n; i++) if (w[i].n[0] * nx + w[i].n[1] * nz > 0.99) { if (o && !w[i].o) w[i].o = o; return; } if (*n < 64) { w[*n].n[0] = nx; w[*n].n[1] = nz; w[(*n)++].o = o; } }
static void cwOff(KSim *S) { if (S->cw.on) { if (S->cw.eff <= 0) S->cw.forbid = 10; else { S->cw.eff--; return; } } S->cw.on = S->cw.top = S->cw.topT = 0; S->cw.startY = 0; }
static void knock(KSim *S, KObj *o, const KTab *tp, double *vx, double *vz) {
  double mx, mz, ml, kx, kz, kl, sp; if (!o->hasPath || !o->hasPpos) return; mx = o->pos[0] - o->ppos[0]; mz = o->pos[2] - o->ppos[2]; ml = jhypot2(mx, mz); if (!(ml > 1e-9)) return; mx /= ml; mz /= ml; kx = S->pos[0] - o->pos[0]; kz = S->pos[2] - o->pos[2]; kl = jhypot2(kx, kz); if (kl == 0) kl = 1;
  if (kx / kl * mx + kz / kl * mz > 0) { sp = dmin(ml * 2.9, tp->speed * tp->r[3] * 1.3); *vx = mx * sp; *vz = mz * sp; dashCancel(S, 1); S->ctrlOff = 10; event(S, KE_CRUSH); }
}
static void rollBall(KSim *S, double ax, double ay, double az, double ang) { double M[9]; axisAngle(ax, ay, az, ang, M); mmul(M, S->R, S->R); }

/* ---- one frame ---- */
void ksim_pad(double r, double f, double *q) { padSticks(r, f, q); }
void ksim_step(KSim *S, const KInput *in0) {
  double p0[3], R = radius(S), vx, vz, oldMag, fx, fz, acc = 0, ratio = 0, power, fmax, vx0, vz0, vIn, vmax, hitPow = 0, bottom, oldP[3], moved = 0, mx = 0, mz = 0, meshTop = -1e9; int i, k, dir, fly, cwWasOn, moveTurn, rocking, noClimb = 0, nw = 0, crumbled0, wasHold; Wall w[64]; Ctrl st; KTab tp; KInput in = *in0;
  const double BRAKE_COS = jcos(0.334 * PI / 2), ANGLE_COS = jcos(0.4 * PI / 2), CAM_COS = jcos(PI / 3);
  CP3(p0, S->pos); S->frame++; sizeLimit(S); S->nev = 0; moveMonos(S); flyMonos(S);
  for (i = 0; i < S->nobjs; i++) { KObj *o = &S->objs[i]; if ((o->state == KO_MAP || o->state == KO_FLY || o->state == KO_BALL) && o->info->hasAnim) o->aph += o->info->animSpeed * (o->state == KO_BALL ? 3 : 1); }
  if (S->crumbleCool > 0) S->crumbleCool--;
  if (in.hasFwd) { in.L = clampd(in.fwd - in.turn, -1, 1); in.R = clampd(in.fwd + in.turn, -1, 1); in.hasP = in.fwd != 0; in.P = fabs(in.fwd); in.hasStick = in.hasSticks = in.hasPad = 0; }
  ksim_table(S, &tp); cwWasOn = S->cw.on; if (S->cw.forbid > 0) S->cw.forbid--;
  if (S->ctrlOff > 0) { S->ctrlOff--; memset(&in, 0, sizeof in); in.tap = -1; }
  if (in.hasPad) { double q[4]; padSticks(in.pad[0], in.pad[1], q); st = in.hasSticks ? readCtrl(in.sticks[0][0], in.sticks[0][1], in.sticks[1][0], in.sticks[1][1]) : readCtrl(q[0], q[1], q[2], q[3]); }
  else if (in.hasSticks) st = readCtrl(in.sticks[0][0], in.sticks[0][1], in.sticks[1][0], in.sticks[1][1]); else if (in.hasStick) st = readCtrl(in.sx, in.sz, in.sx, in.sz); else st = readCtrl(0, in.L, 0, in.R);
  if (!in.hasPad && !in.hasStick && in.hasP && st.dir != 0) st.power = dmax(0, dmin(1, in.P));
  if (in.flip && !S->flipHeld && S->flipT == 0) { const double *j = S->jump; S->flipN = (int)(j[0] + (j[2] - j[0]) * dmax(0, dmin(1, (S->diam - j[1]) / (j[3] - j[1])))); S->flipT = S->flipN; S->flipYaw0 = S->yaw; event(S, KE_FLIP); }
  S->flipHeld = in.flip; if (S->flipT > 0) { S->yaw += PI / S->flipN; S->flipT--; } else S->yaw += st.turn;
  moveTurn = st.moveTurn && S->flipT == 0 && jhypot2(S->v[0], S->v[1]) > 1e-3; if (moveTurn) { double c = jcos(st.turn), n = jsin(st.turn), ox = S->v[0], oz = S->v[1]; S->v[0] = ox * c + oz * n; S->v[1] = oz * c - ox * n; }
  { int tap = in.tap;                                                                /* dash strokes */
    if (tap < 0) { if (!in.dash) { S->dashLock = 0; S->dashRep = 0; tap = 0; } else if (S->dashLock) { tap = 0; if (S->soft && ++S->lockT >= 15) S->dashLock = 0; } else { tap = !S->dashHeld || ++S->dashRep >= 5; if (tap) S->dashRep = 0; } S->dashHeld = !!in.dash; } else S->dashLock = 0;
    S->dS.start = 0;
    if (S->dS.forbid) { dashCancel(S, 1); S->dS.w = 0; if (--S->dS.fw <= 0) { S->dS.forbid = 0; S->dS.fw = 0; S->dS.dur = 240; } }
    else if (!S->dS.spin && S->flyT >= (S->soft ? 16 : 5)) dashCancel(S, 1);
    else if (S->dS.n != 0 && S->dS.on && --S->dS.dur <= 0) { S->dS.forbid = 1; S->dS.fw = 240; S->dS.dur = 240; S->dS.w = 0; dashCancel(S, 1); }
    else { int trig = 0; if (tap) { S->dS.dw = 1; S->dS.w = 14; S->dS.n++; trig = 1; }
      if (S->dS.w != 0) { int c1 = 3, c2 = c1 + (S->diam < 50 ? 3 : S->diam < 100 ? 4 : S->diam < 500 ? 5 : S->diam < 1000 ? 6 : 7); S->dS.w--; if (S->dS.n == c2 && trig) { S->dS.start = 1; event(S, KE_DASH); } if (S->dS.n == c1 && trig) event(S, KE_SPIN); if (S->dS.n >= c2) { S->dS.spin = 0; S->dS.on = 1; } else if (S->dS.n >= c1) { S->dS.spin = 1; S->dS.on = 1; } }
      else { int stat = 1; if (S->dS.on) { S->dS.dw--; if (S->dS.dw > 0) stat = 0; } if (S->dS.spin) { S->dS.dw = 0; stat = 1; } S->dS.n = 0; if (stat) S->dS.spin = S->dS.on = 0; } }
    if (S->dashInf) { S->dS.dur = 240; S->dS.forbid = 0; } if (S->dashRefill && !S->dS.on && !S->dS.spin && !S->dS.forbid && S->dS.dur < 240) S->dS.dur++;
    S->dash = S->dS.on; S->wheelSpin = S->dS.spin; S->dashT = S->dS.forbid ? 0 : 240 - S->dS.dur; S->dashCool = S->dS.forbid ? S->dS.fw : 0; if (S->crushCool > 0) S->crushCool--;
    if (S->dS.spin || S->dS.start) S->wheelSpd = dmin(S->wheelSpd + tp.acc[3], tp.speed * tp.r[3]); else S->wheelSpd = 0;
    if (S->dS.start) { S->v[0] = jsin(S->yaw) * S->wheelSpd; S->v[1] = jcos(S->yaw) * S->wheelSpd; } }
  fx = jsin(S->yaw); fz = jcos(S->yaw); dir = S->flipT > 0 ? 0 : S->dash ? 1 : st.dir; power = st.power;
  if (S->dash) { power = 1; acc = S->wheelSpin ? 0 : tp.acc[3]; ratio = tp.r[3]; }
  else if (dir != 0 && st.mdir >= 0) { acc = tp.acc[st.mdir] * power; ratio = (st.mdir == 0 ? tp.r[2] + (tp.r[0] - tp.r[2]) * st.msr : tp.r[2] + (tp.r[1] - tp.r[2]) * st.msr) * tiltFactor(power); }
  fly = !S->grounded && !S->cw.on; if (fly) { acc = 0; ratio = 1; } if (fly || !(S->dash || st.dir)) S->brake = 0;   /* no push and no brake in the air, no brake with the stick at rest (A253) */
  fmax = tp.speed * ratio * (S->cw.on ? 0.95 : 1); vx = S->v[0]; vz = S->v[1]; oldMag = jhypot2(vx, vz);
  if (S->hasReflV) { vx = S->reflV[0]; vz = S->reflV[1]; S->hasReflV = 0; S->dy = 0; if (S->hasReflVy) { S->vy = S->reflVy; S->hasReflVy = 0; } }
  else if (dir != 0) {
    double pa = S->yaw + (st.mdir >= 0 ? st.phi : 0), ix = jsin(pa), iz = jcos(pa), iy = 0; int braking = 0;
    if (S->cw.on) { ix = -S->cw.norm[0]; iz = -S->cw.norm[1]; }
    else if (S->grounded && S->gNorm[1] < 0.9999 && S->gNorm[1] > 0.01) { const double *n = S->gNorm; double d = ix * n[0] + iz * n[2], hx = ix - n[0] * d, hy = -n[1] * d, hz = iz - n[2] * d, hl = jhypot3(hx, hy, hz); if (hl > 1e-5) { ix = hx / hl; iy = hy / hl; iz = hz / hl; } }
    if (!fly && oldMag > 1e-4 && (ix * -vx + iz * -vz) / oldMag >= BRAKE_COS) { double along = (fx * vx + fz * vz) / oldMag, mspd; int g = along > 0.7 ? (S->dash ? 3 : 0) : along < -0.7 ? 1 : 2; mspd = tp.speed * tp.r[g]; braking = S->brake || oldMag >= 0.45 * mspd;
      if (braking && !S->brake) { S->brakeEffect = tp.brake[g]; if (S->diam >= 20000 && !S->noBrakeCap) S->brakeEffect = dmax(S->brakeEffect, mspd / 30); } }
    if (braking && !S->brake && S->flipT == 0) event(S, KE_BRAKE); S->brake = braking;
    if (braking) { double b = S->brakeEffect * power; vx -= vx / oldMag * b; vz -= vz / oldMag * b; }
    else { double nm, om3; vx += ix * acc; vz += iz * acc; S->dy += iy * acc; nm = jhypot3(vx, S->dy, vz); om3 = jhypot2(oldMag, S->dy - iy * acc); if (nm > fmax && nm > om3) { double keep = om3 < fmax || S->cw.on ? fmax : om3; vx = vx / nm * keep; vz = vz / nm * keep; S->dy = S->dy / nm * keep; } }
  }
  if (!(S->cw.on || !S->grounded)) { double dr = moveTurn ? DRAG * 0.1234 : DRAG; vx *= 1 - dr; vz *= 1 - dr; S->dy *= 1 - dr; }
  if (S->cw.on) { S->dy = 0; if (S->climbLock) { double d = vx * S->cw.norm[0] + vz * S->cw.norm[1]; vx = S->cw.norm[0] * d; vz = S->cw.norm[1] * d; } }
  if (jhypot2(vx, vz) < 1e-3) vx = vz = 0; vx0 = vx; vz0 = vz; vIn = jhypot2(vx, vz); vmax = tp.speed; bottom = S->pos[1] - R; CP3(oldP, S->pos);
  if (S->wheelSpin) ibReset(S, R); rocking = S->ib.st && !S->cw.on;
  { double dx = vx, dz = vz; if (S->cw.on && S->cw.top) dx = dz = 0; if ((dx != 0 || dz != 0) && !rocking) { S->pos[0] += dx; S->pos[2] += dz; mx = dx; mz = dz; moved = jhypot2(mx, mz); } }
  if (S->grounded || S->cw.on) S->flyT = S->fallT = 0; else { S->flyT++; if (S->vy < 0) S->fallT++; }
  if (rocking) { double d = H3(S->ib.vec), mh = jhypot2(vx, vz), a = d <= 1e-4 ? 0 : mh / d, v[3]; a = dmax(-PI, dmin(PI, a));
    if (a > 0 && mh > 1e-9) { double M[9]; axisAngle(vz / mh, 0, -vx / mh, a, M); mmul(M, S->ib.rot, S->ib.rot); mmul(M, S->R, S->R); }
    SET3(v, -S->ib.fluidVec[0], -S->ib.fluidVec[1], -S->ib.fluidVec[2]); mvec(S->ib.rot, v, v); for (k = 0; k < 3; k++) S->pos[k] = S->ib.posi[k] + v[k]; S->vy = 0; moved = 0; }
  else { double g = S->cw.on || S->fallT >= FALL_GRAV_MAX ? 0 : tp.grav; KTab t2; if (g != 0) { ksim_table(S, &t2); g = t2.grav; } S->vy = S->cw.on ? 0 : S->vy - g; S->pos[1] += S->vy + (S->cw.on ? 0 : S->dy); }
  distortPoints(S, R, S->pos, vIn, S->cw.on); rayContacts(S, R, oldP); for (i = 0; i < S->nmonos; i++) knock(S, S->monos[i], &tp, &vx, &vz);
  S->forceReflect = S->fastHit; { double a[3] = { 0, 0, 0 }, l; for (i = 0; i < S->wall.n; i++) for (k = 0; k < 3; k++) a[k] += S->wall.h[i].n[k]; l = H3(a); S->hasWallN = l > 1e-9; if (S->hasWallN) SET3(S->hitWallN, a[0] / l, a[1] / l, a[2] / l); }
  for (k = 0; k < 3; k++) S->pos[k] -= S->total[k];
  { double g[3] = { 0, 0, 0 }, l; int hitG = S->ground.n > 0 && !S->cw.on, flat = 0; for (i = 0; i < S->ground.n; i++) { for (k = 0; k < 3; k++) g[k] += S->ground.h[i].n[k]; if (S->ground.h[i].n[1] > 0.9999) flat = 1; } l = H3(g); if (l > 1e-9) SET3(S->gNorm, g[0] / l, g[1] / l, g[2] / l);
    if (hitG && S->vy < 0) { if (!S->grounded && !S->hasReflV && !S->noReflect) landingBounce(S, vmax, S->gNorm); S->vy = 0; } S->grounded = hitG; S->rampLift = hitG && !flat; }
  { int no = -1, check = -1; double mr = 2, dlen = R, vec[3] = { 0, 0, 0 }; const KHit *f = NULL;                 /* the ground hit that touches first may start or continue a lump rock */
    for (i = 0; i < S->ground.n; i++) if (S->ground.h[i].r < mr) { f = &S->ground.h[i]; mr = f->r; no = f->tag < 0 ? -1 : f->tag; }
    if (S->ib.st) for (k = 0; k < 3; k++) S->ib.posi[k] -= S->adjW[k];
    if (no >= 0) { KPoint *pt = point(S, no); if (S->ib.st && no == S->ib.no) check = S->ib.no; else { check = no; dlen = pt ? pt->len : R; CP3(vec, f->vec); } }
    if (S->ground.n + S->wall.n == 0) ibReset(S, R);
    else { int res = 0; if (check > 0) { if (check == S->ib.no) res = 2; else if (dlen / R > 1) res = 1; }
      if (res == 0) ibReset(S, R);
      else if (res == 1) { KPoint *pt = point(S, check); if (check >= IB_FLUID0 && pt && pt->hasN) { S->ib.st = 2; S->ib.no = check; S->ib.len = dlen; CP9(S->ib.rot, ID9); for (k = 0; k < 3; k++) { S->ib.fluidVec[k] = pt->n[k] * pt->len; S->ib.vec[k] = vec[k] * 1.05; S->ib.posi[k] = S->pos[k] + S->ib.vec[k]; } event(S, KE_IBITSU)->v = dlen / R; } else ibReset(S, R); }
      else if (S->total[1] >= 1) S->ib.posi[1] -= S->total[1]; } }
  for (i = 0; i < S->wall.n; i++) { const KHit *h = &S->wall.h[i]; double hl = jhypot2(h->n[0], h->n[2]), nx, nz, vn; if (hl < 0.3) continue; nx = h->n[0] / hl; nz = h->n[2] / hl;
    if (!h->mono && S->hit->kind && S->noClimbKind[S->hit->kind[h->pt]]) noClimb = 1;
    if (h->mono) meshTop = dmax(meshTop, h->mono->top); else { const double *T = S->hit->T + h->pt * 9; meshTop = dmax(dmax(dmax(meshTop, T[1]), T[4]), T[7]); }
    addWall(w, &nw, nx, nz, h->mono); vn = vx * nx + vz * nz; if (vn < 0) { hitPow = dmax(hitPow, impactPower(vx0, vz0, nx, nz, vIn, vmax)); vx -= vn * nx; vz -= vn * nz; } }
  if (!S->noObjGuard) for (i = 0; i < S->nobjs; i++) { KObj *o = &S->objs[i]; double Rt[9], l[3], c[4][3], nn[3], vn, wv[3]; int b = 0; if (!stuckAt(S, o) || jhypot3(o->pos[0] - S->pos[0], o->pos[1] - S->pos[1], o->pos[2] - S->pos[2]) > R + o->maxlen) continue;
    mtr(o->rot, Rt); SET3(l, S->pos[0] - o->pos[0], S->pos[1] - o->pos[1], S->pos[2] - o->pos[2]); mvec(Rt, l, l); if (l[0] <= o->lo[0] || l[0] >= o->hi[0] || l[2] <= o->lo[2] || l[2] >= o->hi[2] || l[1] <= o->lo[1] || l[1] >= o->hi[1]) continue;
    SET3(c[0], l[0] - o->lo[0], o->lo[0] - R * 0.98, -1); SET3(c[1], o->hi[0] - l[0], o->hi[0] + R * 0.98, 1); SET3(c[2], l[2] - o->lo[2], o->lo[2] - R * 0.98, -1); SET3(c[3], o->hi[2] - l[2], o->hi[2] + R * 0.98, 1);
    for (k = 1; k < 4; k++) if (c[k][0] < c[b][0]) b = k; l[b < 2 ? 0 : 2] = c[b][1]; mvec(o->rot, l, wv); SET3(nn, b < 2 ? c[b][2] : 0, 0, b < 2 ? 0 : c[b][2]); mvec(o->rot, nn, nn);
    S->pos[0] = o->pos[0] + wv[0]; S->pos[2] = o->pos[2] + wv[2]; vn = vx * nn[0] + vz * nn[2]; if (vn < 0) { vx -= vn * nn[0]; vz -= vn * nn[2]; } S->objGuard++; }
  crumbled0 = S->crumbled; if (hitPow > 0 && !S->cw.on && !cwWasOn && !S->noWallCrumble) crumbleHit(S, hitPow, vIn, vmax);
  wasHold = S->holdIn; holdInWall(S, w, nw, crumbled0);
  if (S->holdIn) { S->pos[0] = oldP[0] - S->total[0]; S->pos[2] = oldP[2] - S->total[2]; if (!wasHold) { double a[3] = { 0, 0, 0 }, l; for (i = 0; i < S->wall.n; i++) for (k = 0; k < 3; k++) a[k] += S->wall.h[i].n[k]; l = H3(a); if (l == 0) l = 1; vx = a[0] / l * tp.speed * 0.05; vz = a[2] / l * tp.speed * 0.05; } }
  S->v[0] = vx; S->v[1] = vz; S->speed = jhypot2(vx, vz); if (S->rampLift) S->vy = dmax(S->vy, 0);
  { int ok = 0; double pa = S->yaw + (st.mdir >= 0 ? st.phi : 0);                                                 /* wall climb */
    if (nw == 1) { int fr = w[0].o && w[0].o->top <= bottom + 0.7 * S->diam && S->grounded, can = (S->cw.on || fr) && !S->noClimbAll;
      if (!can && !S->noClimbAll) can = S->grounded && S->cw.forbid == 0 && !S->rampLift; if (S->edgeHit && !fr) can = 0; if (noClimb && !fr) can = 0;
      if (can) { double cc = fx * -w[0].n[0] + fz * -w[0].n[1]; if (cc >= CAM_COS && dir != 0) { const double *n = S->cw.on ? S->cw.norm : w[0].n; if (-(jsin(pa) * n[0] + jcos(pa) * n[1]) >= ANGLE_COS) ok = 1; } }
      if (ok && !S->cw.on) { S->cw.speed = 0; S->cw.top = 0; S->cw.norm[0] = w[0].n[0]; S->cw.norm[1] = w[0].n[1]; S->cw.len = R; for (i = 0; i < S->wall.n; i++) S->cw.len = dmax(S->cw.len, H3(S->wall.h[i].vec)); S->cw.startY = S->pos[1]; } }
    if (!ok && S->cw.on && nw == 0 && S->ground.n > 0 && dir != 0 && !S->edgeHit && -(jsin(pa) * S->cw.norm[0] + jcos(pa) * S->cw.norm[1]) >= ANGLE_COS) ok = 1;
    if (S->cw.on && (nw > 0 || ok)) S->cw.gap = 0;
    if (!ok && S->climbKeep && S->cw.on && !S->cw.top && nw == 0 && dir != 0 && S->pos[1] - R < S->cw.wallTop && ++S->cw.gap <= S->keepMax) ok = 1;
    if (ok && !S->cw.on && nw == 1) S->cw.wallTop = w[0].o ? w[0].o->top : meshTop;
    if (ok) { if (!S->cw.top) S->cw.eff = 1; S->cw.forbid = 0; S->cw.on = 1; } else cwOff(S);
    if (S->cw.on && S->ib.st) ibReset(S, R);
    if (S->cw.on) { if (S->cw.top) { S->cw.topT++; if (S->cw.topT > (S->climbFast ? 2 : 10)) cwOff(S); }
      else { double reach = 0.7 * S->diam, now = dmax(0, S->pos[1] - S->cw.startY), u; if (now < reach) { { double cf = !S->climbFast ? 1 : S->pos[1] > S->cw.wallTop ? 5 : 2; double mx = S->diam * 0.015 * cf; S->cw.speed = dmin(S->cw.speed + (S->climbFast ? dmax(0.1 * cf, mx / 16) : 0.1), mx); } u = S->cw.speed; now += S->cw.speed; if (now > reach) { u -= now - reach; S->cw.top = 1; S->cw.topT = 0; } S->pos[1] += u; } else { S->cw.top = 1; S->cw.topT = 1; } } } }
  if (!S->cw.on && !cwWasOn && nw && vIn > 1e-6 && !S->noReflect) { double sx = 0, sz = 0, sl; for (i = 0; i < nw; i++) { sx += w[i].n[0]; sz += w[i].n[1]; } sl = jhypot2(sx, sz);
    if (sl > 1e-6) { double nx = sx / sl, nz = sz / sl, ux = vx0 / vIn, uz = vz0 / vIn, inner = ux * nx + uz * nz; if (inner < 0) { double refp = (jacos(dmax(-1, inner)) - PI / 2) / (PI / 2), hv = S->forceReflect ? 0.5 : 1; if (refp > 0) {
      S->reflV[0] = (ux - 2 * inner * nx) * REFL * vIn * hv; S->reflV[1] = (uz - 2 * inner * nz) * REFL * vIn * hv; S->hasReflV = 1; if (!S->soft || refp > 0.3) dashCancel(S, 0); if (dmin(1, vIn / vmax) > 0.3 && refp > 0.3 && !(S->crushCool > 0)) { event(S, KE_WALLCRUSH); S->crushCool = 8; } } } } }
  { double d[3], D; SET3(d, S->pos[0] - p0[0], S->pos[1] - p0[1], S->pos[2] - p0[2]); D = H3(d);                   /* roll */
    if (S->grounded && !S->cw.on && !S->ib.st && D > dmax(moved, 1e-6) * 1.02 + 1e-6 && D < 3 * R) { const double *g = S->gNorm; double dn = d[0] * g[0] + d[1] * g[1] + d[2] * g[2], tv[3], tl; for (k = 0; k < 3; k++) tv[k] = d[k] - g[k] * dn; tl = H3(tv);
      if (tl > 1e-6) { double a[3], al; SET3(a, g[1] * tv[2] - g[2] * tv[1], g[2] * tv[0] - g[0] * tv[2], g[0] * tv[1] - g[1] * tv[0]); al = H3(a); if (al == 0) al = 1; rollBall(S, a[0] / al, a[1] / al, a[2] / al, tl / R); } }
    else if (moved > 1e-6) { double l = jhypot3(mz, 0, -mx); if (l == 0) l = 1; rollBall(S, mz / l, 0 / l, -mx / l, moved / R); } }
  if (S->wheelSpin || (S->dS.start && S->wheelSpd > 0)) { double a = jcos(S->yaw), b = -jsin(S->yaw), l = jhypot3(a, 0, b); if (l == 0) l = 1; rollBall(S, a / l, 0 / l, b / l, S->wheelSpd / R); }
  if (S->hasRecover && S->pos[1] < -S->recover[0]) { const double *r = S->recover; SET3(S->pos, r[1], dmax(-r[2], 5) + S->diam, r[3]); S->vy = 0; S->v[0] = S->v[1] = 0; S->speed = 0; S->yaw = r[4]; dashCancel(S, 1); event(S, KE_RECOVER); }
  waterStep(S, R);
  { double cdm = S->diam * 10; for (i = 0; i < S->nobjs; i++) { KObj *o = &S->objs[i]; double v[3]; if (o->state != KO_MAP || o->noPick || o->stopped || S->noPick || cdm < o->catchMm || (o->hitOff && o->hitOff > S->frame)) continue; SET3(v, o->pos[0] - S->pos[0], o->pos[1] - S->pos[1], o->pos[2] - S->pos[2]); if (H3(v) > R + o->maxlen) continue; if (!S->pickRaw && !engineHit(o, v, R)) continue; attachMono(S, o, v); } }
  cullStuck(S, R);
  if (S->layer + 1 < S->nlayers && S->until[S->layer] > 0 && S->diam >= S->until[S->layer]) { S->layer++; for (i = 0; i < S->nobjs; i++) if (S->objs[i].state == KO_HIDDEN && S->objs[i].layer == S->layer) { S->objs[i].state = KO_MAP; S->objs[i].born = S->frame; } event(S, KE_LAYER)->n = S->layer; }
  for (i = 0; i < S->nstop; i++) { int kd = (int)S->stop[i*2+1]; if (!S->erased[kd] && S->diam >= S->stop[i*2]) { S->erased[kd] = 1; event(S, KE_AREA)->n = kd; } }
  if (!S->won && !S->target && !S->noWin && S->diam >= S->goal) { S->won = 1; event(S, KE_WON); }
  convergeRay(S, vmax);
  if (!S->noPassGuard && S->hit && (S->pos[0] != p0[0] || S->pos[2] != p0[2])) { Seg h; if (segHit(S, p0, S->pos, &h)) { CP3(S->pos, p0); S->v[0] = S->v[1] = 0; S->passFix++; } }
}

/* ---- loading a stage (play.json) ---- */
static Node *key(const Node *o, const char *k) { size_t i, l = strlen(k); if (!o || o->type != N_OBJ) return NULL; for (i = 0; i < o->u.obj.n; i++) if (o->u.obj.kv[i].klen == l && !memcmp(o->u.obj.kv[i].k, k, l)) return o->u.obj.kv[i].val->type == N_NULL ? NULL : o->u.obj.kv[i].val; return NULL; }
static double num(const Node *n, double d) { return n && n->type == N_NUM ? n->u.num : d; }
static int alen(const Node *n) { return n && n->type == N_ARR ? (int)n->u.arr.n : 0; }
static double at(const Node *n, int i, double d) { return i < alen(n) ? num(n->u.arr.v[i], d) : d; }
static double *nums(const Node *n, int *len) { int i, l = alen(n); double *o = xmalloc((size_t)(l + 1) * sizeof(double)); for (i = 0; i < l; i++) o[i] = num(n->u.arr.v[i], 0); *len = l; return o; }
static double *rows(const Node *n, int min, int *cnt, int *w) { int i, j, m = 0, c = 0; double *o; for (i = 0; i < alen(n); i++) { int l = alen(n->u.arr.v[i]); if (l >= min && l > m) m = l; } o = xmalloc((size_t)(alen(n) * m + 1) * sizeof(double)); for (i = 0; i < alen(n); i++) { const Node *r = n->u.arr.v[i]; if (alen(r) < min) continue; for (j = 0; j < m; j++) o[c * m + j] = at(r, j, 0); c++; } *cnt = c; *w = m; return o; }
static double *pairsOf(const Node *n, int *cnt) { int l, i; double *o = nums(n, &l); for (i = 0; i + 1 < l; i += 2) if (o[i] < 0) break; *cnt = i / 2; return o; }
static const char *str(const Node *n) { return n && n->type == N_STR ? n->u.str.s : ""; }
KSim *ksim_create(const char *js, size_t len, const KOpts *op) {
  static const KOpts none; Parser ps; Node *root, *mis, *q; KSim *S = xmalloc(sizeof *S); double *mf, sd, kspd; int i, j, k, l, nmf; char set, sname[2] = { 0, 0 }; if (!op) op = &none;
  memset(S, 0, sizeof *S); ps.p = js; ps.end = js + len; ps.depth = 0; root = parse_value(&ps); S->json = root; mis = key(root, "mis"); mf = nums(key(mis, "mission_floats"), &nmf); set = op->set ? op->set : 'S'; sname[0] = set;
  sd = op->startDiam ? op->startDiam : mf[8]; S->grid = dmax(40, sd * 1.5); S->startDiam = sd;
  { double *t = nums(key(root, "tris"), &l); S->G = buildGround(t, l, S->grid); }
  if (alen(key(root, "hit"))) { double *t = nums(key(root, "hit"), &l); S->hit = buildGround(t, l, S->grid); q = key(root, "hit_kind"); if (q) { S->hit->kind = xmalloc((size_t)(S->hit->n + 1) * sizeof(int)); for (i = 0; i < S->hit->n; i++) S->hit->kind[i] = (int)at(q, i, 0) & 255; } }
  if ((l = alen(q = key(root, "camhit")))) { S->camhit = xmalloc((size_t)l * sizeof(float)); for (i = 0; i < l; i++) S->camhit[i] = (float)at(q, i, 0); S->ncamhit = l / 9; }
  if ((l = alen(q = key(root, "water")))) { S->water = xmalloc((size_t)l * sizeof(float)); for (i = 0; i < l; i++) S->water[i] = (float)at(q, i, 0); S->nwater = l / 9; S->waterBB = xmalloc((size_t)(S->nwater * 4 + 1) * sizeof(float)); for (i = 0; i < S->nwater; i++) for (k = 0; k < 2; k++) { double a = at(q, i*9+k*2, 0), b = at(q, i*9+3+k*2, 0), c = at(q, i*9+6+k*2, 0); S->waterBB[i*4+k*2] = (float)dmin(dmin(a, b), c); S->waterBB[i*4+k*2+1] = (float)dmax(dmax(a, b), c); } }
  S->tab = rows(key(mis, "speed"), 11, &S->ntab, &S->wtab); kspd = num(key(mis, "speed_k"), 0); if (S->ntab < 3) die("speed table too short");
  if (kspd > 0) { const double *prev = S->tab + S->wtab; for (i = 2; i < S->ntab; i++) { double *r = S->tab + i * S->wtab; const double *np = prev; if (r[0] > 0) { double v = F32(F32(prev[1] * F32(r[0] / prev[0])) * kspd); np = r; if (r[1] <= v) { r[1] = v; np = prev; } } prev = np; } }
  S->speedLimit = num(key(mis, "speed_limit"), 0); if (S->speedLimit == 0) S->speedLimit = INFINITY; S->grav = pairsOf(key(mis, "gravity"), &S->ngrav); S->addv = pairsOf(key(mis, "addvol"), &S->naddv); S->cam = rows(key(mis, "camera"), 1, &S->ncam, &S->wcam); { int w2; S->stop = rows(key(mis, "stoppers"), 2, &S->nstop, &w2); }
  q = key(key(mis, "layers_by_mode"), sname); if (!alen(q)) q = key(mis, "layers"); S->nlayers = alen(q); S->until = xmalloc((size_t)(S->nlayers + 1) * sizeof(double)); for (i = 0; i < S->nlayers; i++) S->until[i] = num(key(q->u.arr.v[i], "until"), 0);
  q = key(mis, "ouji_jump"); S->jump[0] = at(q, 0, 12); S->jump[1] = at(q, 1, 10); S->jump[2] = at(q, 2, 20); S->jump[3] = at(q, 3, 80.1); q = key(mis, "recover"); if (q) { S->hasRecover = 1; for (i = 0; i < 5; i++) S->recover[i] = at(q, i, 0); }
  q = key(mis, "splines"); S->nsplines = 0; if (q && q->type == N_OBJ) for (i = 0; i < (int)q->u.obj.n; i++) { k = atoi(q->u.obj.kv[i].k); if (k + 1 > S->nsplines) S->nsplines = k + 1; } else if (q) S->nsplines = alen(q);
  S->spl = xmalloc((size_t)(S->nsplines + 1) * sizeof *S->spl); S->nspl = xmalloc((size_t)(S->nsplines + 1) * sizeof(int)); for (i = 0; i < S->nsplines; i++) { char b[16]; int w3; const Node *c; sprintf(b, "%d", i); c = q->type == N_OBJ ? key(q, b) : q->u.arr.v[i]; S->spl[i] = rows(c, 3, &S->nspl[i], &w3); if (S->nspl[i] && w3 != 3) die("spline points"); }
  q = key(root, "info"); S->ninfos = q ? (int)q->u.obj.n : 0; S->infos = xmalloc((size_t)(S->ninfos + 1) * sizeof(KInfo)); memset(S->infos, 0, (size_t)(S->ninfos + 1) * sizeof(KInfo));
  for (i = 0; i < S->ninfos; i++) { KInfo *f = &S->infos[i]; const Node *v = q->u.obj.kv[i].val, *p; f->name = q->u.obj.kv[i].k; f->model = str(key(v, "model")); f->label = str(key(v, "label")); for (k = 0; k < 3; k++) { f->lo[k] = at(key(v, "lo"), k, 0); f->hi[k] = at(key(v, "hi"), k, 0); } f->boxvol = num(key(v, "boxvol"), 0); f->volRatio = num(key(v, "vol_ratio"), 0); f->addRatio = num(key(v, "add_ratio"), 0);
    if ((p = key(v, "anim"))) { f->hasAnim = 1; f->animSpeed = num(key(p, "speed"), 0); p = key(p, "frames"); f->nframes = alen(p); if (f->nframes) { f->frames = xmalloc((size_t)f->nframes * sizeof *f->frames); for (j = 0; j < f->nframes; j++) f->frames[j] = str(p->u.arr.v[j]); } } f->pathNo = -1; if ((p = key(v, "path"))) { k = (int)num(key(p, "no"), -1); if (k >= 0 && k < S->nsplines && S->nspl[k]) { f->pathNo = k; f->pathSpeed = num(key(p, "speed"), 0); } }
    p = key(v, "catch_se"); f->catchSe = p ? (int)at(p, 2, 0) : -1; f->catchEvery = p ? (int)at(p, 4, 0) : 0; if (!f->catchEvery) f->catchEvery = 300;
    p = key(v, "ibi"); f->nibi = alen(p); if (f->nibi) { f->ibi = xmalloc((size_t)f->nibi * sizeof *f->ibi); for (j = 0; j < f->nibi; j++) for (k = 0; k < 3; k++) f->ibi[j][k] = at(p->u.arr.v[j], k, 0); } }
#define CATCH(i_) (op->catchMode && !strcmp(op->catchMode, "goal") && key(key(q, (i_)->name), "catch_goal_mm") ? num(key(key(q, (i_)->name), "catch_goal_mm"), 0) : engineCatchMm(i_))
  { const char *t = str(key(mis, "target")); if (!op->noTarget && *t) for (i = 0; i < S->ninfos; i++) if (!strcmp(S->infos[i].name, t)) S->target = &S->infos[i]; } S->goal = op->goal ? op->goal : S->target ? CATCH(S->target) / 10 : mf[9]; S->noWin = op->noTarget;
  { const Node *ob = key(root, "objs"); int n = alen(ob); S->objs = xmalloc((size_t)(n + 1) * sizeof(KObj)); memset(S->objs, 0, (size_t)(n + 1) * sizeof(KObj)); S->attached = xmalloc((size_t)(n + 1) * sizeof(KObj *)); S->ibi = xmalloc((size_t)(n + 1) * sizeof(KObj *)); S->monos = xmalloc((size_t)(n + 1) * sizeof(KObj *));
    for (i = 0; i < n; i++) { const Node *v = ob->u.arr.v[i], *p = key(v, "p"), *r = key(v, "r"); const char *s = str(key(v, "set")), *nm = str(key(v, "n")); KObj *o; const KInfo *f = NULL; if ((*s ? *s : 'S') != set) continue; for (j = 0; j < S->ninfos; j++) if (!strcmp(S->infos[j].name, nm)) { f = &S->infos[j]; break; } if (!f) continue;
      o = &S->objs[S->nobjs++]; o->info = f; for (k = 0; k < 3; k++) { o->pos[k] = at(p, k, 0); o->lo[k] = f->lo[k]; o->hi[k] = f->hi[k]; } if (!strcmp(nm, "BRIDGE")) { o->lo[1] = -3985.2; o->hi[1] = -2461.5; }
      eulerView(at(r, 0, 0), at(r, 1, 0), at(r, 2, 0), o->rot); o->catchMm = CATCH(f); o->top = o->pos[1] + o->hi[1]; o->maxlen = dmax(H3(f->lo), H3(f->hi)); o->layer = (int)num(key(v, "layer"), 0); o->state = o->layer == 0 ? KO_MAP : KO_HIDDEN; o->hasPath = f->pathNo >= 0; }
    for (i = 0; i < S->nobjs; i++) if (S->objs[i].hasPath) pathStart(S, &S->objs[i]); }
  SET3(S->pos, mf[0], dmax(-mf[1], 5) + sd, mf[2]); S->yaw = mf[6]; CP9(S->R, ID9); SET3(S->gNorm, 0, 1, 0); { double r = sd / 200; S->volume = 4.0 / 3 * PI * r * r * r; } S->diam = diamFromVol(S->volume);
  S->dS.dur = 240; S->flipN = 14; S->ib.no = -1; CP9(S->ib.rot, ID9); S->rippleWait = 8; S->climbKeep = 1; S->keepMax = 4; S->noCull = op->noCull; S->noClimbKind[2] = 1; if (!op->stopperClimb) for (i = 0; i < S->nstop; i++) S->noClimbKind[(int)S->stop[i*2+1] & 255] = 1;
  free(mf); return S;
}
double ksim_add_ratio(const KSim *S) { return S->naddv ? interpRows(S->addv, S->naddv, S->diam) : 1; }
double ksim_mission(const KSim *S, const char *name, int i, double none) { const Node *q = key(key(S->json, "mis"), name); return q && q->type == N_ARR ? at(q, i, none) : num(q, none); }
void ksim_free(KSim *S) {
  int i; if (!S) return; freeGrid(S->G); freeGrid(S->hit); free(S->camhit); free(S->water); free(S->waterBB); free(S->tab); free(S->grav); free(S->addv); free(S->cam); free(S->stop); free(S->until); for (i = 0; i < S->nsplines; i++) free(S->spl[i]); free(S->spl); free(S->nspl);
  for (i = 0; i < S->ninfos; i++) { free(S->infos[i].ibi); free((void *)S->infos[i].frames); } free(S->infos); free(S->objs); free(S->attached); free(S->ibi); free(S->monos); free(S->ground.h); free(S->wall.h); free(S->ev); free_node(S->json); free(S);
}
