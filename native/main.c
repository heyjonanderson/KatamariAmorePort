/* The native game's window (SDL3). Usage: katamari DATA [STAGE] [MODE]. DATA is a pack made by the importer, or the web project's folder. No menus yet:
 * Page Up and Page Down change the stage, Tab the mode, M the sound, R restarts, F11 full screen, Escape quits. Keys and gamepad as in the web version. */
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "khud.h"
#include "ksound.h"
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
int main(int argc, char **argv) {
  static const char *MODES[4] = { "Story", "Time Attack", "Exact Size", "Eternal" }; const char *shot = getenv("KSHOT"); int stage = argc > 2 ? atoi(argv[2] + (argv[2][0] == 'S')) : 1, mode = argc > 3 ? atoi(argv[3]) : 0, run = 1, load = 1, desktop = 0, frames = 0, target = shot ? atoi(shot) : 0; SDL_Window *w; SDL_GLContext c; KFiles *f; KDraw *D; KHud U; KPlay P; SDL_Gamepad *pad = NULL; SDL_AudioStream *au = NULL; int mute = 0; Uint64 last, now; double acc = 0;
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) return fail(SDL_GetError()); if (argc < 2) return fail("Give the pack or the data folder as the first argument."); if (!(f = kfiles_open(argv[1]))) return fail("That is neither a pack nor the game's data folder.");
  { int t; w = NULL; c = NULL;   /* OpenGL ES 2 first, then desktop OpenGL 2.1, each with smooth edges and without */
    for (t = getenv("KDESKTOPGL") ? 2 : 0; t < 4 && !c; t++) { desktop = t > 1; if (w) SDL_DestroyWindow(w); SDL_GL_ResetAttributes(); if (!desktop) SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, desktop); SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24); if (!(t & 1)) { SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1); SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4); }
      w = SDL_CreateWindow("Katamari Re-Amore", 960, 640, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY); c = w ? SDL_GL_CreateContext(w) : NULL; } if (!c) return fail(SDL_GetError()); }
  SDL_GL_SetSwapInterval(1); D = kdraw_open(gp, desktop); if (kdraw_error(D)) return fail(kdraw_error(D)); khud_open(&U, D, f); memset(&P, 0, sizeof P); P.settle = P.ballFlat = P.backClock = P.far = 1; last = SDL_GetTicks();
  if (!shot && SDL_InitSubSystem(SDL_INIT_AUDIO)) { SDL_AudioSpec sp; sp.format = SDL_AUDIO_F32; sp.channels = 2; sp.freq = 44100; au = SDL_CreateAudioStream(&sp, &sp); if (au && (SND = ksound_open(f, sndLock, au))) { SDL_AudioDeviceID dev; SDL_SetAudioStreamGetCallback(au, sndFeed, NULL); dev = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL); if (dev) SDL_BindAudioStream(dev, au); } }   /* no sound card: the game runs silent */
  while (run) { SDL_Event e; int pw, ph;
    while (SDL_PollEvent(&e)) { if (e.type == SDL_EVENT_QUIT) run = 0; else if (e.type == SDL_EVENT_GAMEPAD_ADDED && !pad) pad = SDL_OpenGamepad(e.gdevice.which); else if (e.type == SDL_EVENT_GAMEPAD_REMOVED && pad && SDL_GetGamepadID(pad) == e.gdevice.which) { SDL_CloseGamepad(pad); pad = NULL; } else if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.gbutton.button == SDL_GAMEPAD_BUTTON_START) load = 1;
      else if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) switch (e.key.scancode) { case SDL_SCANCODE_ESCAPE: run = 0; break; case SDL_SCANCODE_R: load = 1; break; case SDL_SCANCODE_M: mute = !mute; ksound_mute(SND, mute); break; case SDL_SCANCODE_TAB: mode = (mode + 1) % 4; load = 1; break; case SDL_SCANCODE_PAGEDOWN: stage = stage % 21 + 1; load = 1; break; case SDL_SCANCODE_PAGEUP: stage = (stage + 19) % 21 + 1; load = 1; break; case SDL_SCANCODE_F11: SDL_SetWindowFullscreen(w, !(SDL_GetWindowFlags(w) & SDL_WINDOW_FULLSCREEN)); break; default: break; } }
    if (load) { char s[80]; snprintf(s, sizeof s, "S%03d", stage); if (!kplay_start(&P, f, s, mode)) return fail("This stage cannot be read from the data."); if (!kdraw_stage(D, f, &P)) return fail(kdraw_error(D)); snprintf(s, sizeof s, "Katamari Re-Amore: stage %d, %s", stage, MODES[mode]); SDL_SetWindowTitle(w, s); ksound_start(SND, &P); load = 0; acc = 0; last = SDL_GetTicks(); }
    now = SDL_GetTicks(); acc += shot ? 1 / 30.0 : fmin((double)(now - last) / 1000, 0.25); last = now; { int n = 0; while (acc >= 1 / 30.0 - 1e-9 && n < 5) { KInput in; readInput(pad, &in, now); if (shot) { in.L = in.R = 1; in.hasP = 1; in.P = 1; } kplay_step(&P, &in); ksound_step(SND, &P); acc -= 1 / 30.0; n++; } if (n == 5) acc = 0; }
    SDL_GetWindowSizeInPixels(w, &pw, &ph); kdraw_frame(D, &P, pw, ph, fmin(acc * 30, 1)); khud_draw(&U, D, &P, pw, ph, SDL_GetWindowPixelDensity(w));
    if (shot && ++frames == target) { void (*rp)(int, int, int, int, unsigned, unsigned, void *); unsigned char *px = malloc((size_t)pw * (size_t)ph * 4); FILE *o = fopen(strchr(shot, ' ') + 1, "wb"); int y; *(void **)&rp = gp("glReadPixels"); rp(0, 0, pw, ph, 0x1908, 0x1401, px); for (y = ph - 1; y >= 0; y--) fwrite(px + (size_t)y * (size_t)pw * 4, 4, (size_t)pw, o); fclose(o); free(px); printf("%d x %d, %s\n", pw, ph, desktop ? "OpenGL 2.1" : "OpenGL ES 2"); run = 0; }
    SDL_GL_SwapWindow(w); if (!shot) SDL_Delay(1); }
  if (au) SDL_DestroyAudioStream(au); ksound_close(SND); kdraw_close(D); kplay_end(&P); kfiles_close(f); SDL_GL_DestroyContext(c); SDL_DestroyWindow(w); SDL_Quit(); return 0;
}
