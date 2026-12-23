/* The menus, the King's texts, pause, and results. Laid out in the art's own 480 x 320 like menu.html, and scaled to the window. Buttons are drawn and tested in one go every frame */
#ifndef KUI_H
#define KUI_H
#include "ksave.h"
#include "ksound.h"
#include "kstr.h"
#include "ktext.h"
enum { KS_LOGO, KS_TITLE, KS_PACK, KS_STAGE, KS_MODE, KS_KING, KS_PLAY, KS_RESULT };
enum { KC_NONE, KC_START, KC_RESTART, KC_LEAVE, KC_STOP, KC_QUIT, KC_LANG };      /* what the host has to do: start P-less stage and mode, start again, leave the run, end an Exact Size or Eternal run, close the program, load the texts of the new language */
enum { KA_NONE, KA_UP, KA_DOWN, KA_LEFT, KA_RIGHT, KA_OK, KA_BACK, KA_PAUSE };
typedef struct KUi KUi;
KUi *kui_open(KDraw *D, KText *T, KFiles *f, KSound *A, KSave *V, KStr *K, const char *resDir);
void kui_strings(KUi *U, KStr *K);
void kui_act(KUi *U, int action);                                              /* keyboard or gamepad */
void kui_mouse(KUi *U, double x, double y, int down);                          /* pixels; down 1 for a press */
void kui_goto(KUi *U, int screen);
int  kui_screen(const KUi *U);
int  kui_paused(const KUi *U);
int  kui_covers(const KUi *U);                                                 /* 1 when the stage behind it is not visible */
int  kui_draw(KUi *U, KPlay *P, int w, int h, double dt);                      /* the whole screen, or what goes over a run. Returns a KC_ command */
void kui_choice(const KUi *U, int *stage, int *mode);                          /* for KC_START */
#endif
