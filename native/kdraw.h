/* Draws a run with OpenGL ES 2 (or desktop OpenGL 2.1): map, objects, ripples, the ball, the prince. The same picture as game.js draw() */
#ifndef KDRAW_H
#define KDRAW_H
#include "kplay.h"
typedef struct KDraw KDraw;
KDraw *kdraw_open(void *(*getProc)(const char *), int desktopGL);              /* with a current context. NULL if the shader does not build */
int  kdraw_stage(KDraw *D, KFiles *f, const KPlay *P);                         /* loads the stage's models and textures; 0 if something is missing */
void kdraw_frame(KDraw *D, KPlay *P, int w, int h, double alpha);              /* alpha: how far between the last two steps, 0 to 1 */
const char *kdraw_error(const KDraw *D);
void kdraw_close(KDraw *D);
#endif
