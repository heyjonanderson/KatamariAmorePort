/* Playing with fingers (or a mouse drag), after game.js: one floating stick on the left, DASH on the right, the quick turn at the bottom. All in points of the window, not in pixels */
#ifndef KTOUCH_H
#define KTOUCH_H
#include "kplay.h"
#include "ktext.h"
#define KTOUCH_MOUSE (-1LL)
typedef struct { unsigned pad, knob; int show; long long stick, dash, turn; double ox, oy, x, y; } KTouch;   /* show: fingers were used last, so the buttons are drawn. stick, dash, turn: the finger on it, 0 for none */
void ktouch_open(KTouch *T, KDraw *D, KFiles *f);
void ktouch_down(KTouch *T, long long id, double x, double y, double w, double h);
void ktouch_move(KTouch *T, long long id, double x, double y, double w, double h);
void ktouch_up(KTouch *T, long long id);
void ktouch_clear(KTouch *T);                                                  /* lets go of everything: a pause, the King, the end of a run */
void ktouch_input(const KTouch *T, KInput *in, double *steer, double w);       /* on top of keyboard and gamepad; steer is for Galaga */
void ktouch_draw(const KTouch *T, KDraw *D, KText *X, int pw, int ph, double density, int buttons);
#endif
