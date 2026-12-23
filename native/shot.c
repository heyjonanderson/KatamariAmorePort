/* A picture of a run without a window, for the tests: shot DATA STAGE MODE WIDTH HEIGHT OUT.rgba [1: settle and unlit ball, the Amore set] < inputs (one line a frame: fwd turn dash flip). DATA is the project folder or a pack */
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kdraw.h"
static void *gp(const char *n) { void *p; __eglMustCastToProperFunctionPointerType f = eglGetProcAddress(n); memcpy(&p, &f, sizeof p); return p; }
int main(int c, char **a) {
  static const EGLint CA[] = { EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_DEPTH_SIZE, 24, EGL_NONE }, XA[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
  EGLint sa[5] = { EGL_WIDTH, 0, EGL_HEIGHT, 0, EGL_NONE }, n; EGLDisplay d; EGLConfig cf; int w, h, y; KFiles *f; KPlay P; KDraw *D; KInput in; unsigned char *px; FILE *o; PFNEGLGETPLATFORMDISPLAYEXTPROC gd; if (c < 7) return 1; w = atoi(a[4]); h = atoi(a[5]); sa[1] = w; sa[3] = h;
  gd = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT"); d = gd ? gd(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, NULL) : eglGetDisplay(EGL_DEFAULT_DISPLAY); if (!eglInitialize(d, NULL, NULL) || !eglBindAPI(EGL_OPENGL_ES_API) || !eglChooseConfig(d, CA, &cf, 1, &n) || !n) { fprintf(stderr, "no EGL\n"); return 1; }
  { EGLSurface s = eglCreatePbufferSurface(d, cf, sa); EGLContext x = eglCreateContext(d, cf, EGL_NO_CONTEXT, XA); if (!eglMakeCurrent(d, s, s, x)) { fprintf(stderr, "no context\n"); return 1; } }
  f = kfiles_open(a[1]); memset(&P, 0, sizeof P); P.settle = P.ballFlat = c > 7 && atoi(a[7]); if (!f || !kplay_start(&P, f, a[2], atoi(a[3]))) { fprintf(stderr, "no stage\n"); return 1; } D = kdraw_open(gp, 0); if (kdraw_error(D) || !kdraw_stage(D, f, &P)) { fprintf(stderr, "%s\n", kdraw_error(D)); return 1; }
  memset(&in, 0, sizeof in); in.hasFwd = 1; in.tap = -1; while (scanf("%lf %lf %d %d", &in.fwd, &in.turn, &in.dash, &in.flip) == 4) kplay_step(&P, &in);
  P.pulse = 0; kdraw_frame(D, &P, w, h, 1); glFinish(); printf("frame %d diam %.17g attached %d gl error %d %s\n", P.S->frame, P.S->diam, P.S->nattached, (int)glGetError(), (const char *)glGetString(GL_RENDERER));
  px = malloc((size_t)w * (size_t)h * 4); glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px); o = fopen(a[6], "wb"); for (y = h - 1; y >= 0; y--) fwrite(px + (size_t)y * (size_t)w * 4, 4, (size_t)w, o); fclose(o); free(px); kdraw_close(D); kplay_end(&P); kfiles_close(f); return 0;
}
