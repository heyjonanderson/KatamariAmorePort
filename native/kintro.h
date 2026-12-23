/* The opening story of a pack: the original's sprites, script tables, sounds, and texts, after intro.js */
#ifndef KINTRO_H
#define KINTRO_H
#include "ksound.h"
#include "kstr.h"
#include "ktext.h"
typedef struct KIntro KIntro;
KIntro *kintro_open(KDraw *D, KFiles *f, int pack);                            /* NULL when the data has none */
int  kintro_step(KIntro *K, KSound *A, double dt);                             /* 1 when it is over */
void kintro_skip(KIntro *K);
void kintro_draw(KIntro *K, KDraw *D, KText *T, KStr *S, const int *view);
void kintro_close(KIntro *K, KDraw *D);
#endif
