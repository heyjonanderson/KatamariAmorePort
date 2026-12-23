#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static void mtr(const double *a, double *out) {
    out[0] = a[0]; out[1] = a[3]; out[2] = a[6];
    out[3] = a[1]; out[4] = a[4]; out[5] = a[7];
    out[6] = a[2]; out[7] = a[5]; out[8] = a[8];
}

static void mvec(const double *a, const double *v, double *out) {
    out[0] = a[0]*v[0] + a[1]*v[1] + a[2]*v[2];
    out[1] = a[3]*v[0] + a[4]*v[1] + a[5]*v[2];
    out[2] = a[6]*v[0] + a[7]*v[1] + a[8]*v[2];
}

/* o: pos(3) rot(9) lo(3) hi(3) */
static int boxSeg(const double *o, const double *p0, const double *p1,
                  double *r, double *n) {
    double Rt[9];
    mtr(o + 3, Rt);
    double d0[3], d1[3], a[3], b[3];
    d0[0] = p0[0] - o[0]; d0[1] = p0[1] - o[1]; d0[2] = p0[2] - o[2];
    d1[0] = p1[0] - o[0]; d1[1] = p1[1] - o[1]; d1[2] = p1[2] - o[2];
    mvec(Rt, d0, a);
    mvec(Rt, d1, b);
    double tmin = 0.0, tmax = 1.0;
    int ax = -1, sg = 0;
    for (int k = 0; k < 3; k++) {
        double d = b[k] - a[k];
        if (fabs(d) < 1e-12) {
            if (a[k] < o[12 + k] || a[k] > o[15 + k]) return 0;
            continue;
        }
        double t1 = (o[12 + k] - a[k]) / d;
        double t2 = (o[15 + k] - a[k]) / d;
        int sn = -1;
        if (t1 > t2) { double t = t1; t1 = t2; t2 = t; sn = 1; }
        if (t1 > tmin) { tmin = t1; ax = k; sg = sn; }
        if (t2 < tmax) tmax = t2;
        if (tmin > tmax) return 0;
    }
    if (ax < 0) return 0;
    double nl[3];
    nl[0] = 0.0; nl[1] = 0.0; nl[2] = 0.0;
    nl[ax] = (double)sg;
    *r = tmin;
    mvec(o + 3, nl, n);
    return 1;
}

static void boxClosest(const double *o, const double *c,
                       double *p, double *dist) {
    double Rt[9];
    mtr(o + 3, Rt);
    double d[3], l[3], q[3], w[3];
    d[0] = c[0] - o[0]; d[1] = c[1] - o[1]; d[2] = c[2] - o[2];
    mvec(Rt, d, l);
    q[0] = (l[0] > o[12]) ? ((l[0] < o[15]) ? l[0] : o[15]) : o[12];
    q[1] = (l[1] > o[13]) ? ((l[1] < o[16]) ? l[1] : o[16]) : o[13];
    q[2] = (l[2] > o[14]) ? ((l[2] < o[17]) ? l[2] : o[17]) : o[14];
    mvec(o + 3, q, w);
    p[0] = w[0] + o[0];
    p[1] = w[1] + o[1];
    p[2] = w[2] + o[2];
    double e0 = l[0] - q[0], e1 = l[1] - q[1], e2 = l[2] - q[2];
    *dist = sqrt(e0*e0 + e1*e1 + e2*e2);
}

static int engineHit(const double *o, const double *v, double R) {
    double dist = sqrt(v[0]*v[0] + v[1]*v[1] + v[2]*v[2]);
    double m = o[15] - o[12];
    double t = o[16] - o[13];
    if (t < m) m = t;
    t = o[17] - o[14];
    if (t < m) m = t;
    if (m < 0.1) m = 0.1;
    double minHalf = 0.5 * m;
    if (minHalf + R >= dist) return 1;
    double Rt[9];
    mtr(o + 3, Rt);
    double nv[3], p0[3], n[3], p1[3];
    nv[0] = -v[0]; nv[1] = -v[1]; nv[2] = -v[2];
    mvec(Rt, nv, p0);
    n[0] = p0[0] / dist; n[1] = p0[1] / dist; n[2] = p0[2] / dist;
    p1[0] = p0[0] - n[0] * R;
    p1[1] = p0[1] - n[1] * R;
    p1[2] = p0[2] - n[2] * R;
    double t0 = 0.0, t1 = 1.0;
    for (int k = 0; k < 3; k++) {
        double d = p1[k] - p0[k];
        if (fabs(d) < 1e-12) {
            if (p0[k] < o[12 + k] || p0[k] > o[15 + k]) return 0;
            continue;
        }
        double ta = (o[12 + k] - p0[k]) / d;
        double tb = (o[15 + k] - p0[k]) / d;
        if (ta > tb) { double x = ta; ta = tb; tb = x; }
        if (ta > t0) t0 = ta;
        if (tb < t1) t1 = tb;
        if (t0 > t1) return 0;
    }
    return 1;
}

static char *pp;

static double nextnum(void) {
    double v = strtod(pp, &pp);
    return v;
}

int main(void) {
    size_t cap = 1024, len = 0;
    char *buf = (char *)malloc(cap);
    if (!buf) return 1;
    int c;
    while ((c = getchar()) != EOF) {
        len = 0;
        while (c != EOF && c != '\n') {
            if (len + 1 >= cap) {
                cap *= 2;
                char *nb = (char *)realloc(buf, cap);
                if (!nb) { free(buf); return 1; }
                buf = nb;
            }
            buf[len++] = (char)c;
            c = getchar();
        }
        buf[len] = '\0';
        while (len > 0 && (buf[len-1] == '\r' || buf[len-1] == ' ' ||
                           buf[len-1] == '\t')) buf[--len] = '\0';
        if (len == 0) continue;
        char *word = buf;
        char *rest = word;
        while (*rest && *rest != ' ' && *rest != '\t') rest++;
        if (*rest) { *rest = '\0'; rest++; }
        pp = rest;
        if (strcmp(word, "boxSeg") == 0) {
            double o[18], p0[3], p1[3], r, n[3];
            for (int i = 0; i < 18; i++) o[i] = nextnum();
            for (int i = 0; i < 3; i++) p0[i] = nextnum();
            for (int i = 0; i < 3; i++) p1[i] = nextnum();
            if (boxSeg(o, p0, p1, &r, n)) {
                printf("%.17g %.17g %.17g %.17g\n", r, n[0], n[1], n[2]);
            } else {
                printf("null\n");
            }
        } else if (strcmp(word, "boxClosest") == 0) {
            double o[18], cc[3], p[3], dist;
            for (int i = 0; i < 18; i++) o[i] = nextnum();
            for (int i = 0; i < 3; i++) cc[i] = nextnum();
            boxClosest(o, cc, p, &dist);
            printf("%.17g %.17g %.17g %.17g\n", p[0], p[1], p[2], dist);
        } else if (strcmp(word, "engineHit") == 0) {
            double o[18], v[3], R;
            for (int i = 0; i < 18; i++) o[i] = nextnum();
            for (int i = 0; i < 3; i++) v[i] = nextnum();
            R = nextnum();
            printf("%d\n", engineHit(o, v, R) ? 1 : 0);
        } else {
            printf("null\n");
        }
    }
    free(buf);
    return 0;
}
