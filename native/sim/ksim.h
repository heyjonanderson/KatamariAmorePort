/* The game's simulation core in C: the same code as sim.js, line by line, checked frame by frame against it (check_sim.js).
 * Units: cm, 30 frames a second. View space (y up, z mirrored), as in sim.js. No drawing, no files, no globals. */
#ifndef KSIM_H
#define KSIM_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct KInfo {               /* one kind of object (play.json info) */
  const char *name, *model, *label; double lo[3], hi[3], boxvol, volRatio, addRatio, animSpeed, pathSpeed; int hasAnim, pathNo, nibi, nframes; double (*ibi)[3]; const char **frames; int catchSe, catchEvery;   /* catchSe: the sound of this kind when caught, -1 for none. frames: models of a flip-book object */
} KInfo;
enum { KO_MAP, KO_HIDDEN, KO_FLY, KO_BALL, KO_BURIED, KO_GONE, KO_XHID };   /* KO_XHID: an extra stage has hidden it */
typedef struct KObj {                /* one object of the stage */
  const KInfo *info; int state, layer, near, flyT, hitOff, bnc, born, hasPath, hasPpos, hasHome;
  int noPick, stopLand, stopped, keep, holdSeen;            /* noPick, stopLand, keep: set by the extra stages */
  double pos[3], rot[9], ppos[3], rotHome[9], lo[3], hi[3], catchMm, top, maxlen, pathT, aph, sc, lpos[3], lrot[9], addVol, crumbleVol, vel[3], spinAx[3], spinW;
} KObj;
enum { KE_FLIP, KE_DASH, KE_SPIN, KE_BRAKE, KE_CRUSH, KE_WALLCRUSH, KE_BOUNCE, KE_CRUMBLE, KE_PICKUP, KE_WON, KE_IBITSU, KE_RECOVER, KE_LAYER, KE_AREA, KE_SPLASH };
typedef struct { int type, n; double v; const KObj *o; } KEvent;
typedef struct { int hasFwd, hasStick, hasSticks, hasPad, hasP, tap, dash, flip; double fwd, turn, L, R, sx, sz, sticks[2][2], pad[2], P; } KInput;   /* tap: -1 not given. With none of the has flags: L and R */
typedef struct { double startDiam, goal; char set; int noTarget, stopperClimb, noCull; const char *catchMode; } KOpts;   /* 0 or NULL: the stage's own value. set: S story, T time attack, J exact size, E eternal */
typedef struct { double speed, grav, brake[4], r[4], acc[4], oujiZ; } KTab;   /* front, back, side, dash */
typedef struct { double n[3], adj[3], len, r, vec[3], hp[3]; int tag, pt; KObj *mono; } KHit;   /* tag: distort point 0 and up, or an edge ray (negative) */
typedef struct { int i, hasN; double p[3], n[3], len; KObj *o; } KPoint;
typedef struct { KHit *h; int n, cap; } KHits;
typedef struct { double back, up, ahead, lookUp, far; } KCam;
typedef struct { double pos[3], sc100, alpha, scale; int age; } KRipple;
typedef struct KGrid KGrid;
typedef struct KSim {
  double pos[3], R[9], v[2], yaw, vy, dy, speed, diam, volume, vvol, startDiam, goal, gNorm[3], brakeEffect, wheelSpd;
  int frame, grounded, won, picked, buried, crumbled, layer, dash, wheelSpin, brake, flyT, fallT, flipT, flipN, dashT, dashCool, hitWater;
  const KInfo *target; KObj *objs; int nobjs; KObj **attached; int nattached; KObj **ibi; int nibi; KEvent *ev; int nev, capev;
  KRipple ripples[10]; int nripples; double waterPos[3];
  /* switches, as in sim.js (all off at the start except climbKeep) */
  int gatePass, dashInf, dashRefill, noCrumble, noWallCrumble, noClimbAll, noReflect, noBrakeCap, noPick, pickRaw, noObjGuard, noPassGuard, noCull, climbLock, climbFast, climbKeep, keepMax, soft, holdNext, lockT; double convMul, lim[2];
  /* the rest is the simulation's own */
  struct { int n, w, dw, dur, fw, forbid, on, spin, start; } dS; int dashLock, dashHeld, dashRep, crushCool, crumbleCool, ctrlOff, flipHeld, rampLift, rippleWait, holdTime, holdIn, noWin;
  struct { int on, top, topT, eff, forbid, gap; double startY, speed, norm[2], len, wallTop; } cw;
  struct { int st, no; double len, posi[3], vec[3], fluidVec[3], rot[9]; } ib;
  int hasReflV, hasReflVy, hasWallN, forceReflect, fastHit, edgeHit; double reflV[2], reflVy, hitWallN[3], flipYaw0;
  struct { int wc; double n[2]; } hold[3]; int nhold;
  KPoint dpts[32]; int ndpts; KHits ground, wall; KObj **monos; int nmonos; double total[3], adjW[3];
  int objGuard, passFix, fastFrames;
  double grid, speedLimit, jump[4], recover[5]; int hasRecover;
  double *tab; int ntab, wtab; double *grav; int ngrav; double *addv; int naddv; double *cam; int ncam, wcam; double *stop; int nstop; double *until; int nlayers;
  double *(*spl); int *nspl; int nsplines; unsigned char erased[256], noClimbKind[256];
  KGrid *G, *hit; float *camhit; int ncamhit; float *water, *waterBB; int nwater;
  KInfo *infos; int ninfos; void *json;
} KSim;

KSim *ksim_create(const char *playJson, size_t len, const KOpts *o);
void ksim_step(KSim *S, const KInput *in);
void ksim_pad(double right, double up, double q[4]);                             /* the touch stick as two sticks: lx lz rx rz */
void ksim_free(KSim *S);
void ksim_path_reset(KSim *S);                                /* moving objects back to the start of their paths */
void ksim_table(const KSim *S, KTab *t);
int  ksim_cam_row(const KSim *S);
int  ksim_cam_next(const KSim *S, int cur);
KCam ksim_cam(const KSim *S, int row);
int  ksim_ray(const KSim *S, const double o[3], const double d[3], double maxT, int oneSided, double *t);   /* camera ray against the collision mesh */
int  ksim_floor(const KSim *S, double x, double z, double yMax, double *y);     /* height of the drawn ground */
int  ksim_hit_floor(KSim *S, double x, double z, double yMax, double *y);       /* height of the collision floor */
void ksim_attach(KSim *S, KObj *o);                           /* force a pickup */
void ksim_unstick(KSim *S, KObj *o);                           /* off the ball's lists, nothing else changes */
KObj *ksim_take_off(KSim *S, int i);                          /* Galaga beam: object i leaves the ball */
void ksim_crumble_one(KSim *S, int i, double power);
void ksim_set_vvol(KSim *S, double v);
double ksim_add_ratio(const KSim *S);                         /* the size table's factor for added volume at this size */
double ksim_mission(const KSim *S, const char *name, int i, double none);   /* a number from the stage's mission data (play.json mis): name, or name and index */
#ifdef __cplusplus
}
#endif
#endif
