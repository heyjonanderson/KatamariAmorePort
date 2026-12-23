/* galaga.js in C with its test host, by the local model, five lines fixed by hand. Same results as the JavaScript over 26,798 commands (llm/native/mkgame.js). To be split like kpac.c when the stage is joined */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include <stdarg.h>

/* ---------- data ---------- */
typedef struct { double *v; size_t n; } Arr;
typedef struct {
  Arr *paths; size_t npaths;
  Arr sin;
  Arr *entryOff; size_t nentry;
  Arr *diveOff; size_t ndive;
  Arr **rows; size_t *nrows; size_t nstages;
  Arr t89e20, t89e28;
} Data;

static Data D;
static double *nums; static size_t nnums = 0, capnums = 0;

static void addnum(double v){
  if (nnums == capnums){ capnums = capnums ? capnums*2 : 4096; nums = realloc(nums, capnums*sizeof(double)); }
  nums[nnums++] = v;
}

static void read_data(const char *path){
  FILE *f = fopen(path, "rb");
  if (!f){ fprintf(stderr,"no data\n"); exit(1); }
  fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
  char *buf = malloc((size_t)sz + 1);
  size_t n = fread(buf, 1, (size_t)sz, f);
  buf[n] = 0; fclose(f);
  size_t i = 0;
  while (i < n){
    char *e; double v = strtod(buf + i, &e);
    if (e == buf + i){ i++; continue; }
    addnum(v); i = (size_t)(e - buf);
  }
  free(buf);
}

static void parse_data(void){
  size_t p = 0;
  size_t np = (size_t)nums[p++];
  D.paths = malloc(np*sizeof(Arr)); D.npaths = np;
  for (size_t i = 0; i < np; i++){ size_t l = (size_t)nums[p++]; Arr a; a.v = &nums[p]; a.n = l; p += l; D.paths[i] = a; }
  { size_t l = (size_t)nums[p++]; D.sin.v = &nums[p]; D.sin.n = l; p += l; }
  size_t ne = (size_t)nums[p++]; D.entryOff = malloc(ne*sizeof(Arr)); D.nentry = ne;
  for (size_t i = 0; i < ne; i++){ Arr a; a.v = &nums[p]; a.n = 4; p += 4; D.entryOff[i] = a; }
  size_t nd = (size_t)nums[p++]; D.diveOff = malloc(nd*sizeof(Arr)); D.ndive = nd;
  for (size_t i = 0; i < nd; i++){ Arr a; a.v = &nums[p]; a.n = 4; p += 4; D.diveOff[i] = a; }
  size_t ns = (size_t)nums[p++]; D.rows = malloc(ns*sizeof(Arr*)); D.nrows = malloc(ns*sizeof(size_t)); D.nstages = ns;
  for (size_t s = 0; s < ns; s++){
    size_t m = (size_t)nums[p++]; Arr *rs = malloc(m*sizeof(Arr)); D.nrows[s] = m;
    for (size_t j = 0; j < m; j++){ size_t l = (size_t)nums[p++]; rs[j].v = &nums[p]; rs[j].n = l; p += l; }
    D.rows[s] = rs;
  }
  { size_t l = (size_t)nums[p++]; D.t89e20.v = &nums[p]; D.t89e20.n = l; p += l; }
  { size_t l = (size_t)nums[p++]; D.t89e28.v = &nums[p]; D.t89e28.n = l; p += l; }
}

/* ---------- constants ---------- */
#define FPS 30
#define PLAYER_Z 60
#define BULLET_SPEED 2
#define BULLET_END_Z 180
#define FIRE_DIAM 16
#define HIT_K 0.75
#define DROP 0.2
#define WINDOW0 0
#define WINDOW1 20
#define BEAM_PATH 0x19
#define BEAM_IDX 8
#define BEAM_REM 210
#define CAP_DX 10
#define CAP_TAKE 0.5
#define REL_KEEP 0.4
#define REL_RET 1.4
#define TRACTOR_DZ 24
#define CAPMA_DZ -16
static const int POOLMAP[5] = {3,5,2,4,1};
static const double TV[6] = {0,100,160,400,100,320};
static double form_x[40], form_z[40];

static void init_form(void){
  for (int i = 0; i < 4; i++){ form_x[i] = (i-1.5)*12; form_z[i] = -120; }
  for (int k = 0; k < 8; k++){ form_x[4+k] = (k-3.5)*12; form_z[4+k] = -100; form_x[12+k] = (k-3.5)*12; form_z[12+k] = -80; }
  for (int k = 0; k < 10; k++){ form_x[20+k] = (k-4.5)*12; form_z[20+k] = -60; form_x[30+k] = (k-4.5)*12; form_z[30+k] = -40; }
}

static int32_t to_i32(double x){
  double t = trunc(x);
  if (isnan(t)) return 0;
  int64_t n = (int64_t)t;
  return (int32_t)(uint32_t)(uint64_t)n;
}
static uint32_t to_u32(double x){
  double t = trunc(x);
  if (isnan(t)) return 0;
  int64_t n = (int64_t)t;
  return (uint32_t)(uint64_t)n;
}

/* ---------- host state ---------- */
static int shown[140];
static double posx[140], posz[140], posa[140];
static int *stuck; static int nstuck = 0, capstuck = 0;
static double sum;

static void note(double x){ sum = fmod(sum*31.0 + floor(x*64.0 + 0.5), 1000000007.0); }

static int in_stuck(int m){ for (int i = 0; i < nstuck; i++) if (stuck[i] == m) return 1; return 0; }
static void push_stuck(int m){
  if (nstuck == capstuck){ capstuck = capstuck ? capstuck*2 : 256; stuck = realloc(stuck, capstuck*sizeof(int)); }
  stuck[nstuck++] = m;
}

static void ctx_show(int i, int on){ shown[i] = on ? 1 : 0; note(1); note((double)i); note(on ? 1 : 0); }
static void ctx_place(int i, double x, double z, double a){ posx[i]=x; posz[i]=z; posa[i]=a; note(2); note((double)i); note(x); note(z); note(a); }
static int ctx_att_count(void){ return nstuck; }

static int att_mono[8192], att_type[8192]; static int natt = 0;
static void ctx_attached(void){
  natt = 0;
  for (int i = 0; i < nstuck; i++){ att_mono[natt] = stuck[i]; att_type[natt] = (int)fmod((double)stuck[i], 5.0) + 1; natt++; }
}
static void ctx_drop(double f){
  int n = (int)ceil((double)nstuck * f);
  if (n < 0) n = 0;
  if (n > nstuck) n = nstuck;
  for (int i = n; i < nstuck; i++) stuck[i-n] = stuck[i];
  nstuck -= n;
  note(3); note((double)n);
}
static void ctx_beam_place(double x, double z){ note(4); note(x); note(z); }
static void ctx_beam_off(void){ note(5); }
static void ctx_tractor(double x, double z){ note(6); note(x); note(z); }
static void ctx_take_off(int m){
  int idx = -1;
  for (int i = 0; i < nstuck; i++) if (stuck[i] == m){ idx = i; break; }
  if (idx < 0) idx = nstuck - 1;
  if (idx >= 0){ for (int i = idx; i < nstuck-1; i++) stuck[i] = stuck[i+1]; nstuck--; }
  note(7); note((double)m);
}
static void ctx_release(int *list, int n){
  note(8); note((double)n);
  for (int i = 0; i < n; i++) if (!in_stuck(list[i])) push_stuck(list[i]);
}
static void ctx_cap(int i, double x, double z, double s){ note(9); note((double)i); note(x); note(z); note(s); }

/* ---------- game ---------- */
typedef struct { int id; double x, y, ang; int idx; int spd, turn; int rem; int tick; int on; } Path;
typedef struct { double x, z, ang; } Placed;
typedef struct { int monos[8]; int count, remaining, kind; } Group;
typedef struct { int on; double x, z, tx, tz; int mono, owner; } Bullet;
typedef struct { int on, cap; int t; double x, z; int boss; int list[0x77]; int nlist; int types[0x77]; int ntypes; double cnt[5]; int has_frz; double frz; } Beam;
typedef struct { int i, st, lives; double *row; Path pi; int has_pi; double x, z, ang, ox, oz, f65; int stage0, grp, beam, dropped, mono, doff, wasAtt; } Slot;
typedef struct { int on; double n; } Timer;

typedef struct Game {
  Data *D; int stage;
  Group groups[10]; Slot slots[40]; Bullet bullets[4]; Beam beams[4]; Timer timers[44];
  double pool[5]; double bonus; int pat, par; int frame;
  int has_lockX; double lockX; int has_pushX; double pushX;
  uint32_t rs; int ev[8192]; int nev;
} Game;

static Game *Gm = NULL;

static double rng_next(Game *G){
  uint32_t s = G->rs = G->rs + 0x6D2B79F5u;
  uint32_t t = s;
  uint32_t a = t ^ (t >> 15);
  uint32_t b = (uint32_t)(a * (t | 1u));
  t = b; t ^= t + (uint32_t)((t ^ (t >> 7)) * (t | 61u));
  uint32_t r = t ^ (t >> 14);
  return (double)r / 4294967296.0;
}

static Path path_init(Data *D, int id){
  if (id < 0) id = 0;
  if (id > 25) id = 25;
  Arr *w = &D->paths[id];
  Path p;
  p.id = id; p.x = w->v[0]*65536.0; p.y = w->v[1]*65536.0; p.ang = w->v[2];
  p.idx = 3; p.spd = 0; p.turn = 0; p.rem = 0; p.tick = 0; p.on = 1;
  return p;
}

static void path_step(Data *D, Path *p){
  if (!p->on) return;
  int move = 0;
  if (p->rem == 0){
    Arr *pa = &D->paths[p->id];
    int idx = p->idx++;
    int32_t w = to_i32(pa->v[idx]);
    p->spd = (w >> 16) & 0xff;
    p->turn = (w << 16) >> 24;
    int ticks = w & 0xff;
    if (p->spd == 0xff) p->on = 0;
    else { p->rem = ticks; if (ticks != 0) move = 1; }
  } else move = 1;
  if (move){
    p->ang = (double)(to_i32(p->ang - (double)p->turn) & 0x3ff);
    int a2 = ((int)p->ang + 0x100) & 0x3ff;
    double sa = D->sin.v[(int)p->ang], sb = D->sin.v[a2];
    double A = fabs(sa), B = fabs(sb);
    double dx, dy;
    if (A <= B){ dx = (a2 >= 0x201 ? -65536.0 : 65536.0); dy = trunc(sa*65536.0/B); }
    else { dx = trunc(sb*65536.0/A); dy = ((int)p->ang >= 0x201 ? -65536.0 : 65536.0); }
    int n = ((p->tick & 1) == 0) ? ((p->spd >> 4) & 0xf) : (p->spd & 0xf);
    p->x += (double)n * dx; p->y -= (double)n * dy; p->rem--;
  }
  p->tick++;
}

static Placed place(Path *p, int rot, int fx, int fy, Arr *off, double so0, double so1){
  double X = (p->x/65536.0 - 112.0)*1.25;
  double Y = (p->y/65536.0 - 144.0)*-1.25;
  double a = p->ang * 2.0 * M_PI / 1024.0;
  if (rot){ double t = X; X = Y; Y = -t; a += 4.71238899230957; }
  if (fx){ X = -X; a = M_PI - a; }
  if (fy){ Y = -Y; a = -a; }
  a += M_PI/2.0;
  Placed r;
  r.x = X*off->v[0] + off->v[2] + so0;
  r.z = Y*off->v[1] + off->v[3] + so1;
  r.ang = a;
  return r;
}

static double cap_scale(int t){
  double d = (double)t;
  if (d < 60) return 0;
  if (d >= 180) return 0.5;
  return floor((d - 60.0)/30.0)/10.0 + 0.1;
}

static void push_ev(Game *G, int code){ if (G->nev < 8192) G->ev[G->nev++] = code; }

static void init_stage(Game *G, int st){
  Data *D = G->D;
  Arr *rows = D->rows[st-1];
  G->stage = st;
  for (int i = 0; i < 10; i++){ G->groups[i].count = 0; G->groups[i].remaining = 0; G->groups[i].kind = -1; }
  for (int i = 0; i < 4; i++){ Bullet *b = &G->bullets[i]; b->on = 0; b->x = 0; b->z = 0; b->tx = 0; b->tz = 0; b->mono = 120+i; b->owner = -1; }
  int beam = 0;
  for (int i = 0; i < 4; i++){
    Beam *b = &G->beams[i];
    b->on = 0; b->cap = 0; b->t = 0; b->x = 0; b->z = 0; b->boss = -1;
    b->nlist = 0; b->ntypes = 0; b->has_frz = 0; b->frz = 0;
    for (int k = 0; k < 5; k++) b->cnt[k] = 0;
  }
  for (int k = 0; k < 5; k++) G->pool[k] = 0;
  ctx_beam_off();
  for (int i = 0; i < 4; i++) ctx_cap(i, 0, 0, 0);
  for (int i = 0; i < 40; i++){
    double *row = rows[i].v;
    Slot *sl = &G->slots[i];
    sl->i = i; sl->st = 0; sl->lives = 3; sl->row = row; sl->has_pi = 0;
    sl->x = 1000; sl->z = 1000; sl->ang = 0; sl->ox = 0; sl->oz = 0; sl->f65 = 1;
    sl->stage0 = st-1; sl->grp = i >> 3;
    sl->beam = (row[6] == 0) ? beam++ : -1;
    sl->dropped = 0; sl->mono = to_i32(row[7]); sl->doff = 0; sl->wasAtt = 0;
    ctx_show(sl->mono, 0);
    ctx_place(sl->mono, 1000, 1000, 0);
  }
  for (int i = 0; i < 4; i++) ctx_show(120+i, 0);
  if (st == 2){
    int kinds[10] = {2,2,4,2,3,4,5,5,5,4};
    for (int i = 0; i < 40; i++){
      Group *g = &G->groups[i >> 2];
      if (g->count < 8){ g->monos[g->count++] = G->slots[i].mono; g->remaining++; }
    }
    for (int k = 0; k < 10; k++) G->groups[k].kind = kinds[k];
  }
  double unit = (st == 2 ? 10 : 5) * FPS;
  for (int i = 0; i < 40; i++){
    G->timers[i].on = 1;
    G->timers[i].n = (double)(i >> 3)*unit + trunc(rows[i].v[2]*FPS/50.0);
  }
  for (int i = 40; i < 44; i++){ G->timers[i].on = 0; G->timers[i].n = 0; }
  if (((st | 2)) == 3){ G->timers[0x28].on = 1; G->timers[0x28].n = unit*5.0; }
  push_ev(G, -1); /* 'stage' is not in EV: indexOf = -1 */
}

static double group_remove(Game *G, int mono){
  double bonus = 0;
  for (int i = 0; i < 10; i++){
    Group *g = &G->groups[i];
    for (int k = 0; k < g->count; k++) if ((double)g->monos[k] == (double)mono){ g->monos[k] = -1; g->remaining--; }
    if (g->remaining < 1){
      if (g->kind >= 0) bonus = G->D->t89e20.v[g->kind];
      g->kind = -1; g->count = 0; g->remaining = 0;
    }
  }
  return bonus;
}

static void dissolve(Game *G, int mono){
  for (int i = 0; i < 10; i++){
    Group *g = &G->groups[i];
    int found = 0;
    for (int k = 0; k < g->count; k++) if (g->monos[k] == mono){ found = 1; break; }
    if (found){ g->kind = -1; g->count = 0; g->remaining = 0; }
  }
}

static void start_dive(Game *G, Slot *sl, int mode){
  Data *D = G->D;
  double *row = sl->row;
  sl->st = 4; sl->f65 = 0;
  int id, off;
  if (mode == 1){ id = 2; off = 2; }
  else if (mode == 2){ id = 1; off = 1; }
  else if (mode == 3){ id = 0x19; off = 3; }
  else { id = to_i32(row[3]); off = (row[3] < 4) ? to_i32(row[3]) : 3; }
  sl->pi = path_init(D, id); sl->has_pi = 1; sl->doff = off;
  int r4 = to_i32(row[4]);
  Placed st = place(&sl->pi, 0, r4 & 1, (r4 >> 8) & 1, &D->diveOff[off], 0, 0);
  sl->ox = sl->x - st.x; sl->oz = sl->z - st.z;
}

static int free_slot(Game *G, Slot *sl){
  (void)G;
  return sl->st == 3 && sl->lives > 0 && !in_stuck(sl->mono) && !sl->dropped;
}

static void collect(Game *G, int *list, int *nl, int max, int cls, int has_par, int par){
  for (int i = 0; i < 40; i++){
    if (*nl >= max) return;
    Slot *sl = &G->slots[i];
    if (free_slot(G, sl) && sl->row[6] == (double)cls && (!has_par || ((to_i32(sl->row[4]) & 1) == par)))
      list[(*nl)++] = sl->i;
  }
}

static int beam_dive(Game *G, Slot *sl){
  return (double)(4 - sl->lives) == G->D->t89e28.v[G->stage*4 + (sl->beam & 3)];
}

static void group_add(Game *G, int *monos, int n, int kind){
  Group *g = NULL;
  for (int i = 0; i < 10; i++) if (G->groups[i].count == 0){ g = &G->groups[i]; break; }
  if (!g) return;
  g->kind = kind;
  for (int i = 0; i < n; i++){ if (g->count < 8){ g->monos[g->count++] = monos[i]; g->remaining++; } }
}

static void shuffle_list(Game *G, int *list, int *nl){
  for (int k = 0; k < 16 && *nl > 0; k++){
    int a = (int)floor(rng_next(G)*(double)*nl);
    int b = (int)floor(rng_next(G)*(double)*nl);
    int t = list[a]; list[a] = list[b]; list[b] = t;
  }
}

static void shuffle2(Game *G, int n){
  for (int k = 0; k < 100 && n > 1; k++){
    int i = (int)floor(rng_next(G)*(double)n);
    int j = (int)floor(rng_next(G)*(double)n);
    int t = att_mono[i]; att_mono[i] = att_mono[j]; att_mono[j] = t;
    t = att_type[i]; att_type[i] = att_type[j]; att_type[j] = t;
  }
}

static void select_dive(Game *G){
  int list[20]; int nl = 0;
  int pat = G->pat;
  if (pat == 0){
    collect(G, list, &nl, 20, 4, 0, 0);
    collect(G, list, &nl, 20, 2, 0, 0);
    collect(G, list, &nl, 20, 1, 0, 0);
    collect(G, list, &nl, 20, 0, 0, 0);
    shuffle_list(G, list, &nl);
  } else if (pat == 1){
    collect(G, list, &nl, 3, 1, 1, G->par); G->par ^= 1;
    if (nl < 3){
      collect(G, list, &nl, 3, 1, 0, 0);
      collect(G, list, &nl, 3, 4, 0, 0);
      collect(G, list, &nl, 3, 2, 0, 0);
      collect(G, list, &nl, 3, 0, 0, 0);
    }
    shuffle_list(G, list, &nl);
  } else {
    collect(G, list, &nl, 2, 0, 0, 0);
    collect(G, list, &nl, 2, 1, 0, 0);
    collect(G, list, &nl, 2, 2, 0, 0);
    collect(G, list, &nl, 2, 4, 0, 0);
  }
  G->pat = (pat + 1) % 3;
  if (nl < 1) return;
  Slot *s0 = &G->slots[list[0]];
  if (s0->row[6] == 0){
    if (beam_dive(G, s0)) start_dive(G, s0, 3);
    else {
      start_dive(G, s0, 0);
      int mem[64]; int nm = 0; mem[nm++] = s0->mono;
      int esc[64]; int ne = 0;
      for (int i = 0; i < 40; i++){
        Slot *q = &G->slots[i];
        if (ne < 2 && free_slot(G, q) && fabs(q->row[5] - (s0->row[5] + 6)) < 2) esc[ne++] = q->i;
      }
      for (int j = 0; j < ne; j++){ Slot *q = &G->slots[esc[j]]; start_dive(G, q, 1); mem[nm++] = q->mono; }
      group_add(G, mem, nm, 0);
    }
  } else if (!(nl >= 3 && G->slots[list[1]].row[6] == 1 && G->slots[list[2]].row[6] == 1)){
    start_dive(G, s0, 0);
    if (nl > 1) start_dive(G, &G->slots[list[1]], 0);
  } else {
    int three[3] = { list[0], list[1], list[2] };
    for (int j = 0; j < 3; j++) start_dive(G, &G->slots[three[j]], 2);
    int monos[3];
    for (int j = 0; j < 3; j++) monos[j] = G->slots[three[j]].mono;
    group_add(G, monos, 3, 1);
  }
  push_ev(G, 0); /* dive */
}

static void start_beam(Game *G, Beam *b, Slot *sl){
  b->on = 1; b->cap = 0; b->has_frz = 0; b->frz = 0; b->t = 0;
  b->x = sl->x; b->z = sl->z; b->boss = sl->mono;
  ctx_beam_place(b->x, b->z);
  push_ev(G, 1);
}
static void stop_beam(Game *G, Beam *b){
  (void)G;
  b->on = 0; b->cap = 0; b->has_frz = 0; b->frz = 0;
  ctx_beam_off();
}

static void capture(Game *G, Beam *b){
  b->cap = 1; ctx_tractor(b->x, b->z + TRACTOR_DZ);
  ctx_attached();
  shuffle2(G, natt);
  int nA = natt;
  double pc = 0;
  for (int k = 0; k < 5; k++) pc += G->pool[k];
  int c1 = (int)ceil((double)nA * CAP_TAKE);
  double Tt = ceil((pc + (double)nA) * CAP_TAKE);
  for (int k = 0; k < c1 && k < nA; k++){
    ctx_take_off(att_mono[k]);
    if (b->nlist < 0x77){ b->list[b->nlist++] = att_mono[k]; b->types[b->ntypes++] = att_type[k]; }
  }
  double r = Tt - ((double)((c1 < nA) ? c1 : nA));
  double per = trunc(r/5.0);
  double take[5] = {0,0,0,0,0};
  for (int k = 0; k < 4; k++){
    take[k] = (G->pool[k] < per) ? G->pool[k] : per;
    r -= take[k];
  }
  take[4] = (r > 0) ? r : 0;
  for (int k = 0; k < 5; k++){ b->cnt[k] += take[k]; G->pool[k] -= take[k]; }
  push_ev(G, 2);
}

static void rescue(Game *G, Beam *b, int idx){
  if (b->nlist == 0) return;
  ctx_release(b->list, b->nlist);
  int n[5] = {0,0,0,0,0};
  for (int i = 0; i < b->ntypes; i++){
    int ty = b->types[i];
    for (int k = 0; k < 5; k++) if (POOLMAP[k] == ty){ n[k]++; break; }
  }
  for (int k = 0; k < 5; k++){
    G->pool[k] += ceil((double)n[k]*REL_KEEP) + ceil(b->cnt[k]*REL_RET);
    b->cnt[k] = 0;
  }
  b->nlist = 0; b->ntypes = 0;
  ctx_cap(idx, 0, 0, 0);
  push_ev(G, 3);
}

static void game_step(Game *G, double ballx, double ballz, double balldiam){
  Data *D = G->D;
  G->frame++;
  if (G->stage >= 4) return;
  G->has_lockX = 0; G->has_pushX = 0;
  int locked = 0;
  for (int k = 0; k < 4; k++){
    Beam *b = &G->beams[k];
    if (b->on){ ctx_beam_place(b->x, b->z); b->t++; }
    int used = b->nlist > 0;
    int inb = b->on && !b->cap && !used && fabs(b->x - ballx) < CAP_DX;
    if (inb && ctx_att_count() > 0) capture(G, b);
    else if (inb && !b->has_frz){ b->has_frz = 1; b->frz = ballx; }
    if (b->cap){ G->has_lockX = 1; G->lockX = b->x; locked = 1; }
    else if (b->on && b->has_frz){ G->has_lockX = 1; G->lockX = b->frz; locked = 1; }
    else if (used && b->on && fabs(b->x - ballx) < CAP_DX){ G->has_pushX = 1; G->pushX = b->x + (ballx >= b->x ? CAP_DX : -CAP_DX); }
  }
  if (locked) G->has_pushX = 0;

  for (int i = 0; i < 4; i++){
    Bullet *b = &G->bullets[i];
    if (!b->on) continue;
    double dx = b->tx - b->x, dz = b->tz - b->z;
    double d = hypot(dx, dz);
    if (d < BULLET_SPEED){ b->x = b->tx; b->z = b->tz; b->on = 0; ctx_show(b->mono, 0); }
    else { b->x += BULLET_SPEED*dx/d; b->z += BULLET_SPEED*dz/d; }
    ctx_place(b->mono, b->x, b->z, atan2(dx, dz) + M_PI);
    if (b->on && hypot(b->x - ballx, b->z - ballz) < HIT_K*balldiam/2.0){
      b->on = 0; ctx_show(b->mono, 0); push_ev(G, 4); ctx_drop(DROP);
    }
  }

  int alive = 0;
  for (int i = 0; i < 40; i++){
    Slot *sl = &G->slots[i];
    double *row = sl->row;
    int att = in_stuck(sl->mono);
    if (!att && !sl->dropped && sl->st != 0){
      if (sl->st == 1){
        path_step(D, &sl->pi);
        Arr *off = &D->entryOff[sl->stage0*5 + sl->grp];
        int r1 = to_i32(row[1]);
        Placed q = place(&sl->pi, r1 & 1, (r1 >> 8) & 1, (r1 >> 16) & 1, off, sl->ox, sl->oz);
        sl->x = q.x; sl->z = q.z; sl->ang = q.ang;
        ctx_place(sl->mono, sl->x, sl->z, sl->ang);
        if (!sl->pi.on){
          if (row[5] < 0){ sl->st = 0; sl->lives = 0; ctx_show(sl->mono, 0); }
          else sl->st = 2;
        }
      } else if (sl->st == 2 || sl->st == 5){
        int fi = to_i32(row[5]);
        double fx = form_x[fi], fz = form_z[fi];
        double d = hypot(sl->x - fx, sl->z - fz);
        if (d < 3){ sl->x = fx; sl->z = fz; sl->st = 3; }
        else { sl->x += 3*(fx - sl->x)/d; sl->z += 3*(fz - sl->z)/d; }
        sl->ang = 0;
        ctx_place(sl->mono, sl->x, sl->z, 0);
        if (row[6] == 0 && sl->beam >= 0 && sl->beam < 4 && G->beams[sl->beam].nlist)
          ctx_cap(sl->beam, sl->x, sl->z + CAPMA_DZ, 0.5);
      } else if (sl->st == 4){
        path_step(D, &sl->pi);
        Arr *off = &D->diveOff[sl->doff];
        int r4 = to_i32(row[4]);
        Placed q = place(&sl->pi, 0, r4 & 1, (r4 >> 8) & 1, off, sl->ox, sl->oz);
        sl->x = q.x; sl->z = q.z; sl->ang = q.ang;
        ctx_place(sl->mono, sl->x, sl->z, sl->ang);
        if (row[6] == 0 && sl->beam >= 0 && sl->beam < 4){
          Beam *b = &G->beams[sl->beam];
          int on = (sl->pi.id == BEAM_PATH && sl->pi.idx == BEAM_IDX && sl->pi.rem < BEAM_REM);
          if (!b->on){ if (on) start_beam(G, b, sl); }
          else if (!on) stop_beam(G, b);
          if (b->nlist) ctx_cap(sl->beam, sl->x, sl->z + CAPMA_DZ, cap_scale(b->t));
        }
        if (!sl->pi.on){
          if (sl->lives > 0) sl->lives--;
          if (row[5] >= 0 && sl->lives >= 1){
            sl->st = 5; dissolve(G, sl->mono);
            if (sl->pi.id != 0x19) sl->z = -180;
            else if (row[6] == 0 && sl->beam >= 0 && sl->beam < 4 && G->beams[sl->beam].nlist){
              ctx_cap(sl->beam, sl->x, sl->z + CAPMA_DZ, 0.1);
              push_ev(G, 5);
            }
          } else { sl->st = 0; sl->lives = 0; ctx_show(sl->mono, 0); }
        }
      }
    }
    if (!locked && !att && !sl->dropped && sl->lives > 0 && balldiam >= FIRE_DIAM &&
        sl->st == 4 && sl->f65 == 0 && sl->z >= WINDOW0 && sl->z <= WINDOW1 && row[6] != 0){
      int has = 0;
      for (int j = 0; j < 4; j++) if (G->bullets[j].on && G->bullets[j].owner == sl->i) has = 1;
      Bullet *b = NULL;
      if (!has){ for (int j = 0; j < 4; j++) if (!G->bullets[j].on){ b = &G->bullets[j]; break; } }
      if (b){
        b->on = 1; b->owner = sl->i; b->x = sl->x; b->z = sl->z; b->tz = BULLET_END_Z;
        b->tx = sl->x + (ballx - sl->x)*(BULLET_END_Z - sl->z)/(ballz - sl->z);
        ctx_show(b->mono, 1);
        ctx_place(b->mono, b->x, b->z, 0);
        push_ev(G, 6);
      }
    }
    if (att && !sl->wasAtt && row[6] == 0 && sl->beam >= 0 && sl->beam < 4){
      Beam *b = &G->beams[sl->beam];
      if (b->on) stop_beam(G, b);
      rescue(G, b, sl->beam);
    }
    sl->wasAtt = att;
    if (att && (sl->st == 1 || sl->st == 4)) G->bonus += group_remove(G, sl->mono);
    if (!att && sl->lives > 0) alive++;
  }

  for (int i = 0; i < 0x2c; i++){
    Timer *t = &G->timers[i];
    if (!t->on) continue;
    if (t->n > 0) t->n--;
    if (t->n < 1){
      t->on = 0;
      if (i < 0x28){
        Slot *sl = &G->slots[i];
        sl->st = 1; sl->lives = 3; sl->f65 = 1; sl->dropped = 0;
        sl->pi = path_init(D, to_i32(sl->row[0])); sl->has_pi = 1;
        sl->ox = 0; sl->oz = 0;
        ctx_show(sl->mono, 1);
      } else if (i == 0x28){
        select_dive(G);
        t->on = 1; t->n = FPS*5;
      }
    }
  }

  if (alive == 0){
    for (int i = 0; i < 44; i++){ G->timers[i].on = 0; G->timers[i].n = 0; }
    for (int i = 0; i < 4; i++){ G->bullets[i].on = 0; ctx_show(G->bullets[i].mono, 0); }
    if (G->stage < 3) init_stage(G, G->stage + 1);
    else { G->stage = 4; push_ev(G, 7); }
  }
}

static Game *game_create(Data *D, double seed){
  Game *G = calloc(1, sizeof(Game));
  G->D = D;
  uint32_t s = to_u32(seed);
  if (s == 0) s = 1;
  G->rs = s;
  G->stage = 0; G->bonus = 0; G->pat = 0; G->par = 0; G->frame = 0;
  init_stage(G, 1);
  return G;
}

static double tier(double n){
  double v = n*100.0;
  if (v < 2400) return 1000;
  if (v < 6000) return 2000;
  if (v < 9000) return 4000;
  if (v < 12000) return 8000;
  if (v < 14400) return 16000;
  if (v < 16800) return 32000;
  return 64000;
}

static double game_score(Game *G){
  double s = 0; int n = 0;
  for (int i = 0; i < nstuck; i++){
    int t = (int)fmod((double)stuck[i], 5.0) + 1;
    if (t >= 1 && t <= 5 && TV[t] != 0){ s += TV[t]; n++; }
  }
  return tier((double)n) + s + G->bonus;
}

static double game_virt(Game *G){
  double v = 0;
  for (int k = 0; k < 5; k++) v += (POOLMAP[k]*0.5)*G->pool[k];
  return (v > 0) ? v : 0;
}

/* ---------- output ---------- */
static void outn(int n, ...){
  va_list ap;
  va_start(ap, n);
  for (int i = 0; i < n; i++){
    double v = va_arg(ap, double);
    if (i) putchar(' ');
    printf("%.17g", v);
  }
  putchar('\n');
  va_end(ap);
}

static void call(const char *name, double *a, int na){
  if (!strcmp(name, "create")){
    for (int i = 0; i < 140; i++){ shown[i] = 0; posx[i] = 0; posz[i] = 0; posa[i] = 0; }
    nstuck = 0; sum = 0;
    Game *G = game_create(&D, na > 0 ? a[0] : 0);
    Gm = G;
    outn(2, (double)G->stage, sum);
  } else if (!strcmp(name, "catch")){
    int n = 0;
    for (int i = 0; i < 40; i++){
      Slot *s = &Gm->slots[i];
      if (s->lives > 0 && shown[s->mono] && !in_stuck(s->mono) &&
          hypot(posx[s->mono] - a[0], posz[s->mono] - a[1]) < a[2]){
        push_stuck(s->mono); n++;
      }
    }
    outn(2, (double)n, (double)nstuck);
  } else if (!strcmp(name, "step")){
    game_step(Gm, a[0], PLAYER_Z, a[1]);
    double ev = 0;
    for (int i = 0; i < Gm->nev; i++) ev = ev*9.0 + (double)(Gm->ev[i] + 1);
    Gm->nev = 0;
    outn(11, (double)Gm->stage, sum, fmod(ev, 1000003.0), Gm->bonus,
         Gm->has_lockX ? Gm->lockX : -999.0,
         Gm->has_pushX ? Gm->pushX : -999.0,
         Gm->pool[0], Gm->pool[1], Gm->pool[2], Gm->pool[3], Gm->pool[4]);
  } else if (!strcmp(name, "score")){
    outn(2, game_score(Gm), game_virt(Gm));
  }
}

int main(int argc, char **argv){
  init_form();
  if (argc < 2) return 1;
  read_data(argv[1]);
  parse_data();
  capstuck = 256; stuck = malloc(capstuck*sizeof(int)); nstuck = 0;

  static char line[1 << 16];
  while (fgets(line, sizeof line, stdin)){
    char *s = line;
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
    if (*s == '\0' || *s == '\n' || *s == '\r') continue;
    char *name = s;
    while (*s && *s != ' ' && *s != '\n' && *s != '\r' && *s != '\t') s++;
    int save = *s;
    *s = 0;
    double a[64]; int na = 0;
    char *t = s;
    if (save){ t++; while (*t == ' ') t++; }
    while (*t && *t != '\n' && *t != '\r'){
      while (*t == ' ') t++;
      if (*t == '\0' || *t == '\n' || *t == '\r') break;
      char *e;
      double v = strtod(t, &e);
      if (e == t) break;
      if (na < 64) a[na++] = v;
      t = e;
    }
    call(name, a, na);
  }
  return 0;
}
