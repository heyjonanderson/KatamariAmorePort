#include "kextra.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static void camSet(KPlay *P, KCam c) { P->cam.back = c.back; P->cam.up = c.up; P->cam.ahead = c.ahead; P->cam.lookUp = c.lookUp; }
static void camInit(KPlay *P) { KCam c; P->camRow = ksim_cam_row(P->S); c = ksim_cam(P->S, P->camRow); camSet(P, c); P->cam.far = c.far; P->cam.hop = 0; P->camLeft = 0; P->camPrev = P->cam; }
static void camStep(KPlay *P) {   /* a new row only when no move is running; the offsets move in 32 equal steps (A102) */
  int r; P->camStepped = 0; P->cam.hop = P->S->flipT > 0 ? fmin(1, P->cam.hop + 0.3) : P->cam.hop * 0.91;
  if (P->camLeft > 0) { P->cam.back += P->camVel[0]; P->cam.up += P->camVel[1]; P->cam.ahead += P->camVel[2]; P->cam.lookUp += P->camVel[3]; if (--P->camLeft == 0) camSet(P, P->camTo); return; }
  r = P->camRow < 0 ? -1 : ksim_cam_next(P->S, P->camRow); if (r < 0 || r == P->camRow) return; P->camTo = ksim_cam(P->S, r); P->camRow = r; P->cam.far = P->camTo.far; P->camLeft = 32; P->camStepped = 1;
  P->camVel[0] = (P->camTo.back - P->cam.back) / 32; P->camVel[1] = (P->camTo.up - P->cam.up) / 32; P->camVel[2] = (P->camTo.ahead - P->cam.ahead) / 32; P->camVel[3] = (P->camTo.lookUp - P->cam.lookUp) / 32;
}
void kplay_options(KPlay *P) { KSim *S = P->S; if (!S) return; S->climbLock = P->climb; S->climbFast = P->climbFast; S->convMul = P->convFast ? 4 : 1; S->dashRefill = P->refill; S->dashInf = P->dashInf; S->noCrumble = P->noCrumble; S->holdSoft = P->holdSoft; S->gatePass = P->gatePass; }
int kplay_start(KPlay *P, KFiles *f, const char *stage, int mode) {
  char n[64]; size_t len; unsigned char *js; KOpts o; KInput no; int i, still; static const char SET[] = "STJET"; static const int TL[5] = { 2, 3, 4, 5, 1 };
  snprintf(n, sizeof n, "data/%.7s/play.json", stage); if (!(js = kfiles_read(f, n, &len))) return 0; memset(&o, 0, sizeof o); o.set = SET[mode]; o.noTarget = mode != KM_STORY; if (P->S) ksim_free(P->S);
  P->S = ksim_create((const char *)js, len, &o); free(js); if (!P->S) return 0; snprintf(P->stage, sizeof P->stage, "%s", stage); P->mode = mode; if (mode == KM_EXACT) P->S->goal = ksim_mission(P->S, "exact_mm", 0, 0) / 10;
  memset(&no, 0, sizeof no); no.tap = -1; for (i = 0; i < 60; i++) ksim_step(P->S, &no); if (P->settle) for (i = 0, still = 0; i < 180 && still < 6; i++) { ksim_step(P->S, &no); still = P->S->grounded && fabs(P->S->vy) < 1e-3 ? still + 1 : 0; }
  ksim_path_reset(P->S); P->S->frame = 0; P->S->nev = 0; memcpy(P->prevPos, P->S->pos, sizeof P->prevPos); P->prevYaw = P->S->yaw; memcpy(P->prevR, P->S->R, sizeof P->prevR); camInit(P); P->timeLimit = ksim_mission(P->S, "time_limit_n", TL[mode], 10000); if (!(P->timeLimit < 10000)) P->timeLimit = 1e9; else if (P->minute) P->timeLimit += 60;
  memset(P->got, 0, sizeof P->got); P->last = NULL; P->gone = P->fell = 0; kplay_options(P);
  P->lost = P->over = P->walk = P->walkT = P->faceN = P->faceT = 0; P->face = 1; P->pulse = 0; kextra_end(P); if (mode == KM_EXTRA && !kextra_start(P, f)) return 0; return 1;
}
static void idle(KPlay *P) { P->walk = 0; if (P->face != 1) { P->face = 1; P->faceT = P->faceN = 0; } else { P->faceT += 1024; P->faceN = (P->faceN + (P->faceT >> 12)) % 4; P->faceT &= 4095; } }
void kplay_step(KPlay *P, const KInput *in) {
  KSim *S = P->S; double L, R; int i; memcpy(P->prevPos, S->pos, sizeof P->prevPos); P->prevYaw = S->yaw; memcpy(P->prevR, S->R, sizeof P->prevR); P->camPrev = P->cam; P->pulse *= 0.7396; if (S->won || P->lost) { P->over = 1; S->nev = 0; P->camStepped = 0; if (S->won) camStep(P); idle(P); return; }   /* the pull-back of the camera and the prince go on, nothing else (Nonny 2026-12-23, A259) */ if (P->x) { KInput q = *in; kextra_pre(P, &q); ksim_step(S, &q); kextra_mid(P); } else ksim_step(S, in); camStep(P);
  for (i = 0; i < S->nev; i++) if (S->ev[i].type == KE_PICKUP) { int k = (int)(S->ev[i].o->info - S->infos); P->pulse = fmin(1, P->pulse + 0.6); P->last = S->ev[i].o->info; if (k >= 0 && k < 128) P->got[k] = 1; } else if (S->ev[i].type == KE_RECOVER) { P->fell++; memcpy(P->prevPos, S->pos, sizeof P->prevPos); P->prevYaw = S->yaw; memcpy(P->prevR, S->R, sizeof P->prevR); camInit(P); }
  if (P->x) kextra_post(P);
  if (!S->won && (P->x ? kextra_time(P) : S->frame / 30.0) >= P->timeLimit) { if (P->mode == KM_TIME || P->mode == KM_EXTRA) S->won = 1; else P->lost = 1; }
  L = in->hasFwd ? fmax(-1, fmin(1, in->fwd - in->turn)) : in->L; R = in->hasFwd ? fmax(-1, fmin(1, in->fwd + in->turn)) : in->R;
  { int input = fabs(L) > 0.2 || fabs(R) > 0.2, stop = S->speed < 0.05, hop = S->flipT > 0, hard = S->brake || S->wheelSpin, sp = hop ? 0 : S->dash ? 2048 : 1024, st;   /* princeAnim in game.js (A253) */
    if (hop || (!input && !S->dash && stop)) { P->walk = 0; sp = 0; } if (hard) sp = 4096;
    P->walkT += sp; if (P->walkT >= 4096) { P->walk = (P->walk + (P->walkT >> 12)) % 4; P->walkT &= 4095; }
    st = hard ? 2 : hop ? 1 : S->dash ? 2 : !input && stop ? 1 : 0;
    if (st != P->face) { P->face = st; P->faceT = P->faceN = 0; } else { static const int V[3] = { 2048, 1024, 4096 }; P->faceT += V[st]; P->faceN = (P->faceN + (P->faceT >> 12)) % 4; P->faceT &= 4095; } }
}
void kplay_cam_cut(KPlay *P) { memcpy(P->prevPos, P->S->pos, sizeof P->prevPos); P->prevYaw = P->S->yaw; memcpy(P->prevR, P->S->R, sizeof P->prevR); camInit(P); }
void kplay_end(KPlay *P) { kextra_end(P); ksim_free(P->S); P->S = NULL; }
