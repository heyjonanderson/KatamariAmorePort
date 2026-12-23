/* The three extra stages around the simulation, after game.js: Pac-Man (rules in kpac.c), Kuma, and Galaga (rules in rules/galaga.inc) */
#ifndef KEXTRA_H
#define KEXTRA_H
#include "kpac.h"
#include "kplay.h"
enum { KX_PAC = 1, KX_KUMA, KX_GALAGA };
typedef struct KExtra {
  int kind, score, nse, stop, waka, musicAt, dots; char se[24][20], bgm[12]; unsigned rnd;     /* se: sounds of this frame; bgm: the music it wants ("" for no change), stop: silence */
  Maze maze; Pac pac; int cur, lastCount;                                                        /* Pac-Man */
  int tek[6], hit, freeze, ntech, techs[3], bonus, tech, st, c, dur, i, p, pd;                   /* Kuma */
  struct Game *gal; int banner, bannerAt, started;                                               /* Galaga: banner is the stage number */
} KExtra;
int  kextra_start(KPlay *P, KFiles *f);
void kextra_pre(KPlay *P, KInput *in);
void kextra_mid(KPlay *P);                 /* right after the simulation */
void kextra_post(KPlay *P);
double kextra_time(const KPlay *P);        /* seconds on the clock */
int  kextra_left(const KPlay *P);          /* dots left in the maze */
void kextra_end(KPlay *P);
#endif
