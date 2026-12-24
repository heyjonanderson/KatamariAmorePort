#include "kfx.h"
#include "kextra.h"
#include <math.h>
#include <string.h>
static double rnd(KFx *F) { F->rnd = F->rnd * 1103515245u + 12345u; return (F->rnd >> 8 & 0xffffff) / 16777216.0; }
void kfx_open(KFx *F, KDraw *D, KFiles *f) { memset(F, 0, sizeof *F); F->rnd = 1; F->bang = -1; F->dust = kdraw_texture(D, f, "ui/GAMEDT2x/GiFx03.png"); F->circle = kdraw_texture(D, f, "ui/GAMEDT2x/GiFx02.png"); }
void kfx_clear(KFx *F) { F->n = F->air = F->nring = F->thud = F->echoN = F->echoNew = 0; F->bang = -1; }
static void puff(KFx *F, double x, double y, double z, double vx, double vy, double vz, double s, double life) { KPuff *q; if (F->n >= 90) return; q = &F->puff[F->n++]; q->p[0] = x; q->p[1] = y; q->p[2] = z; q->v[0] = vx; q->v[1] = vy; q->v[2] = vz; q->s = s; q->age = 0; q->life = life; }
void kfx_step(KFx *F, const KPlay *P) {
  const KSim *S = P->S; double R = S->diam / 2, sp = S->speed, vmax, k, dx, dz, side; KTab t; int i, n; F->thud = 0; if (P->camStepped) { F->echoN = 30; F->echoNew = 1; } else if (F->echoN > 0) F->echoN--; if (P->over || S->won || P->lost) return;
  for (i = 0; i < S->nev; i++) if (S->ev[i].type == KE_CRUMBLE) F->bang = 0; else if (S->ev[i].type == KE_PICKUP && F->nring < 6) F->ring[F->nring++] = 0;
  if (S->cw.on) { F->air = 0; return; } if (!S->grounded) { F->air++; return; }
  if (F->air > 6) { n = (int)fmin(14, 4 + F->air / 3.0); for (i = 0; i < n; i++) { double a = rnd(F) * 6.283; puff(F, S->pos[0] + cos(a) * R * 0.8, S->pos[1] - R * 0.9, S->pos[2] + sin(a) * R * 0.8, cos(a) * R * 1.2, R * 0.5 + rnd(F) * R * 0.4, sin(a) * R * 1.2, R * (0.35 + rnd(F) * 0.25), 0.5 + rnd(F) * 0.3); } F->thud = 1; } F->air = 0;
  ksim_table(S, &t); vmax = t.speed; if (sp < vmax * 0.5 || sp <= 0) return; k = fmin(1, (sp / vmax - 0.5) / 1.2) * (S->dash ? 1.6 : 0.8); if (rnd(F) > k) return;
  dx = S->v[0] / sp; dz = S->v[1] / sp; side = (rnd(F) - 0.5) * R; puff(F, S->pos[0] - dx * R * 0.7 - dz * side, S->pos[1] - R * 0.95, S->pos[2] - dz * R * 0.7 + dx * side, -dx * sp * 8 + (rnd(F) - 0.5) * R, R * 0.35, -dz * sp * 8 + (rnd(F) - 0.5) * R, R * (0.25 + rnd(F) * 0.2), 0.45 + rnd(F) * 0.3);
}
void kfx_draw(KFx *F, KDraw *D, const KPlay *P, int w, int h, double dt) {
  static const double ALL[4] = { 0, 0, 1, 1 }; double R = P->S->diam / 2, a[3], b[3], c[3], d[4], close; int i, k, ball;
  if (F->echoNew) { kdraw_forget(D, F->echo); F->echo = kdraw_grab(D, 0, 0, w, h); F->echoNew = 0; }   /* the camera steps out: four fading copies of the last picture grow over the new one for a second (echoDraw in game.js, A108) */
  if (F->echoN > 0 && F->echo) { static const double UP[4] = { 0, 1, 1, -1 }; double t = (30 - F->echoN) / 30.0; kdraw_2d(D, w, h); for (i = 4; i >= 1; i--) { double k2 = fmax(1 + 2 * t - i / 10.0, 1); d[0] = w / 2.0 - w * k2 / 2; d[1] = h / 2.0 - h * k2 / 2; d[2] = w * k2; d[3] = h * k2; kdraw_quad(D, F->echo, UP, d, 0.25 * (1 - t)); } }
  if (!F->n && !F->nring && F->bang < 0) return; ball = kdraw_project(D, P->S->pos, c); kdraw_2d(D, w, h);
  for (i = F->n - 1; i >= 0; i--) { KPuff *q = &F->puff[i]; double f, m, sz, up[3]; q->age += dt; if (q->age >= q->life) { *q = F->puff[--F->n]; continue; } q->v[1] -= 0.5 * dt * R * 4; for (k = 0; k < 3; k++) q->p[k] += q->v[k] * dt; m = pow(0.96, dt * 60); q->v[0] *= m; q->v[2] *= m;
    f = q->age / q->life; memcpy(up, q->p, sizeof up); up[1] += q->s * (1 + f); if (!kdraw_project(D, q->p, a) || !kdraw_project(D, up, b)) continue; sz = fabs(b[1] - a[1]) * h * 1.3; close = ball ? fmin(1, (a[2] / c[2] - 0.4) / 0.3) : 1; if (sz < 1 || close <= 0) continue; d[0] = a[0] * w - sz / 2; d[1] = a[1] * h - sz / 2; d[2] = d[3] = sz; kdraw_quad(D, F->dust, ALL, d, 0.55 * (1 - f) * fmin(1, f * 8) * close); }
  if (F->nring && kdraw_project(D, P->S->pos, c)) { double r = R / c[2] * 0.5 / tan(0.45); kdraw_add(D, 1); for (i = F->nring - 1; i >= 0; i--) { double p, sz; F->ring[i] += dt; p = F->ring[i] / 0.42; if (p >= 1) { F->ring[i] = F->ring[--F->nring]; continue; } sz = h * r * 2 * (1.05 + 0.9 * p); d[0] = c[0] * w - sz / 2; d[1] = c[1] * h - sz / 2; d[2] = d[3] = sz; kdraw_quad(D, F->circle, ALL, d, 0.75 * (1 - p)); } kdraw_add(D, 0); }
  if (F->bang >= 0) { double t = F->bang * 1000, pop = t < 140 ? 1 + 0.4 * sin(t / 140 * 3.14159265) : 1, r, hh = h * 0.14 * pop; F->bang = t < 900 ? F->bang + dt : -1; if (t < 900 && F->crash && kdraw_project(D, P->S->pos, c)) { r = R / c[2] * 0.5 / tan(0.45); d[2] = d[3] = hh; d[0] = c[0] * w - hh / 2; d[1] = (c[1] - r) * h - hh * 1.05 + sin(t / 90) * h * 0.006; kdraw_quad(D, F->crash, ALL, d, t > 650 ? 1 - (t - 650) / 250 : 1); } }   /* game.js drawBang */
}
