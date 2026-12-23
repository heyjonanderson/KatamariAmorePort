/* The menus, the King's texts, pause, and results. Laid out in the art's own 480 x 320 like menu.html, and scaled to the window. Buttons are drawn and tested in one go every frame */
#ifndef KUI_H
#define KUI_H
#include "ksave.h"
#include "ksound.h"
#include "kstr.h"
#include "ktext.h"
enum { KS_LOGO, KS_TITLE, KS_PACK, KS_STAGE, KS_MODE, KS_KING, KS_PLAY, KS_RESULT, KS_STORY, KS_EXTRA, KS_RECORDS, KS_ALBUM, KS_OPTIONS };
enum { KC_NONE, KC_START, KC_RESTART, KC_LEAVE, KC_STOP, KC_QUIT, KC_LANG, KC_OPTIONS, KC_FULL, KC_REPORT };      /* what the host has to do: start P-less stage and mode, start again, leave the run, end an Exact Size or Eternal run, close the program, load the texts of the new language */
enum { KA_NONE, KA_UP, KA_DOWN, KA_LEFT, KA_RIGHT, KA_OK, KA_BACK, KA_PAUSE, KA_STOP };
typedef struct KUi KUi;
KUi *kui_open(KDraw *D, KText *T, KFiles *f, KSound *A, KSave *V, KStr *K, const char *resDir);
void kui_strings(KUi *U, KStr *K);
void kui_lose(KUi *U);                                                        /* the graphics context is gone (Android): before the old KDraw is closed */
void kui_regain(KUi *U, KDraw *D, KText *T, const char *res);                /* and after there is a new one */
void kui_act(KUi *U, int action);                                              /* keyboard or gamepad */
void kui_mouse(KUi *U, double x, double y, int down);                          /* pixels; down 1 for a press */
int  kui_onTab(const KUi *U, double x, double y);                               /* pixels: is this the red pause tab of a run? */
void kui_goto(KUi *U, int screen);
int  kui_screen(const KUi *U);
int  kui_paused(const KUi *U);
int  kui_holds(const KUi *U);                                                  /* 1 while the King talks over the stage: the run waits */
void kui_hud(KUi *U, const KPlay *P, int w, int h, double density);             /* the goal and the number of objects under the size */
void kui_options(const KUi *U, KPlay *P);                                      /* the saved options into a run; for KC_OPTIONS and before a start */
int  kui_covers(const KUi *U);                                                 /* 1 when the stage behind it is not visible */
unsigned kui_picture(KDraw *D, const char *res, const char *name);             /* a picture from the folder res */
int  kui_draw(KUi *U, KPlay *P, int w, int h, double dt);                      /* the whole screen, or what goes over a run. Returns a KC_ command */
void kui_report(const KUi *U, const KPlay *P, char *out, size_t n);             /* the text of a bug report; for KC_REPORT, which puts it on the clipboard */
void kui_choice(const KUi *U, int *stage, int *mode);                          /* for KC_START */
#endif
