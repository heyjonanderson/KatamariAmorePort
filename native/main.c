/* The native game's window (SDL3). Usage: katamari [DATA] [STAGE MODE]. DATA is a pack made by the importer (katamari.kpk beside the program when it is left out) or the web project's folder.
 * With a stage (S001) and a mode (0 Story, 1 Time Attack, 2 Exact Size, 3 Eternal) the run starts at once, otherwise the menus. The folder res beside the program holds the fonts.
 * For tests: KSCRIPT="30:ok 60:down 90:shot=/tmp/a.rgba 100:quit" sends menu actions at those frames, with a fixed clock and without sound. In a run, "roll" holds forward and "stop" lets go. KSAVE names the save file */
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "khud.h"
#include "kfx.h"
#include "kui.h"
#include "ktouch.h"
static void *gp(const char *n) { SDL_FunctionPointer f = SDL_GL_GetProcAddress(n); void *p; memcpy(&p, &f, sizeof p); return p; }
#ifdef __ANDROID__
#define FULL SDL_WINDOW_FULLSCREEN
#else
#define FULL 0
#endif
static int fail(const char *what) { fprintf(stderr, "%s\n", what); SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Katamari Re-Amore", what, NULL); SDL_Quit(); return 1; }
static KSound *SND;
static void sndLock(void *st, int on) { if (on) SDL_LockAudioStream(st); else SDL_UnlockAudioStream(st); }
static void SDLCALL sndFeed(void *u, SDL_AudioStream *st, int more, int all) { float b[1024]; (void)u; (void)all; while (more > 0) { int n = more / 8 + 1; if (n > 512) n = 512; ksound_mix(SND, b, n); SDL_PutAudioStreamData(st, b, n * 8); more -= n * 8; } }
static double dz(Sint16 v) { double x = v / 32767.0, a = fabs(x); return a < 0.18 ? 0 : (x < 0 ? -1 : 1) * fmin(1, (a - 0.18) / 0.82); }
static double full(double y, double x) { return fabs(y) > fabs(x) ? (y < 0 ? -1 : 1) * fmin(1, hypot(x, y) / 0.85) : y; }   /* real sticks rarely point exactly up or reach 1 */
/* a stick as [right, forward], 0 to 1 (stick() in pad.js): round dead zone, full at 0.9, within 6 degrees of an axis is the axis */
static void stick(Sint16 sx, Sint16 sy, double *o) { const double PI4 = 0.78539816339744831, SN = PI4 * 6 / 45; double x = fmax(-1, sx / 32767.0), y = fmax(-1, sy / 32767.0), m = hypot(x, y), ax = fabs(x), ay = fabs(y), k, a, b; o[0] = o[1] = 0; if (m < 0.18) return; k = fmin(1, (m - 0.18) / 0.72); a = atan2(fmin(ax, ay), fmax(ax, ay)); b = a < SN ? 0 : (a - SN) * PI4 / (PI4 - SN); o[0] = (x < 0 ? -1 : 1) * (ax < ay ? sin(b) : cos(b)) * k; o[1] = (y < 0 ? 1 : -1) * (ax < ay ? cos(b) : sin(b)) * k; }
static double ramp(double v, double t, double up, double down) { double r = (fabs(t) > fabs(v) || t * v < 0 ? up : down) / 30; return fabs(t - v) <= r ? t : v + (t > v ? r : -r); }
static void readInput(SDL_Gamepad *pad, KInput *in, Uint64 now, int smooth) {
  static Uint64 dashUntil; const bool *k = SDL_GetKeyboardState(NULL); int f = (k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_W]) - (k[SDL_SCANCODE_DOWN] || k[SDL_SCANCODE_S]), l = (k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A]) - (k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D]), i; double t;
  memset(in, 0, sizeof *in); in->tap = -1; in->dash = k[SDL_SCANCODE_LSHIFT] || k[SDL_SCANCODE_RSHIFT] || k[SDL_SCANCODE_SPACE]; in->flip = k[SDL_SCANCODE_Q] || k[SDL_SCANCODE_E]; t = l * (f ? 0.5 : 1); in->L = fmax(-1, fmin(1, f - t)); in->R = fmax(-1, fmin(1, f + t)); if (f) { in->hasP = 1; in->P = 1; }
  if (smooth) { static double F, G; F = ramp(F, f, 7, 2.5); G = ramp(G, l, 8, 4); t = G * (fabs(F) > 0.2 ? 0.7 : 1); in->L = fmax(-1, fmin(1, F - t)); in->R = fmax(-1, fmin(1, F + t)); in->hasP = fabs(F) > 0.2; in->P = in->hasP ? fmin(1, fabs(F)) : 0; }   /* the keys as a stick that is pushed quickly and let go slowly */
  if (pad) { double l2[2], r2[2], d; static int last; static Uint64 flip[2]; stick(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX), SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY), l2); stick(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTX), SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTY), r2);
#define B(b) SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_##b)
    d = dz(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTY)) - dz(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY)); if (fabs(d) > 1) { int s = d < 0 ? -1 : 1; if (last && s != last) { flip[1] = flip[0]; flip[0] = now; if (flip[1] && now - flip[1] < 600) dashUntil = now + 450; } last = s; }   /* the dash: one stick up while the other is down, in turns (A259) */
    if (now < dashUntil || SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 13000 || B(SOUTH)) in->dash = 1; if (SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 16000 || B(EAST) || (B(LEFT_STICK) && B(RIGHT_STICK))) in->flip = 1;
    if (!f && !l && (l2[0] != 0 || l2[1] != 0 || r2[0] != 0 || r2[1] != 0)) { in->hasP = 0; in->hasSticks = 1; in->sticks[0][0] = l2[0]; in->sticks[0][1] = l2[1]; in->sticks[1][0] = r2[0]; in->sticks[1][1] = r2[1]; in->L = hypot(l2[0], l2[1]) * (l2[1] < 0 ? -1 : 1); in->R = hypot(r2[0], r2[1]) * (r2[1] < 0 ? -1 : 1); } }
}
static double steering(SDL_Gamepad *pad) { const bool *k = SDL_GetKeyboardState(NULL); double v = (k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D]) - (k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A]), a; if (pad && v == 0) { v = dz(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX)); a = dz(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTX)); if (fabs(a) > fabs(v)) v = a; } return v; }   /* left and right only, for Galaga */
static KFiles *findData(int argc, char **argv, int *used) { char p[1200]; const char *b = SDL_GetBasePath(); KFiles *f; *used = 0; if (argc > 1 && (f = kfiles_open(argv[1]))) { *used = 1; return f; } snprintf(p, sizeof p, "%skatamari.kpk", b ? b : ""); return kfiles_open(p); }
/* one step of the test script: returns a KA_ action, or -1 for shot (the name goes to out) */
static int script(const char **s, int frame, char *out, size_t n, int *roll, int *quit) {   /* late: the time runs out a second later */
  static const char *const W[] = { "", "up", "down", "left", "right", "ok", "back", "pause" }; const char *p = *s; char w[256]; int f, k, i; while (*p == ' ') p++; if (sscanf(p, "%d:%255s%n", &f, w, &k) != 2 || f > frame) return 0; *s = p + k;
  if (!strncmp(w, "shot=", 5)) { snprintf(out, n, "%s", w + 5); return -1; } if (!strncmp(w, "touch=", 6) || !strncmp(w, "drag=", 5) || !strncmp(w, "lift=", 5)) { SDL_Event e; double x = 0, y = 0; int id = 0; memset(&e, 0, sizeof e); sscanf(strchr(w, '=') + 1, "%d,%lf,%lf", &id, &x, &y); e.type = w[0] == 't' ? SDL_EVENT_FINGER_DOWN : w[0] == 'd' ? SDL_EVENT_FINGER_MOTION : SDL_EVENT_FINGER_UP; e.tfinger.fingerID = (SDL_FingerID)id; e.tfinger.x = (float)x; e.tfinger.y = (float)y; SDL_PushEvent(&e); return 99; } if (!strcmp(w, "stop!")) return KA_STOP; if (!strcmp(w, "lose")) { SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_EVENT_RENDER_DEVICE_RESET; SDL_PushEvent(&e); return 99; } if (!strcmp(w, "roll")) *roll = 1; if (!strcmp(w, "stop")) *roll = 0; if (!strcmp(w, "quit")) *quit = 1; if (!strcmp(w, "late")) *quit = 2; if (!strcmp(w, "fall")) *quit = 3; for (i = 1; i < 8; i++) if (!strcmp(w, W[i])) return i; return 0;
}
static void shoot(const char *name, int w, int h) { void (*rp)(int, int, int, int, unsigned, unsigned, void *); unsigned char *px = malloc((size_t)w * (size_t)h * 4); FILE *o = fopen(name, "wb"); int y; void *g = gp("glReadPixels"); memcpy(&rp, &g, sizeof g); if (o && px) { rp(0, 0, w, h, 0x1908, 0x1401, px); for (y = h - 1; y >= 0; y--) fwrite(px + (size_t)y * (size_t)w * 4, 4, (size_t)w, o); } if (o) fclose(o); free(px); }
#ifdef KIMPORT
#include "kimport.h"
/* ---- no game data yet: the player's IPA goes in here, like import.html ---- */
static char PICK[1200]; static SDL_AtomicInt PICKED;
static void SDLCALL chosen(void *u, const char *const *l, int filter) { (void)u; (void)filter; if (l && l[0]) { snprintf(PICK, sizeof PICK, "%s", l[0]); SDL_SetAtomicInt(&PICKED, 1); } }
typedef struct { KImport I; const char *ipa, *out; SDL_AtomicInt over; int ok; } Work;
static int SDLCALL work(void *u) { Work *W = u; W->ok = kimport_run(&W->I, W->ipa, W->out); SDL_SetAtomicInt(&W->over, 1); return 0; }
static void rows(KDraw *D, double x, double y, double w, double h, double r, double g, double b, double a) { double p[8], c[4]; p[0] = p[6] = x; p[1] = p[3] = y; p[2] = p[4] = x + w; p[5] = p[7] = y + h; c[0] = r; c[1] = g; c[2] = b; c[3] = a; kdraw_shape(D, p, 4, c); }
#ifdef __ANDROID__
#define NFILTER 0   /* Android knows no type for .ipa and would hide the file */
#else
#define NFILTER 1
#endif
static int importScreen(SDL_Window *w, KDraw **Dp, KText **Tp, const char *res, int desktop, int lang, const char *out, const char *first) {   /* 1 when the pack is there, 0 when the player closes the window */
  static const SDL_DialogFileFilter F[1] = { { "IPA", "ipa" } }; static Work W; SDL_Thread *th = NULL; char error[200] = ""; int run = 1, ok = 0, shots = 0; KDraw *D = *Dp; KText *T = *Tp; if (first) { snprintf(PICK, sizeof PICK, "%s", first); SDL_SetAtomicInt(&PICKED, 1); }
  while (run && !ok) { SDL_Event e; int pw, ph; double s, x, y; while (SDL_PollEvent(&e)) switch (e.type) { case SDL_EVENT_QUIT: run = 0; break; case SDL_EVENT_DROP_FILE: if (!th) { snprintf(PICK, sizeof PICK, "%s", e.drop.data); SDL_SetAtomicInt(&PICKED, 1); } break; case SDL_EVENT_RENDER_DEVICE_RESET: ktext_close(T); kdraw_close(D); *Dp = D = kdraw_open(gp, desktop); *Tp = T = ktext_open(D, res); if (!T) return 0; break; case SDL_EVENT_MOUSE_BUTTON_DOWN: case SDL_EVENT_FINGER_UP: if (!th) SDL_ShowOpenFileDialog(chosen, NULL, w, NFILTER ? F : NULL, NFILTER, NULL, false); break; case SDL_EVENT_KEY_DOWN: if (e.key.scancode == SDL_SCANCODE_ESCAPE || e.key.scancode == SDL_SCANCODE_AC_BACK) run = 0; else if (!th && (e.key.scancode == SDL_SCANCODE_RETURN || e.key.scancode == SDL_SCANCODE_SPACE)) SDL_ShowOpenFileDialog(chosen, NULL, w, NFILTER ? F : NULL, NFILTER, NULL, false); break; default: break; }
    if (!th && SDL_SetAtomicInt(&PICKED, 0)) { memset(&W, 0, sizeof W); W.ipa = PICK; W.out = out; error[0] = 0; { SDL_PropertiesID q = SDL_CreateProperties(); SDL_SetPointerProperty(q, SDL_PROP_THREAD_CREATE_ENTRY_FUNCTION_POINTER, (void *)work); SDL_SetStringProperty(q, SDL_PROP_THREAD_CREATE_NAME_STRING, "import"); SDL_SetPointerProperty(q, SDL_PROP_THREAD_CREATE_USERDATA_POINTER, &W); SDL_SetNumberProperty(q, SDL_PROP_THREAD_CREATE_STACKSIZE_NUMBER, 8 << 20); th = SDL_CreateThreadWithProperties(q); SDL_DestroyProperties(q); } } if (th && SDL_GetAtomicInt(&W.over)) { SDL_WaitThread(th, NULL); th = NULL; ok = W.ok; snprintf(error, sizeof error, "%s", W.I.error); }
    SDL_GetWindowSizeInPixels(w, &pw, &ph); s = fmin(pw / 480.0, ph / 320.0); x = (pw - 480 * s) / 2; y = (ph - 320 * s) / 2; kdraw_clear(D, pw, ph, 0.05, 0.16, 0.36); kdraw_2d(D, pw, ph); kdraw_place(D, x, y, s); ktext_scale(T, s);
    { KStyle t = ktext_style(22, 1, 0.894, 0.361, 1), b = ktext_style(15, 1, 1, 1, 1), n = ktext_style(11, 0.8, 0.88, 1, 1); ktext_draw(T, "Katamari Re-Amore", 0, 44, 480, &t, -1);
      if (th) { double q = W.I.total ? (double)W.I.done / W.I.total : 0; ktext_draw(T, kstr_text(lang, W.I.sounds ? "Music and sounds" : "Building the game"), 0, 130, 480, &b, -1); rows(D, 90, 160, 300, 14, 1, 1, 1, 0.2); rows(D, 90, 160, 300 * q, 14, 1, 0.824, 0.29, 1); }
      else { rows(D, 60, 104, 360, 92, 1, 1, 1, 0.12); ktext_draw(T, kstr_text(lang, "Drop your decrypted IPA here"), 70, 128, 340, &b, -1); ktext_draw(T, kstr_text(lang, "or tap to choose the file"), 70, 156, 340, &n, -1); ktext_draw(T, kstr_text(lang, "The IPA must be decrypted. A file straight from the App Store does not work."), 60, 214, 360, &n, -1); if (error[0]) { KStyle r = ktext_style(13, 1, 0.55, 0.5, 1); ktext_draw(T, kstr_text(lang, error), 40, 262, 400, &r, -1); } } }
    if (getenv("KSHOT") && !th && ++shots == 30) { shoot(getenv("KSHOT"), pw, ph); printf("%d %d\n", pw, ph); run = 0; }   /* for the build checks: a picture of this screen, then out */
    SDL_GL_SwapWindow(w); SDL_Delay(8); }
  if (th) { SDL_DetachThread(th); if (!ok) { SDL_Quit(); exit(0); } } return ok;
}
#endif
static int begin(KDraw *D, KFiles *f, KPlay *P, SDL_Window *w, int stage, int mode) { static const char *const M[5] = { "Story", "Time Attack", "Exact Size", "Eternal", "Extra" }; char s[80]; snprintf(s, sizeof s, "S%03d", stage); if (!kplay_start(P, f, s, mode) || !kdraw_stage(D, f, P)) return 0; snprintf(s, sizeof s, "Katamari Re-Amore: stage %d, %s", stage, M[mode]); SDL_SetWindowTitle(w, s); ksound_start(SND, P); return 1; }
int main(int argc, char **argv) {
  const char *test = getenv("KSCRIPT"); int used = 0, stage = 0, mode = 0, run = 1, load = 0, desktop = 0, mute = 0, frame = 0, roll = 0, lang = 0, nlang = KLANGS, i; SDL_Window *w = NULL; SDL_GLContext c = NULL; KFiles *f; KDraw *D; KText *T; KHud H; KFx X; KTouch G; KPlay P; KSave V; KStr *K; KUi *U; SDL_Gamepad *pad = NULL; SDL_AudioStream *au = NULL; Uint64 last, now; double acc = 0; const char *ipa = NULL; char own[1200], res[1200], shot[256] = ""; int lost = 0, playing; Sint16 ax0 = 0, ay0 = 0;
  SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0"); SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1"); SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");   /* a finger is a finger only: it also counted as a mouse press before, so buttons got two */
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) return fail(SDL_GetError()); { char *pr = SDL_GetPrefPath("", "KatamariReAmore"); snprintf(own, sizeof own, "%skatamari.kpk", pr ? pr : ""); SDL_free(pr); }
#ifdef KIMPORT
  if (argc > 1 && strlen(argv[1]) > 4 && !SDL_strcasecmp(argv[1] + strlen(argv[1]) - 4, ".ipa")) { ipa = argv[1]; f = NULL; used = 1; } else
#endif
  if (!(f = findData(argc, argv, &used)) && !(f = kfiles_open(own))) {
#ifndef KIMPORT
    return fail("The game data was not found. Put katamari.kpk beside the program.");
#endif
  }
  if (argc > used + 1) { stage = atoi(argv[used + 1] + (argv[used + 1][0] == 'S')); if (stage < 1 || stage > 21) stage = 1; } if (argc > used + 2) mode = atoi(argv[used + 2]) & 3; if (stage && stage % 7 == 0) mode = KM_EXTRA;
  for (i = getenv("KDESKTOPGL") ? 2 : 0; i < 4 && !c; i++) {   /* OpenGL ES 2 first, then desktop OpenGL 2.1, each with smooth edges and without */
    desktop = i > 1; if (w) SDL_DestroyWindow(w); SDL_GL_ResetAttributes(); if (!desktop) SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, desktop); SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24); if (!(i & 1)) { SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1); SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4); }
    w = SDL_CreateWindow("Katamari Re-Amore", 960, 640, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | FULL); c = w ? SDL_GL_CreateContext(w) : NULL; }
  if (!c) return fail(SDL_GetError()); SDL_GL_SetSwapInterval(test ? 0 : 1); D = kdraw_open(gp, desktop); if (kdraw_error(D)) return fail(kdraw_error(D));
  if (test) { const unsigned char *(*gs)(unsigned); void *q = gp("glGetString"); int dep = 0, smp = 0; memcpy(&gs, &q, sizeof q); SDL_GL_GetAttribute(SDL_GL_DEPTH_SIZE, &dep); SDL_GL_GetAttribute(SDL_GL_MULTISAMPLESAMPLES, &smp); printf("%s, %s, depth %d, samples %d\n", (const char *)gs(0x1F01), (const char *)gs(0x1F02), dep, smp); fflush(stdout); }
  { const char *b = SDL_GetBasePath(); char *pr; snprintf(res, sizeof res, "%sres/", !FULL && b ? b : "");   /* on Android: inside the APK */ 
#if defined(__linux__) && !defined(__ANDROID__)
    { char q[1300]; size_t l; unsigned char *b2, *px; int iw, ih; snprintf(q, sizeof q, "%sicon.png", res); if ((b2 = kfiles_slurp(q, &l))) { if ((px = kpng_decode(b2, l, &iw, &ih))) { SDL_Surface *su = SDL_CreateSurfaceFrom(iw, ih, SDL_PIXELFORMAT_RGBA32, px, iw * 4); if (su) { SDL_SetWindowIcon(w, su); SDL_DestroySurface(su); } free(px); } free(b2); } }   /* Windows and the Mac take it from the program itself */
#endif
    if (!(T = ktext_open(D, res))) return fail("The folder res with the fonts has to be beside the program."); if (getenv("KSAVE")) ksave_open(&V, getenv("KSAVE")); else { char p[1200]; pr = SDL_GetPrefPath("", "KatamariReAmore"); snprintf(p, sizeof p, "%ssave.txt", pr ? pr : ""); SDL_free(pr); ksave_open(&V, p); } }
  lang = (int)ksave_get(&V, "lang", -1); if (ksave_get(&V, "korean", 0) == 0) nlang = KLANGS - 1; if (lang < 0 || lang >= nlang) { int n = 0; SDL_Locale **l = SDL_GetPreferredLocales(&n); lang = 0; if (l && n) for (i = 0; i < nlang; i++) if (!strcmp(l[0]->language, KLANG_ID[i])) lang = i; SDL_free(l); } 
#ifdef KIMPORT
  if (!f) { if (!importScreen(w, &D, &T, res, desktop, lang, own, ipa)) { SDL_Quit(); return 0; } if (!(f = kfiles_open(own))) return fail("The game data cannot be read."); }
#else
  (void)ipa;
#endif
  khud_open(&H, D, f); kfx_open(&X, D, f); memset(&G, 0, sizeof G); G.show = FULL != 0; ktouch_open(&G, D, f); X.crash = kui_picture(D, res, "CRASH.png"); if (!(K = kstr_open(f, lang)) && !(K = kstr_open(f, lang = 0))) return fail("The game's texts are missing from the data.");
  if (!test && SDL_InitSubSystem(SDL_INIT_AUDIO)) { SDL_AudioSpec sp; sp.format = SDL_AUDIO_F32; sp.channels = 2; sp.freq = 44100; au = SDL_CreateAudioStream(&sp, &sp); if (au && (SND = ksound_open(f, sndLock, au))) { SDL_AudioDeviceID dev; SDL_SetAudioStreamGetCallback(au, sndFeed, NULL); dev = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL); if (dev) SDL_BindAudioStream(dev, au); } }   /* no sound card: the game runs silent */
  mute = ksave_get(&V, "mute", 0) != 0; ksound_mute(SND, mute); memset(&P, 0, sizeof P); U = kui_open(D, T, f, SND, &V, K, res); kui_options(U, &P); kdraw_look(D, P.look, P.filter); H.ja = lang == 5; if (stage) { load = 1; kui_goto(U, KS_PLAY); } last = SDL_GetTicks();
  while (run) { SDL_Event e; int pw, ph, cmd; double dt, dens = SDL_GetWindowPixelDensity(w), pts = SDL_GetWindowDisplayScale(w); if (pts <= 0) pts = 1; SDL_GetWindowSizeInPixels(w, &pw, &ph); playing = kui_screen(U) == KS_PLAY && P.S && !kui_paused(U) && !kui_holds(U) && !P.over && !P.S->won; if (!playing) ktouch_clear(&G); if (P.keepTouch) G.show = 1;   /* pts: pixels for a point, the size a browser would use */
    while (SDL_PollEvent(&e)) switch (e.type) {
      case SDL_EVENT_QUIT: run = 0; break; case SDL_EVENT_GAMEPAD_ADDED: if (!pad) pad = SDL_OpenGamepad(e.gdevice.which); break; case SDL_EVENT_GAMEPAD_REMOVED: if (pad && SDL_GetGamepadID(pad) == e.gdevice.which) { SDL_CloseGamepad(pad); pad = NULL; } break;
      case SDL_EVENT_MOUSE_MOTION: if (!test) kui_mouse(U, e.motion.x * dens, e.motion.y * dens, 0); ktouch_move(&G, KTOUCH_MOUSE, e.motion.x * dens / pts, e.motion.y * dens / pts, pw / pts, ph / pts); break;
      case SDL_EVENT_MOUSE_BUTTON_DOWN: if (e.button.button == SDL_BUTTON_LEFT) { double x = e.button.x * dens, y = e.button.y * dens; kui_mouse(U, x, y, 1); if (playing && !kui_onTab(U, x, y)) ktouch_down(&G, KTOUCH_MOUSE, x / pts, y / pts, pw / pts, ph / pts); } break; case SDL_EVENT_MOUSE_BUTTON_UP: if (e.button.button == SDL_BUTTON_LEFT) ktouch_up(&G, KTOUCH_MOUSE); break;
      case SDL_EVENT_FINGER_DOWN: { double x = e.tfinger.x * pw, y = e.tfinger.y * ph; kui_mouse(U, x, y, 1); G.show = 1; if (playing && !kui_onTab(U, x, y)) ktouch_down(&G, (long long)e.tfinger.fingerID + 1, x / pts, y / pts, pw / pts, ph / pts); } break;
      case SDL_EVENT_FINGER_MOTION: ktouch_move(&G, (long long)e.tfinger.fingerID + 1, e.tfinger.x * pw / pts, e.tfinger.y * ph / pts, pw / pts, ph / pts); break; case SDL_EVENT_FINGER_UP: case SDL_EVENT_FINGER_CANCELED: ktouch_up(&G, (long long)e.tfinger.fingerID + 1); break;
      case SDL_EVENT_RENDER_DEVICE_RESET: lost = 1; break; case SDL_EVENT_WILL_ENTER_BACKGROUND: if (kui_screen(U) == KS_PLAY && !kui_paused(U)) kui_act(U, KA_PAUSE); break;
      case SDL_EVENT_WINDOW_FOCUS_LOST: if (!test && kui_screen(U) == KS_PLAY && !kui_paused(U)) kui_act(U, KA_PAUSE); break;
      case SDL_EVENT_GAMEPAD_BUTTON_DOWN: G.show = 0; switch (e.gbutton.button) { case SDL_GAMEPAD_BUTTON_WEST: kui_act(U, KA_STOP); break; case SDL_GAMEPAD_BUTTON_START: kui_act(U, KA_PAUSE); break; case SDL_GAMEPAD_BUTTON_SOUTH: kui_act(U, KA_OK); break; case SDL_GAMEPAD_BUTTON_EAST: kui_act(U, KA_BACK); break; case SDL_GAMEPAD_BUTTON_DPAD_UP: kui_act(U, KA_UP); break; case SDL_GAMEPAD_BUTTON_DPAD_DOWN: kui_act(U, KA_DOWN); break; case SDL_GAMEPAD_BUTTON_DPAD_LEFT: kui_act(U, KA_LEFT); break; case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: kui_act(U, KA_RIGHT); break; default: break; } break;
      case SDL_EVENT_GAMEPAD_AXIS_MOTION: if (e.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX) { Sint16 v = e.gaxis.value; if (abs(v) > 18000 && abs(ax0) <= 18000) kui_act(U, v > 0 ? KA_RIGHT : KA_LEFT); ax0 = v; } else if (e.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY) { Sint16 v = e.gaxis.value; if (abs(v) > 18000 && abs(ay0) <= 18000) kui_act(U, v > 0 ? KA_DOWN : KA_UP); ay0 = v; } break;
      case SDL_EVENT_KEY_DOWN: if (e.key.repeat) break; if (e.key.scancode != SDL_SCANCODE_AC_BACK) G.show = 0; switch (e.key.scancode) { case SDL_SCANCODE_AC_BACK: if (kui_screen(U) == KS_TITLE || kui_screen(U) == KS_LOGO) { run = 0; break; } /* fall through */ case SDL_SCANCODE_ESCAPE: kui_act(U, kui_paused(U) ? KA_BACK : KA_PAUSE); break; case SDL_SCANCODE_P: kui_act(U, KA_PAUSE); break; case SDL_SCANCODE_BACKSPACE: kui_act(U, KA_BACK); break; case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: if (e.key.mod & SDL_KMOD_ALT) { SDL_SetWindowFullscreen(w, !(SDL_GetWindowFlags(w) & SDL_WINDOW_FULLSCREEN)); break; } kui_act(U, KA_OK); break; case SDL_SCANCODE_SPACE: kui_act(U, KA_OK); break;
        case SDL_SCANCODE_UP: case SDL_SCANCODE_W: kui_act(U, KA_UP); break; case SDL_SCANCODE_DOWN: case SDL_SCANCODE_S: kui_act(U, KA_DOWN); break; case SDL_SCANCODE_LEFT: case SDL_SCANCODE_A: kui_act(U, KA_LEFT); break; case SDL_SCANCODE_RIGHT: case SDL_SCANCODE_D: kui_act(U, KA_RIGHT); break;
        case SDL_SCANCODE_R: if (kui_screen(U) == KS_PLAY && !kui_paused(U)) load = 1; break; case SDL_SCANCODE_M: mute = !mute; ksound_mute(SND, mute); ksave_set(&V, "mute", mute); break; case SDL_SCANCODE_F11: SDL_SetWindowFullscreen(w, !(SDL_GetWindowFlags(w) & SDL_WINDOW_FULLSCREEN)); break; default: break; } break;
      default: break; }
    if (test) { int a, q = 0; while ((a = script(&test, frame, shot, sizeof shot, &roll, &q)) != 0) { if (a < 0) break; if (a != 99) kui_act(U, a); } if (q == 1) run = 0; if (q == 3 && P.S) P.S->pos[1] -= 5000; if (q == 2 && P.S) P.timeLimit = P.S->frame / 30.0 + 1; }
    if (lost) {   /* Android threw the graphics context away while the program was in the background: everything on the graphics card is made again, the run goes on */
      lost = 0; kui_lose(U); ktext_close(T); kdraw_close(D); D = kdraw_open(gp, desktop); if (kdraw_error(D)) return fail(kdraw_error(D)); if (!(T = ktext_open(D, res))) return fail("The fonts cannot be read."); { int ja = H.ja, show = G.show; khud_open(&H, D, f); H.ja = ja; kfx_open(&X, D, f); ktouch_open(&G, D, f); G.show = show; X.crash = kui_picture(D, res, "CRASH.png"); }
      kui_regain(U, D, T, res); kdraw_look(D, P.look, P.filter); if (P.S && !kdraw_stage(D, f, &P)) return fail(kdraw_error(D) ? kdraw_error(D) : "This stage cannot be read from the data."); }
    SDL_GetWindowSizeInPixels(w, &pw, &ph); if (load) { if (!begin(D, f, &P, w, stage, mode)) return fail(kdraw_error(D) ? kdraw_error(D) : "This stage cannot be read from the data."); kui_goto(U, KS_PLAY); kfx_clear(&X); load = 0; acc = 0; last = SDL_GetTicks(); }
    now = SDL_GetTicks(); dt = getenv("KSCRIPT") ? 1 / 30.0 : fmin((double)(now - last) / 1000, 0.25); last = now;
    if (kui_screen(U) == KS_PLAY && P.S) { int n = 0; if (kui_paused(U) || kui_holds(U)) acc = 0; else acc += dt; while (acc >= 1 / 30.0 - 1e-9 && n < 5) { KInput in; readInput(pad, &in, now, P.kbSmooth); if (roll) { in.L = in.R = 1; in.hasP = 1; in.P = 1; } P.steer = steering(pad); ktouch_input(&G, &in, &P.steer, pw / pts); if (roll && P.x) P.steer = P.S->frame / 60 & 1 ? 1 : -1; kplay_step(&P, &in); ksound_step(SND, &P); kfx_step(&X, &P); if (X.thud) ksound_se(SND, "KD_SE_game_07"); acc -= 1 / 30.0; n++; } if (n == 5) acc = 0; kdraw_frame(D, &P, pw, ph, fmin(acc * 30, 1)); kfx_draw(&X, D, &P, pw, ph, kui_paused(U) ? 0 : dt); khud_draw(&H, D, &P, pw, ph, pts); if (!P.over) { kui_hud(U, &P, pw, ph, pts); if (playing) ktouch_draw(&G, D, T, pw, ph, pts, !(P.x && P.x->kind == KX_GALAGA)); } }
    cmd = kui_draw(U, &P, pw, ph, dt);
    if (cmd == KC_QUIT) run = 0; else if (cmd == KC_START) { kui_choice(U, &stage, &mode); load = 1; } else if (cmd == KC_RESTART) load = 1; else if (cmd == KC_STOP && P.S) { P.S->won = 1; ksound_bgm(SND, NULL); ksound_se(SND, "KD_SE_game_20"); } else if (cmd == KC_LEAVE) SDL_SetWindowTitle(w, "Katamari Re-Amore"); else if (cmd == KC_OPTIONS) { kui_options(U, &P); kplay_options(&P); kdraw_look(D, P.look, P.filter); mute = ksave_get(&V, "mute", 0) != 0; ksound_mute(SND, mute); } else if (cmd == KC_REPORT && P.S) { char t[500]; kui_report(U, &P, t, sizeof t); SDL_SetClipboardText(t); } else if (cmd == KC_FULL) SDL_SetWindowFullscreen(w, !(SDL_GetWindowFlags(w) & SDL_WINDOW_FULLSCREEN)); else if (cmd == KC_LANG) { KStr *n; lang = (lang + 1) % nlang; if ((n = kstr_open(f, lang))) { kstr_close(K); K = n; H.ja = lang == 5; kui_strings(U, K); ksave_set(&V, "lang", lang); } }
    if (shot[0]) { shoot(shot, pw, ph); shot[0] = 0; } SDL_GL_SwapWindow(w); frame++; if (!getenv("KSCRIPT")) SDL_Delay(1); }
  if (au) SDL_DestroyAudioStream(au); ksound_close(SND); kstr_close(K); ktext_close(T); kdraw_close(D); kplay_end(&P); kfiles_close(f); free(U); SDL_GL_DestroyContext(c); SDL_DestroyWindow(w); SDL_Quit(); return 0;
}
