#include "ksound.h"
#include "kextra.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define RATE 44100.0
#define VOICES 24
typedef struct { char name[32]; int16_t *s; double rate; int ch; size_t n; int music; } Wave;
typedef struct { const Wave *w, *next; double at; float gain, fade; int loop, on; } Voice;   /* fade: taken off the gain every frame while a track is cut (0.15 s) */
struct KSound { KFiles *f; void (*lock)(void *, int); void *arg; Wave *w[256]; int nw; Voice v[VOICES], m[4], king; char stem[24]; uint64_t clock; uint64_t lastSe[256]; int mute, repSe, repEvery, repNext; unsigned rnd; };
KSound *ksound_open(KFiles *f, void (*lock)(void *, int), void *arg) { KSound *A = calloc(1, sizeof *A); if (A) { A->f = f; A->lock = lock; A->arg = arg; A->rnd = 1; A->repSe = -1; } return A; }
static void hold(KSound *A, int on) { if (A->lock) A->lock(A->arg, on); }
static int wave(KSound *A, const char *name, int music) {   /* number of the sound, loaded on first use; -1 if there is none */
  int i, slot = -1; char p[64]; size_t len; unsigned char *b; Wave *w; for (i = 0; i < A->nw; i++) if (A->w[i] && !strcmp(A->w[i]->name, name)) return i; else if (!A->w[i]) slot = i; if (slot < 0) { if (A->nw == 256) return -1; slot = A->nw; }
  w = calloc(1, sizeof *w); if (!w) return -1; snprintf(w->name, sizeof w->name, "%s", name); w->music = music; snprintf(p, sizeof p, "audio/%s.caf", name); b = kfiles_read(A->f, p, &len); if (b) { w->s = kcaf_decode(b, len, &w->rate, &w->ch, &w->n); free(b); } if (w->s && w->n < 2) { free(w->s); w->s = NULL; }
  A->w[slot] = w; A->lastSe[slot] = 0; if (slot == A->nw) A->nw++; return slot;   /* a missing file is remembered too, so it is looked for once */
}
static int mixVoice(Voice *v, float *out, int frames) {
  int i; const Wave *w = v->w; double st = w->rate / RATE;
  for (i = 0; i < frames; i++) { size_t k = (size_t)v->at, q; float t = (float)(v->at - (double)k), l, r; 
    if (k >= w->n) { if (v->next) { v->at -= (double)w->n; v->w = w = v->next; v->next = NULL; v->loop = 1; st = w->rate / RATE; } else if (v->loop) v->at -= (double)w->n; else return 0; if (v->at < 0) v->at = 0; k = (size_t)v->at; t = (float)(v->at - (double)k); }
    q = k + 1 < w->n ? k + 1 : v->loop ? 0 : k; if (w->ch == 1) l = r = (float)w->s[k] + ((float)w->s[q] - (float)w->s[k]) * t; else { size_t c = (size_t)w->ch; l = (float)w->s[k*c] + ((float)w->s[q*c] - (float)w->s[k*c]) * t; r = (float)w->s[k*c+1] + ((float)w->s[q*c+1] - (float)w->s[k*c+1]) * t; }
    out[i*2] += l * v->gain / 32768.f; out[i*2+1] += r * v->gain / 32768.f; v->at += st; if (v->fade > 0) { v->gain -= v->fade; if (v->gain <= 0) return 0; } }
  return 1;
}
void ksound_mix(KSound *A, float *out, int frames) {
  int i; memset(out, 0, (size_t)frames * 2 * sizeof *out); for (i = 0; i < 4; i++) if (A->m[i].on) A->m[i].on = mixVoice(&A->m[i], out, frames); for (i = 0; i < VOICES; i++) if (A->v[i].on) A->v[i].on = mixVoice(&A->v[i], out, frames);
  if (A->king.on) A->king.on = mixVoice(&A->king, out, frames); A->clock += (uint64_t)frames; for (i = 0; i < frames * 2; i++) out[i] = A->mute ? 0 : out[i] > 1 ? 1 : out[i] < -1 ? -1 : out[i];
}
static void cut(KSound *A) { int i; for (i = 0; i < 4; i++) if (A->m[i].on && A->m[i].fade == 0) A->m[i].fade = (float)(A->m[i].gain / (0.15 * RATE)); }
void ksound_bgm(KSound *A, const char *stem) {
  char n[32]; int a, b, i, j; Voice *v = NULL; if (!A || (stem && !strcmp(stem, A->stem))) return;
  hold(A, 1); cut(A); for (i = 0; i < A->nw; i++) if (A->w[i] && A->w[i]->music) { for (j = 0; j < 4; j++) if (A->m[j].on && (A->m[j].w == A->w[i] || A->m[j].next == A->w[i])) break; if (j == 4) { free(A->w[i]->s); free(A->w[i]); A->w[i] = NULL; } } hold(A, 0);   /* tracks no longer heard are let go */
  A->stem[0] = 0; if (!stem) return; snprintf(A->stem, sizeof A->stem, "%s", stem);
  snprintf(n, sizeof n, "%s_A", stem); a = wave(A, n, 1); snprintf(n, sizeof n, "%s_B", stem); b = wave(A, n, 1); if (a >= 0 && !A->w[a]->s) a = -1; if (b >= 0 && !A->w[b]->s) b = -1; if (b < 0 && a < 0) { b = wave(A, stem, 1); if (b < 0 || !A->w[b]->s) return; }
  hold(A, 1); for (i = 0; i < 4; i++) if (!A->m[i].on) v = &A->m[i]; if (!v) v = &A->m[0]; memset(v, 0, sizeof *v); v->w = A->w[a >= 0 ? a : b]; v->next = a >= 0 && b >= 0 ? A->w[b] : NULL; v->loop = a < 0; v->gain = 0.55f; v->on = 1; hold(A, 0);
}
void ksound_se(KSound *A, const char *name) {
  int k, i, best = 0; if (!A || (k = wave(A, name, 0)) < 0 || !A->w[k]->s) return; hold(A, 1);
  if (!A->lastSe[k] || A->clock + 1 - A->lastSe[k] >= (uint64_t)(0.06 * RATE)) { A->lastSe[k] = A->clock + 1; for (i = 0; i < VOICES; i++) { if (!A->v[i].on) { best = i; break; } if (A->v[i].at > A->v[best].at) best = i; } memset(&A->v[best], 0, sizeof A->v[best]); A->v[best].w = A->w[k]; A->v[best].gain = 0.9f; A->v[best].on = 1; } hold(A, 0);
}
void ksound_talk(KSound *A, int on) { int k; if (!A || on == A->king.on) return; if (on && ((k = wave(A, "KD_SE_game_21", 0)) < 0 || !A->w[k]->s)) return; hold(A, 1); memset(&A->king, 0, sizeof A->king); if (on) { A->king.w = A->w[k]; A->king.gain = 0.9f; A->king.loop = A->king.on = 1; } hold(A, 0); }
void ksound_mute(KSound *A, int on) { if (A) { hold(A, 1); A->mute = on; hold(A, 0); } }
void ksound_close(KSound *A) { int i; if (!A) return; for (i = 0; i < A->nw; i++) if (A->w[i]) { free(A->w[i]->s); free(A->w[i]); } free(A); }

/* ---- which sound when: game.js frame(), with the reasons there ---- */
static int catchFile(int stage, int n) { static const int R[6][3] = { { 1, 2, 0 }, { 3, 4, 0 }, { 5, 6, 0 }, { 7, 8, 9 }, { 10, 11, 0 }, { 12, 13, 0 } }; if (n < 0 || n > 2) return 0; if (stage <= 6) return R[stage-1][n]; if (n > 1) return 0; if (stage >= 8 && stage <= 13) return 14 + 2 * (stage - 8) + n; if (stage >= 15 && stage <= 20) return 26 + 2 * (stage - 15) + n; return 0; }
static void mono(KSound *A, int n) { char s[24]; if (n) { snprintf(s, sizeof s, "KD2_SE_mono_%02d", n); ksound_se(A, s); } }
static void game(KSound *A, int n) { char s[24]; snprintf(s, sizeof s, "KD_SE_game_%02d", n); ksound_se(A, s); }
void ksound_start(KSound *A, const KPlay *P) { char s[16]; int i; if (!A) return; A->repSe = -1; if (P->x && P->x->kind != KX_KUMA) { ksound_bgm(A, NULL); for (i = 0; i < P->x->nse; i++) ksound_se(A, P->x->se[i]); return; } if (P->mode == KM_TIME) strcpy(s, "BGM_ST00"); else snprintf(s, sizeof s, "BGM_ST%02d", atoi(P->stage + 1)); ksound_bgm(A, s); }
void ksound_step(KSound *A, const KPlay *P) {
  const KSim *S = P->S; int i, got = 0, big = !(S->diam * 10 < 1000), st = atoi(P->stage + 1); if (!A || P->over) return; if (P->x) { for (i = 0; i < P->x->nse; i++) ksound_se(A, P->x->se[i]); if (P->x->bgm[0]) ksound_bgm(A, P->x->bgm); if (P->x->stop) ksound_bgm(A, NULL); }
  for (i = 0; i < S->nev; i++) { const KEvent *e = &S->ev[i]; switch (e->type) {
    case KE_SPIN: game(A, 9); break; case KE_DASH: game(A, 10); break; case KE_CRUSH: case KE_WALLCRUSH: game(A, 3 + big); break; case KE_CRUMBLE: game(A, 5 + big); break; case KE_FLIP: game(A, 13); break; case KE_BRAKE: if (!P->x || P->x->kind != KX_GALAGA) game(A, 12); break; case KE_SPLASH: game(A, 29); break; case KE_IBITSU: if ((e->v - 1) / 1.5 >= 0.3) game(A, 11); break; case KE_WON: ksound_bgm(A, NULL); game(A, 20); break;
    case KE_PICKUP: got = 1; if (e->o->info->catchSe >= 0) { A->repSe = catchFile(st, e->o->info->catchSe); A->repEvery = e->o->info->catchEvery; A->repNext = S->frame + A->repEvery; mono(A, A->repSe); } break; default: break; } }
  if (got && !(P->x && P->x->kind == KX_PAC)) { A->rnd = A->rnd * 1103515245u + 12345u; if (P->x && P->x->kind == KX_KUMA) { char s[20]; snprintf(s, sizeof s, "kuma_dm_s_0%d", 1 + (int)(A->rnd >> 16) % 3); ksound_se(A, s); } else game(A, (int)(A->rnd >> 16) % 3); } if (A->repSe >= 0 && !P->quiet && !S->won && !P->lost && S->frame >= A->repNext) { mono(A, A->repSe); A->repNext = S->frame + A->repEvery; } if (P->camStepped) game(A, 14);
  if (P->timeLimit < 1e9 && !P->lost) { double left = P->timeLimit * 30 - (P->x ? kextra_time(P) * 30 : S->frame); if (left <= 0) { ksound_bgm(A, NULL); if (P->mode == KM_TIME || P->mode == KM_EXTRA) game(A, 20); } else if (left <= 900 && S->frame % 30 == 0 && !S->won) game(A, 19); } if (P->lost) ksound_bgm(A, NULL);
}
