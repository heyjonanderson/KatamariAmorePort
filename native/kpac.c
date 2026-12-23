/* pacman.js in C. Written by the local model, checked against the JavaScript over 46,602 commands (llm/native/mkgame.js) */
#include "kpac.h"
#include <math.h>
#define FPS 30
#define PI 3.14159265358979323846
#define BONUS0 200.0
#define BONUS_MAX 6400.0
#define FRIGHT_V KPAC_FRIGHT
#define HIT_DIST KPAC_HIT_DIST

static double rng(Pac *P) {
  P->seed = (uint32_t)(P->seed + 0x6D2B79F5u);
  uint32_t t = P->seed;
  t = (uint32_t)((t ^ (t >> 15)) * (t | 1u));
  t = t ^ (t + (uint32_t)((t ^ (t >> 7)) * (t | 61u)));
  return (double)(t ^ (t >> 14)) / 4294967296.0;
}

void kpac_create(Pac *P, Maze *m, unsigned seed) {
  P->seed = seed ? seed : 1u;
  P->maze = m;
  P->fright = 0.0; P->stun = 0.0; P->bonus = BONUS0;
  P->score = 0.0; P->mscore = 0.0; P->cookies = 0.0;
  for (int i = 0; i < 4; i++) {
    P->ghosts[i].st = 0.0;
    P->ghosts[i].edge = 0x57;
    P->ghosts[i].dir = 1;
    P->ghosts[i].prog = i * 0.33;
    P->pel[i] = 0;
  }
  P->blinkOff = 0;
}

static double nodeX(const Maze *m, int n) { return m->nodes[2 * n]; }
static double nodeZ(const Maze *m, int n) { return m->nodes[2 * n + 1]; }

static double edgeLen(const Maze *m, int e) {
  int a = m->edges[2 * e], b = m->edges[2 * e + 1];
  double dx = fabs(trunc(nodeX(m, b) - nodeX(m, a)));
  double dz = fabs(trunc(nodeZ(m, b) - nodeZ(m, a)));
  return dx + dz;
}

static int endNode(const Maze *m, const Ghost *g) {
  return g->dir ? m->edges[2 * g->edge + 1] : m->edges[2 * g->edge];
}

static void lerp(const Maze *m, const Ghost *g, double p, double *ox, double *oz) {
  int e = g->edge;
  int a = g->dir ? m->edges[2 * e] : m->edges[2 * e + 1];
  int b = g->dir ? m->edges[2 * e + 1] : m->edges[2 * e];
  *ox = nodeX(m, a) + (nodeX(m, b) - nodeX(m, a)) * p;
  *oz = nodeZ(m, a) + (nodeZ(m, b) - nodeZ(m, a)) * p;
}

static double angle(const Maze *m, const Ghost *g) {
  int e = g->edge;
  double dx = fabs(trunc(nodeX(m, m->edges[2 * e + 1]) - nodeX(m, m->edges[2 * e])));
  double dz = fabs(trunc(nodeZ(m, m->edges[2 * e + 1]) - nodeZ(m, m->edges[2 * e])));
  double t0, t1;
  if (dz < dx) { t0 = PI / 2.0; t1 = 3.0 * PI / 2.0; }
  else { t0 = PI; t1 = 0.0; }
  return g->dir ? t1 : t0;
}

void kpac_pose(const Maze *m, const Ghost *g, double *ox, double *oz, double *oang, double *oface) {
  double qx, qz;
  lerp(m, g, g->prog, &qx, &qz);
  double a = angle(m, g);
  *ox = qx; *oz = qz; *oang = a;
  *oface = (a == 0.0 || a == PI) ? a + PI : a;
}

static void walkNext(Pac *P, Ghost *g) {
  Maze *m = P->maze;
  int node = endNode(m, g);
  int c[4]; int nc = 0;
  for (int k = 0; k < m->nedges; k++) {
    if (k != g->edge && (m->edges[2 * k] == node || m->edges[2 * k + 1] == node) && nc < 4) c[nc++] = k;
  }
  if (nc > 0) g->edge = c[(int)floor(rng(P) * (double)nc)];
  g->dir = (node == m->edges[2 * g->edge]) ? 1 : 0;
}

static int findEdge(const Maze *m, int node, int mode) {
  for (int k = 0; k < m->nedges; k++) {
    int a = m->edges[2 * k], b = m->edges[2 * k + 1];
    int skip;
    if (mode == 2) skip = (b != node);
    else if (mode == 3) skip = (a != node);
    else if (mode == 1) skip = (a != node);
    else skip = (b != node);
    if (skip) continue;
    double d = (mode >= 2) ? (nodeX(m, a) - nodeX(m, b)) : (nodeZ(m, a) - nodeZ(m, b));
    if (fabs(trunc(d)) >= 1.0) return k;
  }
  return -1;
}

static int eyesNext(Pac *P, Ghost *g, double x, double z) {
  Maze *m = P->maze;
  int n = endNode(m, g);
  if (n == 0x40 || n == 0x41) return 0;
  if (n == 0x42) { g->edge = 0x56; g->dir = 1; return 1; }
  if (n == 0x43) { g->edge = 0x57; g->dir = 0; return 1; }
  switch (n) {
    case 8: g->edge = 0x13; g->dir = 1; return 1;
    case 9: g->edge = 0xc; g->dir = 0; return 1;
    case 10: g->edge = 0xe; g->dir = 1; return 1;
    case 0xb: g->edge = 0x14; g->dir = 1; return 1;
    case 0x16: case 0x1a: g->edge = findEdge(m, n, 3); g->dir = 1; return 1;
    case 0x17: g->edge = 0x54; g->dir = 1; return 1;
    case 0x18: g->edge = 0x55; g->dir = 1; return 1;
    case 0x19: case 0x1d: g->edge = findEdge(m, n, 2); g->dir = 0; return 1;
    default: break;
  }
  g->edge = -1;
  int k = -1;
  if (fabs(trunc(z + 39.60052490234375)) >= 1.0) k = findEdge(m, n, (z < -39.60052490234375) ? 1 : 0);
  if (k < 0) { k = findEdge(m, n, (x < 0.0) ? 3 : 2); if (k < 0) k = findEdge(m, n, (x < 0.0) ? 2 : 3); }
  if (k < 0) { g->edge = 0x57; g->dir = 1; return 0; }
  g->edge = k;
  g->dir = (n == m->edges[2 * k]) ? 1 : 0;
  return 1;
}

int kpac_step(Pac *P, Ghost *g) {
  Maze *m = P->maze;
  double L = edgeLen(m, g->edge);
  double base = 0.1 / L;
  int ev = 0;
  double add;
  if (g->st == 0.0) add = base * 8.0;
  else if (g->st == 1.0) add = base * 8.0 * (2.0 / 3.0);
  else add = base * 20.0;
  g->prog += add;
  if (g->prog >= 1.0) {
    if (g->st != 2.0) {
      walkNext(P, g);
    } else {
      double qx, qz;
      lerp(m, g, g->prog, &qx, &qz);
      if (!eyesNext(P, g, qx, qz)) { g->st = 0.0; g->edge = 0x57; g->dir = 1; ev = 1; }
    }
    g->prog = 0.0;
  }
  return ev;
}

static double hypot3(double x, double y, double z) {
  if (isnan(x) || isnan(y) || isnan(z)) return NAN;
  double ax = fabs(x), ay = fabs(y), az = fabs(z);
  double mx = ax; if (ay > mx) mx = ay; if (az > mx) mx = az;
  if (isinf(mx)) return INFINITY;
  if (mx == 0.0) return 0.0;
  if (mx > 1e154) {
    ax /= mx; ay /= mx; az /= mx;
    double s = ax * ax + ay * ay + az * az;
    return mx * sqrt(s);
  }
  return sqrt(ax * ax + ay * ay + az * az);
}

int kpac_touch(Pac *P, int i, const double *ball, const double *gp) {
  Ghost *g = &P->ghosts[i];
  if (g->st != 0.0) return 0;
  double d = hypot3(ball[0] - gp[0], ball[1] - gp[1], ball[2] - gp[2]);
  if (d >= HIT_DIST) return 0;
  g->dir = g->dir ? 0 : 1;
  g->prog = 1.0 - g->prog;
  return 1;
}

void kpac_shown(Pac *P, int *v) {
  int flash = (P->fright <= 5.0 * FPS);
  for (int i = 0; i < 4; i++) {
    double st = P->ghosts[i].st;
    v[i] = (st == 0.0);
    v[4 + i] = (!flash && st == 1.0);
    v[8 + i] = (flash && st == 1.0);
    v[12 + i] = (st == 2.0);
  }
}

double kpac_eat(Pac *P) {
  double b = P->bonus;
  P->mscore += b;
  double d = b * 2.0;
  if (isnan(d) || d < BONUS_MAX) P->bonus = d; else P->bonus = BONUS_MAX;
  return b;
}

void kpac_power(Pac *P) {
  P->fright = FRIGHT_V;
  for (int i = 0; i < 4; i++) P->ghosts[i].st = 1.0;
}

int kpac_tick(Pac *P) {
  if (P->fright > 0.0) {
    P->fright -= 1.0;
    if (P->fright == 0.0) {
      P->bonus = BONUS0;
      for (int i = 0; i < 4; i++) P->ghosts[i].st = 0.0;
      return 1;
    }
  }
  return 0;
}

int kpac_drop(int n) { return (int)(n * 0.2); }
