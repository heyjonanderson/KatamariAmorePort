/* The game's own HUD pictures over the scene: size gauge, size, clock, dash meter, the prince on his planet. After game.js drawHud0 */
#ifndef KHUD_H
#define KHUD_H
#include "kdraw.h"
#include "kextra.h"
typedef struct { unsigned back, front, numW, numO, timer, timerH, hand, earth, ouji, tired, head, tek, tekJ, gal; int ja; } KHud;   /* ja: the Kuma words in Japanese */
void khud_open(KHud *U, KDraw *D, KFiles *f);
void khud_size(double cm, char *out, size_t n);                                /* 1m24cm1mm */
void khud_draw(const KHud *U, KDraw *D, const KPlay *P, int w, int h, double density);   /* density: pixels for each point of the window */
#endif
