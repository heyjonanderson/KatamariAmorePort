#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.141592653589793
#endif

#define SIDE_ANGLE 0.3634740
#define TURNFAST_F 0.8733223
#define TURNFAST_B 2.2702518
#define FRONT_SPEED_ANGLE 0.5
#define TURN_ANGLE2 0.75

#define TILT 0.2
#define TURNDELTA 0.035
#define TURNDELTA2 0.055
#define TURNDELTA3 0.025
#define MOVEDELTA 0.06
#define MOVEDELTA_B 0.03

static double clamp1(double v) { return v > 1.0 ? 1.0 : (v < -1.0 ? -1.0 : v); }

static void out(const double *v, int n)
{
    int i;
    for (i = 0; i < n; i++) printf(i ? " %.17g" : "%.17g", v[i]);
    printf("\n");
}

static void do_tank(double fwd, double turn, double *o)
{
    o[0] = clamp1(fwd - turn);
    o[1] = clamp1(fwd + turn);
}

static void none7(double *o)
{
    o[0] = 0; o[1] = 0; o[2] = 0; o[3] = -1; o[4] = 0; o[5] = 0; o[6] = 0;
}

static void pivot7(double *o, double v)
{
    o[0] = v; o[1] = 0; o[2] = 0; o[3] = -1; o[4] = 0; o[5] = 0; o[6] = 0;
}

static void do_readctrl(double lx, double ly, double rx, double ry, double *o, int *n)
{
    double t = TILT, rng = 1 - t;
    double pl = fmin(1.0, hypot(lx, ly)), pr = fmin(1.0, hypot(rx, ry));
    double lz, rz, ll, rl, ln0, ln1, rn0, rn1, ang;
    double power, sx, sz, sl, th, range1, range2, phi, ratio, ratio2, md, msr;
    int left, back, mdir;

    if (pl < t) { lx = 0; ly = 0; pl = 0; }
    if (pr < t) { rx = 0; ry = 0; pr = 0; }
    lz = ly; rz = ry;

    if (pl == 0 && pr == 0) { none7(o); *n = 7; return; }

    if (lz >= t && fabs(rz) <= t && pr == 0) { pivot7(o, TURNDELTA * (lz - t) / rng); *n = 7; return; }
    if (rz >= t && fabs(lz) <= t && pl == 0) { pivot7(o, -TURNDELTA * (rz - t) / rng); *n = 7; return; }
    if (lz <= -t && fabs(rz) <= t && pr == 0) { pivot7(o, -TURNDELTA3 * (fabs(lz) - t) / rng); *n = 7; return; }
    if (rz <= -t && fabs(lz) <= t && pl == 0) { pivot7(o, TURNDELTA3 * (fabs(rz) - t) / rng); *n = 7; return; }
    if (pl <= 0 || pr <= 0) { none7(o); *n = 7; return; }

    ll = hypot(lx, ly); rl = hypot(rx, ry);
    ln0 = lx / ll; ln1 = ly / ll; rn0 = rx / rl; rn1 = ry / rl;
    ang = acos(clamp1(ln0 * rn0 + ln1 * rn1));

    if (ang >= M_PI / 2) {
        double lim = TURN_ANGLE2 * M_PI;
        double r = 0; int ok = 0;
        if (ln1 > 0) {
            if (rn1 < 0) { r = ang >= lim ? 1 : (ang - M_PI / 2) / (lim - M_PI / 2); ok = 1; }
        } else if (rn1 > 0) {
            r = ang >= lim ? -1 : -(ang - M_PI / 2) / (lim - M_PI / 2); ok = 1;
        }
        o[0] = ok ? TURNDELTA2 * r : 0;
        o[1] = 0; o[2] = 0; o[3] = -1; o[4] = 0; o[5] = 0; o[6] = 1; o[7] = ok ? 1 : 0;
        *n = 8;
        return;
    }

    {
        double epl = pl >= t ? (pl - t) / rng : 0;
        double epr = pr >= t ? (pr - t) / rng : 0;
        power = (epl + epr) * 0.5;
    }

    sx = ln0 * pl + rn0 * pr;
    sz = ln1 * pl + rn1 * pr;
    sl = hypot(sx, sz); if (sl == 0) sl = 1;
    sx /= sl; sz /= sl;

    th = acos(clamp1(sz));
    range1 = M_PI / 2 - SIDE_ANGLE;
    range2 = M_PI / 2 + SIDE_ANGLE;
    left = sx < 0;

    phi = th;
    if (th > range1 && th < range2) phi = M_PI / 2;
    if (left) phi = -phi;

    ratio = 0; back = 0;
    if (th <= TURNFAST_F) ratio = th / TURNFAST_F;
    else if (th <= range1) ratio = (range1 - th) / (range1 - TURNFAST_F);
    else if (th <= range2) ratio = 0;
    else if (th <= TURNFAST_B) { back = 1; ratio = -(th - range2) / (TURNFAST_B - range2); }
    else { back = 1; ratio = -(M_PI - th) / (M_PI - TURNFAST_B); }
    if (left) ratio = -ratio;

    ratio2 = pl - pr;
    if (th > M_PI / 2) ratio2 = -ratio2;

    md = back ? MOVEDELTA_B : MOVEDELTA;
    {
        double turn = md * ratio * 0.5 + md * ratio2 * 0.5;
        if (th <= range1) {
            double q = (range1 - th) / range1;
            q = q >= FRONT_SPEED_ANGLE ? 1 : q / FRONT_SPEED_ANGLE;
            msr = q; mdir = 0;
        } else if (th >= range2) {
            msr = (th - range2) / range1; mdir = 1;
        } else {
            msr = 0; mdir = 2;
        }
        o[0] = turn; o[1] = power; o[2] = mdir == 1 ? -1 : 1; o[3] = mdir;
        o[4] = phi; o[5] = msr; o[6] = 0;
    }
    *n = 7;
}

static double jssign(double x) { return x > 0 ? 1.0 : (x < 0 ? -1.0 : 0.0); }

static void do_padsticks(double r, double f, double *o)
{
    double X = clamp1(r), Y = -clamp1(f);
    if (fabs(X) >= 0.5 && Y >= -0.5 && Y <= 0.75) {
        double q = jssign(X) * 10;
        o[0] = 0; o[1] = q; o[2] = 0; o[3] = -q;
        return;
    }
    {
        double L0 = 0, L1 = 0, R0 = 0, R1 = 0;
        if (fabs(Y) < 0.05) {
            if (fabs(4 * X) > 0.3) { L1 = 4 * X; R1 = -4 * X; }
            o[0] = L0; o[1] = L1; o[2] = R0; o[3] = R1;
            return;
        }
        {
            int near = fabs(Y) < 0.1;
            double z = (near ? -8 : -12) * Y;
            double x = (near ? 8 : 20) * X;
            L1 = z; R1 = z;
            if (X <= 0) L0 = x; else R0 = x;
            o[0] = L0; o[1] = L1; o[2] = R0; o[3] = R1;
        }
    }
}

int main(void)
{
    static char buf[8192];
    while (fgets(buf, sizeof buf, stdin)) {
        char *p = buf, *s, *q, *end;
        size_t len;
        double a[8];
        int cnt = 0;

        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
        if (*p == 0) continue;
        s = p;
        while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') p++;
        len = (size_t)(p - s);
        q = *p ? p + 1 : p;
        s[len] = 0;

        while (cnt < 8) {
            while (*q == ' ' || *q == '\t') q++;
            if (*q == 0) break;
            a[cnt] = strtod(q, &end);
            if (end == q) break;
            cnt++;
            q = end;
        }

        if (len == 4 && strcmp(s, "tank") == 0) {
            double o[2];
            do_tank(cnt > 0 ? a[0] : 0, cnt > 1 ? a[1] : 0, o);
            out(o, 2);
        } else if (len == 8 && strcmp(s, "readCtrl") == 0) {
            double o[8];
            int n = 7;
            do_readctrl(cnt > 0 ? a[0] : 0, cnt > 1 ? a[1] : 0,
                       cnt > 2 ? a[2] : 0, cnt > 3 ? a[3] : 0, o, &n);
            out(o, n);
        } else if (len == 9 && strcmp(s, "padSticks") == 0) {
            double o[4];
            do_padsticks(cnt > 0 ? a[0] : 0, cnt > 1 ? a[1] : 0, o);
            out(o, 4);
        }
    }
    return 0;
}
