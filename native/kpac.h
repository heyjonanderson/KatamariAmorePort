/* The rules of the Pac-Man extra stage (S007): ghosts, the eyes' way home, the power time, hits, and score. pacman.js in C; node numbers and addresses are explained there */
#ifndef KPAC_H
#define KPAC_H
#include <stdint.h>
#define KPAC_HIT_DIST 10.0
#define KPAC_FRIGHT 600.0   /* frames */
#define KPAC_STUN 90.0
#define KPAC_TUNNEL 148.0
typedef struct { double *nodes; int nnodes; int *edges; int nedges; } Maze;      /* x z of each node (z is minus the world's z), two node numbers for each edge */
typedef struct { double st; int edge; int dir; double prog; } Ghost;              /* st: 0 walks, 1 frightened, 2 eyes */
typedef struct { Maze *maze; double fright, stun, bonus, score, mscore, cookies; Ghost ghosts[4]; int pel[4]; int blinkOff; uint32_t seed; } Pac;
void kpac_create(Pac *P, Maze *m, unsigned seed);
int  kpac_step(Pac *P, Ghost *g);                                                 /* one frame of a ghost; 1 when eyes reach the house */
void kpac_pose(const Maze *m, const Ghost *g, double *x, double *z, double *ang, double *face);
int  kpac_touch(Pac *P, int i, const double *ball, const double *ghost);          /* 1 when ghost i hurts; it turns round */
void kpac_shown(Pac *P, int *v);                                                  /* which of the 16 ghost objects are drawn */
double kpac_eat(Pac *P);
void kpac_power(Pac *P);
int  kpac_tick(Pac *P);                                                           /* 1 when the power time ends */
int  kpac_drop(int n);                                                            /* how many of n dots a hit costs */
#endif
