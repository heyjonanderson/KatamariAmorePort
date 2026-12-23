/* The JavaScript engine's sin, cos, acos (fdlibm) and hypot, so the C core gives the same bits as sim.js, and the same bits on every platform.
 * The system's own functions differ in the last bit for 1 to 8 values in 100, which is enough to make a run drift apart.
 * sin, cos and acos after fdlibm: Copyright (C) 1993 by Sun Microsystems, Inc. Permission to use, copy, modify, and distribute this software is freely granted, provided that this notice is preserved. */
#ifndef JMATH_H
#define JMATH_H
#include <math.h>
#include <stdint.h>
#include <string.h>
#define JPI 3.141592653589793
static int32_t j_hi(double x) { uint64_t u; memcpy(&u, &x, 8); return (int32_t)(u >> 32); }
static double j_lo0(double x) { uint64_t u; memcpy(&u, &x, 8); u &= 0xffffffff00000000ull; memcpy(&x, &u, 8); return x; }
static double j_ksin(double x, double y, int iy) {
  static const double S1 = -1.66666666666666324348e-01, S2 = 8.33333333332248946124e-03, S3 = -1.98412698298579493134e-04, S4 = 2.75573137070700676789e-06, S5 = -2.50507602534068634195e-08, S6 = 1.58969099521155010221e-10;
  double z, r, v; if ((j_hi(x) & 0x7fffffff) < 0x3e400000 && (int)x == 0) return x;
  z = x * x; v = z * x; r = S2 + z * (S3 + z * (S4 + z * (S5 + z * S6)));
  return iy == 0 ? x + v * (S1 + z * r) : x - ((z * (0.5 * y - v * r) - y) - v * S1);
}
static double j_kcos(double x, double y) {
  static const double C1 = 4.16666666666666019037e-02, C2 = -1.38888888888741095749e-03, C3 = 2.48015872894767294178e-05, C4 = -2.75573143513906633035e-07, C5 = 2.08757232129817482790e-09, C6 = -1.13596475577881948265e-11;
  double z, r, qx, iz, a; int32_t ix = j_hi(x) & 0x7fffffff; if (ix < 0x3e400000 && (int)x == 0) return 1.0;
  z = x * x; r = z * (C1 + z * (C2 + z * (C3 + z * (C4 + z * (C5 + z * C6)))));
  if (ix < 0x3fd33333) return 1.0 - (0.5 * z - (z * r - x * y));
  if (ix > 0x3fe90000) qx = 0.28125; else { uint64_t u = (uint64_t)(uint32_t)(ix - 0x00200000) << 32; memcpy(&qx, &u, 8); }
  iz = 0.5 * z - qx; a = 1.0 - qx; return a - (iz - (z * r - x * y));
}
static int j_rem(double x, double *y) {   /* good up to about 800,000 radians, far past any angle here */
  static const double inv = 6.36619772367581382433e-01, P1 = 1.57079632673412561417e+00, P1t = 6.07710050650619224932e-11, P2 = 6.07710050630396597660e-11, P2t = 2.02226624879595063154e-21, P3 = 2.02226624871116645580e-21, P3t = 8.47842766036889956997e-32;
  int32_t hx = j_hi(x), ix = hx & 0x7fffffff; double z, t, w, r, fn; int n, i, j;
  if (ix <= 0x3fe921fb) { y[0] = x; y[1] = 0; return 0; }
  if (ix < 0x4002d97c) {
    if (hx > 0) { z = x - P1; if (ix != 0x3ff921fb) { y[0] = z - P1t; y[1] = (z - y[0]) - P1t; } else { z -= P2; y[0] = z - P2t; y[1] = (z - y[0]) - P2t; } return 1; }
    z = x + P1; if (ix != 0x3ff921fb) { y[0] = z + P1t; y[1] = (z - y[0]) + P1t; } else { z += P2; y[0] = z + P2t; y[1] = (z - y[0]) + P2t; } return -1;
  }
  t = fabs(x); n = (int)(t * inv + 0.5); fn = (double)n; r = t - fn * P1; w = fn * P1t; y[0] = r - w;
  if (!(n < 32 && ix != j_hi(n * 1.5707963267948966))) {
    j = ix >> 20; i = j - ((j_hi(y[0]) >> 20) & 0x7ff);
    if (i > 16) { t = r; w = fn * P2; r = t - w; w = fn * P2t - ((t - r) - w); y[0] = r - w; i = j - ((j_hi(y[0]) >> 20) & 0x7ff);
      if (i > 49) { t = r; w = fn * P3; r = t - w; w = fn * P3t - ((t - r) - w); y[0] = r - w; } }
  }
  y[1] = (r - y[0]) - w; if (hx < 0) { y[0] = -y[0]; y[1] = -y[1]; return -n; } return n;
}
static double jsin(double x) {
  double y[2]; int n; if ((j_hi(x) & 0x7fffffff) <= 0x3fe921fb) return j_ksin(x, 0, 0);
  n = j_rem(x, y); switch (n & 3) { case 0: return j_ksin(y[0], y[1], 1); case 1: return j_kcos(y[0], y[1]); case 2: return -j_ksin(y[0], y[1], 1); default: return -j_kcos(y[0], y[1]); }
}
static double jcos(double x) {
  double y[2]; int n; if ((j_hi(x) & 0x7fffffff) <= 0x3fe921fb) return j_kcos(x, 0);
  n = j_rem(x, y); switch (n & 3) { case 0: return j_kcos(y[0], y[1]); case 1: return -j_ksin(y[0], y[1], 1); case 2: return -j_kcos(y[0], y[1]); default: return j_ksin(y[0], y[1], 1); }
}
static double jacos(double x) {
  static const double hi = 1.57079632679489655800e+00, lo = 6.12323399573676603587e-17, p0 = 1.66666666666666657415e-01, p1 = -3.25565818622400915405e-01, p2 = 2.01212532134862925881e-01, p3 = -4.00555345006794114027e-02, p4 = 7.91534994289814532176e-04, p5 = 3.47933107596021167570e-05, q1 = -2.40339491173441421878e+00, q2 = 2.02094576023350569471e+00, q3 = -6.88283971605453293030e-01, q4 = 7.70381505559019352791e-02;
  double z, p, q, r, w, s, c, df; int32_t hx = j_hi(x), ix = hx & 0x7fffffff;
  if (x == 1.0) return 0.0; if (x == -1.0) return JPI + 2.0 * lo; if (!(x > -1.0 && x < 1.0)) return NAN;
#define JP(z) (z * (p0 + z * (p1 + z * (p2 + z * (p3 + z * (p4 + z * p5))))))
#define JQ(z) (1.0 + z * (q1 + z * (q2 + z * (q3 + z * q4))))
  if (ix < 0x3fe00000) { if (ix <= 0x3c600000) return hi + lo; z = x * x; p = JP(z); q = JQ(z); r = p / q; return hi - (x - (lo - x * r)); }
  if (hx < 0) { z = (1.0 + x) * 0.5; p = JP(z); q = JQ(z); s = sqrt(z); r = p / q; w = r * s - lo; return JPI - 2.0 * (s + w); }
  z = (1.0 - x) * 0.5; s = sqrt(z); df = j_lo0(s); c = (z - df * df) / (s + df); p = JP(z); q = JQ(z); r = p / q; w = r * s + c; return 2.0 * (df + w);
#undef JP
#undef JQ
}
/* Math.hypot: scaled by the largest value, Kahan sum */
static double jhypot3(double a, double b, double c) {
  double v[3], m = 0, s = 0, k = 0; int i; v[0] = fabs(a); v[1] = fabs(b); v[2] = fabs(c); for (i = 0; i < 3; i++) if (v[i] > m) m = v[i]; if (m == 0) return 0;
  for (i = 0; i < 3; i++) { double n = v[i] / m, d = n * n - k, p = s + d; k = (p - s) - d; s = p; } return sqrt(s) * m;
}
static double jhypot2(double a, double b) {
  double v[2], m = 0, s = 0, k = 0; int i; v[0] = fabs(a); v[1] = fabs(b); for (i = 0; i < 2; i++) if (v[i] > m) m = v[i]; if (m == 0) return 0;
  for (i = 0; i < 2; i++) { double n = v[i] / m, d = n * n - k, p = s + d; k = (p - s) - d; s = p; } return sqrt(s) * m;
}
#endif
