#include "khud.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#define PI 3.14159265358979323846
void khud_open(KHud *U, KDraw *D, KFiles *f) {
#define T(k, n) U->k = kdraw_texture(D, f, "ui/GAMEDT2x/" n ".png")
  T(back, "GiSIZEB"); T(front, "GiSIZEF"); T(numW, "GiNUM_W"); T(numO, "GiNUM_O"); T(timer, "GiTIMER"); T(timerH, "GiTIMERH"); T(earth, "GiEARTH"); T(ouji, "GiOUJI"); T(tired, "GiOUJI_NS"); T(head, "GiOUJI2");
}
static void part(KDraw *D, unsigned t, double tw, double th, double sx, double sy, double sw, double sh, double x, double y, double w, double h, double a) { double s[4], d[4]; s[0] = sx / tw; s[1] = sy / th; s[2] = sw / tw; s[3] = sh / th; d[0] = x; d[1] = y; d[2] = w; d[3] = h; kdraw_quad(D, t, s, d, a); }
static double number(KDraw *D, unsigned t, const char *q, double x, double y, double h, int draw) {   /* digits from the sheet; c and m are smaller. Returns the width */
  double x0 = x, sc = h / 56; for (; *q; q++) { int cm = *q == 'c' || *q == 'm', d = *q - '0'; double gx = cm ? *q == 'c' ? 160 : 192 : (d % 5) * 44 + 4, gy = cm ? 152 : d < 5 ? 0 : 56, gw = cm ? 32 : 36, gh = cm ? 40 : 56, w = cm ? 32 * sc * 0.9 : 44 * sc * 0.62, dh = cm ? 40 * sc * 0.9 : h; if (draw) part(D, t, 256, 256, gx, gy, gw, gh, x, y + h - dh, w, dh, 1); x += w + h * 0.03; } return x - x0;
}
static void sizeText(double cm, char *o, size_t n) { long t = (long)floor((double)((float)((float)cm * 10)) + 1e-6), m = t / 1000, c = t % 1000 / 10; int mm = (int)(t % 10); if (m) snprintf(o, n, "%ldm%02ldcm%dmm", m, c, mm); else if (c) snprintf(o, n, "%ldcm%dmm", c, mm); else snprintf(o, n, "%dmm", mm); }
void khud_draw(const KHud *U, KDraw *D, const KPlay *P, int pw, int ph, double density) {
  static const double WHITE[4] = { 1, 1, 1, 1 }, DARK[4] = { 0, 0, 0, 0.4 }, GOLD[4] = { 1, 0.824, 0.29, 1 }, GREY[4] = { 0.533, 0.533, 0.533, 1 }; const KSim *S = P->S; double cw = pw / density, ch = ph / density, us = fmax(1, fmin(2.4, fmin(cw, ch) / 700)), W = cw / us, H = ch / us, gs = fmax(120, fmin(190, fmin(W, H) * 0.3)); char s[40];
  kdraw_2d(D, W, H);
  { double prog = P->mode == KM_EXACT ? 0 : fmin(1.5, (S->diam - S->startDiam) / fmax(S->goal - S->startDiam, 1e-6)), g = gs * (0.3 + 0.7 * prog), pul = 0.05 * sin(PI / 4 * (S->frame / 3 + 1)), b = g * (1 + pul), f = g * (1 - pul); part(D, U->back, 1, 1, 0, 0, 1, 1, 0, 0, b, b, 0.78); part(D, U->front, 1, 1, 0, 0, 1, 1, 0, 0, f, f, 0.78); }
  if (P->mode != KM_EXACT) { sizeText(S->diam, s, sizeof s); number(D, U->numW, s, 10, gs * 0.64, gs * 0.26, 1); }
  { double ts = fmax(64, fmin(96, fmin(W, H) * 0.16)), tx = W - ts - 12, ty = 12;
    if (P->mode == KM_STORY || P->mode == KM_TIME) { double el = S->frame / 30.0, left = fmax(0, P->timeLimit - el), a, len = ts * 0.4, cx = tx + ts / 2, cy = ty + ts / 2, bw = ts * 0.045, q[6], c[32], nh = ts * 0.46, sx, sy; int last = left <= 60, n, i; part(D, last ? U->timerH : U->timer, 1, 1, 0, 0, 1, 1, tx, ty, ts, ts, 1);
      a = (P->backClock ? fmod(el, 60) / 60 : last ? (60 - left) / 60 : fmin(1, el / fmax(1, P->timeLimit - 60)) * (295.2 / 360)) * 2 * PI; sx = sin(a); sy = -cos(a); q[0] = cx + sx * len; q[1] = cy + sy * len; q[2] = cx - sy * bw; q[3] = cy + sx * bw; q[4] = cx + sy * bw; q[5] = cy - sx * bw; kdraw_shape(D, q, 3, WHITE); for (i = 0; i < 16; i++) { c[i*2] = cx + cos(i * PI / 8) * ts * 0.06; c[i*2+1] = cy + sin(i * PI / 8) * ts * 0.06; } kdraw_shape(D, c, 16, WHITE);
      n = last ? (int)ceil(left) : (int)ceil(left / 60) - (P->backClock ? 1 : 0); snprintf(s, sizeof s, "%02d", n > 99 ? 99 : n); number(D, last ? U->numO : U->numW, s, tx - number(D, 0, s, 0, 0, nh, 0) - 8, ty + ts * 0.08, nh, 1); }
    if (S->dashCool > 0 || S->dashT > 0) { double f = S->dashCool > 0 ? 1 - S->dashCool / 240.0 : 1 - S->dashT / 240.0, y = ty + ts + 4, r[8], v[8]; int i; for (i = 0; i < 4; i++) { r[i*2] = tx + (i == 1 || i == 2) * ts; v[i*2] = tx + (i == 1 || i == 2) * ts * f; r[i*2+1] = v[i*2+1] = y + (i > 1) * 5; } kdraw_shape(D, r, 4, DARK); kdraw_shape(D, v, 4, S->dashCool > 0 ? GREY : GOLD); } }
  { static const int OX[3][4] = { { 24, 146, 268, 390 }, { 20, 144, 267, 386 }, { 22, 143, 265, 382 } }, OY[3] = { 12, 174, 335 }, IDLE[4] = { 4, 5, 6, 5 }; double es = fmax(120, fmin(260, H * 0.3)), h = es * 0.66, w = h * 96 / 152, x = W - w - es * 0.04, y = H - h - es * 0.02, k = w / 96; int fr = S->dash ? S->frame >> 2 & 1 ? 7 : 11 : S->speed > 0.05 ? S->frame >> 2 & 3 : IDLE[S->frame >> 3 & 3], r = fr >> 2, c = fr & 3;
    part(D, U->earth, 256, 256, 32, 26, 126, 132, W - es * 126 / 132, H - es, es * 126 / 132, es, 1); part(D, S->dashCool > 0 && U->tired ? U->tired : U->ouji, 512, 512, OX[r][c], OY[r], 96, 152, x, y, w, h, 1);
    if (S->hitWater) { if (c < 3 || r == 0) part(D, U->head, 512, 512, 2 + 72 * c, 2 + 72 * r, 70, 70, x + 3 * k, y - k, 70 * k, 70 * k, 1); else part(D, U->head, 512, 512, r == 1 ? 2 : 74, r == 1 ? 232 : 233, 70, r == 1 ? 56 : 55, x + 5 * k, y + 21 * k, 70 * k, (r == 1 ? 56 : 55) * k, 1); } }
}
