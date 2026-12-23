#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static double bF(double x)
{
    double a = fabs(x);
    if (a < 0.5) return 0.75 - a * a;
    if (a < 1.5) return (4 * a * a - 12 * a + 9) / 8;
    return 0.0;
}

static double bD(double x)
{
    double a = fabs(x);
    double d;
    if (a < 0.5) d = -2 * a;
    else if (a < 1.5) d = a - 1.5;
    else d = 0.0;
    return x < 0 ? -d : d;
}

static void splineAt(const double *pts, int n, double t, double *pos, double *tan)
{
    double u = t * n;
    while (n - 0.5 <= u) u -= n;
    while (u < -0.5) u += n;

    double id = trunc(u + 0.5);
    int i = (int)id;
    int ip = (id - 1 < 0) ? n - 1 : i - 1;
    int inx = (i + 1 >= n) ? 0 : i + 1;

    int ks[3];
    double xs[3];
    ks[0] = ip;  xs[0] = u - (id - 1);
    ks[1] = i;   xs[1] = u - id;
    ks[2] = inx; xs[2] = u - (id + 1);

    pos[0] = pos[1] = pos[2] = 0.0;
    tan[0] = tan[1] = tan[2] = 0.0;

    for (int q = 0; q < 3; q++)
        for (int k = 0; k < 3; k++) {
            pos[q] += pts[ks[k] * 3 + q] * bF(xs[k]);
            tan[q] += pts[ks[k] * 3 + q] * bD(xs[k]);
        }
}

int main(void)
{
    static char buf[1 << 16];
    while (fgets(buf, sizeof buf, stdin)) {
        size_t len = strlen(buf);
        while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
            buf[--len] = 0;

        char *name = buf;
        char *q = buf;
        while (*q && *q != ' ' && *q != '\t') q++;
        if (*q) { *q = 0; q++; }

        double nums[4096];
        int cnt = 0;
        char *p = q;
        while (*p && cnt < 4096) {
            while (*p == ' ' || *p == '\t') p++;
            if (!*p) break;
            char *end;
            double v = strtod(p, &end);
            if (end == p) break;
            nums[cnt++] = v;
            p = end;
        }

        if (strcmp(name, "spline") == 0 && cnt >= 2) {
            double t = nums[0];
            int n = (int)nums[1];
            if (n < 0) n = 0;
            if (cnt < 2 + 3 * n) n = (cnt - 2) / 3;
            double pos[3], tan[3];
            splineAt(nums + 2, n, t, pos, tan);
            printf("%.17g %.17g %.17g %.17g %.17g %.17g\n",
                   pos[0], pos[1], pos[2], tan[0], tan[1], tan[2]);
        }
    }
    return 0;
}
