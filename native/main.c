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
#include "kui.h"
static void *gp(const char *n) { SDL_FunctionPointer f = SDL_GL_GetProcAddress(n); void *p; memcpy(&p, &f, sizeof p); return p; }
static int fail(const char *what) { fprintf(stderr, "%s\n", what); SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Katamari Re-Amore", what, NULL); SDL_Quit(); return 1; }
static KSound *SND;
static void sndLock(void *st, int on) { if (on) SDL_LockAudioStream(st); else SDL_UnlockAudioStream(st); }
static void SDLCALL sndFeed(void *u, SDL_AudioStream *st, int more, int all) { float b[1024]; (void)u; (void)all; while (more > 0) { int n = more / 8 + 1; if (n > 512) n = 512; ksound_mix(SND, b, n); SDL_PutAudioStreamData(st, b, n * 8); more -= n * 8; } }
static double dz(Sint16 v) { double x = v / 32767.0, a = fabs(x); return a < 0.18 ? 0 : (x < 0 ? -1 : 1) * fmin(1, (a - 0.18) / 0.82); }
static double full(double y, double x) { return fabs(y) > fabs(x) ? (y < 0 ? -1 : 1) * fmin(1, hypot(x, y) / 0.85) : y; }   /* real sticks rarely point exactly up or reach 1 */
static void readInput(SDL_Gamepad *pad, KInput *in, Uint64 now) {
  static double sign[2]; static Uint64 flips[4], dashUntil; const bool *k = SDL_GetKeyboardState(NULL); int f = (k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_W]) - (k[SDL_SCANCODE_DOWN] || k[SDL_SCANCODE_S]), l = (k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A]) - (k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D]), i; double t;
  memset(in, 0, sizeof *in); in->tap = -1; in->dash = k[SDL_SCANCODE_LSHIFT] || k[SDL_SCANCODE_RSHIFT] || k[SDL_SCANCODE_SPACE]; in->flip = k[SDL_SCANCODE_Q] || k[SDL_SCANCODE_E]; t = l * (f ? 0.5 : 1); in->L = fmax(-1, fmin(1, f - t)); in->R = fmax(-1, fmin(1, f + t)); if (f) { in->hasP = 1; in->P = 1; }
  if (pad) { double lx = dz(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX)), ly = -dz(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY)), rx = dz(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTX)), ry = -dz(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTY)), y[2], lz, rz, m; int side; y[0] = ly; y[1] = ry;
#define B(b) SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_##b)
    for (i = 0; i < 2; i++) { double s = fabs(y[i]) > 0.6 ? (y[i] < 0 ? -1 : 1) : 0; if (s != 0 && sign[i] != 0 && s != sign[i]) { memmove(flips + 1, flips, 3 * sizeof *flips); flips[0] = now; if (flips[3] && now - flips[3] < 700) dashUntil = now + 450; } if (s != 0) sign[i] = s; }
    if (now < dashUntil || SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 13000 || B(SOUTH)) in->dash = 1; if (SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 16000 || B(EAST) || (B(LEFT_STICK) && B(RIGHT_STICK))) in->flip = 1;
    if (!f && !l && (lx != 0 || ly != 0 || rx != 0 || ry != 0)) { lz = full(ly, lx); rz = full(ry, rx); side = lx * rx > 0 && fabs(lx) >= 0.5 && fabs(rx) >= 0.5 && lz * rz > -0.25; m = fmax(fabs(lx), fabs(rx)) * (lx < 0 ? -1 : 1);
      in->L = side && fabs(lx) >= fabs(lz) ? m : lz; in->R = side && fabs(rx) >= fabs(rz) ? m : rz; if (side) { in->hasSticks = 1; in->sticks[0][0] = lx; in->sticks[0][1] = lz; in->sticks[1][0] = rx; in->sticks[1][1] = rz; } else if (lz * rz > 0) { in->hasP = 1; in->P = fmax(fabs(lz), fabs(rz)); } } }
}
static KFiles *findData(int argc, char **argv, int *used) { char p[1200]; const char *b = SDL_GetBasePath(); KFiles *f; *used = 0; if (argc > 1 && (f = kfiles_open(argv[1]))) { *used = 1; return f; } snprintf(p, sizeof p, "%skatamari.kpk", b ? b : ""); return kfiles_open(p); }
/* one step of the test script: returns a KA_ action, or -1 for shot (the name goes to out) */
static int script(const char **s, int frame, char *out, size_t n, int *roll, int *quit) {   /* late: the time runs out a second later */
  static const char *const W[] = { "", "up", "down", "left", "right", "ok", "back", "pause" }; const char *p = *s; char w[256]; int f, k, i; while (*p == ' ') p++; if (sscanf(p, "%d:%255s%n", &f, w, &k) != 2 || f > frame) return 0; *s = p + k;
  if (!strncmp(w, "shot=", 5)) { snprintf(out, n, "%s", w + 5); return -1; } if (!strcmp(w, "roll")) *roll = 1; if (!strcmp(w, "stop")) *roll = 0; if (!strcmp(w, "quit")) *quit = 1; if (!strcmp(w, "late")) *quit = 2; for (i = 1; i < 8; i++) if (!strcmp(w, W[i])) return i; return 0;
}
static void shoot(const char *name, int w, int h) { void (*rp)(int, int, int, int, unsigned, unsigned, void *); unsigned char *px = malloc((size_t)w * (size_t)h * 4); FILE *o = fopen(name, "wb"); int y; void *g = gp("glReadPixels"); memcpy(&rp, &g, sizeof g); if (o && px) { rp(0, 0, w, h, 0x1908, 0x1401, px); for (y = h - 1; y >= 0; y--) fwrite(px + (size_t)y * (size_t)w * 4, 4, (size_t)w, o); } if (o) fclose(o); free(px); }
static int begin(KDraw *D, KFiles *f, KPlay *P, SDL_Window *w, int stage, int mode) { static const char *const M[4] = { "Story", "Time Attack", "Exact Size", "Eternal" }; char s[80]; snprintf(s, sizeof s, "S%03d", stage); if (!kplay_start(P, f, s, mode) || !kdraw_stage(D, f, P)) return 0; snprintf(s, sizeof s, "Katamari Re-Amore: stage %d, %s", stage, M[mode]); SDL_SetWindowTitle(w, s); ksound_start(SND, P); return 1; }
int main(int argc, char **argv) {
  const char *test = getenv("KSCRIPT"); int used, stage = 0, mode = 0, run = 1, load = 0, desktop = 0, mute = 0, frame = 0, roll = 0, lang = 0, i; SDL_Window *w = NULL; SDL_GLContext c = NULL; KFiles *f; KDraw *D; KText *T; KHud H; KPlay P; KSave V; KStr *K; KUi *U; SDL_Gamepad *pad = NULL; SDL_AudioStream *au = NULL; Uint64 last, now; double acc = 0; char res[1200], shot[256] = ""; Sint16 ax0 = 0, ay0 = 0;
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) return fail(SDL_GetError()); if (!(f = findData(argc, argv, &used))) return fail("The game data was not found. Put katamari.kpk beside the program.");
  if (argc > used + 1) { stage = atoi(argv[used + 1] + (argv[used + 1][0] == 'S')); if (stage < 1 || stage > 21) stage = 1; } if (argc > used + 2) mode = atoi(argv[used + 2]) & 3;
  for (i = getenv("KDESKTOPGL") ? 2 : 0; i < 4 && !c; i++) {   /* OpenGL ES 2 first, then desktop OpenGL 2.1, each with smooth edges and without */
    desktop = i > 1; if (w) SDL_DestroyWindow(w); SDL_GL_ResetAttributes(); if (!desktop) SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, desktop); SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24); if (!(i & 1)) { SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1); SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4); }
    w = SDL_CreateWindow("Katamari Re-Amore", 960, 640, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY); c = w ? SDL_GL_CreateContext(w) : NULL; }
  if (!c) return fail(SDL_GetError()); SDL_GL_SetSwapInterval(test ? 0 : 1); D = kdraw_open(gp, desktop); if (kdraw_error(D)) return fail(kdraw_error(D)); khud_open(&H, D, f);
  { const char *b = SDL_GetBasePath(); char *pr; snprintf(res, sizeof res, "%sres/", b ? b : ""); if (!(T = ktext_open(D, res))) return fail("The folder res with the fonts has to be beside the program."); if (getenv("KSAVE")) ksave_open(&V, getenv("KSAVE")); else { char p[1200]; pr = SDL_GetPrefPath("", "KatamariReAmore"); snprintf(p, sizeof p, "%ssave.txt", pr ? pr : ""); SDL_free(pr); ksave_open(&V, p); } }
  lang = (int)ksave_get(&V, "lang", -1); if (lang < 0 || lang >= KLANGS) { int n = 0; SDL_Locale **l = SDL_GetPreferredLocales(&n); lang = 0; if (l && n) for (i = 0; i < KLANGS; i++) if (!strcmp(l[0]->language, KLANG_ID[i])) lang = i; SDL_free(l); } if (!(K = kstr_open(f, lang)) && !(K = kstr_open(f, lang = 0))) return fail("The game's texts are missing from the data.");
  if (!test && SDL_InitSubSystem(SDL_INIT_AUDIO)) { SDL_AudioSpec sp; sp.format = SDL_AUDIO_F32; sp.channels = 2; sp.freq = 44100; au = SDL_CreateAudioStream(&sp, &sp); if (au && (SND = ksound_open(f, sndLock, au))) { SDL_AudioDeviceID dev; SDL_SetAudioStreamGetCallback(au, sndFeed, NULL); dev = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL); if (dev) SDL_BindAudioStream(dev, au); } }   /* no sound card: the game runs silent */
  mute = ksave_get(&V, "mute", 0) != 0; ksound_mute(SND, mute); memset(&P, 0, sizeof P); P.settle = P.ballFlat = P.backClock = P.far = 1; U = kui_open(D, T, f, SND, &V, K, res); if (stage) { load = 1; kui_goto(U, KS_PLAY); } last = SDL_GetTicks();
  while (run) { SDL_Event e; int pw, ph, cmd; double dt, dens = SDL_GetWindowPixelDensity(w);
    while (SDL_PollEvent(&e)) switch (e.type) {
      case SDL_EVENT_QUIT: run = 0; break; case SDL_EVENT_GAMEPAD_ADDED: if (!pad) pad = SDL_OpenGamepad(e.gdevice.which); break; case SDL_EVENT_GAMEPAD_REMOVED: if (pad && SDL_GetGamepadID(pad) == e.gdevice.which) { SDL_CloseGamepad(pad); pad = NULL; } break;
      case SDL_EVENT_MOUSE_MOTION: if (!test) kui_mouse(U, e.motion.x * dens, e.motion.y * dens, 0); break; case SDL_EVENT_MOUSE_BUTTON_DOWN: if (e.button.button == SDL_BUTTON_LEFT) kui_mouse(U, e.button.x * dens, e.button.y * dens, 1); break;
      case SDL_EVENT_FINGER_DOWN: SDL_GetWindowSizeInPixels(w, &pw, &ph); kui_mouse(U, e.tfinger.x * pw, e.tfinger.y * ph, 1); break;
      case SDL_EVENT_WINDOW_FOCUS_LOST: if (!test && kui_screen(U) == KS_PLAY && !kui_paused(U)) kui_act(U, KA_PAUSE); break;
      case SDL_EVENT_GAMEPAD_BUTTON_DOWN: switch (e.gbutton.button) { case SDL_GAMEPAD_BUTTON_START: kui_act(U, KA_PAUSE); break; case SDL_GAMEPAD_BUTTON_SOUTH: kui_act(U, KA_OK); break; case SDL_GAMEPAD_BUTTON_EAST: kui_act(U, KA_BACK); break; case SDL_GAMEPAD_BUTTON_DPAD_UP: kui_act(U, KA_UP); break; case SDL_GAMEPAD_BUTTON_DPAD_DOWN: kui_act(U, KA_DOWN); break; case SDL_GAMEPAD_BUTTON_DPAD_LEFT: kui_act(U, KA_LEFT); break; case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: kui_act(U, KA_RIGHT); break; default: break; } break;
      case SDL_EVENT_GAMEPAD_AXIS_MOTION: if (e.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX) { Sint16 v = e.gaxis.value; if (abs(v) > 18000 && abs(ax0) <= 18000) kui_act(U, v > 0 ? KA_RIGHT : KA_LEFT); ax0 = v; } else if (e.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY) { Sint16 v = e.gaxis.value; if (abs(v) > 18000 && abs(ay0) <= 18000) kui_act(U, v > 0 ? KA_DOWN : KA_UP); ay0 = v; } break;
      case SDL_EVENT_KEY_DOWN: if (e.key.repeat) break; switch (e.key.scancode) { case SDL_SCANCODE_ESCAPE: case SDL_SCANCODE_P: kui_act(U, KA_PAUSE); break; case SDL_SCANCODE_BACKSPACE: kui_act(U, KA_BACK); break; case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: if (e.key.mod & SDL_KMOD_ALT) { SDL_SetWindowFullscreen(w, !(SDL_GetWindowFlags(w) & SDL_WINDOW_FULLSCREEN)); break; } kui_act(U, KA_OK); break; case SDL_SCANCODE_SPACE: kui_act(U, KA_OK); break;
        case SDL_SCANCODE_UP: case SDL_SCANCODE_W: kui_act(U, KA_UP); break; case SDL_SCANCODE_DOWN: case SDL_SCANCODE_S: kui_act(U, KA_DOWN); break; case SDL_SCANCODE_LEFT: case SDL_SCANCODE_A: kui_act(U, KA_LEFT); break; case SDL_SCANCODE_RIGHT: case SDL_SCANCODE_D: kui_act(U, KA_RIGHT); break;
        case SDL_SCANCODE_R: if (kui_screen(U) == KS_PLAY && !kui_paused(U)) load = 1; break; case SDL_SCANCODE_M: mute = !mute; ksound_mute(SND, mute); ksave_set(&V, "mute", mute); break; case SDL_SCANCODE_F11: SDL_SetWindowFullscreen(w, !(SDL_GetWindowFlags(w) & SDL_WINDOW_FULLSCREEN)); break; default: break; } break;
      default: break; }
    if (test) { int a, q = 0; while ((a = script(&test, frame, shot, sizeof shot, &roll, &q)) != 0) { if (a < 0) break; kui_act(U, a); } if (q == 1) run = 0; if (q == 2 && P.S) P.timeLimit = P.S->frame / 30.0 + 1; }
    SDL_GetWindowSizeInPixels(w, &pw, &ph); if (load) { if (!begin(D, f, &P, w, stage, mode)) return fail(kdraw_error(D) ? kdraw_error(D) : "This stage cannot be read from the data."); kui_goto(U, KS_PLAY); load = 0; acc = 0; last = SDL_GetTicks(); }
    now = SDL_GetTicks(); dt = getenv("KSCRIPT") ? 1 / 30.0 : fmin((double)(now - last) / 1000, 0.25); last = now;
    if (kui_screen(U) == KS_PLAY && P.S) { int n = 0; if (kui_paused(U)) acc = 0; else acc += dt; while (acc >= 1 / 30.0 - 1e-9 && n < 5) { KInput in; readInput(pad, &in, now); if (roll) { in.L = in.R = 1; in.hasP = 1; in.P = 1; } kplay_step(&P, &in); ksound_step(SND, &P); acc -= 1 / 30.0; n++; } if (n == 5) acc = 0; kdraw_frame(D, &P, pw, ph, fmin(acc * 30, 1)); khud_draw(&H, D, &P, pw, ph, dens); }
    cmd = kui_draw(U, &P, pw, ph, dt);
    if (cmd == KC_QUIT) run = 0; else if (cmd == KC_START) { kui_choice(U, &stage, &mode); load = 1; } else if (cmd == KC_RESTART) load = 1; else if (cmd == KC_STOP && P.S) { P.S->won = 1; ksound_bgm(SND, NULL); ksound_se(SND, "KD_SE_game_20"); } else if (cmd == KC_LEAVE) SDL_SetWindowTitle(w, "Katamari Re-Amore"); else if (cmd == KC_LANG) { KStr *n; lang = (lang + 1) % KLANGS; if ((n = kstr_open(f, lang))) { kstr_close(K); K = n; kui_strings(U, K); ksave_set(&V, "lang", lang); } }
    if (shot[0]) { shoot(shot, pw, ph); shot[0] = 0; } SDL_GL_SwapWindow(w); frame++; if (!getenv("KSCRIPT")) SDL_Delay(1); }
  if (au) SDL_DestroyAudioStream(au); ksound_close(SND); kstr_close(K); ktext_close(T); kdraw_close(D); kplay_end(&P); kfiles_close(f); free(U); SDL_GL_DestroyContext(c); SDL_DestroyWindow(w); SDL_Quit(); return 0;
}
