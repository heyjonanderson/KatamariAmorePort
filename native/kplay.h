/* One run of a stage, without drawing: the parts of game.js around the simulation (start, camera, clock, the prince's walk) */
#ifndef KPLAY_H
#define KPLAY_H
#include "kfiles.h"
#include "sim/ksim.h"
enum { KM_STORY, KM_TIME, KM_EXACT, KM_ETERNAL, KM_EXTRA };   /* KM_EXTRA: Pac-Man (S007), Kuma (S014), Galaga (S021) */
typedef struct {
  KSim *S; char stage[8]; int mode, lost, over; double timeLimit;              /* seconds; 1e9 for no limit */
  double prevPos[3], prevYaw, prevR[9]; struct { double back, up, ahead, lookUp, far, hop; } cam, camPrev;   /* camPrev: one step earlier, for the pictures in between */ KCam camTo; double camVel[4]; int camRow, camLeft, camStepped;
  unsigned char got[128]; int gone, fell;                                                 /* got: the kinds rolled up in this run, by number in the stage's list; gone: the King has taken the ball */
  int minute, climb, refill, dashInf, noCrumble, gatePass, convFast, climbFast, quiet;                /* options that change the run, read at the start */
  struct KExtra *x; double steer, swing;                                           /* the extra stage; steer: only left (-1) and right (1), for Galaga; swing: how far the prince walks round the ball there */
  int walk, walkT, face, faceN, faceT; double pulse; int soft, far, wide, settle, ballFlat, backClock, cutout, pickLeft, modeText, perfect, pacHud, combo3, kbSmooth, keepTouch, look, filter; const KInfo *last;                            /* options, as in the pause menu */
} KPlay;
int  kplay_start(KPlay *P, KFiles *f, const char *stage, int mode);            /* set the options first; 0 if the stage is not there */
void kplay_step(KPlay *P, const KInput *in);                                   /* one frame of 1/30 s */
void kplay_options(KPlay *P);                                                  /* after a change of the options during a run */
void kplay_cam_cut(KPlay *P);                                                  /* the ball was put somewhere else: no movement in between */
void kplay_end(KPlay *P);
#endif
