/* One run of a stage, without drawing: the parts of game.js around the simulation (start, camera, clock, the prince's walk) */
#ifndef KPLAY_H
#define KPLAY_H
#include "kfiles.h"
#include "sim/ksim.h"
enum { KM_STORY, KM_TIME, KM_EXACT, KM_ETERNAL };
typedef struct {
  KSim *S; char stage[8]; int mode, lost, over; double timeLimit;              /* seconds; 1e9 for no limit */
  double prevPos[3], prevYaw; struct { double back, up, ahead, lookUp, far, hop; } cam, camPrev;   /* camPrev: one step earlier, for the pictures in between */ KCam camTo; double camVel[4]; int camRow, camLeft, camStepped;
  int walk, walkT; double pulse; int far, wide, settle, ballFlat, backClock;                            /* options, as in the pause menu */
} KPlay;
int  kplay_start(KPlay *P, KFiles *f, const char *stage, int mode);            /* set the options first; 0 if the stage is not there */
void kplay_step(KPlay *P, const KInput *in);                                   /* one frame of 1/30 s */
void kplay_end(KPlay *P);
#endif
