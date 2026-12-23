/* Text: M PLUS Rounded 1c for Latin letters, Noto Sans for Japanese and Korean (native/res). Sizes are font sizes as in CSS, in the units set with ktext_scale */
#ifndef KTEXT_H
#define KTEXT_H
#include "kdraw.h"
typedef struct KText KText;
typedef struct { double size, lead; double rgba[4]; double shadow[4], sx, sy; double edge, edgeRgba[4]; int align; double space; } KStyle;   /* lead: line height, 0 for 1.25 x size. align: 0 left, 1 centre, 2 right. edge: outline width. space: between letters */
KText *ktext_open(KDraw *D, const char *resDir);                               /* resDir ends with a slash. NULL if the Latin font is missing */
void ktext_close(KText *T);
void ktext_scale(KText *T, double pixelsPerUnit);
double ktext_width(KText *T, const char *s, double size);                      /* of the widest line */
int  ktext_lines(KText *T, const char *s, double width, double size);          /* how many lines it takes when broken at width (0: only at line ends) */
double ktext_draw(KText *T, const char *s, double x, double y, double width, const KStyle *st, int show);   /* y: top of the first line. For align 1 and 2, x is the left of a box of that width, or the point itself when width is 0. show: how many characters are visible, -1 for all. Returns the height */
int  ktext_length(const char *s);                                             /* characters */
KStyle ktext_style(double size, double r, double g, double b, int align);      /* with the soft dark shadow used all over the menus */
#endif
