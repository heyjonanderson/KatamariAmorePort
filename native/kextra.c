#define KJSON_LIB
#include "kjson.c"
#include "kextra.h"
#include <math.h>
#include <stdint.h>
#define KPI 3.14159265358979323846
static KPlay *GP;   /* the run the Galaga rules talk to */
static double rnd01(KExtra *X) { X->rnd = X->rnd * 1103515245u + 12345u; return (X->rnd >> 8 & 0xffffff) / 16777216.0; }
static void say(KExtra *X, const char *n) { if (X->nse < 24) snprintf(X->se[X->nse++], sizeof X->se[0], "%s", n); }
static void music(KExtra *X, const char *n) { snprintf(X->bgm, sizeof X->bgm, "%s", n); }
static void yawRot(double a, double *R) { double c = cos(a), s = sin(a); memset(R, 0, 9 * sizeof *R); R[0] = c; R[2] = -s; R[4] = 1; R[6] = s; R[8] = c; }   /* eulerView(0, a, 0) */
static void show(KObj *o, int on) { if (o->state == KO_MAP && !on) { o->state = KO_XHID; o->hasPpos = 0; } else if (o->state == KO_XHID && on) { o->state = KO_MAP; o->hasPpos = 0; } }
static int is(const KObj *o, const char *n) { return !strcmp(o->info->name, n); }
static void done(KPlay *P) { P->S->won = 1; P->x->stop = 1; say(P->x, "KD_SE_game_20"); }
static Node *load(KFiles *f, const char *name) { size_t n; unsigned char *b = kfiles_read(f, name, &n); Parser p; Node *r; if (!b) return NULL; p.p = (const char *)b; p.end = p.p + n; p.depth = 0; r = parse_value(&p); free(b); return r; }
static const Node *field(const Node *o, const char *k) { size_t i; if (o && o->type == N_OBJ) for (i = 0; i < o->u.obj.n; i++) if (!strcmp(o->u.obj.kv[i].k, k)) return o->u.obj.kv[i].val; return NULL; }
static int count(const Node *n) { return n && n->type == N_ARR ? (int)n->u.arr.n : 0; }
static double numAt(const Node *n, int i) { return i < count(n) && n->u.arr.v[i]->type == N_NUM ? n->u.arr.v[i]->u.num : 0; }

/* ---- Pac-Man ---- */
static int isDot(const KObj *o) { return is(o, "COCKIE") || is(o, "PCOCKIE"); }
int kextra_left(const KPlay *P) { int i, n = 0; for (i = 0; i < P->S->nobjs; i++) { const KObj *o = &P->S->objs[i]; if (o->state == KO_MAP && !o->stopped && isDot(o)) n++; } return n; }
static void pacTier(KExtra *X) { char s[8]; int c = (int)X->pac.cookies, id; if (X->cur == 34) return; id = c < 48 ? 34 : c < 96 ? 35 : c < 144 ? 36 : c < 192 ? 37 : c < 240 ? 38 : 34; X->cur = id; snprintf(s, sizeof s, "s%02d", id - 30); music(X, s); }
static void pacPlace(KPlay *P) {
  KExtra *X = P->x; KObj *O = P->S->objs; int v[16], i, j; kpac_shown(&X->pac, v);
  for (i = 0; i < 4; i++) { double x, z, a, face; kpac_pose(&X->maze, &X->pac.ghosts[i], &x, &z, &a, &face); for (j = i; j < 16; j += 4) { KObj *o = &O[j]; if (o->state != KO_MAP && o->state != KO_XHID) continue; o->hasPpos = o->state == KO_MAP; if (o->hasPpos) memcpy(o->ppos, o->pos, sizeof o->ppos); o->pos[0] = x; o->pos[2] = -z; yawRot(face + KPI, o->rot); o->top = o->pos[1] + o->hi[1]; } }
  for (j = 0; j < 16; j++) show(&O[j], v[j]);
}
static int pacStart(KPlay *P, KFiles *f) {
  KExtra *X = P->x; KSim *S = P->S; const Node *n, *e; Node *r = load(f, "data/S007/maze.json"); int i; if (!r || S->nobjs < 28) { if (r) free_node(r); return 0; } n = field(r, "nodes"); e = field(r, "edges"); X->maze.nnodes = count(n); X->maze.nedges = count(e); X->maze.nodes = calloc((size_t)X->maze.nnodes * 2 + 2, sizeof(double)); X->maze.edges = calloc((size_t)X->maze.nedges * 2 + 2, sizeof(int));
  for (i = 0; i < X->maze.nnodes; i++) { X->maze.nodes[i*2] = numAt(n->u.arr.v[i], 0); X->maze.nodes[i*2+1] = numAt(n->u.arr.v[i], 1); } for (i = 0; i < X->maze.nedges; i++) { X->maze.edges[i*2] = (int)numAt(e->u.arr.v[i], 0); X->maze.edges[i*2+1] = (int)numAt(e->u.arr.v[i], 1); } free_node(r); if (X->maze.nedges < 0x58) return 0;
  kpac_create(&X->pac, &X->maze, X->rnd); for (i = 0; i < 16; i++) S->objs[i].noPick = i < 4 || i >= 12; for (i = 16; i <= 20; i++) show(&S->objs[i], 0); for (i = 25; i <= 27; i++) { S->objs[i].noPick = 1; show(&S->objs[i], 0); }
  S->pickRaw = S->noClimbAll = S->noWallCrumble = 1; X->dots = kextra_left(P); pacPlace(P); X->musicAt = 120; say(X, "s00"); return 1;
}
static void pacPre(KPlay *P) {
  KExtra *X = P->x; Pac *A = &X->pac; KSim *S = P->S; int i, hit = 0;
  if (fabs(trunc(S->pos[2])) <= 16 && (S->pos[0] < -KPAC_TUNNEL || S->pos[0] >= KPAC_TUNNEL)) { int l = S->pos[0] < 0; S->pos[0] = l ? 140 : -140; S->yaw = l ? -1.57 : 1.57; kplay_cam_cut(P); }   /* the side tunnel */
  if (A->stun == 0) { A->blinkOff = 0; for (i = 0; i < 4; i++) if (kpac_touch(A, i, S->pos, S->objs[i].pos)) hit = 1;
    if (hit) { int n = 0, k, j; say(X, "s15"); A->stun = KPAC_STUN; S->ctrlOff = (int)KPAC_STUN; for (i = 0; i < S->nobjs; i++) if (S->objs[i].state == KO_BALL && is(&S->objs[i], "COCKIE")) n++;
      if (n) { k = kpac_drop(n); A->score -= 10 * k; for (i = 0; i < S->nobjs; i++) { KObj *o = &S->objs[i]; if (o->state != KO_BALL || !is(o, "COCKIE")) continue; o->stopLand = 1; for (j = 0; j < S->nattached; j++) if (S->attached[j] == o) break; if (j < S->nattached) ksim_crumble_one(S, j, 1); say(X, "KD_SE_game_05"); if (--k < 1) break; } } } }
  else { A->stun--; A->blinkOff = ((int)(A->stun / 10) & 1) == 1; }
  S->noPick = A->stun > 0; for (i = 0; i < 4; i++) if (kpac_step(A, &A->ghosts[i]) && A->fright > 30) music(X, "s09"); pacPlace(P); for (i = 0; i < 4; i++) { int s = S->objs[21+i].state; A->pel[i] = s != KO_MAP && s != KO_XHID; }
}
static void pacPost(KPlay *P) {
  KExtra *X = P->x; Pac *A = &X->pac; KSim *S = P->S; int i, fresh = 0; for (i = 0; i < 4; i++) { int s = S->objs[21+i].state; if (!A->pel[i] && s != KO_MAP && s != KO_XHID) { show(&S->objs[17+i], 1); kpac_power(A); fresh = 1; music(X, "s09"); } }
  if (A->stun == 0 && !fresh && kpac_tick(A)) { X->cur = 0; pacTier(X); } if (X->lastCount < A->cookies && A->fright == 0) pacTier(X); X->lastCount = (int)A->cookies;
  for (i = 4; i < 12; i++) { KObj *o = &S->objs[i]; if (o->state != KO_BALL) continue; ksim_unstick(S, o); S->picked--; o->state = KO_XHID; o->hasPpos = 0; kpac_eat(A); A->ghosts[i % 4].st = 2; music(X, "s10"); }
  X->score = (int)(A->score + A->mscore); if (X->musicAt >= 0 && S->frame >= X->musicAt) { X->musicAt = -1; X->cur = 0; pacTier(X); } if (X->dots && kextra_left(P) == 0) done(P);
}
static void pacPick(KExtra *X, const char *n) { static const char *const N[7] = { "COCKIE", "PCOCKIE", "CHERRY", "BERRY", "ORANGE", "APPLE", "MELON" }; static const int PTS[7] = { 10, 100, 800, 800, 800, 800, 800 }; int k; for (k = 0; k < 7; k++) if (!strcmp(n, N[k])) { X->pac.score += PTS[k]; if (!k) { X->pac.cookies++; say(X, X->waka ? "s12" : "s11"); X->waka = !X->waka; } else if (k >= 2) say(X, "s03"); } }

/* ---- Kuma: six kinds of trick items, and the statue ends the run ---- */
static const int TEK[6] = { 4, 8, 12, 13, 18, 22 }, TEKMIN[6] = { 8, 8, 8, 10, 10, 10 };
static int tekOf(const KSim *S, const KInfo *f) { int i, n = (int)(f - S->infos); for (i = 0; i < 6; i++) if (TEK[i] == n) return i; return -1; }
static int tekScore(KExtra *X) {
  static const int DB[12][3] = { {400,0,1},{800,0,2},{1000,1,2},{1600,1,3},{1200,2,1},{1600,2,3},{2000,2,5},{2000,4,2},{2400,5,2},{3200,5,1},{4800,5,3},{6400,5,4} }, TR[7][4] = { {1600,0,1,3},{3200,0,2,1},{4000,1,2,3},{4800,2,1,3},{8000,4,2,1},{9600,5,2,1},{12800,5,1,3} };
  int c[6], n, i, sc = 0; memcpy(c, X->tek, sizeof c); X->ntech = X->bonus = 0; for (n = 0; n < 3; n++) { int b = -1, run = 0; for (i = 0; i < 6; i++) if (c[i] >= run && c[i] >= TEKMIN[i]) { b = i; run = c[i]; } if (b < 0) break; X->techs[X->ntech++] = b; c[b] = 0; } for (i = 0; i < X->ntech; i++) sc += (1 << X->techs[i]) * 200;
  if (X->ntech == 3) for (i = 0; i < 7; i++) if (TR[i][1] == X->techs[0] && TR[i][2] == X->techs[1] && TR[i][3] == X->techs[2]) { X->bonus = 3; return sc + TR[i][0]; } if (X->ntech >= 2) for (i = 0; i < 12; i++) if (DB[i][1] == X->techs[0] && DB[i][2] == X->techs[1]) { X->bonus = 2; return sc + DB[i][0]; } return sc;
}
static void tekPost(KPlay *P) {
  KExtra *X = P->x; KSim *S = P->S; int i; if (!X->hit) { double R = S->diam / 2; for (i = 0; i < S->nobjs; i++) { KObj *o = &S->objs[i]; double x, y, z; if (o->state != KO_MAP || !is(o, "HEIHACHI")) continue; x = o->pos[0] - S->pos[0]; y = o->pos[1] - S->pos[1]; z = o->pos[2] - S->pos[2]; if (sqrt(x*x + y*y + z*z) > R + o->maxlen) continue;
      X->hit = 1; X->freeze = S->frame; X->tech = tekScore(X); X->score = X->tech + (P->timeLimit < 1e9 ? (int)floor(fmax(0, P->timeLimit - S->frame / 30.0)) * 50 : 0); if (X->ntech || S->diam * 10 >= o->catchMm) ksim_attach(S, o); X->st = 2; X->c = 0; X->dur = X->ntech ? 31 : 1; X->i = 0; X->p = 15; say(X, "kuma_down"); break; } }
  if (X->st == 2) { int n; if (++X->c < 29 || X->c < X->dur) return; n = (X->ntech > 1 ? X->ntech : 1) + (X->bonus > 0 ? X->bonus - 1 : 0); X->pd = n == 1 ? 1 : n + 1; X->st = 3; X->i = 0; X->p = 15; say(X, X->tech ? "kuma_waza01" : "kuma_dm_l_02"); return; }
  if (X->st == 3 && --X->p <= 0) { int k = X->i++; const char *a = X->bonus == 2 ? "kuma_at_m_02" : NULL, *s; X->p = 15; if (X->i >= X->pd) { X->st = 4; done(P); return; } s = k == 0 ? "kuma_waza02" : k == 1 ? X->ntech == 2 ? a : "kuma_waza03" : k == 2 ? X->bonus == 3 ? "kuma_at_m_03" : a : NULL; if (s) say(X, s); if (k == 3) X->p = 60; }
}

/* ---- Galaga ---- */
#define GO(i) (GP->S->objs[i])
static int stuck[256], nstuck, att_mono[256], att_type[256], natt;
static int in_stuck(int m) { return GO(m).state == KO_BALL; }
static void gather(void) { int i; nstuck = 0; for (i = 0; i < GP->S->nattached && nstuck < 256; i++) if (GP->S->attached[i]->state == KO_BALL) stuck[nstuck++] = (int)(GP->S->attached[i] - GP->S->objs); }
static int typeOf(int m) { return (int)(GO(m).info - GP->S->infos) + 1; }
static void put(int i, double x, double z, double a, double sc) { KObj *o = &GO(i); o->pos[0] = x; o->pos[2] = -z; yawRot(a, o->rot); o->sc = sc; }
static void ctx_show(int i, int on) { show(&GO(i), on); }
static void ctx_place(int i, double x, double z, double a) { KObj *o = &GO(i); if (o->state != KO_MAP && o->state != KO_XHID) return; o->hasPpos = o->state == KO_MAP; if (o->hasPpos) memcpy(o->ppos, o->pos, sizeof o->ppos); put(i, x, z, -a, 0); }
static int ctx_att_count(void) { gather(); return nstuck; }
static void ctx_attached(void) { int i; gather(); natt = nstuck; for (i = 0; i < natt; i++) { att_mono[i] = stuck[i]; att_type[i] = typeOf(stuck[i]); } }
static void ctx_drop(double f);
static void ctx_beam_place(double x, double z) { show(&GO(124), 1); GO(124).hasPpos = 0; put(124, x, z, KPI, 1); }
static void ctx_beam_off(void) { static const int I[4] = { 124, 136, 137, 138 }; int i; for (i = 0; i < 4; i++) show(&GO(I[i]), 0); }
static void ctx_tractor(double x, double z) { int i; for (i = 136; i <= 138; i++) { show(&GO(i), 1); GO(i).hasPpos = 0; put(i, x, z, 0, 0.5); } }
static void ctx_take_off(int m);
static void ctx_release(int *list, int n) { KSim *S = GP->S; int i; for (i = 0; i < n; i++) { KObj *o = &GO(list[i]); double a = rnd01(GP->x) * 2 * KPI, R = S->diam / 2; o->state = KO_MAP; o->stopped = 0; o->hasPpos = 0; o->pos[0] = S->pos[0] + cos(a) * R * 0.8; o->pos[1] = 2.851; o->pos[2] = S->pos[2] + sin(a) * R * 0.8; yawRot(a, o->rot); memcpy(o->rotHome, o->rot, sizeof o->rot); o->hasHome = 1; o->top = o->pos[1] + o->hi[1]; } }
static void ctx_cap(int i, double x, double z, double s) { KObj *o; if (139 + i >= GP->S->nobjs) return; o = &GO(139 + i); if (s <= 0) { show(o, 0); return; } show(o, 1); o->hasPpos = 0; put(139 + i, x, z, 0, s); }
#include "rules/galaga.inc"
static void outOfGame(int m) { int i; for (i = 0; i < 40; i++) if (GP->x->gal->slots[i].mono == m) { GP->x->gal->slots[i].dropped = 1; GP->x->gal->slots[i].lives = 0; break; } }
static void ctx_take_off(int m) { KSim *S = GP->S; int k; for (k = 0; k < S->nattached; k++) if (S->attached[k] == &GO(m)) break; if (k == S->nattached) return; ksim_take_off(S, k); outOfGame(m); GO(m).state = KO_XHID; GO(m).pos[0] = 1000; GO(m).pos[2] = -1000; }
static void ctx_drop(double f) { KSim *S = GP->S; int k, i, j; gather(); if (!nstuck) return; k = (int)floor(nstuck * f); if (k < 1) k = 1; for (i = nstuck - 1; i > 0; i--) { int t; j = (int)(rnd01(GP->x) * (i + 1)); t = stuck[i]; stuck[i] = stuck[j]; stuck[j] = t; } for (i = 0; i < k; i++) { KObj *o = &GO(stuck[i]); outOfGame(stuck[i]); o->stopLand = 1; for (j = 0; j < S->nattached; j++) if (S->attached[j] == o) { ksim_crumble_one(S, j, 1); break; } } }
static void flat(const Node *n) { int i; for (i = 0; i < count(n); i++) if (n->u.arr.v[i]->type == N_ARR) flat(n->u.arr.v[i]); else addnum(numAt(n, i)); }
static int galStart(KPlay *P, KFiles *f) {
  KSim *S = P->S; int i, j; if (S->nobjs < 143) return 0;
  if (!nnums) { static const char *const K[2] = { "entryOff", "diveOff" }, *const T[2] = { "t89e20", "t89e28" }; Node *r = load(f, "data/S021/galaga.json"); const Node *n; if (!r) return 0; n = field(r, "paths"); addnum(count(n)); for (i = 0; i < count(n); i++) { addnum(count(n->u.arr.v[i])); flat(n->u.arr.v[i]); } n = field(r, "sin"); addnum(count(n)); flat(n); for (i = 0; i < 2; i++) { n = field(r, K[i]); addnum(count(n)); flat(n); }
    n = field(r, "rows"); addnum(count(n)); for (i = 0; i < count(n); i++) { const Node *s = n->u.arr.v[i]; addnum(count(s)); for (j = 0; j < count(s); j++) { addnum(count(s->u.arr.v[j])); flat(s->u.arr.v[j]); } } for (i = 0; i < 2; i++) { n = field(r, T[i]); addnum(count(n)); flat(n); } free_node(r); init_form(); parse_data(); }
  for (i = 0; i < S->nobjs; i++) { S->objs[i].noPick = i >= 120; if (i >= 120) S->objs[i].catchMm = 0; show(&S->objs[i], 0); } S->pickRaw = S->noClimbAll = 1; P->x->gal = game_create(&D, 1); return P->x->gal != NULL;
}
static void galPre(KPlay *P, KInput *in) {
  KExtra *X = P->x; KSim *S = P->S; Game *G = X->gal; int i; double x = fmax(-1, fmin(1, P->steer)), pw = fabs(x) < 0.3 ? 0 : (fabs(x) - 0.3) / 0.7, side = pw > 0 ? x > 0 ? -1 : 1 : 0, w = 0.6 * side * fmax(0, fmin(1, (pw - 0.35) / 0.45));
  if (!X->started) { X->started = 1; say(X, "galaga_11"); X->banner = 1; X->bannerAt = S->frame; } for (i = 0; i < S->nobjs; i++) if (S->objs[i].state == KO_MAP && !S->objs[i].hasPath) S->objs[i].hasPpos = 0;
  game_step(G, S->pos[0], PLAYER_Z, S->diam);
  for (i = 0; i < G->nev; i++) switch (G->ev[i]) { case 0: say(X, "galaga_19"); break; case 1: say(X, "galaga_05"); break; case 3: say(X, "galaga_17"); break; case 4: say(X, "galaga_23"); break; case 5: say(X, "galaga_09"); break; case 6: say(X, "galaga_04"); break; case 7: done(P); break; case -1: if (G->stage > 1 && G->stage < 4) { say(X, G->stage == 2 ? "galaga_13" : "galaga_20"); X->banner = G->stage; X->bannerAt = S->frame; } break; default: break; } G->nev = 0;
  P->swing = w != 0 && (P->swing == 0 || (w > 0) == (P->swing > 0)) ? P->swing + fmax(-0.15, fmin(0.15, w - P->swing)) : 0; if (side != 0) S->yaw = side > 0 ? KPI / 2 : -KPI / 2; memset(in, 0, sizeof *in); in->tap = -1; in->hasFwd = 1; in->fwd = pw;
}
static void galMid(KPlay *P) {
  static const double LIM = 70; KSim *S = P->S; Game *G = P->x->gal; double v = 0, d; int k; S->yaw = 0; P->prevYaw = 0; if (S->pos[0] > LIM) { S->pos[0] = LIM; if (S->v[0] > 0) S->v[0] = 0; } else if (S->pos[0] < -LIM) { S->pos[0] = -LIM; if (S->v[0] < 0) S->v[0] = 0; } S->pos[2] = -60; S->v[1] = 0;
  if (G->has_lockX) { d = G->lockX - S->pos[0]; S->pos[0] += (d > 0 ? 1 : d < 0 ? -1 : 0) * fmin(fabs(d), fmax(fabs(d) * 0.12, 0.4)); S->v[0] = 0; } else if (G->has_pushX) { d = G->pushX - S->pos[0]; S->pos[0] += (d > 0 ? 1 : d < 0 ? -1 : 0) * (fabs(d) <= 4 ? fabs(d) : fmax(fabs(d) * 0.6, 2)); if (S->v[0] * d < 0) S->v[0] = 0; }
  for (k = 0; k < 5; k++) { const KInfo *f = &S->infos[POOLMAP[k] - 1]; v += f->boxvol * f->addRatio * G->pool[k]; } ksim_set_vvol(S, fmax(0, v) * ksim_add_ratio(S));
}
static void galPost(KPlay *P) { double s = 0; int i, n = 0, t; gather(); for (i = 0; i < nstuck; i++) if ((t = typeOf(stuck[i])) <= 5) { s += TV[t]; n++; } P->x->score = (int)(tier(n) + s + P->x->gal->bonus); }

/* ---- all three ---- */
int kextra_start(KPlay *P, KFiles *f) {
  int st = atoi(P->stage + 1); KExtra *X = P->x = calloc(1, sizeof *X); static unsigned seed = 7; if (!X) return 0; X->kind = st == 7 ? KX_PAC : st == 14 ? KX_KUMA : KX_GALAGA; X->musicAt = -1; X->rnd = seed += 7919; GP = P; if (X->kind == KX_PAC) return pacStart(P, f); if (X->kind == KX_GALAGA) { P->timeLimit = 1e9; return galStart(P, f); }
  { int i; for (i = 0; i < P->S->nobjs; i++) if (tekOf(P->S, P->S->objs[i].info) >= 0) P->S->objs[i].keep = 1; } return 1;
}
void kextra_pre(KPlay *P, KInput *in) { GP = P; P->x->nse = P->x->stop = 0; P->x->bgm[0] = 0; if (P->x->kind == KX_PAC) pacPre(P); else if (P->x->kind == KX_GALAGA) galPre(P, in); else if (P->x->hit) { memset(in, 0, sizeof *in); in->tap = -1; } }
void kextra_mid(KPlay *P) { if (P->x->kind == KX_GALAGA) galMid(P); }
void kextra_post(KPlay *P) {
  KSim *S = P->S; KExtra *X = P->x; int i, k; for (i = 0; i < S->nev; i++) if (S->ev[i].type == KE_PICKUP) { if (X->kind == KX_PAC) pacPick(X, S->ev[i].o->info->name); else if (X->kind == KX_KUMA && (k = tekOf(S, S->ev[i].o->info)) >= 0) X->tek[k]++; }
  if (X->kind == KX_PAC) pacPost(P); else if (X->kind == KX_KUMA) tekPost(P); else galPost(P);
}
double kextra_time(const KPlay *P) { return (P->x->hit ? P->x->freeze : P->S->frame) / 30.0; }
void kextra_end(KPlay *P) { if (!P->x) return; free(P->x->maze.nodes); free(P->x->maze.edges); free(P->x->gal); free(P->x); P->x = NULL; }
