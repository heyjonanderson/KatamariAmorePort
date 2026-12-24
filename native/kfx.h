/* Dust under the ball, the ring when something sticks, and the thud of a landing: game.js spawnDust, burst, drawPuffs, and rings (A63, A66, A101) */
#ifndef KFX_H
#define KFX_H
#include "kdraw.h"
typedef struct { double p[3], v[3], s, age, life; } KPuff;
typedef struct { KPuff puff[90]; int n, air, nring, thud; double ring[6]; unsigned dust, circle, crash, rnd, echo; int echoN, echoNew; double bang; } KFx;   /* thud: 1 for the frame of a landing; crash: Nonny's star, set by the program; bang: seconds since a crash knocked something off, or -1 */
void kfx_open(KFx *F, KDraw *D, KFiles *f);
void kfx_clear(KFx *F);
void kfx_step(KFx *F, const KPlay *P);                                         /* after every kplay_step */
void kfx_draw(KFx *F, KDraw *D, const KPlay *P, int w, int h, double dt);      /* after kdraw_frame */
#endif
