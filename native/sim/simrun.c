/* Replays inputs through ksim.c for check_sim.js: simrun PLAY.json SET STARTDIAM NOTARGET SWITCHES < inputs > records (doubles, one record a frame) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "ksim.h"
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
static uint64_t H; static void mix(const void *p, size_t n) { const unsigned char *b = p; while (n--) { H ^= *b++; H *= 0x100000001b3ull; } }
static void d(double v) { if (v == 0) v = 0; mix(&v, 8); }
int main(int c, char **a) {
#ifdef _WIN32
  _setmode(_fileno(stdout), _O_BINARY);   /* the records are not text */
#endif
  FILE *f = fopen(a[1], "rb"); long n; char *b; KSim *S; KOpts o; int m, sw; double q[4], P; KInput in; if (c < 6 || !f) return 1;
  fseek(f, 0, SEEK_END); n = ftell(f); rewind(f); b = malloc((size_t)n + 1); if (fread(b, 1, (size_t)n, f) != (size_t)n) return 1; b[n] = 0; fclose(f);
  memset(&o, 0, sizeof o); o.set = a[2][0]; o.startDiam = atof(a[3]); o.noTarget = atoi(a[4]); S = ksim_create(b, (size_t)n, &o); free(b); if (!S) return 1; sw = atoi(a[5]);
  S->gatePass = sw & 1; S->dashInf = sw >> 1 & 1; S->climbLock = sw >> 2 & 1; S->noCrumble = sw >> 3 & 1; S->dashRefill = sw >> 4 & 1; if (sw >> 5 & 1) S->convMul = 4; S->climbFast = sw >> 6 & 1; S->soft = sw >> 7 & 1;
  memset(&in, 0, sizeof in);
  while (scanf("%d %lf %lf %lf %lf %d %d %d %lf", &m, q, q + 1, q + 2, q + 3, &in.tap, &in.dash, &in.flip, &P) == 9) {
    double r[36]; int i, k = 0, j; in.hasFwd = m == 1; in.hasStick = m == 2; in.hasSticks = m == 3; in.hasPad = m == 4; in.hasP = m == 0 && P >= 0; in.P = P; in.L = in.fwd = in.sx = in.pad[0] = in.sticks[0][0] = q[0]; in.R = in.turn = in.sz = in.pad[1] = in.sticks[0][1] = q[1]; in.sticks[1][0] = q[2]; in.sticks[1][1] = q[3];
    ksim_step(S, &in); H = 0xcbf29ce484222325ull;
    for (i = 0; i < S->nobjs; i++) { const KObj *p = &S->objs[i]; d(p->state); for (j = 0; j < 3; j++) d(p->pos[j]); if (p->state == KO_BALL) for (j = 0; j < 3; j++) d(p->lpos[j]); if (p->state == KO_FLY || p->state == KO_MAP) for (j = 0; j < 9; j++) d(p->rot[j]); }
    for (i = 0; i < 3; i++) r[k++] = S->pos[i]; for (i = 0; i < 9; i++) r[k++] = S->R[i]; r[k++] = S->v[0]; r[k++] = S->v[1]; r[k++] = S->vy; r[k++] = S->dy; r[k++] = S->yaw; r[k++] = S->diam; r[k++] = S->volume; r[k++] = S->nattached; r[k++] = S->picked; r[k++] = S->grounded; r[k++] = S->cw.on; r[k++] = S->ib.st; r[k++] = S->crumbled; r[k++] = S->layer; r[k++] = S->won; r[k++] = S->dashT; r[k++] = S->nripples; r[k++] = S->ground.n * 100 + S->wall.n; r[k++] = S->nev; r[k++] = (double)(H & 0xffffffffffffull);
    { static int cur = -1; double o3[3], d3[3], t = -1; if (cur < 0) cur = ksim_cam_row(S); cur = ksim_cam_next(S, cur); r[k++] = ksim_cam_row(S); r[k++] = cur;
      for (i = 0; i < 3; i++) o3[i] = S->pos[i]; o3[1] += S->diam; d3[0] = -S->R[0]; d3[1] = 0.25; d3[2] = -S->R[2]; if (S->frame % 10 || !ksim_ray(S, o3, d3, S->diam * 40, S->frame % 20 == 0, &t)) t = -1; r[k++] = t; if (S->frame % 10 || !ksim_hit_floor(S, o3[0], o3[2], o3[1], &t)) t = -1; r[k++] = t; }
    fwrite(r, 8, 36, stdout);
  }
  ksim_free(S); return 0;
}
