#include "kui.h"
#include "khud.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { TX_LOGO, TX_TITLE, TX_NAME, TX_BG, TX_KR, TX_ST1, TX_ST2, TX_ST3, TX_KING, TX_KING2, TX_RES0, TX_RES1, TX_N };
static const char *const FILES[TX_N] = { "ui/TITLE/TITLE000.png", "ui/TITLE/TITLE001.png", "ui/LOGOE/TITLE_L.png", "ui/MODE/ModMBG.png", "ui/MODE/ModK&R.png", "ui/MODE/ModSTAG1.png", "ui/MODE/ModSTAG2.png", "ui/MODE/ModSTAG3.png", "ui/KING/KinSKING.png", "ui/KING/KinSKNG2.png", "ui/GAMEDT2x/GiRes00.png", "ui/GAMEDT2x/GiRes01.png" };
static const double TW[TX_N] = { 256, 512, 512, 512, 512, 512, 512, 512, 512, 256, 512, 512 }, TH[TX_N] = { 256, 512, 512, 512, 512, 512, 512, 512, 512, 64, 512, 512 };   /* size on the 480 x 320 page */
struct KUi { KDraw *D; KText *T; KFiles *F; KSound *A; KSave *V; KStr *K; unsigned tx[TX_N], re, portJ; int scr, pack, slot, mode, paused, cmd, keys, ok, back, dir, nav, focus, want, nhot; double hot[40][4], mx, my, sx, sy, ss; int click, ph; double t, sayT; KPages pg; int page, endPage, bigSeen, said, saved, resWon; double overT, bgmAt; char note[200]; };
static const double WHITE[4] = { 1, 1, 1, 1 };

static unsigned resTex(KDraw *D, const char *dir, const char *n) { char p[600]; FILE *f; long l; unsigned char *b; unsigned t = 0; snprintf(p, sizeof p, "%s%s", dir, n); f = fopen(p, "rb"); if (!f) return 0; if (!fseek(f, 0, SEEK_END) && (l = ftell(f)) > 0 && (b = malloc((size_t)l))) { rewind(f); if (fread(b, 1, (size_t)l, f) == (size_t)l) t = kdraw_texture_mem(D, b, (size_t)l); free(b); } fclose(f); return t; }
KUi *kui_open(KDraw *D, KText *T, KFiles *f, KSound *A, KSave *V, KStr *K, const char *res) { KUi *U = calloc(1, sizeof *U); if (!U) return NULL; U->D = D; U->T = T; U->F = f; U->A = A; U->V = V; U->K = K; U->pack = 1; U->focus = -1; U->mx = -1; U->re = resTex(D, res, "RE.png"); U->portJ = resTex(D, res, "PORT_J.png"); return U; }
void kui_strings(KUi *U, KStr *K) { U->K = K; }
int kui_screen(const KUi *U) { return U->scr; }
int kui_paused(const KUi *U) { return U->paused; }
int kui_covers(const KUi *U) { return U->scr != KS_PLAY; }
void kui_choice(const KUi *U, int *s, int *m) { *s = (U->pack - 1) * 7 + U->slot + 1; *m = U->mode; }
static void se(KUi *U, const char *n) { ksound_se(U->A, n); }
void kui_goto(KUi *U, int s) {
  U->scr = s; U->t = 0; U->focus = -1; U->want = 0; U->note[0] = 0; U->paused = 0; U->click = U->ok = U->back = U->dir = 0; if (s != KS_RESULT) U->overT = 0;
  if (s == KS_TITLE) ksound_bgm(U->A, "KD_BGM_00"); else if (s == KS_PACK || s == KS_STAGE || s == KS_MODE) ksound_bgm(U->A, "KD_BGM_01"); else if (s == KS_KING) ksound_bgm(U->A, "KD_BGM_02");
}
void kui_act(KUi *U, int a) { U->keys = 1; if (a == KA_OK) U->ok = 1; else if (a == KA_BACK) U->back = 1; else if (a == KA_PAUSE) { if (U->scr == KS_PLAY && U->overT == 0) { U->paused = !U->paused; U->focus = -1; U->want = 0; U->t = 0; } else U->back = 1; } else U->dir = a; }
void kui_mouse(KUi *U, double x, double y, int down) { U->mx = (x - U->sx) / U->ss; U->my = (y - U->sy) / U->ss; if (down) U->click = 1; U->keys = 0; }

/* ---- drawing ---- */
static unsigned tex(KUi *U, int i) { if (!U->tx[i]) { U->tx[i] = kdraw_texture(U->D, U->F, FILES[i]); if (!U->tx[i]) U->tx[i] = ~0u; } return U->tx[i] == ~0u ? 0 : U->tx[i]; }   /* loaded when first shown */
static void part(KUi *U, int i, double sx, double sy, double w, double h, double dx, double dy, double dw, double dh, double a) { double s[4], d[4]; s[0] = sx / TW[i]; s[1] = sy / TH[i]; s[2] = w / TW[i]; s[3] = h / TH[i]; d[0] = dx; d[1] = dy; d[2] = dw; d[3] = dh; kdraw_quad(U->D, tex(U, i), s, d, a); }
static void pic(KUi *U, unsigned t, double x, double y, double w, double h) { static const double S[4] = { 0, 0, 1, 1 }; double d[4]; d[0] = x; d[1] = y; d[2] = w; d[3] = h; kdraw_quad(U->D, t, S, d, 1); }
static void box(KUi *U, double x, double y, double w, double h, double r, double cr, double cg, double cb, double ca) { double p[56], c[4]; int i, k; for (k = 0; k < 4; k++) for (i = 0; i < 7; i++) { double a = (k * 90 + i * 15) * 3.14159265358979 / 180, ox = k == 0 || k == 3 ? x + w - r : x + r, oy = k < 2 ? y + h - r : y + r; p[(k*7+i)*2] = ox + cos(a) * r; p[(k*7+i)*2+1] = oy + sin(a) * r; } c[0] = cr; c[1] = cg; c[2] = cb; c[3] = ca; kdraw_shape(U->D, p, 28, c); }
static KStyle onSky(double size, int align) { KStyle s = ktext_style(size, 1, 1, 1, align); s.edge = 0.9; s.edgeRgba[0] = 0.03; s.edgeRgba[1] = 0.12; s.edgeRgba[2] = 0.3; s.edgeRgba[3] = 0.16; return s; }   /* white text over clouds needs more than a shadow */
static double text(KUi *U, const char *s, double x, double y, double w, double size, int align) { KStyle st = onSky(size, align); return ktext_draw(U->T, s, x, y, w, &st, -1); }
/* a place that can be picked. Returns 1 when it was. first: gets the focus when the screen opens */
static int spot(KUi *U, double x, double y, double w, double h, int first) {
  int i = U->nhot, hit = 0; if (i >= 40) return 0; U->hot[i][0] = x; U->hot[i][1] = y; U->hot[i][2] = w; U->hot[i][3] = h; U->nhot++; if (U->focus < 0 && first) U->focus = i;
  if (U->mx >= x && U->mx < x + w && U->my >= y && U->my < y + h) { if (!U->keys) U->focus = i; if (U->click) { hit = 1; U->click = 0; } } if (U->ok && U->focus == i) { hit = 1; U->ok = 0; } return hit;
}
static int isFocus(const KUi *U) { return U->focus == U->nhot - 1; }
static void ring(KUi *U, double x, double y, double w, double h, double r) { if (U->keys && isFocus(U)) box(U, x - 3, y - 3, w + 6, h + 6, r + 3, 1, 0.824, 0.29, 1); }
static int pill(KUi *U, const char *s, double x, double y, int right, int first, int off) {   /* the small dark buttons; x is the right edge when right is set */
  double w = ktext_width(U->T, s, 12) + 20, h = 21; int hit; if (right) x -= w; hit = spot(U, x, y, w, h, first); ring(U, x, y, w, h, 10); box(U, x, y, w, h, 10, 0, 0, 0, off ? 0.2 : U->keys && isFocus(U) ? 0.75 : 0.36); { KStyle st = ktext_style(12, 1, 1, 1, 1); st.lead = h; if (off) st.rgba[3] = 0.5; ktext_draw(U->T, s, x, y, w, &st, -1); } return hit;
}
static int button(KUi *U, const char *s, double x, double y, int yellow) {   /* the game's own long buttons */
  int hit = spot(U, x, y, 300, 38, yellow); KStyle st = ktext_style(17, 1, 1, 1, 1); int on = isFocus(U); ring(U, x + 2, y + 1, 296, 36, 16); part(U, TX_KR, 0, on ? 89 : 1, 300, 42, x, y, 300, 42, 1); if (on) { st.rgba[0] = 0.29; st.rgba[1] = 0.196; st.rgba[2] = 0; st.shadow[3] = 0; } st.lead = 38; ktext_draw(U->T, s, x, y, 300, &st, -1); return hit;
}
static void background(KUi *U) { part(U, TX_BG, 0, 0, 480, 320, 0, 0, 480, 320, 1); }
static double best(const KUi *U, int stage, const char *what, double none) { char k[32]; snprintf(k, sizeof k, "S%03d.%s", stage, what); return ksave_get(U->V, k, none); }
static void keep(KUi *U, int stage, const char *what, double v) { char k[32]; snprintf(k, sizeof k, "S%03d.%s", stage, what); ksave_set(U->V, k, v); }

/* ---- the King talks: letters at 38 a second, a tap finishes the page, the next one turns it ---- */
static int talk(KUi *U, double cx, double top, double maxw, double dt) {   /* 1 when the last page is done */
  const char *s; double w, h; int n, len, full; KStyle st = ktext_style(15, 1, 1, 1, 0); if (U->page >= U->pg.n) return 1; s = U->pg.text[U->page]; len = ktext_length(s); U->sayT += dt; n = (int)floor(U->sayT * 38); full = n >= len; if (full) n = len;
  st.lead = 16; st.shadow[0] = 0.07; st.shadow[1] = 0.157; st.shadow[2] = 0.306; st.shadow[3] = 0.8; w = fmin(ktext_width(U->T, s, 15), maxw - 20); h = ktext_lines(U->T, s, w, 15) * 16; { double bh = fmax(67, h + 12); box(U, cx - w / 2 - 10, top, w + 20, bh, 8, 0.58, 0.753, 0.91, 0.74); ktext_draw(U->T, s, cx - w / 2, top + (bh - h) / 2, w, &st, n);
    if (full && fmod(U->t, 0.9) < 0.55) { double p[6], bx = cx + w / 2 + 1, by = top + bh - 8; p[0] = bx - 4; p[1] = by - 3; p[2] = bx + 4; p[3] = by - 3; p[4] = bx; p[5] = by + 4; kdraw_shape(U->D, p, 3, WHITE); } }
  if (U->ok || U->click) { U->ok = U->click = 0; if (!full) U->sayT = 1e6; else { U->page++; U->sayT = 0; if (U->page >= U->pg.n) return 1; } } return 0;
}
static void kingArt(KUi *U) { part(U, TX_KING, 0, 0, 480, 320, 0, 0, 480, 320, 1); if ((int)(U->t * 30) & 16) part(U, TX_KING2, 0, 0, 256, 64, 107, 35, 256, 64, 1); }
static void briefing(KUi *U) {   /* after menu.js brief() */
  char n[16], t[60], z[40]; int i = U->slot, stage, mode; size_t len; unsigned char *b; KFill v; const char *lim; double sec = 0, mm = 0; static const int TL[4] = { 2, 3, 4, 5 }; kui_choice(U, &stage, &mode); kpages_clear(&U->pg); U->page = 0; U->sayT = -0.5; kstr_pack(U->K, U->pack); snprintf(n, sizeof n, "S%03d", stage);
  { char p[40]; snprintf(p, sizeof p, "data/%s/play.json", n); b = kfiles_read(U->F, p, &len); if (b) { const char *q = strstr((char *)b, "\"time_limit_n\""); int k; if (q && (q = strchr(q, '['))) for (k = 0, lim = q + 1; k <= TL[mode] && lim; k++) { sec = strtod(lim, NULL); lim = strchr(lim, ','); if (lim) lim++; } q = strstr((char *)b, "\"exact_mm\""); if (q && (q = strchr(q, ':'))) mm = strtod(q + 1, NULL); free(b); } }
  kstr_time(U->K, sec, t, sizeof t); khud_size(mm / 10, z, sizeof z); v.goal = kstr_get(U->K, "TARGET_ID", i); v.time = t; v.size = z;
  if (mode == KM_STORY) { kpages_add(&U->pg, U->K, "STORY_INFO", i, i + 1, &v); kpages_add(&U->pg, U->K, "STORY_INFO_COM", 0, -1, &v); } else if (mode == KM_TIME) { kpages_add(&U->pg, U->K, "TIME_INFO", i * 2, i * 2 + 2, &v); kpages_add(&U->pg, U->K, "TIME_INFO_COM", 0, -1, &v); }
  else if (mode == KM_EXACT) { kpages_add(&U->pg, U->K, "SIZE_INFO", i, i + 1, &v); kpages_add(&U->pg, U->K, "SIZE_INFO_COM", 0, -1, &v); } else { kpages_add(&U->pg, U->K, "ETER_INFO", i * 2, i * 2 + 2, &v); kpages_add(&U->pg, U->K, "ETER_INFO_COM", 0, -1, &v); }
}
static void results(KUi *U, const KPlay *P) {   /* after game.js showResult() and saveRecord() */
  const KSim *S = P->S; char t[60], z[40]; int st = atoi(P->stage + 1); double el = S->frame / 30.0, cm = floor(S->diam * 10 + 1e-6) / 10, err = fabs(floor(S->diam * 10 + 1e-6) - ksim_mission(S, "exact_mm", 0, 0)); KFill v; int tol = (int)ksim_mission(S, "exact_tol_mm", 0, 0);
  U->resWon = S->won; kpages_clear(&U->pg); U->page = 0; U->sayT = -0.4; U->bigSeen = 0; U->said = 0; U->bgmAt = 0; kstr_pack(U->K, U->pack); kstr_time(U->K, el, t, sizeof t); khud_size(P->mode == KM_EXACT && err > tol ? S->goal : S->diam, z, sizeof z); v.goal = kstr_get(U->K, "TARGET_ID", (st - 1) % 7); v.time = t; v.size = z;
  if (S->won) { static const char *const E[4] = { "STORY_END", "TIME_END", "SIZE_END", "ETER_END" }; kpages_add(&U->pg, U->K, E[P->mode], 0, -1, &v); kpages_add(&U->pg, U->K, "END_COM", 0, -1, &v); } U->endPage = U->pg.n;
  if (P->mode == KM_STORY) { if (S->won) { kpages_add(&U->pg, U->K, U->pack == 2 && st == 8 ? "=STORY_RES002" : "STORY_RES01", 0, -1, &v); kpages_add(&U->pg, U->K, el > ksim_mission(S, "time_limit_n", 0, 0) ? "STORY_RES02" : "STORY_RES03", 0, -1, &v); } else kpages_add(&U->pg, U->K, "STORY_FAIL", 0, -1, &v); }
  else if (P->mode == KM_EXACT) kpages_add(&U->pg, U->K, err == 0 ? "SIZE_RES03" : err > tol ? "SIZE_RES02" : "SIZE_RES01", 0, -1, &v); else if (P->mode == KM_ETERNAL) kpages_add(&U->pg, U->K, "ETER_RES", 0, -1, &v);
  else { kpages_add(&U->pg, U->K, "TIME_RES01", 0, -1, &v); kpages_add(&U->pg, U->K, S->diam * 10 < ksim_mission(S, "ta_goal_mm", 0, 0) ? "TIME_RES02" : "TIME_RES03", 0, -1, &v); }
  if (P->mode == KM_STORY && S->won) { keep(U, st, "cleared", 1); if (el < best(U, st, "story", 1e9)) keep(U, st, "story", floor(el * 100 + 1e-6) / 100); } else if (P->mode == KM_EXACT) { if (err < best(U, st, "exact", 1e9)) keep(U, st, "exact", err); } else if (P->mode == KM_TIME) { if (cm > best(U, st, "time", 0)) keep(U, st, "time", cm); } else if (P->mode == KM_ETERNAL && cm > best(U, st, "eternal", 0)) keep(U, st, "eternal", cm);
  if (!S->won) { ksound_bgm(U->A, NULL); se(U, "KD_SE_over_01"); }
}

/* ---- screens ---- */
static void screenTitle(KUi *U) {
  int ja = kstr_lang(U->K) == 5; char l[40]; part(U, TX_TITLE, 1, 0, 480, 320, 0, 0, 480, 320, 1);
  if (ja) { KStyle st = ktext_style(44, 1, 0.894, 0.361, 1); st.lead = 52; st.space = 2; st.edge = 1.6; st.edgeRgba[0] = 0.478; st.edgeRgba[1] = 0.165; st.edgeRgba[3] = 1; st.shadow[0] = 0.478; st.shadow[1] = 0.165; st.shadow[2] = 0; st.shadow[3] = 1; st.sy = 3; ktext_draw(U->T, "塊魂 モバイル 2", 0, 18, 480, &st, -1); pic(U, U->portJ, 180, 76, 121, 52); }
  else { part(U, TX_NAME, 45, 0, 229, 98, 2, 2, 229, 98, 1); pic(U, U->re, 235, 43, 85, 48); part(U, TX_NAME, 296, 0, 153, 51, 325, 2, 153, 51, 1); part(U, TX_NAME, 288, 51, 161, 47, 317, 53, 161, 47, 1); }   /* Nonny's Re-Amore title, put together as in menu.html (A237) */
  snprintf(l, sizeof l, "%s", KLANG_NAME[kstr_lang(U->K)]); if (pill(U, l, 468, 10, 1, 0, 0)) { U->cmd = KC_LANG; return; }
  { const char *s = kstr_tr(U->K, "Touch to start"); double w = ktext_width(U->T, s, 16) + 36, a = fmod(U->t, 1.1) / 1.1, k = 0.2 + 0.8 * fabs(1 - 2 * a); KStyle st = ktext_style(16, 1, 1, 1, 1); int hit = spot(U, 240 - w / 2, 256, w, 30, 1); box(U, 240 - w / 2, 256, w, 30, 12, 0, 0, 0, 0.33 * k); st.lead = 30; st.rgba[3] = k; st.shadow[3] *= k; ktext_draw(U->T, s, 240 - w / 2, 256, w, &st, -1); if (hit || U->click) { se(U, "KD_SE_common_00"); kui_goto(U, KS_PACK); } }
  if (U->back) U->cmd = KC_QUIT;
}
static void screenPack(KUi *U) {
  int p; background(U); kstr_pack(U->K, 1); text(U, kstr_get(U->K, "STAGEPACK_SELECT", 0), 0, 8, 480, 17, 1);
  for (p = 0; p < 3; p++) { char d[200]; char *q; KStyle st = ktext_style(11, 0.133, 0.2, 0.267, 1); double y = 40 + p * 78; int hit = button(U, kstr_get(U->K, "STAGEPACK_TYPE1", p), 90, y, p == U->pack - 1); snprintf(d, sizeof d, "%s", kstr_get(U->K, "STAGEPACK_DETAIL", p)); for (q = d; *q; q++) if (*q == '\n') *q = ' '; st.shadow[0] = st.shadow[1] = st.shadow[2] = 1; st.shadow[3] = 0.5; ktext_draw(U->T, d, 14, y + 44, 452, &st, -1); if (hit) { se(U, "KD_SE_common_00"); U->pack = p + 1; kui_goto(U, KS_STAGE); return; } }
  if (pill(U, kstr_tr(U->K, "Back"), 12, 289, 0, 0, 0) || U->back) { se(U, "KD_SE_common_02"); kui_goto(U, KS_TITLE); }
}
static void screenStage(KUi *U) {
  int i, all = ksave_get(U->V, "openAll", 0) != 0; background(U); kstr_pack(U->K, U->pack); text(U, kstr_get(U->K, "PACK_STAGE", 0), 0, 8, 300, 17, 1);
  for (i = 0; i < 6; i++) { static const double AY[3] = { 1, 135, 269 }; int st = (U->pack - 1) * 7 + i + 1, lock = i > 0 && !all && best(U, st - 1, "cleared", 0) == 0, hit; double x = 22 + i % 3 * 156, y = 44 + i / 3 * 118, k = 512 / 308.0, s[4], d[4], t = best(U, st, "story", 0); hit = spot(U, x, y, 124, 82, i == U->slot);
    if (isFocus(U)) box(U, x - 2, y - 2, 128, 86, 8, 1, 0.824, 0.29, 1); else box(U, x, y, 124, 82, 6, lock ? 0.6 : 1, lock ? 0.6 : 1, lock ? 0.6 : 1, 1);
    s[0] = (i % 2 * 202 + k) / 512; s[1] = (AY[i / 2] + k) / 512; s[2] = 120 * k / 512; s[3] = 78 * k / 512; d[0] = x + 2; d[1] = y + 2; d[2] = 120; d[3] = 78; if (lock) kdraw_quad_gray(U->D, tex(U, TX_ST1 + U->pack - 1), s, d, 0.6); else kdraw_quad(U->D, tex(U, TX_ST1 + U->pack - 1), s, d, 1);
    { KStyle q = onSky(11, 1); q.lead = 12; ktext_draw(U->T, kstr_get(U->K, "STAGE_NAME", i), x - 3, y + 86, 130, &q, -1); }
    if (lock || t > 0) { char f[90], tt[60]; KStyle q = ktext_style(9, lock ? 1 : 0.55, lock ? 0.824 : 1, lock ? 0.29 : 0.55, 0); double w; q.shadow[3] = 0; q.lead = 13; if (lock) snprintf(f, sizeof f, "%s", kstr_tr(U->K, "locked")); else { kstr_time(U->K, t, tt, sizeof tt); snprintf(f, sizeof f, "\xe2\x9c\x93 %s", tt); } w = ktext_width(U->T, f, 9); box(U, x + 6, lock ? y + 6 : y + 62, w + 8, 13, 4, 0, 0, 0, 0.6); ktext_draw(U->T, f, x + 10, lock ? y + 6 : y + 62, 0, &q, -1); }
    if (hit) { if (lock) { const char *a = kstr_tr(U->K, "Clear Story mode on {0} to open this stage."), *b = strstr(a, "{0}"); if (b) snprintf(U->note, sizeof U->note, "%.*s%s%s", (int)(b - a), a, kstr_get(U->K, "STAGE_NAME", i - 1), b + 3); } else { se(U, "KD_SE_common_00"); U->slot = i; kui_goto(U, KS_MODE); return; } } }
  if (pill(U, kstr_tr(U->K, all ? "All stages and extras open (tap to lock)" : "Open all stages and extras"), 470, 9, 1, 0, 0)) ksave_set(U->V, "openAll", !all);
  if (U->note[0]) text(U, U->note, 90, 292, 380, 12, 1);
  if (pill(U, kstr_tr(U->K, "Back"), 12, 289, 0, 0, 0) || U->back) { se(U, "KD_SE_common_02"); kui_goto(U, KS_PACK); }
}
static void screenMode(KUi *U) {
  static const char *const N[6][4] = { { "Story", "Time Attack", "Exact Size", "Eternal" }, { "Histoire", "Contre la montre", "Taille exacte", "Éternel" }, { "Geschichte", "Zeitangriff", "Exakte Größe", "Ewig" }, { "Storia", "Contro il tempo", "Misura esatta", "Eterno" }, { "Historia", "Contrarreloj", "Tamaño exacto", "Eterno" }, { "ストーリー", "タイムアタック", "ジャストサイズ", "エターナル" } };
  int i, sel = U->mode; background(U); part(U, TX_KR, 0, 176, 480, 106, 0, 214, 480, 106, 1); part(U, TX_KR, 2, 284, 460, 226, -14, 206, 230, 113, 1); kstr_pack(U->K, U->pack); text(U, kstr_get(U->K, "SELECT_MODE", 0), 0, 8, 480, 17, 1);
  for (i = 0; i < 4; i++) { int hit = button(U, N[kstr_lang(U->K)][i], 170, 34 + i * 46, i == U->mode); if (isFocus(U)) sel = i; if (hit) { se(U, "KD_SE_common_00"); U->mode = i; briefing(U); kui_goto(U, KS_KING); return; } }
  text(U, sel < 3 ? kstr_get(U->K, "SELECT_MODEINFO", sel) : kstr_get(U->K, "SELECT_TAIL", 0), 200, 236, 270, 12, 0);
  if (pill(U, kstr_tr(U->K, "Back"), 12, 289, 0, 0, 0) || U->back) { se(U, "KD_SE_common_02"); kui_goto(U, KS_STAGE); }
}
static void screenKing(KUi *U, double dt) { int skip; kingArt(U); skip = pill(U, kstr_tr(U->K, "Skip"), 468, 10, 1, 0, 0); if (U->keys) U->focus = -1; if (talk(U, 240, 136, 340, dt) || skip) { U->cmd = KC_START; return; } if (U->back) { se(U, "KD_SE_common_02"); kui_goto(U, KS_MODE); } if (U->t < 0.5) box(U, 0, 0, 480, 320, 0, 0, 0, 0, 1 - U->t / 0.5); }
static void screenResult(KUi *U, const KPlay *P, double dt) {
  const KSim *S = P->S; int done = U->page >= U->pg.n; char s[60];
  if (U->resWon) { double b = 7 * sin(U->t * 2 * 3.14159265 / 5 - 1.5708); part(U, TX_RES0, 0, 0, 480, 320, 0, 0, 480, 320, 1); part(U, TX_RES1, 0, 0, 480, 320, 0, 26 + b, 480, 320, 1); } else kingArt(U);
  if (!done) { int k; done = talk(U, U->resWon ? 310 : 240, U->resWon ? 21 : 136, 330, dt); k = U->page < U->pg.n ? U->page : U->pg.n - 1; if (U->pg.big[k] && !U->bigSeen) { U->bigSeen = 1; se(U, "KD_SE_res_01"); } if (U->resWon && U->page >= U->endPage && !U->said) { U->said = 1; se(U, "KD_SE_res_00"); U->bgmAt = U->t + 2.6; } if (done) U->focus = -1; }
  if (U->bgmAt > 0 && U->t > U->bgmAt) { U->bgmAt = 0; ksound_bgm(U->A, "KD_BGM_04"); }
  if (U->bigSeen || done) { KStyle st = ktext_style(15, 1, 1, 1, 2); double y = 127; st.lead = 20; kstr_time(U->K, S->frame / 30.0, s, sizeof s); y += ktext_draw(U->T, s, 0, y, 470, &st, -1); khud_size(S->diam, s, sizeof s); y += ktext_draw(U->T, s, 0, y, 470, &st, -1); snprintf(s, sizeof s, "%d", S->picked); ktext_draw(U->T, s, 0, y, 470, &st, -1); }
  if (done) { int a = pill(U, kstr_tr(U->K, "Retry"), 12, 289, 0, 1, 0), b = pill(U, kstr_tr(U->K, "Stage select"), 32 + ktext_width(U->T, kstr_tr(U->K, "Retry"), 12) + 10, 289, 0, 0, 0); if (a) U->cmd = KC_RESTART; else if (b || U->back) { U->cmd = KC_LEAVE; kui_goto(U, KS_STAGE); } }
}
static void screenPause(KUi *U, const KPlay *P) {
  const char *l[4]; int id[4], n = 0, i; l[n] = "Resume"; id[n++] = 0; l[n] = "Restart"; id[n++] = 1; if (P->mode == KM_EXACT) { l[n] = "Stop with this size"; id[n++] = 2; } if (P->mode == KM_ETERNAL) { l[n] = "Finish Eternal mode"; id[n++] = 2; } l[n] = "Stage select"; id[n++] = 3;
  text(U, kstr_tr(U->K, "Paused"), 0, 44, 480, 24, 1); for (i = 0; i < n; i++) { if (button(U, kstr_tr(U->K, l[i]), 90, 92 + i * 48, i == 0)) { se(U, "KD_SE_common_00"); U->paused = 0; if (id[i] == 1) U->cmd = KC_RESTART; else if (id[i] == 2) U->cmd = KC_STOP; else if (id[i] == 3) { U->cmd = KC_LEAVE; kui_goto(U, KS_STAGE); } return; } } if (U->back) U->paused = 0;
}
static void navigate(KUi *U) {   /* to the nearest spot in that direction, as in pad.js */
  int i, b = -1, dx = U->dir == KA_RIGHT ? 1 : U->dir == KA_LEFT ? -1 : 0, dy = U->dir == KA_DOWN ? 1 : U->dir == KA_UP ? -1 : 0; double bs = 1e9; const double *f; if (!U->dir || !U->nhot) { U->dir = 0; return; } U->dir = 0; if (U->focus < 0 || U->focus >= U->nhot) { U->focus = 0; return; } f = U->hot[U->focus];
  for (i = 0; i < U->nhot; i++) { double ax = U->hot[i][0] + U->hot[i][2] / 2 - f[0] - f[2] / 2, ay = U->hot[i][1] + U->hot[i][3] / 2 - f[1] - f[3] / 2, al = ax * dx + ay * dy, s = al + 2 * (fabs(ax * dy) + fabs(ay * dx)); if (i == U->focus || al <= 2) continue; if (s < bs) { bs = s; b = i; } } if (b >= 0) { U->focus = b; se(U, "KD_SE_common_01"); }
}
int kui_draw(KUi *U, KPlay *P, int w, int h, double dt) {
  int over = U->scr == KS_PLAY; U->ss = fmin(w / 480.0, h / 320.0); U->sx = floor((w - 480 * U->ss) / 2); U->sy = floor((h - 320 * U->ss) / 2); U->cmd = KC_NONE; U->nhot = 0; U->t += dt;
  if (over) { if (P && P->S && (P->S->won || P->lost) && !U->paused) { U->overT += dt; if (U->overT > 0.9) { results(U, P); kui_goto(U, KS_RESULT); over = 0; } } if (over && !U->paused) { U->click = U->ok = U->back = U->dir = 0; return KC_NONE; } }
  if (!over) kdraw_clear(U->D, w, h, 0, 0, 0);
  kdraw_2d(U->D, w, h); if (over) { double p[8] = { 0, 0, 0, 0, 0, 0, 0, 0 }, c[4] = { 0, 0, 0, 0.7 }; p[2] = p[4] = w; p[5] = p[7] = h; kdraw_shape(U->D, p, 4, c); }
  kdraw_place(U->D, U->sx, U->sy, U->ss); ktext_scale(U->T, U->ss); if (!over) kdraw_clip(U->D, (int)U->sx, (int)(h - U->sy - 320 * U->ss), (int)(480 * U->ss + 0.5), (int)(320 * U->ss + 0.5));
  switch (over ? KS_PLAY : U->scr) { case KS_LOGO: kdraw_clear(U->D, w, h, 1, 1, 1); part(U, TX_LOGO, 0, 0, 256, 256, 112, 32, 256, 256, 1); if (U->t > 1.6 || U->click || U->ok || U->back) kui_goto(U, KS_TITLE); break;
    case KS_TITLE: screenTitle(U); break; case KS_PACK: screenPack(U); break; case KS_STAGE: screenStage(U); break; case KS_MODE: screenMode(U); break; case KS_KING: screenKing(U, dt); break; case KS_RESULT: screenResult(U, P, dt); break; default: screenPause(U, P); break; }
  navigate(U); U->click = U->ok = U->back = 0; kdraw_clip(U->D, 0, 0, 0, 0); return U->cmd;
}
