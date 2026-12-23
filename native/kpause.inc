/* Part of kui.c: the options, and the pause menu after pause.js (A251, A252): the red tab, glossy blue buttons with a numbered katamari, a question on a pale blue card. 480 x 320, like every screen */
enum { PG_ROLL, PG_VIEW, PG_CTRL, PG_SOUND, PG_EXTRA, NPAGE };
static const struct { const char *key, *label, *hint; int amore, classic, easy, page; } OPT[] = {   /* the order is the one kui_options reads; what a page shows is in ROWS */
  { "minute", "Extra minute", "From the next restart", 0, 0, 1, PG_ROLL }, { "dashinf", "Endless dash", 0, 0, 0, 1, PG_ROLL }, { "nocrumble", "Nothing falls off", "When you crash", 0, 0, 1, PG_ROLL }, { "refill", "Dash refills", "When you stop dashing", 1, 0, 1, PG_ROLL },
  { "bkclock", "Katamari Damacy clock", "The hand turns once a minute", 1, 0, 1, PG_VIEW }, { "climb", "Climb straight up", "No sliding sideways on walls", 1, 1, 1, PG_ROLL }, { "far", "See far", "Nothing disappears in the distance", 1, 1, 1, PG_VIEW }, { "wide", "Wide view", 0, 0, 0, 0, PG_VIEW },
  { "ballflat", "Flat light on the ball", 0, 1, 1, 1, PG_VIEW }, { "convfast", "Objects sink in faster", 0, 0, 0, 0, PG_ROLL }, { "settle", "Calm start", "No drop or bounce on big stages", 1, 0, 1, PG_ROLL }, { "gatepass", "Open gateways", "Space Colony", 1, 0, 1, PG_EXTRA },
  { "royalwarp", "Royal Warp", "The King says sorry when you fall off", 1, 0, 1, PG_ROLL }, { "quiet", "Repeating object sounds", 0, 1, 0, 1, PG_SOUND }, { "climbfast", "Climb faster", 0, 1, 0, 1, PG_ROLL } };
enum { NOPT = sizeof OPT / sizeof *OPT, R_SOUND = 100, R_LANG, R_FULL, R_END = -1 };
static const int ROWS[NPAGE][10] = { { 14, 5, 3, 1, 2, 9, 0, 10, 12, R_END }, { 7, 6, 8, 4, R_FULL, R_END }, { R_END }, { R_SOUND, 13, R_END }, { 11, R_LANG, R_END } };
static const char *const PAGE[NPAGE] = { "Rolling", "View", "Controls", "Sound", "Extras" }, *const SETN[4] = { "Amore", "Classic", "Easy", "Custom" };
static const char *const SETH[4] = { "The original with small fixes and comforts", "Plays like the original", "An extra minute, endless dash, and nothing falls off", "Your own mix" };
static const char *const YN[7][2] = { { "Yes", "No" }, { "Oui", "Non" }, { "Ja", "Nein" }, { "Sì", "No" }, { "Sí", "No" }, { "はい", "いいえ" }, { "예", "아니요" } };
static int opt(const KUi *U, int i) { char k[32]; snprintf(k, sizeof k, "opt.%s", OPT[i].key); return ksave_get(U->V, k, OPT[i].amore) != 0; }
static void setOpt(KUi *U, int i, int v) { char k[32]; snprintf(k, sizeof k, "opt.%s", OPT[i].key); ksave_set(U->V, k, v); }
static int preOf(int i, int p) { return p == 0 ? OPT[i].amore : p == 1 ? OPT[i].classic : OPT[i].easy; }
static int preset(const KUi *U) { int p, i; for (p = 0; p < 3; p++) { for (i = 0; i < NOPT; i++) if (opt(U, i) != preOf(i, p)) break; if (i == NOPT) return p; } return -1; }
void kui_options(const KUi *U, KPlay *P) { P->minute = opt(U, 0); P->dashInf = opt(U, 1); P->noCrumble = opt(U, 2); P->refill = opt(U, 3); P->backClock = opt(U, 4); P->climb = opt(U, 5); P->far = opt(U, 6); P->wide = opt(U, 7); P->ballFlat = opt(U, 8); P->convFast = opt(U, 9); P->settle = opt(U, 10); P->gatePass = opt(U, 11); P->quiet = opt(U, 13); P->climbFast = opt(U, 14); }
/* a set of your own is kept, so it can be picked again after trying another one */
static void keepSet(KUi *U) { int i; char k[40]; if (preset(U) >= 0) return; for (i = 0; i < NOPT; i++) { snprintf(k, sizeof k, "own.%s", OPT[i].key); ksave_set(U->V, k, opt(U, i)); } ksave_set(U->V, "own", 1); }
static void pickSet(KUi *U, int p) { int i; char k[40]; keepSet(U); for (i = 0; i < NOPT; i++) { snprintf(k, sizeof k, "own.%s", OPT[i].key); setOpt(U, i, p < 3 ? preOf(i, p) : ksave_get(U->V, k, OPT[i].amore) != 0); } U->cmd = KC_OPTIONS; }

/* ---- parts ---- */
static void band(KUi *U, double y0, double y1) { int a = (int)floor(U->sy + y0 * U->ss + 0.5), b = (int)floor(U->sy + y1 * U->ss + 0.5); kdraw_clip(U->D, 0, U->ph - b, U->pw, b > a ? b - a : 1); }
static void unband(KUi *U) { if (U->scr == KS_PLAY) kdraw_clip(U->D, 0, 0, 0, 0); else kdraw_clip(U->D, U->view[0], U->view[1], U->view[2], U->view[3]); }
/* colours read off the original's buttons (South American Ruins Exact Size video) */
static void gloss(KUi *U, double x, double y, double w, double h, int gold, double a) {
  static const double C[2][7][4] = { { {0,.455,.863,.988},{.26,.384,.839,.973},{.44,.22,.753,.918},{.5,.09,.682,.859},{.62,.094,.573,.733},{.8,.118,.525,.659},{1,.125,.486,.62} }, { {0,1,.937,.604},{.26,1,.886,.416},{.44,.984,.8,.24},{.5,.93,.68,.07},{.62,.9,.64,.02},{.8,.863,.6,0},{1,.812,.553,0} } };
  int i, k, N = 14; box(U, x, y + 1.2, w, h, 8, 0, 0, 0, 0.4 * a); if (gold) box(U, x, y, w, h, 8, 0.788, 0.56, 0, a); else box(U, x, y, w, h, 8, 0.05, 0.604, 0.753, a);
  for (i = 0; i < N; i++) { double t = (i + 0.5) / N, c[3], f; int j = 0; while (j < 5 && t > C[gold][j+1][0]) j++; f = (t - C[gold][j][0]) / (C[gold][j+1][0] - C[gold][j][0]); for (k = 0; k < 3; k++) c[k] = C[gold][j][k+1] + f * (C[gold][j+1][k+1] - C[gold][j][k+1]); band(U, y + 1.2 + (h - 2.4) * i / N, y + 1.2 + (h - 2.4) * (i + 1) / N); box(U, x + 1.2, y + 1.2, w - 2.4, h - 2.4, 7, c[0], c[1], c[2], a); } unband(U);
}
static KStyle onGloss(double size, int align, int gold) { KStyle s = ktext_style(size, 1, 1, 1, align); s.shadow[0] = gold ? 0.37 : 0.04; s.shadow[1] = gold ? 0.24 : 0.18; s.shadow[2] = gold ? 0 : 0.24; s.shadow[3] = 0.95; s.sx = 0.6; s.sy = 0.9; return s; }
static void poly(KUi *U, const double *p, int n, double r, double g, double b, double a) { double c[4]; c[0] = r; c[1] = g; c[2] = b; c[3] = a; kdraw_shape(U->D, p, n, c); }
static void disc(KUi *U, double x, double y, double r, double cr, double cg, double cb) { double p[48]; int i; for (i = 0; i < 24; i++) { p[i*2] = x + cos(i * 0.2617994) * r; p[i*2+1] = y + sin(i * 0.2617994) * r; } poly(U, p, 24, cr, cg, cb, 1); }
static void badge(KUi *U, double x, double y, int n) {   /* the cream katamari with the Prince behind it, x y: its left and its middle */
  static const double HEAD[8] = { 0.5,-7.4, 9.2,-5.2, 8.2,-1.0, -0.5,-3.2 }, BODY[8] = { 3.0,-2.6, 6.6,-1.8, 6.2,5.0, 2.2,4.2 }, ARM[8] = { 5.2,-1.4, 11.6,-0.2, 11.4,1.4, 5.0,1.0 }, L1[8] = { 2.2,3.6, 4.2,4.4, 0.6,10.0, -1.0,8.8 }, L2[8] = { 4.4,4.2, 6.2,4.4, 7.4,10.2, 5.6,10.6 }, *const Q[5] = { HEAD, BODY, ARM, L1, L2 };
  int i, k; char s[4]; KStyle st = ktext_style(13, 1, 1, 1, 1); for (i = 0; i < 5; i++) { double p[8]; for (k = 0; k < 4; k++) { p[k*2] = x + Q[i][k*2]; p[k*2+1] = y + Q[i][k*2+1]; } poly(U, p, 4, 1, 0.835, 0.588, 1); } disc(U, x + 5.6, y - 9.0, 1.1, 1, 0.835, 0.588); { double p[8] = { 0 }; p[0] = x + 5.2; p[1] = y - 9; p[2] = x + 6; p[3] = y - 9; p[4] = x + 5.6; p[5] = y - 5.6; p[6] = x + 4.8; p[7] = y - 5.8; poly(U, p, 4, 1, 0.835, 0.588, 1); }
  disc(U, x + 21, y, 9.6, 1, 0.835, 0.588); for (i = 0; i < 7; i++) disc(U, x + 21 + cos(i * 0.8975979) * 8.1, y + sin(i * 0.8975979) * 8.1, 3.1, 1, 0.835, 0.588); snprintf(s, sizeof s, "%d", n); st.edge = 1.4; st.edgeRgba[0] = 0.33; st.edgeRgba[1] = 0.26; st.edgeRgba[2] = 0.17; st.edgeRgba[3] = 1; st.shadow[3] = 0; st.lead = 20; ktext_draw(U->T, s, x + 6, y - 10, 30, &st, -1);
}
static int gbutton(KUi *U, const char *s, double x, double y, double w, double h, double size, int n, int on, int first, double shift) {   /* n: its number, 0 for none (then the text is in the middle) */
  int hit = spot(U, x, y, w, h, first), gold = on || isFocus(U); double tw; KStyle st = onGloss(size, n ? 0 : 1, gold); x += shift; if (U->keys && isFocus(U)) box(U, x - 2, y - 2, w + 4, h + 4, 10, 1, 1, 1, 1); gloss(U, x, y, w, h, gold, 1); if (n) badge(U, x + 9, y + h / 2, n); tw = ktext_width(U->T, s, size); { double room = w - (n ? 54 : 8); if (tw > room) st.size = size * room / tw; } st.lead = h; ktext_draw(U->T, s, n ? x + 46 : x, y, n ? 0 : w, &st, -1); return hit;
}
static double topY(const KUi *U) { return U->scr == KS_PLAY ? -U->sy / U->ss : 0; }   /* the upper edge of the window, for the tab */
static void tab(KUi *U, double w, double h, double cut, double a) {   /* half an ellipse, cut: how much of it is above the edge */
  double p[52], y = topY(U) - cut; int i; for (i = 0; i <= 24; i++) { p[i*2] = 240 + cos(i * 0.1308997) * w / 2; p[i*2+1] = y + sin(i * 0.1308997) * h; } poly(U, p, 25, 0.902, 0.078, 0.067, a); box(U, 240 - w * 0.115, y + h * 0.12, w * 0.08, h * 0.66, 0.4, 0.96, 0.94, 0.94, a); box(U, 240 + w * 0.035, y + h * 0.12, w * 0.08, h * 0.66, 0.4, 0.96, 0.94, 0.94, a);
}
static int tabHit(KUi *U, double w, double h) { double y = topY(U); int in = U->mx >= 240 - w / 2 && U->mx < 240 + w / 2 && U->my >= y && U->my < y + h; if (in && U->click) { U->click = 0; return 1; } return 0; }
static void toggle(KUi *U, double x, double y, int on) { int i; double r = on ? 1 : 0.247, g = on ? 0.965 : 0.38, b = on ? 0.847 : 0.494; disc(U, x, y, 9, 0.984, 0.906, 0.643); for (i = 0; i < 8; i++) disc(U, x + cos(i * 0.7853982) * 7.6, y + sin(i * 0.7853982) * 7.6, 2.9, 0.984, 0.906, 0.643); disc(U, x, y, 7.6, r, g, b); for (i = 0; i < 8; i++) disc(U, x + cos(i * 0.7853982) * 6.9, y + sin(i * 0.7853982) * 6.9, 2, r, g, b); if (on) disc(U, x, y, 4.6, 1, 0.478, 0.078); }
static int backCircle(KUi *U, double x, double y) { int hit = circle(U, x, y, 0, 0); if (U->back) { U->back = 0; hit = 1; } if (hit) se(U, "KD_SE_common_02"); return hit; }
static void open(KUi *U, int s) { U->pauseOpt = s; U->focus = -1; U->note[0] = 0; }
enum { PM_MAIN, PM_OPTIONS, PM_DIFF, PM_ASK, PM_REPORT };

/* ---- the options, from the stage screen (over 0) or in a run ---- */
static void screenOptions(KUi *U, int over) {
  static const char *const KEYS[6] = { "WASD / arrows: roll and steer", "Shift or Space: dash (tap it a few times, or hold)", "Q or E (or the orange button): U-turn", "R: restart", "Esc or P: pause", "Gamepad: the two sticks are the two sides of the ball, flick both up and down to dash, press both sticks in to turn around, Start pauses" };
  int i, p = preset(U), la = kstr_lang(U->K), own = ksave_get(U->V, "own", 0) != 0; double y; if (!over) { background(U); box(U, 0, 0, 480, 320, 0, 0.03, 0.05, 0.12, 0.45); }
  if (backCircle(U, 52, 20)) { if (over) open(U, PM_MAIN); else kui_goto(U, KS_STAGE); return; }
  for (i = 0; i < 4; i++) { int on = i == (p < 0 ? 3 : p); if (i == 3 && p >= 0 && !own) { spot(U, 100 + i * 84, 25, 79, 30, 0); /* keeps the numbers of the places after it */ KStyle st = onGloss(12.5, 1, 0); gloss(U, 100 + i * 84, 25, 79, 30, 0, 0.35); st.lead = 30; st.rgba[3] = 0.5; ktext_draw(U->T, kstr_tr(U->K, SETN[i]), 100 + i * 84, 25, 79, &st, -1); continue; } if (gbutton(U, kstr_tr(U->K, SETN[i]), 100 + i * 84, 25, 79, 30, 12.5, 0, on, 0, 0) && !on) { se(U, "KD_SE_common_00"); pickSet(U, i); } }
  for (i = 0; i < NPAGE; i++) if (gbutton(U, kstr_tr(U->K, PAGE[i]), 52, 66 + i * 36, 92, 31, 12.5, 0, i == U->optPage, i == U->optPage, 0) && i != U->optPage) { se(U, "KD_SE_common_00"); U->optPage = i; }
  box(U, 152, 66, 280, 244, 9, 0.424, 0.588, 0.737, 0.93);
  for (i = 0, y = 70; ROWS[U->optPage][i] != R_END; i++, y += 26) { int k = ROWS[U->optPage][i], hit, on = 0, val = k == R_LANG; const char *n = k == R_SOUND ? "Sound" : k == R_FULL ? 0 : k == R_LANG ? "Language" : OPT[k].label, *h = k < NOPT ? OPT[k].hint : 0; KStyle st = onGloss(12.2, 0, 0), sh = onGloss(8.6, 0, 0);
    hit = spot(U, 156, y, 272, 25, 0); if (isFocus(U)) box(U, 156, y, 272, 25, 5, 1, 1, 1, U->keys ? 0.32 : 0.16); st.lead = h ? 14 : 25; ktext_draw(U->T, n ? kstr_tr(U->K, n) : FULLNAME[la], 163, h ? y + 1 : y, 0, &st, -1); if (h) { sh.lead = 9; sh.rgba[2] = 1; sh.rgba[0] = 0.92; ktext_draw(U->T, kstr_tr(U->K, h), 163, y + 14.5, 0, &sh, -1); }
    if (val) { KStyle v = onGloss(11.5, 2, 0); v.lead = 25; ktext_draw(U->T, KLANG_NAME[la], 250, y, 172, &v, -1); } else if (k != R_FULL) { on = k == R_SOUND ? ksave_get(U->V, "mute", 0) == 0 : opt(U, k) != !strcmp(OPT[k].key, "quiet"); toggle(U, 413, y + 12.5, on); }
    if (!hit) continue; se(U, "KD_SE_common_00"); if (k == R_SOUND) { ksave_set(U->V, "mute", on); U->cmd = KC_OPTIONS; } else if (k == R_LANG) U->cmd = KC_LANG; else if (k == R_FULL) U->cmd = KC_FULL; else { setOpt(U, k, !opt(U, k)); keepSet(U); U->cmd = KC_OPTIONS; } }
  if (U->optPage == PG_CTRL) for (i = 0, y = 76; i < 6; i++) { KStyle st = onGloss(11, 0, 0); st.lead = 14; disc(U, 166, y + 7, 1.6, 1, 1, 1); y += ktext_draw(U->T, kstr_tr(U->K, KEYS[i]), 173, y, 250, &st, -1) + 6; }
}

/* ---- the menu ---- */
void kui_report(const KUi *U, const KPlay *P, char *o, size_t n) { char d[40]; const KSim *S = P->S; khud_size(S->diam, d, sizeof d); snprintf(o, n, "Katamari Re-Amore (native) report\nstage: %s  mode: %d  language: %s  set: %d\ntime: %.1f s  size: %s  picked: %d\npos: %.1f, %.1f, %.1f  window: %d x %d", P->stage, P->mode, KLANG_ID[kstr_lang(U->K)], preset(U), S->frame / 30.0, d, S->picked, S->pos[0], S->pos[1], S->pos[2], U->pw, U->ph); }
static void screenPause(KUi *U, const KPlay *P) {
  static const char *const ASK[3] = { "Restart", "", "Back to stage select" }; const char *l[8]; int id[8], n = 0, i, main = U->pauseOpt == PM_MAIN; double a = main ? fmin(1, U->t / 0.2) : 1; char s[400];
  if (tabHit(U, 118, 45)) { se(U, "KD_SE_common_02"); U->paused = 0; return; }
  if (main || U->pauseOpt == PM_ASK) tab(U, 118, 45, (1 - a) * 28, 1); else tab(U, 118, 45, 24, 1);
  if (U->pauseOpt == PM_OPTIONS) { screenOptions(U, 1); return; }
  if (main) {
    l[n] = "Resume"; id[n++] = 0; if (P->mode == KM_EXACT || P->mode == KM_ETERNAL) { l[n] = P->mode == KM_EXACT ? "Stop with this size" : "Stop rolling"; id[n++] = 2; } l[n] = "Restart"; id[n++] = 1; l[n] = "Difficulty"; id[n++] = 4; l[n] = "Port options"; id[n++] = 5; l[n] = "Report a bug"; id[n++] = 6; l[n] = "Back to stage select"; id[n++] = 3;
    { double h = n > 6 ? 33 : 36, g = n > 6 ? 4 : 6, y = 45 + (275 - n * h - (n - 1) * g) / 2; for (i = 0; i < n; i++, y += h + g) { double t = fmax(0, fmin(1, (U->t - i * 0.045) / 0.3)), sh = 420 * (1 - t) * (1 - t) * (1 - t); if (!gbutton(U, kstr_tr(U->K, l[i]), 104, y, 272, h, 16.2, i + 1, 0, i == U->askId, sh)) continue; se(U, id[i] ? "KD_SE_common_00" : "KD_SE_common_02"); U->askId = i; if (id[i] == 0) { U->paused = 0; U->askId = 0; } else if (id[i] == 4) open(U, PM_DIFF); else if (id[i] == 5) open(U, PM_OPTIONS); else if (id[i] == 6) open(U, PM_REPORT); else { U->askWhat = id[i]; open(U, PM_ASK); } return; } }
    if (U->back) { se(U, "KD_SE_common_02"); U->paused = 0; } return;
  }
  if (U->pauseOpt == PM_ASK) {
    const char *q = U->askWhat == 3 ? kstr_tr(U->K, "Leave this run and pick a stage?") : kstr_get(U->K, "PAUSE_MENU", U->askWhat == 1 ? 3 : P->mode == KM_EXACT ? 1 : 2); int j = 0, la = kstr_lang(U->K); KStyle st = onGloss(15, 0, 0);
    KStyle lb = onGloss(16.2, 0, 0); gloss(U, 104, 56, 272, 36, 0, 1); lb.lead = 36; ktext_draw(U->T, kstr_tr(U->K, U->askWhat == 2 ? P->mode == KM_EXACT ? "Stop with this size" : "Stop rolling" : ASK[U->askWhat - 1]), 114, 56, 0, &lb, -1); box(U, 80, 106, 320, 140, 9, 0.424, 0.588, 0.737, 0.93); for (; *q && j < 390; q++) if (*q != '&' && *q != '$') s[j++] = *q; while (j && s[j-1] == '\n') j--; s[j] = 0; st.lead = 19; ktext_draw(U->T, s, 100, 124, 280, &st, -1);
    if (gbutton(U, YN[la][0], 142, 200, 80, 32, 15, 0, 0, 0, 0)) { se(U, "KD_SE_common_00"); U->paused = 0; U->askId = 0; if (U->askWhat == 1) U->intro1 = 1, U->cmd = KC_RESTART; else if (U->askWhat == 2) U->cmd = KC_STOP; else { U->cmd = KC_LEAVE; kui_goto(U, KS_STAGE); } return; }
    if (gbutton(U, YN[la][1], 258, 200, 80, 32, 15, 0, 0, 1, 0) || U->back) { U->back = 0; se(U, "KD_SE_common_02"); open(U, PM_MAIN); } return;
  }
  if (backCircle(U, 52, 26)) { open(U, PM_MAIN); return; } { KStyle st = onGloss(18, 0, 0); st.lead = 40; ktext_draw(U->T, kstr_tr(U->K, U->pauseOpt == PM_DIFF ? "Difficulty" : "Report a bug"), 102, 26, 0, &st, -1); }
  if (U->pauseOpt == PM_DIFF) { int p = preset(U), own = ksave_get(U->V, "own", 0) != 0; if (p < 0) p = 3;
    for (i = 0; i < 4; i++) { double y = 78 + i * 57; int off = i == 3 && p != 3 && !own, hit = spot(U, 85, y, 310, 50, i == p) && !off, gold = i == p || (!off && isFocus(U)); KStyle st = onGloss(16, 0, gold), sh = onGloss(10.6, 0, gold); if (off) st.rgba[3] = sh.rgba[3] = 0.5; if (!off && U->keys && isFocus(U)) box(U, 83, y - 2, 314, 54, 10, 1, 1, 1, 1); gloss(U, 85, y, 310, 50, gold, off ? 0.35 : 1); st.lead = 22; sh.lead = 14; ktext_draw(U->T, kstr_tr(U->K, SETN[i]), 97, y + 5, 0, &st, -1); { double tw = ktext_width(U->T, kstr_tr(U->K, SETH[i]), 10.6); if (tw > 288) sh.size *= 288 / tw; } ktext_draw(U->T, kstr_tr(U->K, SETH[i]), 97, y + 28, 0, &sh, -1); if (hit) { se(U, "KD_SE_common_00"); if (i != p) pickSet(U, i); } } return; }
  { KStyle st = ktext_style(11, 1, 1, 1, 0), c = onGloss(12.5, 1, 0); box(U, 52, 78, 376, 226, 9, 0.424, 0.588, 0.737, 0.93); kui_report(U, P, s, sizeof s); st.lead = 15; ktext_draw(U->T, s, 66, 90, 350, &st, -1); c.lead = 16; if (U->note[0]) snprintf(s, sizeof s, "%s %s", kstr_tr(U->K, "Copied."), kstr_tr(U->K, "Paste it into a message to us.")); ktext_draw(U->T, U->note[0] ? s : kstr_tr(U->K, "Copy this and send it to us."), 60, 226, 360, &c, -1); if (gbutton(U, kstr_tr(U->K, "Copy"), 196, 256, 88, 34, 15, 0, 0, 1, 0)) { se(U, "KD_SE_common_00"); U->cmd = KC_REPORT; U->note[0] = '1'; } }
}
static int stopAsk(KUi *U, const KPlay *P) { if (U->paused || U->kin || U->overT || (P->mode != KM_EXACT && P->mode != KM_ETERNAL)) return 0; se(U, "KD_SE_common_00"); U->paused = 1; U->askWhat = 2; U->t = 0; open(U, PM_ASK); return 1; }   /* X on a gamepad: the question at once */
void kui_hud(KUi *U, const KPlay *P, int pw, int ph, double density) {
  double cw = pw / density, ch = ph / density, us = fmax(1, fmin(2.4, fmin(cw, ch) / 700)), W = cw / us, H = ch / us, gs = fmax(120, fmin(190, fmin(W, H) * 0.3)), gf = floor(gs * 0.078 + 0.5), y = gs * 0.64 + (P->mode == KM_EXACT ? 0 : gs * 0.26 + gf * 0.25); const KSim *S = P->S; char s[200], z[40]; KStyle st = ktext_style(gf, 1, 1, 1, 0);
  if (P->x || preset(U) == 1) return; kdraw_2d(U->D, W, H); ktext_scale(U->T, density * us); s[0] = 0;
  if (P->mode == KM_STORY) snprintf(s, sizeof s, "%s: %s", kstr_tr(U->K, "Goal"), kstr_get(U->K, "TARGET_ID", (atoi(P->stage + 1) - 1) % 7)); else if (P->mode == KM_EXACT) { khud_size(S->goal, z, sizeof z); snprintf(s, sizeof s, "%s: %s", kstr_tr(U->K, "Goal"), z); }
  if (s[0]) { ktext_draw(U->T, s, 12, y, 0, &st, -1); y += gf * 1.3; } snprintf(s, sizeof s, "%s: %d", kstr_tr(U->K, "Objects"), S->picked); ktext_draw(U->T, s, 12, y, 0, &st, -1);
}
