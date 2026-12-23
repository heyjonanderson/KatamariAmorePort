#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static double f32(double x) { return (double)(float)x; }

#define PI4_32  (f32(4.0 * f32(3.141592653589793)))
#define THIRD32 (f32(0.33333334))
#define RCORR   (f32(0.01))
#define LN2_32  (f32(0.6931471824645996))
#define E_32    (f32(2.7182817459106445))

static double engLn(double x)
{
    x = f32(x);
    if (!(x > 0)) return 0;
    double s = 0;
    while (x >= 2) { x = f32(x * 0.5); s = f32(s + LN2_32); }
    while (x < 1)  { x = f32(x + x);   s = f32(s - LN2_32); }
    double t = f32(f32(x - 1) / f32(x + 1));
    double q = f32(t * t);
    t = f32(t + t);
    for (long long k = 1; ; k += 2) {
        double n = f32(s + f32(t / (double)k));
        t = f32(t * q);
        if (n == s) return n;
        s = n;
    }
}

static double engExp(double x)
{
    x = f32(x);
    double a = fabs(x);
    if (a < 1.1920928955078125e-7) return 1;
    long long n = (long long)a;              /* Math.trunc, a >= 0 */
    double s = 1, t = 1, b = E_32;
    double r = f32(a - (double)n);
    for (long long k = 1; ; k++) {
        t = f32(t * f32(r / (double)k));
        double m = f32(s + t);
        if (m == s) break;
        s = m;
    }
    unsigned int ui = (unsigned int)((unsigned long long)n & 0xFFFFFFFFULL);
    int nn = (int)ui;                        /* ToInt32, as in JS >> */
    while (nn >= 1) { if (nn & 1) s = f32(s * b); b = f32(b * b); nn >>= 1; }
    return x < 0 ? f32(1 / s) : s;
}

static double engCbrt(double x)
{
    return x > 0 ? engExp(f32(engLn(x) * THIRD32)) : 0;
}

static double diamFromVol(double v)
{
    double r = f32(f32(100 * engCbrt(f32(f32(3 * f32(v)) / PI4_32))) + RCORR);
    return f32(r * 2);
}

int main(void)
{
    static char line[1 << 16];
    while (fgets(line, sizeof line, stdin)) {
        size_t len = strlen(line);
        while (len && (line[len - 1] == '\n' || line[len - 1] == '\r')) line[--len] = '\0';
        char *name = strtok(line, " \t");
        if (!name) { printf("\n"); continue; }
        if (strcmp(name, "diamFromVol") == 0) {
            int first = 1;
            char *tok;
            while ((tok = strtok(NULL, " \t")) != NULL) {
                double v = strtod(tok, NULL);
                double res = diamFromVol(v);
                printf("%s%.17g", first ? "" : " ", res);
                first = 0;
            }
            printf("\n");
        } else {
            printf("\n");
        }
    }
    return 0;
}
