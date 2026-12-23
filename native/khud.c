#include "khud.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#define PI 3.14159265358979323846
void khud_open(KHud *U, KDraw *D, KFiles *f) {
#define T(k, n) U->k = kdraw_texture(D, f, "ui/GAMEDT2x/" n ".png")
  T(back, "GiSIZEB"); T(front, "GiSIZEF"); T(numW, "GiNUM_W"); T(numO, "GiNUM_O"); T(timer, "GiTIMER"); T(timerH, "GiTIMERH"); T(earth, "GiEARTH"); T(hand, "GiHAND"); T(ouji, "GiOUJI"); T(tired, "GiOUJI_NS"); T(head, "GiOUJI2"); T(tek, "GiEXTEKE"); T(tekJ, "GiEXTEKJ"); T(gal, "GiEXGAL1");
}
static void part(KDraw *D, unsigned t, double tw, double th, double sx, double sy, double sw, double sh, double x, double y, double w, double h, double a) { double s[4], d[4]; s[0] = sx / tw; s[1] = sy / th; s[2] = sw / tw; s[3] = sh / th; d[0] = x; d[1] = y; d[2] = w; d[3] = h; kdraw_quad(D, t, s, d, a); }
static double number(KDraw *D, unsigned t, const char *q, double x, double y, double h, int draw) {   /* digits from the sheet, spaced as in the original; c and m are smaller (game.js drawNum, A251). Returns the width */
  double k = h / 49, pen = 0; char last = 0; for (; *q; last = *q++) {
    if (*q == 'c' || *q == 'm') { int c = *q == 'c', w = c ? 12 : 20; pen += last == 'c' ? 5.5 : last == 'm' ? 4.5 : c ? 4 : 1.5; if (draw) part(D, t, 256, 256, c ? 168 : 196, 172, w, 16, x + pen * k, y + 33 * k, w * k, 16 * k, 1); pen += w; }
    else if (*q >= '0' && *q <= '9') { int d = *q - '0', a = d == 1 ? 20 : d == 5 ? 3 : 4, w = 40 - a; if (last == 'c' || last == 'm') pen += 1; if (draw) part(D, t, 256, 256, d % 5 * 44 + a, d < 5 ? 4 : 60, w, 49, x + (pen + a) * k, y, w * k, h, 1); pen += 44; } }
  return pen * k;
}
void khud_size(double cm, char *o, size_t n) { long t = (long)floor((double)((float)((float)cm * 10)) + 1e-6), m = t / 1000, c = t % 1000 / 10; int mm = (int)(t % 10); if (m) snprintf(o, n, "%ldm%02ldcm%dmm", m, c, mm); else if (c) snprintf(o, n, "%ldcm%dmm", c, mm); else snprintf(o, n, "%dmm", mm); }
/* ---- the extra stages: game.js tekHud, tekPopup, pacMap, galBanner ---- */
static const int ICON[6][4] = { {265,386,291,424},{301,390,340,420},{344,386,381,422},{385,388,425,421},{428,398,469,414},{471,392,511,421} };
static void dot(KDraw *D, double x, double y, double r, const double *c) { double p[24]; int i; for (i = 0; i < 12; i++) { p[i*2] = x + cos(i * PI / 6) * r; p[i*2+1] = y + sin(i * PI / 6) * r; } kdraw_shape(D, p, 12, c); }
static void bar(KDraw *D, double x, double y, double w, double h, const double *c) { double p[8]; p[0] = p[6] = x; p[1] = p[3] = y; p[2] = p[4] = x + w; p[5] = p[7] = y + h; kdraw_shape(D, p, 4, c); }
static void kumaHud(const KHud *U, KDraw *D, const KExtra *X, double W, double H, double gs) {
  static const int EN[7][4] = { {122,14,416,52},{51,77,481,120},{99,141,436,182},{29,205,484,245},{36,265,479,306},{66,332,463,375},{23,386,246,441} }, JA[7][4] = { {34,9,477,54},{126,69,402,125},{65,133,437,185},{104,198,384,250},{34,261,485,310},{120,325,392,380},{15,386,245,446} }, COMBO[2][4] = { {11,459,247,505},{262,459,493,505} }, NEED[6] = { 8, 8, 8, 10, 10, 10 };
  double rh = fmax(16, gs * 0.17); int k; char s[8]; for (k = 0; k < 6; k++) { const int *q = ICON[k]; double x = 10 + k / 3 * rh * 3.3, y = gs * 0.9 + 26 + k % 3 * rh * 1.05, sc = rh * 0.9 / 40, w = (q[2] - q[0]) * sc, h = (q[3] - q[1]) * sc; part(D, U->tek, 512, 512, q[0], q[1], q[2] - q[0], q[3] - q[1], x + (rh * 0.9 - w) / 2, y + (rh * 0.9 - h) / 2, w, h, 1); snprintf(s, sizeof s, "%02d", X->tek[k] > 99 ? 99 : X->tek[k]); number(D, X->tek[k] >= NEED[k] ? U->numO : U->numW, s, x + rh * 1.1, y, rh * 0.9, 1); }
  if (X->st == 3) { const int (*N)[4] = U->ja ? JA : EN; unsigned t = U->ja ? U->tekJ : U->tek; int n = X->ntech ? X->ntech : 1, tot = n + (X->bonus >= 2), shown = X->i + 1 < tot ? X->i + 1 : tot; double lh = fmin(H * 0.13, 60), sc = lh / 52, y0 = H * 0.5 - (tot - 1) * lh * 0.5, prog = 1 - fmax(X->p, 0) / 15.0; if (prog < 0) prog = 0;
    for (k = 0; k < shown; k++) { const int *r = k < n ? N[X->ntech ? X->techs[k] : 6] : COMBO[X->bonus - 2], *ic = k < n && X->ntech ? ICON[X->techs[k]] : NULL; int now = k == shown - 1 && X->i < tot; double pop = now ? 1 + 0.5 * (1 - prog) : 1, a = now ? fmin(1, 0.4 + prog) : 1, z = sc * pop, w = (r[2] - r[0]) * z, h = (r[3] - r[1]) * z, iw = ic ? (ic[2] - ic[0]) * z : 0, x = W / 2 - (w + (ic ? iw + 10 * pop : 0)) / 2, y = y0 + k * lh; if (ic) { double ih = (ic[3] - ic[1]) * z; part(D, t, 512, 512, ic[0], ic[1], ic[2] - ic[0], ic[3] - ic[1], x, y - ih / 2, iw, ih, a); x += iw + 10 * pop; } part(D, t, 512, 512, r[0], r[1], r[2] - r[0], r[3] - r[1], x, y - h / 2, w, h, a); } }
}
static void pacMap(KDraw *D, const KPlay *P, double W, double gs) {
  static const double BACK[4] = { 0, 0, 0, 0.6 }, LINE[4] = { 0.227, 0.627, 1, 0.8 }, DOT[4] = { 1, 0.847, 0.565, 0.8 }, PAC[4] = { 1, 0.91, 0, 0.8 }, G[6][4] = { {1,0.188,0.188,0.8},{0.25,0.69,1,0.8},{1,0.604,0.188,0.8},{1,0.5,0.753,0.8},{0.314,0.376,1,0.8},{1,1,1,0.8} };
  const KExtra *X = P->x; const Maze *M = &X->maze; double sz = fmin(150, W * 0.3), k = (sz - 12) / 300, x0 = 16, y0 = gs * 0.9 + 58; int i; bar(D, x0 - 6, y0 - 6, sz, sz, BACK);
  for (i = 0; i < M->nedges; i++) { const double *a = M->nodes + M->edges[i*2] * 2, *b = M->nodes + M->edges[i*2+1] * 2; double ax = x0 + (a[0] + 150) * k, ay = y0 + (150 + a[1]) * k, bx = x0 + (b[0] + 150) * k, by = y0 + (150 + b[1]) * k; bar(D, fmin(ax, bx) - 0.7, fmin(ay, by) - 0.7, fabs(ax - bx) + 1.4, fabs(ay - by) + 1.4, LINE); }
  for (i = 0; i < P->S->nobjs; i++) { const KObj *o = &P->S->objs[i]; int big = !strcmp(o->info->name, "PCOCKIE"); double q = big ? 4 : 2; if (o->state == KO_MAP && !o->stopLand && (big || !strcmp(o->info->name, "COCKIE"))) bar(D, x0 + (o->pos[0] + 150) * k - 1, y0 + (150 - o->pos[2]) * k - 1, q, q, DOT); }
  for (i = 0; i < 4; i++) { const KObj *o = &P->S->objs[i]; int st = X->pac.ghosts[i].st; dot(D, x0 + (o->pos[0] + 150) * k, y0 + (150 - o->pos[2]) * k, 3.5, G[st == 1 ? 4 : st == 2 ? 5 : i]); } dot(D, x0 + (P->S->pos[0] + 150) * k, y0 + (150 - P->S->pos[2]) * k, 4.5, PAC);
}
static void galHud(const KHud *U, KDraw *D, const KPlay *P, double W, double H) { static const int ROW[3] = { 34, 106, 175 }; const KExtra *X = P->x; double age = (P->S->frame - X->bannerAt) / 30.0, w = fmin(W * 0.5, 300), h = w * 37 / 270; if (X->banner < 1 || X->banner > 3 || age < 0 || age > 2.5) return; part(D, U->gal, 512, 256, 118, ROW[X->banner-1], 270, 37, (W - w) / 2, H * 0.38, w, h, age < 0.3 ? age / 0.3 : age > 2 ? (2.5 - age) / 0.5 : 1); }
void khud_draw(const KHud *U, KDraw *D, const KPlay *P, int pw, int ph, double density) {
  static const double DARK[4] = { 0, 0, 0, 0.4 }, GOLD[4] = { 1, 0.824, 0.29, 1 }, GREY[4] = { 0.533, 0.533, 0.533, 1 }; const KSim *S = P->S; double cw = pw / density, ch = ph / density, us = fmax(1, fmin(2.4, fmin(cw, ch) / 700)), W = cw / us, H = ch / us, gs = fmax(120, fmin(190, fmin(W, H) * 0.3)); char s[40];
  kdraw_2d(D, W, H);
  { double prog = P->mode == KM_EXACT ? 0 : fmin(1.5, (S->diam - S->startDiam) / fmax(S->goal - S->startDiam, 1e-6)), g = gs * (0.3 + 0.7 * prog), pul = 0.05 * sin(PI / 4 * (S->frame / 3 + 1)), b = g * (1 + pul), f = g * (1 - pul); part(D, U->back, 1, 1, 0, 0, 1, 1, 0, 0, b, b, 0.78); part(D, U->front, 1, 1, 0, 0, 1, 1, 0, 0, f, f, 0.78); }
  if (P->mode != KM_EXACT) { if (P->x && P->x->kind == KX_PAC) snprintf(s, sizeof s, "%d", kextra_left(P)); else khud_size(S->diam, s, sizeof s); number(D, U->numW, s, 10, gs * 0.64, gs * 0.26, 1); }
  if (P->x) { if (P->x->kind == KX_KUMA) kumaHud(U, D, P->x, W, H, gs); else if (P->x->kind == KX_PAC) pacMap(D, P, W, gs); else galHud(U, D, P, W, H); }
  { double ts = fmax(64, fmin(96, fmin(W, H) * 0.16)), tx = W - ts - 12, ty = 12;
    if (P->mode == KM_STORY || P->mode == KM_TIME || (P->x && P->x->kind != KX_GALAGA)) { double el = P->x ? kextra_time(P) : S->frame / 30.0, left = fmax(0, P->timeLimit - el), a, nh = ts * 0.46; int last = left <= 60, n; part(D, last ? U->timerH : U->timer, 1, 1, 0, 0, 1, 1, tx, ty, ts, ts, 1);
      a = (P->backClock ? fmod(el, 60) / 60 : last ? (60 - left) / 60 : fmin(1, el / fmax(1, P->timeLimit - 60)) * (295.2 / 360)) * 2 * PI; { static const double HS[4] = { 0, 0, 24 / 128.0, 76 / 128.0 }; double k = ts / 128; kdraw_quad_turn(D, U->hand, HS, tx + ts / 2, ty + ts / 2, 24 * k, 76 * k, 12 * k, 63 * k, a); }
      n = last ? (int)ceil(left) : (int)ceil(left / 60) - (P->backClock ? 1 : 0); snprintf(s, sizeof s, "%02d", n > 99 ? 99 : n); number(D, last ? U->numO : U->numW, s, tx - number(D, 0, s, 0, 0, nh, 0) - 8, ty + ts * 0.08, nh, 1); }
    if (S->dashCool > 0 || S->dashT > 0) { double f = S->dashCool > 0 ? 1 - S->dashCool / 240.0 : 1 - S->dashT / 240.0, y = ty + ts + 4, r[8], v[8]; int i; for (i = 0; i < 4; i++) { r[i*2] = tx + (i == 1 || i == 2) * ts; v[i*2] = tx + (i == 1 || i == 2) * ts * f; r[i*2+1] = v[i*2+1] = y + (i > 1) * 5; } kdraw_shape(D, r, 4, DARK); kdraw_shape(D, v, 4, S->dashCool > 0 ? GREY : GOLD); } }
  { static const int OX[3][4] = { { 24, 146, 268, 390 }, { 20, 144, 267, 386 }, { 22, 143, 265, 382 } }, OY[3] = { 12, 174, 335 }, IDLE[4] = { 4, 5, 6, 5 }; double es = fmax(120, fmin(260, H * 0.3)), h = es * 0.66, w = h * 96 / 152, x = W - w - es * 0.04, y = H - h - es * 0.02, k = w / 96; int fr = S->dash ? S->frame >> 2 & 1 ? 7 : 11 : S->speed > 0.05 ? S->frame >> 2 & 3 : IDLE[S->frame >> 3 & 3], r = fr >> 2, c = fr & 3;
    part(D, U->earth, 256, 256, 32, 26, 126, 132, W - es * 126 / 132, H - es, es * 126 / 132, es, 1); part(D, S->dashCool > 0 && U->tired ? U->tired : U->ouji, 512, 512, OX[r][c], OY[r], 96, 152, x, y, w, h, 1);
    if (S->hitWater) { if (c < 3 || r == 0) part(D, U->head, 512, 512, 2 + 72 * c, 2 + 72 * r, 70, 70, x + 3 * k, y - k, 70 * k, 70 * k, 1); else part(D, U->head, 512, 512, r == 1 ? 2 : 74, r == 1 ? 232 : 233, 70, r == 1 ? 56 : 55, x + 5 * k, y + 21 * k, 70 * k, (r == 1 ? 56 : 55) * k, 1); } }
}
