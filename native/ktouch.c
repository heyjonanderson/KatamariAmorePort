#include <math.h>
#include "ktouch.h"
#define PI 3.14159265358979323846
static double scale(double w, double h) { return fmax(1, fmin(2.4, fmin(w, h) / 700)); }   /* uiScale in game.js */
static double reach(double w) { return fmax(40, 32 * w / 480); }                           /* padR: a full push (A121) */
static int onDash(double x, double y, double w, double h) { double u = scale(w, h), r = 42 * u; return hypot(x - (w - 18 * u - r), y - (h - 0.26 * h - 6 - r)) <= r * 1.15; }
static int onTurn(double x, double y, double w, double h) { double u = scale(w, h); return fabs(x - w / 2) <= 66 * u && y >= h - 62 * u; }
void ktouch_open(KTouch *T, KDraw *D, KFiles *f) { T->pad = kdraw_texture(D, f, "ui/IMAGE/SYSPAD.png"); T->knob = kdraw_texture(D, f, "ui/IMAGE/SYSPADC.png"); ktouch_clear(T); }
void ktouch_clear(KTouch *T) { T->stick = T->dash = T->turn = 0; }
void ktouch_down(KTouch *T, long long id, double x, double y, double w, double h) {
  if (id != KTOUCH_MOUSE) T->show = 1;
  if (T->show && onDash(x, y, w, h)) { T->dash = id; return; }
  if (T->show && onTurn(x, y, w, h)) { T->turn = id; return; }
  if (x <= w * 0.62 && !T->stick) { T->stick = id; T->ox = T->x = x; T->oy = T->y = y; }
}
void ktouch_move(KTouch *T, long long id, double x, double y, double w, double h) {   /* a finger that slides off a button lets go of it */
  if (T->stick == id) { T->x = x; T->y = y; } if (T->dash == id && !onDash(x, y, w, h)) T->dash = 0; if (T->turn == id && !onTurn(x, y, w, h)) T->turn = 0;
}
void ktouch_up(KTouch *T, long long id) { if (T->stick == id) T->stick = 0; if (T->dash == id) T->dash = 0; if (T->turn == id) T->turn = 0; }
void ktouch_input(const KTouch *T, KInput *in, double *steer, double w) {
  if (T->dash) in->dash = 1; if (T->turn) in->flip = 1;
  if (T->stick) { double r = (T->x - T->ox) / reach(w), f = -(T->y - T->oy) / reach(w), q[4]; ksim_pad(r, f, q); in->hasPad = 1; in->pad[0] = r; in->pad[1] = f; in->hasP = in->hasStick = in->hasSticks = in->hasFwd = 0; in->L = fmax(-1, fmin(1, q[1])); in->R = fmax(-1, fmin(1, q[3])); *steer = fmax(-1, fmin(1, (T->x - T->ox) / 70)); }
}
static void disc(KDraw *D, double x, double y, double r, const double *c) { double p[64]; int i; for (i = 0; i < 32; i++) { p[i*2] = x + cos(i * PI / 16) * r; p[i*2+1] = y + sin(i * PI / 16) * r; } kdraw_shape(D, p, 32, c); }
static void arc(KDraw *D, double x, double y, double r, double t, double a, double b, int n, const double *c) { int i; for (i = 0; i < n; i++) { double u = a + (b - a) * i / n, v = a + (b - a) * (i + 1) / n, p[8]; p[0] = x + cos(u) * r; p[1] = y + sin(u) * r; p[2] = x + cos(v) * r; p[3] = y + sin(v) * r; p[4] = x + cos(v) * (r - t); p[5] = y + sin(v) * (r - t); p[6] = x + cos(u) * (r - t); p[7] = y + sin(u) * (r - t); kdraw_shape(D, p, 4, c); } }
static void bar(KDraw *D, double x, double y, double w, double h, const double *c) { double p[8]; p[0] = p[6] = x; p[1] = p[3] = y; p[2] = p[4] = x + w; p[5] = p[7] = y + h; kdraw_shape(D, p, 4, c); }
void ktouch_draw(const KTouch *T, KDraw *D, KText *X, int pw, int ph, double density, int buttons) {
  static const double ALL[4] = { 0, 0, 1, 1 }, RING[4] = { 0, 0, 110 / 128.0, 110 / 128.0 },   /* the ring fills 110 of the picture's 128 pixels */
    DASH[4] = { 1, 0.478, 0.165, 0.6 }, DOWN[4] = { 1, 0.62, 0.36, 0.85 }, RIM[4] = { 1, 1, 1, 0.53 }, TURN[4] = { 1, 0.392, 0.133, 0.9 }, TDOWN[4] = { 1, 0.56, 0.36, 0.95 }, WHITE[4] = { 1, 1, 1, 1 };
  double w = pw / density, h = ph / density, u = scale(w, h), d[4]; if (!T->show && !T->stick) return; kdraw_2d(D, w, h);
  if (buttons && T->show) { double r = 42 * u, x = w - 18 * u - r, y = h - 0.26 * h - 6 - r; KStyle s = ktext_style(15 * u, 1, 1, 1, 1); disc(D, x, y, r - 3 * u, T->dash ? DOWN : DASH); arc(D, x, y, r, 3 * u, 0, 2 * PI, 48, RIM); ktext_scale(X, density); ktext_draw(X, "DASH", x - r, y - 15 * u * 0.62, 2 * r, &s, -1);
    { double p[64], cx = w / 2; int i; for (i = 0; i < 31; i++) { p[i*2] = cx - cos(i * PI / 30) * 66 * u; p[i*2+1] = h - sin(i * PI / 30) * 62 * u; } kdraw_shape(D, p, 31, T->turn ? TDOWN : TURN);
      { double x0 = cx - 24 * u, y0 = h - 52 * u, t[6]; arc(D, x0 + 22 * u, y0 + 14 * u, 15 * u, 6 * u, PI, 2 * PI, 16, WHITE); bar(D, x0 + 7 * u, y0 + 14 * u, 6 * u, 16 * u, WHITE); bar(D, x0 + 31 * u, y0 + 14 * u, 6 * u, 5 * u, WHITE); t[0] = x0 + 24 * u; t[1] = t[5] = y0 + 17 * u; t[2] = x0 + 34 * u; t[3] = y0 + 29 * u; t[4] = x0 + 44 * u; kdraw_shape(D, t, 3, WHITE); } } }
  { double bx = T->stick ? T->ox : 150 * 0.75 + 14, by = T->stick ? T->oy : h - 150 * 0.75 - 18, kx = 0, ky = 0, a = T->stick ? 0.9 : 0.5, R = reach(w) * 2, m; if (T->stick) { kx = T->x - T->ox; ky = T->y - T->oy; m = hypot(kx, ky); if (m > R) { kx *= R / m; ky *= R / m; } kx *= 0.6; ky *= 0.6; }
    d[2] = d[3] = 150 * 110 / 128.0; d[0] = bx - d[2] / 2; d[1] = by - d[3] / 2; if (T->pad) kdraw_quad(D, T->pad, RING, d, a); d[0] = bx + kx - 32; d[1] = by + ky - 32; d[2] = d[3] = 64; if (T->knob) kdraw_quad(D, T->knob, ALL, d, a); }
}
