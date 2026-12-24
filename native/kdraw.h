/* Draws a run with OpenGL ES 2 (or desktop OpenGL 2.1): map, objects, ripples, the ball, the prince. The same picture as game.js draw() */
#ifndef KDRAW_H
#define KDRAW_H
#include "kplay.h"
typedef struct KDraw KDraw;
KDraw *kdraw_open(void *(*getProc)(const char *), int desktopGL);              /* with a current context. NULL if the shader does not build */
int  kdraw_stage(KDraw *D, KFiles *f, const KPlay *P);                         /* loads the stage's models and textures; 0 if something is missing */
void kdraw_frame(KDraw *D, KPlay *P, int w, int h, double alpha);              /* alpha: how far between the last two steps, 0 to 1 */
unsigned kdraw_texture(KDraw *D, KFiles *f, const char *name);                 /* 0 if it cannot be read */
void kdraw_2d(KDraw *D, double w, double h);                                   /* flat drawing on top, in units of a w by h screen, y down */
void kdraw_quad(KDraw *D, unsigned tex, const double src[4], const double dst[4], double alpha);   /* x y w h; src in parts of the picture, 0 to 1 */
void kdraw_quad_turn(KDraw *D, unsigned tex, const double src[4], double x, double y, double w, double h, double px, double py, double angle);   /* turned about the point px py of the picture, which lands on x y */
void kdraw_quad_gray(KDraw *D, unsigned tex, const double src[4], const double dst[4], double bright);   /* without colour, for things that are locked */
void kdraw_place(KDraw *D, double x, double y, double scale);                   /* after kdraw_2d: moves and scales everything that follows */
void kdraw_clip(KDraw *D, int x, int y, int w, int h);                          /* pixels from the lower left; w 0 turns it off */
void kdraw_clear(KDraw *D, int w, int h, double r, double g, double b);
unsigned kdraw_texture_mem(KDraw *D, const unsigned char *png, size_t len);
unsigned kdraw_mask(KDraw *D, int w, int h);                                    /* an empty texture that holds only coverage, for text */
void kdraw_mask_put(KDraw *D, unsigned tex, int x, int y, int w, int h, const unsigned char *px);
void kdraw_forget(KDraw *D, unsigned tex);
unsigned kdraw_grab(KDraw *D, int x, int y, int w, int h);                      /* what has been drawn there, as a picture (upside down) */
int  kdraw_album(KDraw *D, KFiles *f, const char *stage);                      /* loads a stage's objects for the Collection; NULL lets them go */
void kdraw_look(KDraw *D, int light, int filter);                              /* the player's choice, 0 0 is the original's */
int  kdraw_model(KDraw *D, int album, const char *name, int x, int y, int w, int h, double yaw);   /* one object in a frame of pixels, from the Collection's stage (album 1) or the run's (0), or only its black shape (2 more). Then kdraw_view and kdraw_2d again */
int  kdraw_project(const KDraw *D, const double world[3], double out[3]);        /* where a point of the last frame is on the screen, 0 to 1, and its distance; 0 when it is behind */
void kdraw_add(KDraw *D, int on);                                              /* light added to the picture instead of drawn over it */
void kdraw_view(KDraw *D, int w, int h);
void kdraw_glyphs(KDraw *D, unsigned mask, const float *q, int n, const double rgba[4]);   /* n rectangles of x y w h and u v uw vh; at most 256 */
void kdraw_shape(KDraw *D, const double *xy, int n, const double rgba[4]);     /* a filled convex shape */
void kdraw_shape_tex(KDraw *D, unsigned tex, const double *xy, const double *uv, int n, double alpha);   /* the same with a picture on it; the first point sees all the others */
const char *kdraw_error(const KDraw *D);
void kdraw_close(KDraw *D);
#endif
