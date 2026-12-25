#include "kui.h"
#include "kalbum.h"
#include "khud.h"
#include "klang2.h"
#include "kintro.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { TX_LOGO, TX_TITLE, TX_NAME, TX_BG, TX_KR, TX_ST1, TX_ST2, TX_ST3, TX_KING, TX_KING2, TX_RES0, TX_RES1, TX_EX1, TX_EX2, TX_EX3, TX_SPC, TX_CLIP, TX_ALB, TX_ALB0, TX_ALB1, TX_XR0, TX_XR1, TX_FACE, TX_FLOW, TX_MONO, TX_BAD, TX_CRY, TX_N };
static const char *const FILES[TX_N] = { "ui/TITLE/TITLE000.png", "ui/TITLE/TITLE001.png", "ui/LOGOE/TITLE_L.png", "ui/MODE/ModMBG.png", "ui/MODE/ModK&R.png", "ui/MODE/ModSTAG1.png", "ui/MODE/ModSTAG2.png", "ui/MODE/ModSTAG3.png", "ui/KING/KinSKING.png", "ui/KING/KinSKNG2.png", "ui/GAMEDT2x/GiRes00.png", "ui/GAMEDT2x/GiRes01.png",
  "ui/EXTRA/ExtEXMNU.png", "ui/EXTRA/ExtEXMN2.png", "ui/EXTRA/ExtEXMN3.png", "ui/SCORE/ScoSPC2.png", "ui/SCORE/ScoSCORE.png", "ui/ALBUM/AlbSPC.png", "ui/ALBUM/AlbBG0.png", "ui/ALBUM/AlbBG1.png", "ui/GAMEDT2x/GiEXRSLT.png", "ui/GAMEDT2x/GiEXRSOS.png", "ui/IMAGE/SYSIMG04.png", "ui/IMAGE/SYSIMG03.png", "ui/GAMEDT2x/GiMONO.png", "ui/GAMEDT2x/GiResBad.png", "ui/GAMEDT2x/GiOUJI2.png" };
static const double TW[TX_N] = { 256, 512, 512, 512, 512, 512, 512, 512, 512, 256, 512, 512, 512, 512, 512, 512, 512, 512, 512, 512, 512, 512, 128, 128, 128, 512, 256 }, TH[TX_N] = { 256, 512, 512, 512, 512, 512, 512, 512, 512, 64, 512, 512, 512, 512, 512, 512, 512, 512, 512, 512, 512, 512, 128, 128, 128, 512, 256 };   /* size on the 480 x 320 page */
struct KUi { KDraw *D; KText *T; KFiles *F; KSound *A; KSave *V; KStr *K; unsigned tx[TX_N], re, portJ, ko; int scr, pack, slot, mode, paused, cmd, keys, ok, back, dir, nav, focus, want, nhot; double hot[40][4], mx, my, sx, sy, ss; int click, stop; double t, sayT; KPages pg; int page, endPage, bigSeen, said, saved, resWon; double overT, bgmAt; char note[200]; int recAt, albPack, albStage, albPage, albSel, view[4], pw, ph; KAlbum alb; KIntro *intro; unsigned char seen[128]; char toast[200]; double toastT; int kin, kinOut, intro1, storyThen, optPage, pauseOpt, minuteSaid; double kinP, kinT, rb; int kinSe, saying, fell, warp, warpNo; double warpT; const char *kinModel; int logo; double dark; int askId, askWhat; double stopBox[4]; double badA, badT, badAcc; int badN, badF; unsigned badR; int rbPage, rbA, rbB; const KInfo *nameOf; char nameIn[8], name[160]; int nameLang; };   /* kin: 0 none, 1 in, 2 talk, 3 out, 4 rainbow, 5 done */
static const double WHITE[4] = { 1, 1, 1, 1 };

static unsigned resTex(KDraw *D, const char *dir, const char *n) { char p[1300]; size_t l; unsigned char *b; unsigned t; snprintf(p, sizeof p, "%s%s", dir, n); if (!(b = kfiles_slurp(p, &l))) return 0; t = kdraw_texture_mem(D, b, l); free(b); return t; }
unsigned kui_picture(KDraw *D, const char *res, const char *name) { return resTex(D, res, name); }
void kui_lose(KUi *U) { if (U->scr == KS_STORY || U->scr == KS_ALBUM || U->scr == KS_KING) { if (U->intro) { kintro_close(U->intro, U->D); U->intro = NULL; } kdraw_album(U->D, U->F, NULL); U->albStage = -1; U->scr = KS_STAGE; U->t = 0; U->focus = -1; U->nhot = 0; ksound_bgm(U->A, "KD_BGM_01"); } }
void kui_regain(KUi *U, KDraw *D, KText *T, const char *res) { U->D = D; U->T = T; memset(U->tx, 0, sizeof U->tx); U->re = resTex(D, res, "RE.png"); U->portJ = resTex(D, res, "PORT_J.png"); U->ko = resTex(D, res, "KO.png"); }
KUi *kui_open(KDraw *D, KText *T, KFiles *f, KSound *A, KSave *V, KStr *K, const char *res) { KUi *U = calloc(1, sizeof *U); if (!U) return NULL; U->D = D; U->T = T; U->F = f; U->A = A; U->V = V; U->K = K; U->pack = 1; U->focus = -1; U->mx = -1; U->re = resTex(D, res, "RE.png"); U->portJ = resTex(D, res, "PORT_J.png"); U->ko = resTex(D, res, "KO.png"); return U; }
void kui_strings(KUi *U, KStr *K) { U->K = K; }
int kui_screen(const KUi *U) { return U->scr; }
int kui_paused(const KUi *U) { return U->paused; }
int kui_covers(const KUi *U) { return U->scr != KS_PLAY; }
int kui_onTab(const KUi *U, double x, double y) { double mx = (x - U->sx) / U->ss, my = (y - U->sy) / U->ss; return (fabs(mx - 240) < 52 && my + U->sy / U->ss < 40) || (mx >= U->stopBox[0] && mx < U->stopBox[0] + U->stopBox[2] && my >= U->stopBox[1] && my < U->stopBox[1] + U->stopBox[3]); }   /* the blue Stop button counts too: no stick starts there */
int kui_holds(const KUi *U) { return U->scr == KS_PLAY && U->kin > 0 && U->kin < 5 && !U->kinOut; }   /* at the end the steps go on: the camera and the prince still move */
void kui_choice(const KUi *U, int *s, int *m) { *s = (U->pack - 1) * 7 + U->slot + 1; *m = U->slot == 6 ? KM_EXTRA : U->mode; }
static void se(KUi *U, const char *n) { ksound_se(U->A, n); }
void kui_goto(KUi *U, int s) {
  U->scr = s; U->t = 0; U->focus = -1; U->want = 0; U->note[0] = 0; U->paused = 0; U->click = U->ok = U->back = U->dir = 0; if (s != KS_RESULT) U->overT = 0; if (s == KS_PLAY) { memset(U->seen, 0, sizeof U->seen); U->toastT = 0; U->kin = 0; U->fell = U->warp = 0; U->pauseOpt = 0; }
  if (s == KS_TITLE) ksound_bgm(U->A, "KD_BGM_00"); else if (s == KS_PACK || s == KS_STAGE || s == KS_MODE || s == KS_RECORDS || s == KS_OPTIONS) ksound_bgm(U->A, "KD_BGM_01"); else if (s == KS_ALBUM) ksound_bgm(U->A, "KD_BGM_05"); else if (s == KS_STORY) ksound_bgm(U->A, NULL); else if (s == KS_KING || s == KS_EXTRA) ksound_bgm(U->A, "KD_BGM_02");
}
void kui_act(KUi *U, int a) { U->keys = 1; if (a == KA_OK) U->ok = 1; else if (a == KA_BACK) U->back = 1; else if (a == KA_PAUSE) { if ((U->scr == KS_PLAY && U->kin > 0 && !U->paused) || U->scr == KS_RESULT) U->back = U->scr == KS_PLAY, U->ok = U->scr == KS_RESULT && U->page < U->pg.n; else if (U->scr == KS_PLAY && U->overT == 0) { U->paused = !U->paused; U->askId = 0; U->pauseOpt = 0; U->focus = -1; U->want = 0; U->t = 0; } else U->back = 1; } else if (a == KA_STOP) U->stop = 1; else U->dir = a; }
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
static int preset(const KUi *U);
static double best(const KUi *U, int stage, const char *what, double none) { char k[32]; snprintf(k, sizeof k, "S%03d.%s", stage, what); return ksave_get(U->V, k, none); }
static void keep(KUi *U, int stage, const char *what, double v) { char k[32]; snprintf(k, sizeof k, "S%03d.%s", stage, what); ksave_set(U->V, k, v); }

/* ---- the King talks: one letter every 2 frames with his voice running (FUN_0003fa9c, A247), a tap finishes the page, the next one turns it ---- */
static int talk(KUi *U, double cx, double top, double maxw, double dt) {   /* 1 when the last page is done */
  const char *s; double w, h; int n, len, full; KStyle st = ktext_style(15, 1, 1, 1, 0); if (U->page >= U->pg.n) return 1; s = U->pg.text[U->page]; len = ktext_length(s); U->sayT += dt; n = (int)floor(U->sayT * 15); full = n >= len; if (full) n = len; else if (U->sayT >= 0) U->saying = 1;
  st.lead = 16; st.shadow[0] = 0.07; st.shadow[1] = 0.157; st.shadow[2] = 0.306; st.shadow[3] = 0.8; w = fmin(ktext_width(U->T, s, 15), maxw - 20); h = ktext_lines(U->T, s, w, 15) * 16; { double bh = fmax(67, h + 12); box(U, cx - w / 2 - 10, top, w + 20, bh, 8, 0.58, 0.753, 0.91, 0.74); ktext_draw(U->T, s, cx - w / 2, top + (bh - h) / 2, w, &st, n);
    if (U->scr == KS_PLAY && U->kinOut && U->page == U->rbPage && U->rbB > U->rbA) { static const double C[7][3] = { {0.91,0.09,0.365},{1,0.55,0.1},{1,0.886,0.1},{0.24,0.863,0.24},{0.18,0.77,1},{0.227,0.482,1},{0.627,0.3,1} }; char pre[120], one[8]; const char *q = s; int j = 0; double y = top + (bh - h) / 2; while (*q && j < n && j < U->rbB) { size_t m = 1, u = (size_t)(q - s); while ((q[m] & 0xc0) == 0x80) m++; if (j >= U->rbA && u < sizeof pre && m < sizeof one) { KStyle z = st; memcpy(pre, s, u); pre[u] = 0; memcpy(one, q, m); one[m] = 0; memcpy(z.rgba, C[(j - U->rbA) % 7], sizeof C[0]); ktext_draw(U->T, one, cx - w / 2 + ktext_width(U->T, pre, 15), y, 40, &z, -1); } q += m; j++; } }   /* the word between the # marks is in rainbow colours */
    if (cx == 240) { double p[6], c[4]; p[0] = 236; p[1] = p[5] = top; p[2] = 240; p[3] = top - 14; p[4] = 244; c[0] = 0.58; c[1] = 0.753; c[2] = 0.91; c[3] = 0.74; kdraw_shape(U->D, p, 3, c); }
    if (full && fmod(U->t, 0.9) < 0.55) { double p[6], bx = cx + w / 2 + 1, by = top + bh - 8; p[0] = bx - 4; p[1] = by - 3; p[2] = bx + 4; p[3] = by - 3; p[4] = bx; p[5] = by + 4; kdraw_shape(U->D, p, 3, WHITE); } }
  if (U->ok || U->click) { U->ok = U->click = 0; if (!full) U->sayT = 1e6; else { U->page++; U->sayT = 0; if (U->page >= U->pg.n) return 1; } } return 0;
}
static void kingArt(KUi *U) { part(U, TX_KING, 0, 0, 480, 320, 0, 0, 480, 320, 1); if ((int)(U->t * 30) & 16) part(U, TX_KING2, 0, 0, 256, 64, 108, 36, 256, 64, 1); }
static void briefing(KUi *U) {   /* after menu.js brief() */
  char n[16], t[60], z[40]; int i = U->slot, stage, mode; size_t len; unsigned char *b; KFill v; const char *lim; double sec = 0, mm = 0; static const int TL[5] = { 2, 3, 4, 5, 1 }; kui_choice(U, &stage, &mode); kpages_clear(&U->pg); U->page = 0; U->sayT = -0.5; kstr_pack(U->K, U->pack); snprintf(n, sizeof n, "S%03d", stage);
  { char p[40]; snprintf(p, sizeof p, "data/%s/play.json", n); b = kfiles_read(U->F, p, &len); if (b) { const char *q = strstr((char *)b, "\"time_limit_n\""); int k; if (q && (q = strchr(q, '['))) for (k = 0, lim = q + 1; k <= TL[mode] && lim; k++) { sec = strtod(lim, NULL); lim = strchr(lim, ','); if (lim) lim++; } q = strstr((char *)b, "\"exact_mm\""); if (q && (q = strchr(q, ':'))) mm = strtod(q + 1, NULL); free(b); } }
  memset(&v, 0, sizeof v); kstr_time(U->K, sec, t, sizeof t); khud_size(mm / 10, z, sizeof z); v.goal = kstr_get(U->K, "TARGET_ID", i); v.time = t; v.size = z;
  if (mode == KM_STORY) { kpages_add(&U->pg, U->K, "STORY_INFO", i, i + 1, &v); kpages_add(&U->pg, U->K, "STORY_INFO_COM", 0, -1, &v); } else if (mode == KM_TIME) { kpages_add(&U->pg, U->K, "TIME_INFO", i * 2, i * 2 + 2, &v); kpages_add(&U->pg, U->K, "TIME_INFO_COM", 0, -1, &v); }
  else if (mode == KM_EXACT) { kpages_add(&U->pg, U->K, "SIZE_INFO", i, i + 1, &v); kpages_add(&U->pg, U->K, "SIZE_INFO_COM", 0, -1, &v); } else { kpages_add(&U->pg, U->K, "ETER_INFO", i * 2, i * 2 + 2, &v); kpages_add(&U->pg, U->K, "ETER_INFO_COM", 0, -1, &v); }
}
static int opt(const KUi *U, int i);
static void results(KUi *U, const KPlay *P) {   /* after game.js showResult() and saveRecord() */
  const KSim *S = P->S; char t[60], z[40]; int st = atoi(P->stage + 1); double el = S->frame / 30.0, cm = floor(S->diam * 10 + 1e-6) / 10, err = fabs(floor(S->diam * 10 + 1e-6) - ksim_mission(S, "exact_mm", 0, 0)); KFill v; int tol = (int)ksim_mission(S, "exact_tol_mm", 0, 0);
  char sc[16]; int score = P->x ? P->x->score : 0; memset(&v, 0, sizeof v); snprintf(sc, sizeof sc, "%d", score); v.score = sc; U->resWon = S->won; kpages_clear(&U->pg); U->page = 0; U->sayT = -0.4; U->bigSeen = 0; U->said = 0; U->bgmAt = 0; kstr_pack(U->K, U->pack); kstr_time(U->K, el, t, sizeof t); khud_size(P->mode == KM_EXACT && err > tol ? S->goal : S->diam, z, sizeof z); v.goal = kstr_get(U->K, "TARGET_ID", (st - 1) % 7); v.time = t; v.size = z;
  if (S->won && U->kin != 5) { static const char *const E[5] = { "STORY_END", "TIME_END", "SIZE_END", "ETER_END", "TIME_END" }; kpages_add(&U->pg, U->K, E[P->mode], 0, -1, &v); kpages_add(&U->pg, U->K, "END_COM", 0, -1, &v); } U->endPage = U->pg.n;
  if (P->mode == KM_STORY) { if (S->won) { kpages_add(&U->pg, U->K, U->pack == 2 && st == 8 ? "=STORY_RES002" : "STORY_RES01", 0, -1, &v); kpages_add(&U->pg, U->K, el > ksim_mission(S, "time_limit_n", 0, 0) ? "STORY_RES02" : "STORY_RES03", 0, -1, &v); } else kpages_add(&U->pg, U->K, "STORY_FAIL", 0, -1, &v); }
  else if (P->mode == KM_EXACT) kpages_add(&U->pg, U->K, (err == 0 || (P->perfect && err <= fmax(10, floor(ksim_mission(S, "exact_mm", 0, 0) * 0.01 + 1e-9)))) ? "SIZE_RES03" : err > tol ? "SIZE_RES02" : "SIZE_RES01", 0, -1, &v); else if (P->mode == KM_ETERNAL) kpages_add(&U->pg, U->K, "ETER_RES", 0, -1, &v);
  else if (P->x) { static const int T[3][3] = { { 2000, 5500, 10000 }, { 2000, 5500, 10000 }, { 15000, 50000, 90000 } }; char g[16]; int i, k = 1; for (i = 0; i < 3; i++) if (score >= T[P->x->kind-1][i]) k = i + 2; snprintf(g, sizeof g, "EXTRA_RES0%d", k); kpages_add(&U->pg, U->K, g, 0, -1, &v); if (score > best(U, st, "score", 0)) keep(U, st, "score", score); }
  else { kpages_add(&U->pg, U->K, "TIME_RES01", 0, -1, &v); kpages_add(&U->pg, U->K, S->diam * 10 < ksim_mission(S, "ta_goal_mm", 0, 0) ? "TIME_RES02" : "TIME_RES03", 0, -1, &v); }
  if (S->won && preset(U) == 2) { static int last; const char *const *e = KEASY[kstr_lang(U->K)][P->mode][last = (last + 1) % KEASYV]; int i; for (i = 0; i < KEASYP && e[i]; i++) kpages_text(&U->pg, e[i]); }   /* the King's remark after a win on Easy (A235) */
  if (S->won) { int k; double a = best(U, st, "got0", 0), b = best(U, st, "got1", 0); unsigned x = (unsigned)a, y = (unsigned)b; for (k = 0; k < 64; k++) if (P->got[k]) { if (k < 32) x |= 1u << k; else y |= 1u << (k - 32); } keep(U, st, "got0", x); keep(U, st, "got1", y); }   /* for the Collection */
  if (!S->won) { U->badA = U->badAcc = 0; U->badT = 60; U->badN = U->badF = 0; ksound_bgm(U->A, NULL); se(U, "KD_SE_over_01"); }
  if (P->minute && P->mode != KM_STORY) return;   /* a longer run cannot be compared */
  if (P->mode == KM_STORY && S->won) { keep(U, st, "cleared", 1); if (P->minute) return; if (el < best(U, st, "story", 1e9)) keep(U, st, "story", floor(el * 100 + 1e-6) / 100); } else if (P->mode == KM_EXACT) { if (err < best(U, st, "exact", 1e9)) { keep(U, st, "exact", err); keep(U, st, "exactk", (err == 0 || (P->perfect && err <= fmax(10, floor(ksim_mission(S, "exact_mm", 0, 0) * 0.01 + 1e-9)))) ? 2 : err <= tol); } } else if (P->mode == KM_TIME) { if (cm > best(U, st, "time", 0)) keep(U, st, "time", cm); } else if (P->mode == KM_ETERNAL && cm > best(U, st, "eternal", 0)) keep(U, st, "eternal", cm);
}

static void navigate(KUi *U);
/* ---- blue buttons and green circles of the records, the Collection, and the options (ui.css .abbtn, .abcir) ---- */
static int slate(KUi *U, const char *s, double x, double y, double w, double h, int sel, int first, int dim) {
  int hit = spot(U, x, y, w, h, first); KStyle st = ktext_style(10.5, 1, 1, 1, 1); double tw = ktext_width(U->T, s, 10.5); ring(U, x, y, w, h, 9); if (sel) { box(U, x, y, w, h, 9, 1, 0.94, 0.66, 1); box(U, x + 1, y + 1, w - 2, h - 2, 8, 0.863, 0.604, 0, 1); box(U, x + 1, y + 1, w - 2, h * 0.52, 8, 0.98, 0.8, 0.25, 1); } else { box(U, x, y, w, h, 9, 0.784, 0.95, 1, 1); box(U, x + 1, y + 1, w - 2, h - 2, 8, 0.08, 0.59, 0.86, 1); box(U, x + 1, y + 1, w - 2, h * 0.52, 8, 0.27, 0.77, 0.97, 1); }
  if (dim) st.rgba[3] = 0.6; if (tw > w - 10) { st.size = 10.5 * (w - 10) / tw; if (st.size < 8) st.size = 8; } { int n = ktext_lines(U->T, s, w - 8, st.size); st.lead = n > 1 ? st.size * 1.12 : h - 2; ktext_draw(U->T, s, x + 4, n > 1 ? y + (h - n * st.lead) / 2 : y, w - 8, &st, -1); } return hit;
}
static int circle(KUi *U, double x, double y, int kind, int off) {   /* kind: -1 and 1 for the pages, 0 to go back */
  int hit = spot(U, x, y, 40, 40, 0) && !off; double c = x + 20, m = y + 20, k = off ? 0.55 : 1, p[6]; ring(U, x, y, 40, 40, 20); box(U, x, y, 40, 40, 20, 0.85, 0.97, 0.77, 1); box(U, x + 2, y + 2, 36, 36, 18, 0.2 * k, 0.62 * k, 0.1 * k, 1); box(U, x + 6, y + 4, 28, 20, 10, 0.5 * k, 0.83 * k, 0.32 * k, 0.8);
  if (kind) { p[0] = c + kind * 8; p[1] = m; p[2] = c - kind * 6; p[3] = m - 9; p[4] = c - kind * 6; p[5] = m + 9; } else { box(U, c - 4, m - 7, 12, 4, 2, 1, 1, 1, 1); box(U, c + 5, m - 7, 4, 14, 2, 1, 1, 1, 1); box(U, c - 8, m + 4, 17, 4, 2, 1, 1, 1, 1); p[0] = c - 11; p[1] = m - 5; p[2] = c - 2; p[3] = m - 11; p[4] = c - 2; p[5] = m + 1; } kdraw_shape(U->D, p, 3, WHITE); return hit;
}
static const char *stageOf(int pack, int i) { static char s[3][16]; static int k; char *o = s[k = (k + 1) % 3]; snprintf(o, 16, "S%03d", (pack - 1) * 7 + i + 1); return o; }

/* ---- records (A230): the clipboard shows every mode of the chosen stage ---- */
static void clipLine(KUi *U, const char *s, double y, int red) { KStyle st = ktext_style(11, red ? 1 : 0, 0, 0, 1); st.shadow[3] = 0; st.lead = 12; ktext_draw(U->T, s, 200, y, 260, &st, -1); }
static void screenRecords(KUi *U) {
  int i, packs = U->recAt == -2, first = 1; part(U, TX_SPC, 0, 0, 480, 320, 0, 0, 480, 320, 1); part(U, TX_CLIP, 0, 0, 292, 320, 185, 0, 292, 320, 1); kstr_pack(U->K, U->pack); clipLine(U, kstr_get(U->K, "SCORE_CONT", 0), 97, 0);
  if (circle(U, 10, 10, 0, 0) || U->back) { se(U, "KD_SE_common_02"); U->back = 0; if (packs) kui_goto(U, KS_STAGE); else { U->recAt = -2; U->focus = -1; } return; }
  if (packs) { text(U, kstr_get(U->K, "STAGEPACK_SELECT", 0), 0, 70, 186, 11, 1); for (i = 0; i < 3; i++) if (slate(U, kstr_get(U->K, "STAGEPACK_TYPE1", i), 7, 110 + i * 48, 172, 30, 0, i == U->pack - 1, 0)) { se(U, "KD_SE_common_00"); U->pack = i + 1; U->recAt = -1; U->focus = -1; return; } return; }
  for (i = 0; i < 7; i++) { if (slate(U, kstr_get(U->K, "STAGE_NAME", i), 7, 54 + i * 36, 172, 30, i == U->recAt, first && (U->recAt < 0 || i == U->recAt), 0)) { se(U, "KD_SE_common_00"); U->recAt = i; } if (U->keys && isFocus(U)) U->recAt = i; }
  if (U->recAt < 0) return; clipLine(U, kstr_get(U->K, "STAGE_NAME", U->recAt), 123, 0);
  { static const char *const W[4] = { "story", "time", "exact", "eternal" }; int st = (U->pack - 1) * 7 + U->recAt + 1; char s[90], z[40]; const char *q = kstr_get(U->K, "QUESTION", 0);
    if (U->recAt == 6) { double v = best(U, st, "score", 0); box(U, 199, 158, 264, 30, 0, 0.98, 0.98, 0.98, 1); box(U, 199, 222, 264, 72, 0, 0.98, 0.98, 0.98, 1); snprintf(s, sizeof s, "%.0f pt", v); clipLine(U, kstr_get(U->K, "SCORE_CONT", 5), 191, 0); clipLine(U, v > 0 ? s : q, 207, 1); return; }
    for (i = 0; i < 4; i++) { double v = best(U, st, W[i], -1); clipLine(U, kstr_get(U->K, "SCORE_CONT", 1 + i), 159 + 32 * i, 0); if (v < 0) snprintf(s, sizeof s, "%s", q); else if (i == 0) kstr_time(U->K, v, s, sizeof s); else { khud_size(i == 2 ? v / 10 : v, z, sizeof z); if (i != 2) snprintf(s, sizeof s, "%s", z); else { static const char *const W3[3] = { "Far-off!", "Close!", "Perfect!" }; int e = v == 0 ? 2 : (int)best(U, st, "exactk", -1); snprintf(s, sizeof s, "%s%s\xc2\xb1%s", e < 0 ? "" : opt(U, 19) ? kstr_tr(U->K, W3[e % 3]) : kstr_get(U->K, "SCORE_SIZE", e % 3), e < 0 ? "" : opt(U, 19) || strstr(kstr_get(U->K, "SCORE_SIZE", e % 3), "!") || strstr(kstr_get(U->K, "SCORE_SIZE", e % 3), "\xef\xbc\x81") ? " " : "! ", z); } } clipLine(U, s, 175 + 32 * i, 1); } }
}

/* ---- the Collection (A206) ---- */
static void again(KUi *U) { kdraw_view(U->D, U->pw, U->ph); kdraw_2d(U->D, U->pw, U->ph); kdraw_place(U->D, U->sx, U->sy, U->ss); }
static void model(KUi *U, int album, const char *name, double x, double y, double w, double h, double yaw) { kdraw_model(U->D, album, name, (int)(U->sx + x * U->ss), (int)(U->ph - U->sy - (y + h) * U->ss), (int)(w * U->ss), (int)(h * U->ss), yaw); again(U); if (kui_covers(U)) kdraw_clip(U->D, U->view[0], U->view[1], U->view[2], U->view[3]); }
static void openAlbum(KUi *U, int i) {
  unsigned char got[128] = { 0 }; int st = (U->pack - 1) * 7 + i + 1, k; unsigned a = (unsigned)best(U, st, "got0", 0), b = (unsigned)best(U, st, "got1", 0); for (k = 0; k < 64; k++) got[k] = k < 32 ? a >> k & 1 : b >> (k - 32) & 1;
  kalbum_load(&U->alb, U->F, stageOf(U->pack, i), KLANG_ID[kstr_lang(U->K)], got); kdraw_album(U->D, U->F, stageOf(U->pack, i)); U->albStage = i; U->albPage = U->albSel = 0; U->focus = -1;
}
static void screenAlbum(KUi *U) {
  static const double INK[3] = { 1, 1, 1 }; int i; KStyle st = ktext_style(11, INK[0], INK[1], INK[2], 1); part(U, TX_ALB, 0, 0, 480, 320, 0, 0, 480, 320, 1); kstr_pack(U->K, U->pack);
  if (U->albStage < 0) { int stages = U->albStage == -1;   /* the cover: pack, then stage */
    part(U, TX_ALB0, 0, 0, 250, 320, 231, 0, 250, 320, 1); st.shadow[3] = 0; st.size = 11.5; st.lead = 14; ktext_draw(U->T, kstr_get(U->K, "ALBUM", 1), 238, 110, 236, &st, -1); st.size = 10.5; st.lead = 12; ktext_draw(U->T, kstr_get(U->K, "ALBUM", 0), 246, 218, 228, &st, -1); if (stages) { st.size = 11; st.lead = 32; ktext_draw(U->T, kstr_get(U->K, "STAGEPACK_TYPE1", U->pack - 1), 275, 167, 176, &st, -1); }
    text(U, stages ? kstr_get(U->K, "PACK_STAGE", 0) : kstr_get(U->K, "STAGEPACK_SELECT", 0), 40, stages ? 14 : 70, 180, 11, 1);
    if (circle(U, 11, 9, 0, 0) || U->back) { se(U, "KD_SE_common_02"); U->back = 0; if (stages) { U->albStage = -2; U->focus = -1; } else { kdraw_album(U->D, U->F, NULL); kui_goto(U, KS_STAGE); } return; }
    for (i = 0; i < (stages ? 7 : 3); i++) if (slate(U, kstr_get(U->K, stages ? "STAGE_NAME" : "STAGEPACK_TYPE1", i), 34, stages ? 52 + i * 36 : 110 + i * 48, 176, 30, 0, stages ? i == 0 : i == U->pack - 1, 0)) { se(U, "KD_SE_common_00"); if (stages) openAlbum(U, i); else { U->pack = i + 1; U->albStage = -1; U->focus = -1; } return; } return; }
  { int pages = (U->alb.n + 5) / 6, t = 0; const KAlbumItem *it; char s[20]; if (pages < 1) pages = 1; part(U, TX_ALB1, 0, 0, 480, 320, 0, 0, 480, 320, 1);
    if (circle(U, 11, 9, 0, 0) || U->back) { se(U, "KD_SE_common_02"); U->back = 0; U->albStage = -1; U->focus = -1; return; }
    for (i = 0; i < 6 && U->albPage * 6 + i < U->alb.n; i++) { int k = U->albPage * 6 + i; it = &U->alb.item[k]; if (slate(U, it->got ? it->name : kstr_get(U->K, "QUESTION", 0), 12, 52 + i * 35.8, 214, 30, k == U->albSel, k == U->albSel, !it->got)) { se(U, "KD_SE_common_01"); U->albSel = k; } if (U->keys && isFocus(U)) U->albSel = k; }
    if (circle(U, 11, 268, -1, U->albPage == 0)) t = -1; if (circle(U, 431, 268, 1, U->albPage >= pages - 1)) t = 1; snprintf(s, sizeof s, "%d / %d", U->albPage + 1, pages); st.lead = 32; ktext_draw(U->T, s, 92, 271, 60, &st, -1);
    if (U->albSel < U->alb.n) { KStyle d = ktext_style(10.5, 1, 1, 1, 0); double y = 197; it = &U->alb.item[U->albSel]; d.lead = 12; if (it->got) y += ktext_draw(U->T, it->text, 273, 197, 188, &d, -1); if (opt(U, 20) && U->albStage != 6) { char z[40], b[60]; khud_size(it->mm / 10, z, sizeof z); snprintf(b, sizeof b, "\xe2\x89\xa5 %s", z); ktext_draw(U->T, b, 273, y, 188, &d, -1); } }
    if (U->albSel < U->alb.n && (it = &U->alb.item[U->albSel])->got) { model(U, 1, it->model, 289, 41, 144, 145, 0.6); }
    if (t) { se(U, "KD_SE_common_00"); U->albPage += t; U->albSel = U->albPage * 6; } }
}

/* ---- options ---- */
static const char *const OPTNAME[7] = { "Options", "Options", "Optionen", "Opzioni", "Opciones", "オプション", "옵션" }, *const FULLNAME[7] = { "Full screen", "Plein écran", "Vollbild", "Schermo intero", "Pantalla completa", "全画面", "전체 화면" };
#include "kpause.inc"

/* ---- the extra stages' own picture with the rules, and the opening stories ---- */
static void screenExtra(KUi *U) {
  char s[600], *w = s; const char *q; KStyle st = ktext_style(11.5, 1, 1, 1, 0); part(U, TX_EX1 + U->pack - 1, 0, 0, 480, 320, 0, 0, 480, 320, 1); kstr_pack(U->K, U->pack);
  for (q = kstr_get(U->K, "EXTRA_GUIDE", 0); *q && w < s + sizeof s - 2; q++) if (!strncmp(q, "\xe3\x80\x80", 3)) q += 2; else *w++ = *q; *w = 0; st.lead = 15; ktext_draw(U->T, s, 234, 26, 220, &st, -1);
  snprintf(s, sizeof s, "%s", kstr_get(U->K, "EXTRA_BTN", 0)); for (w = s; *w; w++) if (*w == '\n') *w = ' '; if (!s[0]) strcpy(s, "START"); if (slate(U, s, 265, 274, 156, 38, 0, 1, 0)) { se(U, "KD_SE_common_00"); U->intro1 = 1; U->cmd = KC_START; return; }
  if (circle(U, 6, 4, 0, 0) || U->back) { se(U, "KD_SE_common_02"); kui_goto(U, KS_STAGE); }
}
static void story(KUi *U, int then) { kintro_close(U->intro, U->D); U->intro = kintro_open(U->D, U->F, U->pack); U->storyThen = then; kui_goto(U, KS_STORY); }
static void screenStory(KUi *U, double dt) {
  int over = !U->intro; if (U->intro) { kintro_draw(U->intro, U->D, U->T, U->K, U->view); if (pill(U, kstr_tr(U->K, "Skip"), 468, 10, 1, 0, 0) || U->click || U->ok || U->back) kintro_skip(U->intro); U->back = 0; over = kintro_step(U->intro, U->A, dt); }
  if (over) { char k[16]; kintro_close(U->intro, U->D); U->intro = NULL; snprintf(k, sizeof k, "seen.%d", U->pack); ksave_set(U->V, k, 1); if (U->storyThen) { briefing(U); kui_goto(U, KS_KING); } else kui_goto(U, KS_STAGE); }
}

/* ---- the King inside the stage (A218): game.js kinOpen and kinStep ---- */
static double unit(double v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static void kinStart(KUi *U, const KPlay *P, int out) {
  const KSim *S = P->S; int st = (atoi(P->stage + 1) - 1) % 7, a = 0, b = 0; KFill v; char t[60], z[40]; memset(&v, 0, sizeof v); kpages_clear(&U->pg); U->page = 0; U->sayT = 0; U->kin = 1; U->kinP = U->kinT = U->rb = 0; U->kinSe = 0; U->kinOut = out; U->kinModel = NULL; kstr_pack(U->K, U->pack);
  if (out) { static const char *const E[5] = { "STORY_END", "TIME_END", "SIZE_END", "ETER_END", "TIME_END" }; kpages_add(&U->pg, U->K, E[P->mode], 0, -1, &v); kpages_add(&U->pg, U->K, "END_COM", 0, -1, &v); { const char *q = kstr_get(U->K, "END_COM", 0); int i = 0; U->rbPage = U->pg.n - 1; U->rbA = U->rbB = -1; for (; *q; q++) { if (*q == '#') { if (U->rbA < 0) U->rbA = i; else if (U->rbB < 0) U->rbB = i; } else if ((*q & 0xc0) != 0x80) i++; } } return; }
  kstr_time(U->K, P->timeLimit < 1e9 ? P->timeLimit : 0, t, sizeof t); khud_size(S->goal, z, sizeof z); v.goal = kstr_get(U->K, "TARGET_ID", st); v.time = t; v.size = z; kpages_add(&U->pg, U->K, "START_GAME", P->x ? 6 : st, P->x ? 7 : st + 1, &v);
  if (P->mode == KM_STORY) { a = 0; b = 4; if (S->target) U->kinModel = S->target->nframes ? S->target->frames[0] : S->target->model; } else if (P->mode == KM_TIME) { a = 4; b = 6; } else if (P->mode == KM_EXACT) { a = 6; b = 8; } else if (P->mode == KM_ETERNAL) { a = 8; b = 10; } else { a = 10; b = P->x && P->x->kind == KX_GALAGA ? 11 : 14; } kpages_add(&U->pg, U->K, "START_COM", a, b, &v);
}
/* the King's flower: seven petals that swell in turn; the whole thing turns 4 degrees a frame (A259) */
static void blob(KUi *U, double cx, double cy, double t, double flow) {
  double q[60], uv[60], r0 = 50 * (0.45 + 0.55 * flow), ro = t * 2.13; int i, k; if (flow <= 0) return;
  for (k = 0; k < 3; k++) { q[0] = cx; q[1] = cy; uv[0] = uv[1] = 0.5; for (i = 0; i <= 28; i++) { double a = (k * 28 + i) / 84.0 * 6.283185307, r = r0 * (1 + 0.1 * cos(7 * a - t * 2.2) + 0.035 * sin(3 * a - t * 2.6)); q[i*2+2] = cx + cos(a + ro) * r; q[i*2+3] = cy + sin(a + ro) * r; uv[i*2+2] = 0.5 + cos(a) * r / 116; uv[i*2+3] = 0.5 + sin(a) * r / 116; } kdraw_shape_tex(U->D, tex(U, TX_FLOW), q, uv, 30, 0.92 * flow); }   /* three slices: a shape has 32 points at most */
}
static void kinDraw(KUi *U, KPlay *P, double dt) {
  static const double BAND[7][3] = { {1,0,0},{0.97,0.58,0.114},{1,0.9,0},{0,1,0},{0,0,1},{0.4,0.176,0.569},{1,0,1} }; double flow = 1, face = 1, blk = 0, p, bob, cy; int i, j, skip = 0; U->kinT += dt; p = U->kinP += dt; bob = U->kinOut || U->kinT < 0.55 ? 0 : sin((U->kinT - 0.55) / 1.2 * 6.283185307); cy = 53 + 5 * bob;   /* A257 */
  if (U->kin == 1) { blk = U->kinOut ? 0 : 1 - unit(p / 0.3); flow = unit((p - 0.15) / 0.45); face = unit((p - 0.55) / 0.5); if (p > 1.25) { U->kin = 2; U->kinP = 0; } }
  else if (U->kin == 3) { flow = 1 - unit((p - 0.15) / 0.4); face = 1 - unit(p / 0.35); if (p > 0.6) { U->kin = 0; return; } }
  else if (U->kin == 4) { if (!U->kinSe && p > 0.15) { U->kinSe = 1; se(U, "KD_SE_res_00"); } U->rb = p < 0.15 ? 0 : p < 1.15 ? p - 0.15 : p < 1.3 ? 1 : unit(1 - (p - 1.3)); if (p > 1.15) P->gone = 1; blk = unit((p - 2.4) / 0.6); if (p > 3.05) { U->kin = 5; return; } }
  blob(U, 240, cy, U->kinT, flow);
  if (U->rb > 0) { double L = 262 * U->rb, y0 = 67; for (i = 0; i < 7; i++) { double u0 = (-1 + i * 2 / 7.0) * 0.96, u1 = u0 + 0.96 * 2 / 7, end = L * (1 - 0.05 * sin((i + 0.5) * 1.9)), y1 = end * 0.86, c[4], q[8]; c[0] = BAND[i][0]; c[1] = BAND[i][1]; c[2] = BAND[i][2]; c[3] = 1; q[0] = 240; q[1] = y0; q[2] = 240 + u0 * y1; q[3] = y0 + y1; q[4] = 240 + u1 * y1 + 0.4; q[5] = y0 + y1; kdraw_shape(U->D, q, 3, c); for (j = 0; j < 6; j++) { double a = y1 + (end - y1) * j / 6, b = y1 + (end - y1) * (j + 1) / 6; c[3] = 1 - (j + 0.5) / 6; q[0] = 240 + u0 * a; q[2] = 240 + u1 * a + 0.4; q[4] = 240 + u1 * b + 0.4; q[6] = 240 + u0 * b; q[1] = q[3] = y0 + a; q[5] = q[7] = y0 + b; kdraw_shape(U->D, q, 4, c); } } }
  if (face > 0) part(U, TX_FACE, U->rb > 0 ? 64 : 0, 0, 64, 118, 220.8, 13.3 + 10 * bob, 38.5, 71, face);
  if (U->kin == 2) { if (U->kinModel) { box(U, 180, 181, 120, 120, 8, 0.97, 0.83, 0.56, 0.88); model(U, (atoi(P->stage + 1) - 1) % 7 ? 2 : 0, U->kinModel, 184, 185, 112, 112, 0.6 + U->kinT * 1.2);   /* the first stage of a pack shows the object, the others only its shape (A254) */ } if (talk(U, 240, 104, 340, dt)) { U->kin = U->kinOut ? 4 : 3; U->kinP = 0; } }
  skip = pill(U, kstr_tr(U->K, "Skip"), 12, 289, 0, 0, 0) || U->back; if (skip && U->kin != 4) { if (U->kinOut) { U->kin = 4; U->kinP = 0; } else U->kin = 0; }   /* at the end only the talk is skipped, the Royal Rainbow still comes; a second press ends that too */
  else if (skip) { U->kin = 5; P->gone = 1; }
  if (blk > 0) box(U, -480, -320, 1440, 960, 0, 0, 0, 0, blk);
}
/* first finds: the item that opens the pack's extra stage, and the King's achievements (MonoHit.cppi, A114). The King says so at the top of the screen */
static void finds(KUi *U, const KPlay *P) {
  static const char *const A[3][13] = { { "CARD", "CHECKBOARD", "SKULL", "MANTANKEN_D", "SALE", "COFFIN", "CHINAMENU", "KIRIN", "SPACEDOG", "CHAKURIKU", "GRANGE", "SEADRA", "BERRY" }, { "MASCOT", "MONOCYCLE", "MANHOLE", "OBELISK", "BEEFBONE", "BIGMONEY", "REDBEANS", "SHERIFF", "ROSETTA", "SHIP06", "TAXFREE", "COLTOWER", "FISH04_D" }, { "GREETING", "PICTUREBOOK", "TOOTHFAIRY", "MANBALLOON_D", "WOLFMAN", "JACK02", "GUARD", "TABLESOCCER", "HOTDOGSHOP", "TURKEY", "GASBAG", "CHERRY", "BOSSGALAGA" } }, *const X[3] = { "PACMAN", "TEKKENKUMA", "GALAGA" };
  const KSim *S = P->S; int st = atoi(P->stage + 1), pk = (st - 1) / 7, i, j; char k[32]; for (i = 0; i < S->ninfos && i < 128; i++) { const char *n = S->infos[i].name, *say = NULL; if (!P->got[i] || U->seen[i]) continue; U->seen[i] = 1;
    snprintf(k, sizeof k, "extra%d", pk + 1); if (!strncmp(n, X[pk], strlen(X[pk])) && ksave_get(U->V, k, 0) == 0) { ksave_set(U->V, k, 1); say = "UNLOCK_EX"; }
    for (j = 0; j < 13; j++) { if (strncmp(n, A[pk][j], strlen(A[pk][j])) || (!strcmp(A[pk][j], "GUARD") && st != 18)) continue; snprintf(k, sizeof k, "ach%d.%d", pk + 1, j); if (ksave_get(U->V, k, 0) != 0) continue; ksave_set(U->V, k, 1); if (!say) say = "ACHIEVEMENT"; }
    if (say) { const char *q; size_t m = 0; kstr_pack(U->K, pk + 1); for (q = kstr_get(U->K, say, 0); *q && m < sizeof U->toast - 1; q++) if (*q != '&' && *q != '$' && *q != '#') U->toast[m++] = *q; while (m && U->toast[m-1] == '\n') m--; U->toast[m] = 0; U->toastT = 0.001; } }
  if (P->fell != U->fell) { U->fell = P->fell; if (opt(U, 12)) { U->warp = 1; U->warpT = 0; U->warpNo = (U->warpNo + 1 + (int)(S->frame % (KWARPS - 1))) % KWARPS; } else { snprintf(U->toast, sizeof U->toast, "%s", kstr_tr(U->K, "Back on the map")); U->toastT = 0.001; } }
  if (P->timeLimit > 60 && P->timeLimit < 1e9 && !S->won) { double left = P->timeLimit - (P->x ? kextra_time(P) : S->frame / 30.0); if (left <= 60 && left > 59 && !U->minuteSaid) { U->minuteSaid = 1; snprintf(U->toast, sizeof U->toast, "%s", kstr_get(U->K, "REMAIN_1MIN", 0)); { size_t m = strcspn(U->toast, "&$"); while (m && (U->toast[m-1] == '\n' || U->toast[m-1] == ' ')) m--; U->toast[m] = 0; } U->toastT = 0.001; } else if (left > 61) U->minuteSaid = 0; }
}
/* the Royal Warp (game.js drawWarp): dark with the King's head and a title, then his words in a box; times in 1/30 s */
static void royal(KUi *U, double dt) {
  const char *const *w = KWARP[kstr_lang(U->K)][U->warpNo]; double t = U->warpT += dt * 30; int len = ktext_length(w[1]); if (U->warp == 2 && t < len * 1.5) U->saying = 1;
  if (U->warp == 1) { double a = fmax(0, fmin(1, fmin(t / 12, (54 - t) / 12))); KStyle st = ktext_style(15, 1, 1, 1, 1); st.rgba[3] = a; box(U, -480, -320, 1440, 960, 0, 0.02, 0.012, 0.06, a); part(U, TX_FACE, 0, 0, 64, 118, 222.6, 90 + sin(t * 0.2) * 2.6, 34.7, 64, a); ktext_draw(U->T, w[0], 0, 164, 480, &st, (int)(t / 1.2)); if (t >= 54) { U->warp = 2; U->warpT = 0; } return; }
  { double a = fmin(1, (len * 1.5 + 90 - t) / 20), h, bw, bh, p[6], c[4]; KStyle st = ktext_style(13, 1, 1, 1, 0); if (a <= 0) { U->warp = 0; return; } st.lead = 16; st.rgba[3] = a; st.shadow[0] = 0.07; st.shadow[1] = 0.157; st.shadow[2] = 0.306; st.shadow[3] = 0.8 * a;   /* the same pale blue box as everywhere else (A265) */
    bw = fmax(140, fmin(ktext_width(U->T, w[1], 13) + 1, 320)); h = ktext_lines(U->T, w[1], bw, 13) * 16; bh = fmax(67, h + 14); part(U, TX_FACE, 0, 0, 64, 118, 220.8, 81, 38.5, 71, a); box(U, 240 - bw / 2 - 10, 160, bw + 20, bh, 8, 0.58, 0.753, 0.91, 0.8 * a); p[0] = 236; p[1] = p[5] = 160; p[2] = 240; p[3] = 146; p[4] = 244; c[0] = 0.58; c[1] = 0.753; c[2] = 0.91; c[3] = 0.8 * a; kdraw_shape(U->D, p, 3, c); ktext_draw(U->T, w[1], 240 - bw / 2, 160 + (bh - h) / 2, bw, &st, (int)(t / 1.5)); }
}
/* the King at the upper left on his flower, and a box that types (drawToast in game.js, A259). toastT counts up */
static void toast(KUi *U, double dt) {
  double e, left, out, ba, w, h, bh; int n, len = ktext_length(U->toast); KStyle st = ktext_style(13, 1, 1, 1, 0); if (U->toastT <= 0) return; e = U->toastT; U->toastT += dt; left = 1.9 + len / 15.0 + 2.4 - e; if (left <= 0) { U->toastT = 0; return; } out = unit(left / 0.35); n = (int)floor((e - 1.9) * 15);
  kdraw_place(U->D, 0, 0, U->ss); blob(U, 46, 73, e, unit(e / 0.4) * out); part(U, TX_FACE, 0, 0, 64, 118, 26.8, 35, 38.5, 71, unit((e - 0.4) / 0.4) * out); ba = unit((e - 1.1) / 0.4) * unit((left - 0.35) / 0.2);
  if (ba > 0) { st.lead = 16; st.rgba[3] = ba; st.shadow[0] = 0.07; st.shadow[1] = 0.157; st.shadow[2] = 0.306; st.shadow[3] = 0.8 * ba; w = fmax(140, fmin(ktext_width(U->T, U->toast, 13), fmax(120, U->pw / U->ss - 240))); h = ktext_lines(U->T, U->toast, w, 13) * 16; bh = fmax(67, h + 14); box(U, 160, 47, w + 20, bh, 8, 0.58, 0.753, 0.91, 0.8 * ba); ktext_draw(U->T, U->toast, 170, 47 + (bh - h) / 2, w, &st, n < 0 ? 0 : n < len ? n : len); }
  if (n >= 0 && n < len) U->saying = 1; kdraw_place(U->D, U->sx, U->sy, U->ss);
}

/* ---- screens ---- */
static void screenTitle(KUi *U) {
  int ja = kstr_lang(U->K) == 5; char l[40]; part(U, TX_TITLE, 1, 0, 480, 320, 0, 0, 480, 320, 1);
  if (ja) { KStyle st = ktext_style(44, 1, 0.894, 0.361, 1); st.lead = 52; st.space = 2; st.edge = 1.6; st.edgeRgba[0] = 0.478; st.edgeRgba[1] = 0.165; st.edgeRgba[3] = 1; st.shadow[0] = 0.478; st.shadow[1] = 0.165; st.shadow[2] = 0; st.shadow[3] = 1; st.sy = 3; ktext_draw(U->T, "塊魂 モバイル 2", 0, 18, 480, &st, -1); pic(U, U->portJ, 180, 76, 121, 52); }
  else if (kstr_lang(U->K) == 6) { pic(U, U->ko, 66, 4, 118, 92); pic(U, U->re, 173, 43, 85, 48); part(U, TX_NAME, 296, 0, 153, 51, 262, 2, 153, 51, 1); part(U, TX_NAME, 288, 51, 161, 47, 254, 53, 161, 47, 1); }   /* Nonny's Korean lettering */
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
  int i, all = ksave_get(U->V, "openAll", 0) != 0; background(U); kstr_pack(U->K, U->pack); text(U, kstr_get(U->K, "PACK_STAGE", 0), 14, 9, 0, 15, 0);
  for (i = 0; i < 6; i++) { static const double AY[3] = { 1, 135, 269 }; int st = (U->pack - 1) * 7 + i + 1, lock = i > 0 && !all && best(U, st - 1, "cleared", 0) == 0, hit; double x = 22 + i % 3 * 156, y = 40 + i / 3 * 113, k = 512 / 308.0, s[4], d[4], t = best(U, st, "story", 0); hit = spot(U, x, y, 124, 82, i == U->slot);
    if (isFocus(U)) box(U, x - 2, y - 2, 128, 86, 8, 1, 0.824, 0.29, 1); else box(U, x, y, 124, 82, 6, lock ? 0.6 : 1, lock ? 0.6 : 1, lock ? 0.6 : 1, 1);
    s[0] = (i % 2 * 202 + k) / 512; s[1] = (AY[i / 2] + k) / 512; s[2] = 120 * k / 512; s[3] = 78 * k / 512; d[0] = x + 2; d[1] = y + 2; d[2] = 120; d[3] = 78; if (lock) kdraw_quad_gray(U->D, tex(U, TX_ST1 + U->pack - 1), s, d, 0.6); else kdraw_quad(U->D, tex(U, TX_ST1 + U->pack - 1), s, d, 1);
    { KStyle q = onSky(11, 1); q.lead = 12; ktext_draw(U->T, kstr_get(U->K, "STAGE_NAME", i), x - 3, y + 86, 130, &q, -1); }
    if (lock || t > 0) { char f[90], tt[60]; KStyle q = ktext_style(9, lock ? 1 : 0.55, lock ? 0.824 : 1, lock ? 0.29 : 0.55, 0); double w; q.shadow[3] = 0; q.lead = 13; if (lock) snprintf(f, sizeof f, "%s", kstr_tr(U->K, "locked")); else { kstr_time(U->K, t, tt, sizeof tt); snprintf(f, sizeof f, "\xe2\x9c\x93 %s", tt); } w = ktext_width(U->T, f, 9); box(U, x + 6, lock ? y + 6 : y + 62, w + 8, 13, 4, 0, 0, 0, 0.6); ktext_draw(U->T, f, x + 10, lock ? y + 6 : y + 62, 0, &q, -1); }
    if (hit) { if (lock) { const char *a = kstr_tr(U->K, "Clear Story mode on {0} to open this stage."), *b = strstr(a, "{0}"); if (b) snprintf(U->note, sizeof U->note, "%.*s%s%s", (int)(b - a), a, kstr_get(U->K, "STAGE_NAME", i - 1), b + 3); } else { se(U, "KD_SE_common_00"); U->slot = i; kui_goto(U, KS_MODE); return; } } }
  if (pill(U, kstr_tr(U->K, all ? "All stages and extras open (tap to lock)" : "Open all stages and extras"), 470, 9, 1, 0, 0)) ksave_set(U->V, "openAll", !all);
  { static const int WHERE[3] = { 2, 4, 5 }; char k[16], f[160]; int ex = U->pack * 7, open; double sc = best(U, ex, "score", 0); snprintf(k, sizeof k, "extra%d", U->pack); open = all || ksave_get(U->V, k, 0) != 0; if (!open) snprintf(f, sizeof f, "%s (%s)", kstr_get(U->K, "STAGE_NAME", 6), kstr_tr(U->K, "locked")); else if (sc > 0) snprintf(f, sizeof f, "%s  (%s %.0f)", kstr_get(U->K, "STAGE_NAME", 6), kstr_tr(U->K, "best"), sc); else snprintf(f, sizeof f, "%s", kstr_get(U->K, "STAGE_NAME", 6));
    if (pill(U, f, 468, 265, 1, U->slot == 6, !open)) { if (open) { se(U, "KD_SE_common_00"); U->slot = 6; kui_goto(U, KS_EXTRA); return; } { const char *a = kstr_tr(U->K, "Find the mini-game item in stage {0} of this pack."), *b = strstr(a, "{0}"); if (b) snprintf(U->note, sizeof U->note, "%.*s%d%s", (int)(b - a), a, WHERE[U->pack-1], b + 3); } } }
  if (U->note[0]) text(U, U->note, 12, 268, 330, 10.5, 0);
  { const char *l[5]; double x = 12; l[0] = kstr_tr(U->K, "Back"); l[1] = kstr_tr(U->K, "Records"); l[2] = kstr_tr(U->K, "Collection"); l[3] = OPTNAME[kstr_lang(U->K)]; l[4] = kstr_tr(U->K, "Replay intro");
    for (i = 0; i < 5; i++) { int hit = pill(U, l[i], x, 292, 0, 0, 0); x += ktext_width(U->T, l[i], 12) + 28; if (!hit && !(i == 0 && U->back)) continue; se(U, i ? "KD_SE_common_00" : "KD_SE_common_02"); U->back = 0; if (i == 0) kui_goto(U, KS_PACK); else if (i == 1) { U->recAt = -1; kui_goto(U, KS_RECORDS); } else if (i == 2) { U->albStage = -1; kui_goto(U, KS_ALBUM); } else if (i == 3) { U->optPage = 0; kui_goto(U, KS_OPTIONS); } else story(U, 0); return; } }
}
static void screenMode(KUi *U) {
  static const char *const N[7][4] = { { "Story", "Time Attack", "Exact Size", "Eternal" }, { "Histoire", "Contre la montre", "Taille exacte", "Éternel" }, { "Geschichte", "Zeitangriff", "Exakte Größe", "Ewig" }, { "Storia", "Contro il tempo", "Misura esatta", "Eterno" }, { "Historia", "Contrarreloj", "Tamaño exacto", "Eterno" }, { "ストーリー", "タイムアタック", "ジャストサイズ", "エターナル" }, { "스토리", "타임 어택", "사이즈 맞추기", "이터널" } };
  int i, sel = U->mode; background(U); part(U, TX_KR, 0, 176, 480, 106, 0, 214, 480, 106, 1); part(U, TX_KR, 2, 284, 460, 226, -14, 206, 230, 113, 1); kstr_pack(U->K, U->pack); text(U, kstr_get(U->K, "SELECT_MODE", 0), 0, 8, 480, 17, 1);
  for (i = 0; i < 4; i++) { int hit = button(U, N[kstr_lang(U->K)][i], 170, 34 + i * 46, i == U->mode); if (isFocus(U)) sel = i; if (hit) { se(U, "KD_SE_common_00"); U->mode = i; { char k[16]; snprintf(k, sizeof k, "seen.%d", U->pack); if (i == KM_STORY && U->slot == 0 && ksave_get(U->V, k, 0) == 0) { story(U, 1); return; } } briefing(U); kui_goto(U, KS_KING); return; } }
  text(U, sel < 3 ? kstr_get(U->K, "SELECT_MODEINFO", sel) : kstr_get(U->K, "SELECT_TAIL", 0), 200, 236, 270, 12, 0);
  if (pill(U, kstr_tr(U->K, "Back"), 12, 289, 0, 0, 0) || U->back) { se(U, "KD_SE_common_02"); kui_goto(U, KS_STAGE); }
}
static void screenKing(KUi *U, double dt) { int skip; kingArt(U); skip = pill(U, kstr_tr(U->K, "Skip"), 468, 10, 1, 0, 0); if (U->keys) U->focus = -1; if (talk(U, 240, 136, 340, dt) || skip) { U->intro1 = 1; U->cmd = KC_START; return; } if (U->back) { se(U, "KD_SE_common_02"); kui_goto(U, KS_MODE); } if (U->t < 0.5) box(U, 0, 0, 480, 320, 0, 0, 0, 0, 1 - U->t / 0.5); }
/* a failed run (badLoop in game.js, A263): black, the King's face, the prince on his knees, rain, and every 1 to 5 s a white flash with the King's body behind it and thunder */
static int badRand(KUi *U, int n) { U->badR = U->badR * 1664525u + 1013904223u; return (int)((U->badR >> 8) % (unsigned)n); }
static void badScene(KUi *U, double dt) {
  static const double RAIN[4] = { 0.8, 1, 1, 0.6 }; int i; U->badAcc = fmin(U->badAcc + dt * 30, 4);
  while (U->badAcc >= 1 - 1e-6) { U->badAcc -= 1; U->badF++; if (--U->badT < 0) { U->badA = 1; U->badT = 30 + badRand(U, 120); se(U, U->badN++ % 2 ? "KD_SE_over_00_2" : "KD_SE_over_00"); } else U->badA = fmax(0, U->badA - 1 / 30.0); }
  box(U, 0, 0, 480, 320, 0, 0, 0, 0, 1); if (U->badA > 0) { box(U, 0, 0, 480, 320, 0, 1, 1, 1, U->badA); part(U, TX_BAD, 1, 1, 240, 274, 120, 35, 240, 274, U->badA); }
  part(U, TX_BAD, 1, 479, 480, 32, 0, 288, 480, 32, 1); part(U, TX_BAD, 241, 1, 49, 87, 210, 11, 49, 87, 1); part(U, TX_CRY, U->badF & 2 ? 184 : 123, 175, 60, 80, 210, 224, 60, 80, 1);
  for (i = 0; i < 50; i++) { double x = badRand(U, 490), y = badRand(U, 350), q[8], e = 0.25; q[0] = x - e; q[1] = q[3] = y - 30; q[2] = x + e; q[4] = x - 20 + e; q[5] = q[7] = y + 30; q[6] = x - 20 - e; kdraw_shape(U->D, q, 4, RAIN); }
  if (U->t < 0.5) box(U, 0, 0, 480, 320, 0, 0, 0, 0, 1 - U->t * 2);
}
static void screenResult(KUi *U, const KPlay *P, double dt) {
  const KSim *S = P->S; int done = U->page >= U->pg.n; char s[60];
  if (U->resWon) { double b = 7 * sin(U->t * 2 * 3.14159265 / 5 - 1.5708); part(U, P->x ? TX_XR0 : TX_RES0, 0, 0, 480, 320, 0, 0, 480, 320, 1); part(U, P->x ? TX_XR1 : TX_RES1, 0, 0, 480, 320, 0, 26 + b, 480, 320, 1); } else badScene(U, dt);
  if (!done && (U->resWon || U->t > 0.6)) { int k; done = talk(U, U->resWon ? 310 : 240, U->resWon ? 21 : 75, 330, dt); k = U->page < U->pg.n ? U->page : U->pg.n - 1; if (U->pg.big[k] && !U->bigSeen) { U->bigSeen = 1; se(U, "KD_SE_res_01"); } if (U->resWon && U->kin == 5 && !U->said) { U->said = 1; U->bgmAt = U->t + 0.01; } if (U->resWon && U->page >= U->endPage && !U->said) { U->said = 1; se(U, "KD_SE_res_00"); U->bgmAt = U->t + 2.6; } if (done) U->focus = -1; }
  if (U->bgmAt > 0 && U->t > U->bgmAt) { U->bgmAt = 0; ksound_bgm(U->A, "KD_BGM_04"); }
  if ((U->bigSeen || done) && P->x) { KStyle st = ktext_style(15, 0.478, 0.23, 0, 2); st.shadow[0] = st.shadow[1] = st.shadow[2] = 1; if (!U->resWon) st = ktext_style(15, 1, 1, 1, 2); st.lead = 20; snprintf(s, sizeof s, "%d", P->x->score); ktext_draw(U->T, s, 0, 127, 470, &st, -1); }
  else if (U->bigSeen || done) { KStyle st = ktext_style(15, 1, 1, 1, 2); double y = U->resWon ? 127 : 152; st.lead = 20; if (P->mode == KM_STORY) { kstr_time(U->K, S->frame / 30.0, s, sizeof s); y += ktext_draw(U->T, s, 0, y, 470, &st, -1); } khud_size(S->diam, s, sizeof s); y += ktext_draw(U->T, s, 0, y, 470, &st, -1); snprintf(s, sizeof s, "%d", S->picked); ktext_draw(U->T, s, 0, y, 470, &st, -1); }
  if (done) { int a = pill(U, kstr_tr(U->K, "Retry"), 12, 289, 0, 1, 0), b = pill(U, kstr_tr(U->K, "Stage select"), 32 + ktext_width(U->T, kstr_tr(U->K, "Retry"), 12) + 10, 289, 0, 0, 0); if (a) U->intro1 = 1, U->cmd = KC_RESTART; else if (b || U->back) { U->cmd = KC_LEAVE; kui_goto(U, KS_STAGE); } }
}
static void navigate(KUi *U) {   /* to the nearest spot in that direction, as in pad.js */
  int i, b = -1, dx = U->dir == KA_RIGHT ? 1 : U->dir == KA_LEFT ? -1 : 0, dy = U->dir == KA_DOWN ? 1 : U->dir == KA_UP ? -1 : 0; double bs = 1e9; const double *f; if (!U->dir || !U->nhot) { U->dir = 0; return; } U->dir = 0; if (U->focus < 0 || U->focus >= U->nhot) { U->focus = 0; return; } f = U->hot[U->focus];
  for (i = 0; i < U->nhot; i++) { double ax = U->hot[i][0] + U->hot[i][2] / 2 - f[0] - f[2] / 2, ay = U->hot[i][1] + U->hot[i][3] / 2 - f[1] - f[3] / 2, al = ax * dx + ay * dy, s = al + 2 * (fabs(ax * dy) + fabs(ay * dx)); if (i == U->focus || al <= 2) continue; if (s < bs) { bs = s; b = i; } } if (b >= 0) { U->focus = b; se(U, "KD_SE_common_01"); }
}
static int drawAll(KUi *U, KPlay *P, int w, int h, double dt) {
  int over = U->scr == KS_PLAY; U->ss = fmin(w / 480.0, h / 320.0); U->sx = floor((w - 480 * U->ss) / 2); U->sy = floor((h - 320 * U->ss) / 2); U->cmd = KC_NONE; U->nhot = 0; U->t += dt; U->pw = w; U->ph = h; U->view[0] = (int)U->sx; U->view[1] = (int)(h - U->sy - 320 * U->ss); U->view[2] = (int)(480 * U->ss + 0.5); U->view[3] = (int)(320 * U->ss + 0.5);
  if (U->stop) { U->stop = 0; if (over && P && P->S) stopAsk(U, P); }
  if (over && P && P->S && !U->paused) { if (U->intro1) { U->intro1 = 0; kinStart(U, P, 0); }
    if (P->S->won || P->lost) { U->overT += dt; if (U->kin == 0 && U->overT > 0.3) kinStart(U, P, 1); if (U->kin == 5) { results(U, P); kui_goto(U, KS_RESULT); over = 0; } } else finds(U, P);
    if (over) { if (U->kin > 0 || U->toastT > 0 || U->warp) { again(U); ktext_scale(U->T, U->ss); if (U->kin > 0) kinDraw(U, P, dt); else if (U->warp) royal(U, dt); else toast(U, dt); } navigate(U); if (!U->kin && !U->overT && U->click) { again(U); if (tabHit(U, 104, 40)) { se(U, "KD_SE_common_00"); kui_act(U, KA_PAUSE); U->keys = 0; } } if (!U->kin && !U->overT) { again(U); tab(U, 104, 33, 0, 0.84); } U->click = U->ok = U->back = 0; return U->cmd; } }
  if (over && !U->paused) { U->click = U->ok = U->back = U->dir = 0; return KC_NONE; }
  if (!over) kdraw_clear(U->D, w, h, 0, 0, 0);
  kdraw_2d(U->D, w, h); if (over) { double p[8] = { 0, 0, 0, 0, 0, 0, 0, 0 }, c[4] = { 0, 0, 0, 0.7 }; p[2] = p[4] = w; p[5] = p[7] = h; kdraw_shape(U->D, p, 4, c); }
  kdraw_place(U->D, U->sx, U->sy, U->ss); ktext_scale(U->T, U->ss); if (!over) kdraw_clip(U->D, U->view[0], U->view[1], U->view[2], U->view[3]);
  switch (over ? KS_PLAY : U->scr) { case KS_LOGO: kdraw_clear(U->D, w, h, 1, 1, 1); { double a = U->t < 0.5 ? U->t / 0.5 : U->t < 2.5 ? 1 : fmax(0, 1 - (U->t - 2.5) / 0.5); if (!U->logo) part(U, TX_LOGO, 0, 0, 152, 132, 164, 94, 152, 132, a); else part(U, TX_LOGO, 0, 133, 136, 22, 173, 151, 136, 22, a); if (U->t > 3 || U->click || U->ok || U->back) { if (U->logo++) { kui_goto(U, KS_TITLE); U->t = 0; U->dark = 1; } else U->t = 0; } } break;   /* the two logos of FUN_0002ed94 */
    case KS_TITLE: screenTitle(U); if (U->dark > 0) { box(U, -U->sx / U->ss, -U->sy / U->ss, 480 + 2 * U->sx / U->ss, 320 + 2 * U->sy / U->ss, 0, 1, 1, 1, U->dark); U->dark -= dt; } break; case KS_PACK: screenPack(U); break; case KS_STAGE: screenStage(U); break; case KS_MODE: screenMode(U); break; case KS_KING: screenKing(U, dt); break; case KS_RESULT: screenResult(U, P, dt); break; case KS_STORY: screenStory(U, dt); break; case KS_EXTRA: screenExtra(U); break; case KS_RECORDS: screenRecords(U); break; case KS_ALBUM: screenAlbum(U); break; case KS_OPTIONS: screenOptions(U, 0); break; default: screenPause(U, P); break; }
  navigate(U); U->click = U->ok = U->back = 0; kdraw_clip(U->D, 0, 0, 0, 0); return U->cmd;
}
int kui_draw(KUi *U, KPlay *P, int w, int h, double dt) { int c; U->saying = 0; c = drawAll(U, P, w, h, dt); ksound_talk(U->A, U->saying && !U->paused); return c; }
