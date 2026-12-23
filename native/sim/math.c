#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define PI 3.141592653589793

static double f32(double x) { return (double)(float)x; }

static double PI4_32, THIRD32, RCORR;
static const double D2R = PI / 180.0;

static void mmul(const double *a, const double *b, double *o)
{
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            o[i*3+j] = a[i*3]*b[j] + a[i*3+1]*b[3+j] + a[i*3+2]*b[6+j];
}

static void mvec(const double *a, const double *v, double *o)
{
    o[0] = a[0]*v[0] + a[1]*v[1] + a[2]*v[2];
    o[1] = a[3]*v[0] + a[4]*v[1] + a[5]*v[2];
    o[2] = a[6]*v[0] + a[7]*v[1] + a[8]*v[2];
}

static void mtr(const double *a, double *o)
{
    o[0] = a[0]; o[1] = a[3]; o[2] = a[6];
    o[3] = a[1]; o[4] = a[4]; o[5] = a[7];
    o[6] = a[2]; o[7] = a[5]; o[8] = a[8];
}

static void rx(double a, double *o)
{
    double c = cos(a), s = sin(a);
    o[0] = 1; o[1] = 0; o[2] = 0;
    o[3] = 0; o[4] = c; o[5] = -s;
    o[6] = 0; o[7] = s; o[8] = c;
}

static void ry(double a, double *o)
{
    double c = cos(a), s = sin(a);
    o[0] = c; o[1] = 0; o[2] = s;
    o[3] = 0; o[4] = 1; o[5] = 0;
    o[6] = -s; o[7] = 0; o[8] = c;
}

static void rz(double a, double *o)
{
    double c = cos(a), s = sin(a);
    o[0] = c; o[1] = -s; o[2] = 0;
    o[3] = s; o[4] = c; o[5] = 0;
    o[6] = 0; o[7] = 0; o[8] = 1;
}

static void eulerView(double x, double y, double z, double *o)
{
    double A[9], B[9], C[9], T[9];
    rx(-x * D2R, A);
    ry(-y * D2R, B);
    rz(z * D2R, C);
    mmul(B, A, T);
    mmul(C, T, o);
}

static double sphereVol(double rM)
{
    return 4.0 / 3.0 * PI * rM * rM * rM;
}

static double diamFromVol(double v)
{
    double r = f32(f32(100.0 * f32(pow(f32(f32(3.0 * f32(v))) / PI4_32, THIRD32))) + RCORR);
    return f32(r * 2.0);
}

static double interpRows(const double *rows, double x, int col, int ncols, int nrows)
{
    if (x <= rows[0]) return rows[col];
    for (int i = 1; i < nrows; i++)
        if (x < rows[i*ncols]) {
            const double *a = rows + (i-1)*ncols;
            const double *b = rows + i*ncols;
            double t = (x - a[0]) / (b[0] - a[0]);
            return a[col] + (b[col] - a[col]) * t;
        }
    return rows[(nrows-1)*ncols + col];
}

static char *cur;

static double num(void)
{
    double v = strtod(cur, &cur);
    return v;
}

static void out(const double *v, int n)
{
    for (int i = 0; i < n; i++) {
        if (i) putchar(' ');
        printf("%.17g", v[i]);
    }
    putchar('\n');
}

int main(void)
{
    PI4_32 = f32(4.0 * f32(PI));
    THIRD32 = f32(0.33333334);
    RCORR = f32(0.01);

    static char buf[1 << 16];

    while (fgets(buf, sizeof buf, stdin)) {
        size_t n = strlen(buf);
        while (n && (buf[n-1] == '\n' || buf[n-1] == '\r')) buf[--n] = '\0';

        char *p = buf;
        while (*p == ' ') p++;
        if (*p == '\0') continue;

        char *cmd = p;
        while (*p && *p != ' ') p++;
        if (*p) { *p = '\0'; p++; }

        if (strcmp(cmd, "mmul") == 0) {
            double a[9], b[9], o[9];
            cur = p;
            for (int i = 0; i < 9; i++) a[i] = num();
            for (int i = 0; i < 9; i++) b[i] = num();
            mmul(a, b, o);
            out(o, 9);
        } else if (strcmp(cmd, "mvec") == 0) {
            double a[9], v[3], o[3];
            cur = p;
            for (int i = 0; i < 9; i++) a[i] = num();
            for (int i = 0; i < 3; i++) v[i] = num();
            mvec(a, v, o);
            out(o, 3);
        } else if (strcmp(cmd, "mtr") == 0) {
            double a[9], o[9];
            cur = p;
            for (int i = 0; i < 9; i++) a[i] = num();
            mtr(a, o);
            out(o, 9);
        } else if (strcmp(cmd, "eulerView") == 0) {
            double x, y, z, o[9];
            cur = p;
            x = num(); y = num(); z = num();
            eulerView(x, y, z, o);
            out(o, 9);
        } else if (strcmp(cmd, "sphereVol") == 0) {
            double r, o;
            cur = p;
            r = num();
            o = sphereVol(r);
            out(&o, 1);
        } else if (strcmp(cmd, "diamFromVol") == 0) {
            double v, o;
            cur = p;
            v = num();
            o = diamFromVol(v);
            out(&o, 1);
        } else if (strcmp(cmd, "interpRows") == 0) {
            cur = p;
            double x = num();
            int col = (int)num();
            int ncols = (int)num();
            int nrows = (int)num();
            double *rows = NULL;
            if (nrows > 0 && ncols > 0) {
                rows = (double *)malloc((size_t)nrows * (size_t)ncols * sizeof(double));
                for (long i = 0; i < (long)nrows * (long)ncols; i++) rows[i] = num();
            }
            double o = 0.0;
            if (rows && nrows > 0) o = interpRows(rows, x, col, ncols, nrows);
            out(&o, 1);
            free(rows);
        }
    }
    return 0;
}
