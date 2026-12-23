#define KJSON_LIB
#include "kjson.c"
#include "kdraw.h"
#include <math.h>
#include <stdint.h>
#ifdef KGL_SDL   /* the window build takes the headers SDL brings along: Windows has none of its own */
#include <SDL3/SDL_opengles2.h>
#else
#include <GLES2/gl2.h>
#endif
#define PI 3.14159265358979323846
#define GLF(X) X(void, ActiveTexture, (GLenum)) X(void, AttachShader, (GLuint, GLuint)) X(void, BindAttribLocation, (GLuint, GLuint, const GLchar *)) X(void, BindBuffer, (GLenum, GLuint)) X(void, BindTexture, (GLenum, GLuint)) X(void, BlendFunc, (GLenum, GLenum)) X(void, BufferData, (GLenum, GLsizeiptr, const void *, GLenum)) X(void, Clear, (GLbitfield)) X(void, ClearColor, (GLfloat, GLfloat, GLfloat, GLfloat)) X(void, CompileShader, (GLuint)) X(GLuint, CreateProgram, (void)) X(GLuint, CreateShader, (GLenum)) X(void, CullFace, (GLenum)) X(void, DeleteBuffers, (GLsizei, const GLuint *)) X(void, DeleteTextures, (GLsizei, const GLuint *)) X(void, DepthFunc, (GLenum)) X(void, DepthMask, (GLboolean)) X(void, Disable, (GLenum)) X(void, DrawElements, (GLenum, GLsizei, GLenum, const void *)) X(void, Enable, (GLenum)) X(void, EnableVertexAttribArray, (GLuint)) X(void, FrontFace, (GLenum)) X(void, GenBuffers, (GLsizei, GLuint *)) X(void, GenTextures, (GLsizei, GLuint *)) X(void, GenerateMipmap, (GLenum)) X(void, GetProgramiv, (GLuint, GLenum, GLint *)) X(void, GetShaderInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *)) X(void, GetShaderiv, (GLuint, GLenum, GLint *)) X(GLint, GetUniformLocation, (GLuint, const GLchar *)) X(void, LinkProgram, (GLuint)) X(void, PixelStorei, (GLenum, GLint)) X(void, Scissor, (GLint, GLint, GLsizei, GLsizei)) X(void, TexSubImage2D, (GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *)) X(void, ShaderSource, (GLuint, GLsizei, const GLchar *const *, const GLint *)) X(void, TexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *)) X(void, TexParameteri, (GLenum, GLenum, GLint)) X(void, Uniform1f, (GLint, GLfloat)) X(void, Uniform1i, (GLint, GLint)) X(void, Uniform3f, (GLint, GLfloat, GLfloat, GLfloat)) X(void, UniformMatrix4fv, (GLint, GLsizei, GLboolean, const GLfloat *)) X(void, UseProgram, (GLuint)) X(void, VertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void *)) X(void, Viewport, (GLint, GLint, GLsizei, GLsizei))
#ifndef GL_APIENTRY
#define GL_APIENTRY
#endif
#define DECL(r, n, a) r (GL_APIENTRY *n) a;
typedef struct { GLF(DECL) } GLT;
typedef struct { GLuint tex; size_t off; int n; } Sub;
typedef struct { char *name; size_t voff; int nv, nsub; Sub *sub; } Model;
typedef struct { GLuint vbo, ibo; Model *m; int n; GLuint *tex; int ntex; unsigned char *blob; } Group;
struct KDraw { GLT gl; GLuint prog; GLint vp, model, tex, use, tint, light, alpha, flat; Group map, obj, core, ouji; GLuint ballV, ballI, ripV, ripI, ripTex, uiV, uiI, quadI; Sub ball; int *kindModel, **kindFrames; const KSim *S; float clear[3]; double far; char err[600]; };
static const char *VS = "attribute vec3 aPos; attribute vec3 aNrm; attribute vec2 aUv; uniform mat4 uVP; uniform mat4 uModel; varying vec3 vN; varying vec2 vUv;\n"
  "void main() { gl_Position = uVP * (uModel * vec4(aPos, 1.0)); vN = mat3(uModel) * aNrm; vUv = aUv; }\n";
static const char *FS = "varying vec3 vN; varying vec2 vUv; uniform sampler2D uTex; uniform float uUseTex; uniform vec3 uTint; uniform vec3 uLight; uniform float uAlpha; uniform float uFlat;\n"
  "void main() { vec4 c = uUseTex > 0.5 ? texture2D(uTex, vUv) : vec4(uTint, 1.0); if (uUseTex > 2.5) c.rgb = vec3(dot(c.rgb, vec3(0.2126, 0.7152, 0.0722))) * uTint; else if (uUseTex > 1.5) c = vec4(uTint, c.a); if (c.a < 0.002) discard; vec3 n = normalize(vN);\n"
  "float l = uLight.z > 0.5 ? min(uLight.x + uLight.y * max(dot(n, normalize(vec3(42.0, 349.0, -29.0))), 0.0), 1.0) : uLight.x + uLight.y * abs(dot(n, normalize(vec3(0.4, 0.8, 0.5))));\n"
  "gl_FragColor = vec4(c.rgb * (uFlat > 0.5 ? 1.0 : l), c.a * uAlpha); }\n";
static Node *jkey(const Node *o, const char *k) { size_t i, l = strlen(k); if (!o || o->type != N_OBJ) return NULL; for (i = 0; i < o->u.obj.n; i++) if (o->u.obj.kv[i].klen == l && !memcmp(o->u.obj.kv[i].k, k, l)) return o->u.obj.kv[i].val; return NULL; }
static double jnum(const Node *n) { return n && n->type == N_NUM ? n->u.num : 0; }
static int jlen(const Node *n) { return n && n->type == N_ARR ? (int)n->u.arr.n : 0; }
static const char *jstr(const Node *n) { return n && n->type == N_STR ? n->u.str.s : ""; }

KDraw *kdraw_open(void *(*gp)(const char *), int desktop) {
  KDraw *D = calloc(1, sizeof *D); GLuint s[2]; GLint ok; int i; if (!D) return NULL;
#define LOAD(r, n, a) { void *p_ = gp("gl" #n); memcpy(&D->gl.n, &p_, sizeof p_); if (!p_) { snprintf(D->err, sizeof D->err, "OpenGL function gl" #n " is missing"); return D; } }
  GLF(LOAD)
  D->prog = D->gl.CreateProgram();
  for (i = 0; i < 2; i++) { const char *src[2]; src[0] = desktop ? "#version 120\n" : i ? "#version 100\nprecision mediump float;\n" : "#version 100\n"; src[1] = i ? FS : VS; s[i] = D->gl.CreateShader(i ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER); D->gl.ShaderSource(s[i], 2, src, NULL); D->gl.CompileShader(s[i]); D->gl.GetShaderiv(s[i], GL_COMPILE_STATUS, &ok); if (!ok) { D->gl.GetShaderInfoLog(s[i], (GLsizei)sizeof D->err, NULL, D->err); if (!D->err[0]) strcpy(D->err, "shader"); return D; } D->gl.AttachShader(D->prog, s[i]); }
  D->gl.BindAttribLocation(D->prog, 0, "aPos"); D->gl.BindAttribLocation(D->prog, 1, "aNrm"); D->gl.BindAttribLocation(D->prog, 2, "aUv"); D->gl.LinkProgram(D->prog); D->gl.GetProgramiv(D->prog, GL_LINK_STATUS, &ok); if (!ok) { strcpy(D->err, "the shader does not link"); return D; }
#define U(f, n) D->f = D->gl.GetUniformLocation(D->prog, n)
  U(vp, "uVP"); U(model, "uModel"); U(tex, "uTex"); U(use, "uUseTex"); U(tint, "uTint"); U(light, "uLight"); U(alpha, "uAlpha"); U(flat, "uFlat"); return D;
}
const char *kdraw_error(const KDraw *D) { return D ? D->err[0] ? D->err : NULL : "out of memory"; }
static GLuint texMake(KDraw *D, unsigned char *b, size_t n) {
  int w, h, pot; GLuint t; unsigned char *px = kpng_decode(b, n, &w, &h); if (!px) return 0; pot = !(w & (w - 1)) && !(h & (h - 1));
  D->gl.GenTextures(1, &t); D->gl.BindTexture(GL_TEXTURE_2D, t); D->gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px); free(px); if (pot) D->gl.GenerateMipmap(GL_TEXTURE_2D);
  D->gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, pot ? GL_REPEAT : GL_CLAMP_TO_EDGE); D->gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, pot ? GL_REPEAT : GL_CLAMP_TO_EDGE); D->gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, pot ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR); D->gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); return t;
}
static GLuint texLoad(KDraw *D, KFiles *f, const char *name) { size_t n; unsigned char *b = kfiles_read(f, name, &n); GLuint t = b ? texMake(D, b, n) : 0; free(b); return t; }
static void groupFree(KDraw *D, Group *g) { int i; if (g->vbo) D->gl.DeleteBuffers(1, &g->vbo); if (g->ibo) D->gl.DeleteBuffers(1, &g->ibo); if (g->ntex) D->gl.DeleteTextures(g->ntex, g->tex); for (i = 0; i < g->n; i++) { free(g->m[i].name); free(g->m[i].sub); } free(g->m); free(g->tex); free(g->blob); memset(g, 0, sizeof *g); }
static GLuint buffer(KDraw *D, GLenum kind, const void *p, size_t n) { GLuint b; D->gl.GenBuffers(1, &b); D->gl.BindBuffer(kind, b); D->gl.BufferData(kind, (GLsizeiptr)n, p, GL_STATIC_DRAW); return b; }
static int groupLoad(KDraw *D, KFiles *f, const char *base, const char *tag, Group *g) {
  char n[128]; size_t len, bl; unsigned char *t; Parser ps; Node *root, *ms, *ts; int i, j, k; groupFree(D, g); snprintf(n, sizeof n, "data/%s/%s.json", base, tag); t = kfiles_read(f, n, &len); if (!t) goto miss;
  ps.p = (const char *)t; ps.end = ps.p + len; ps.depth = 0; root = parse_value(&ps); free(t); snprintf(n, sizeof n, "data/%s/%s.bin", base, tag); g->blob = kfiles_read(f, n, &bl); if (!g->blob) { free_node(root); goto miss; }
  g->vbo = buffer(D, GL_ARRAY_BUFFER, g->blob, bl); g->ibo = buffer(D, GL_ELEMENT_ARRAY_BUFFER, g->blob, bl); ts = jkey(root, "tex"); ms = jkey(root, "models"); g->tex = calloc((size_t)jlen(ts) + 1, sizeof *g->tex); g->m = calloc((size_t)jlen(ms) + 1, sizeof *g->m);
  for (i = 0; i < jlen(ts); i++) { snprintf(n, sizeof n, "data/%s/tex/%s.png", base, jstr(ts->u.arr.v[i])); g->tex[g->ntex++] = texLoad(D, f, n); if (!g->tex[i]) { free_node(root); goto miss; } }
  for (i = 0; i < jlen(ms); i++) { Model *m = &g->m[g->n++]; const Node *v = ms->u.arr.v[i], *s = jkey(v, "subs"); const char *q = jstr(jkey(v, "name")); m->name = malloc(strlen(q) + 1); strcpy(m->name, q); m->voff = (size_t)jnum(jkey(v, "voff")); m->nv = (int)jnum(jkey(v, "nv")); m->nsub = jlen(s); m->sub = calloc((size_t)m->nsub + 1, sizeof(Sub));
    for (j = 0; j < m->nsub; j++) { Sub *b = &m->sub[j]; const Node *o = s->u.arr.v[j]; b->off = (size_t)jnum(jkey(o, "off")); b->n = (int)jnum(jkey(o, "n")); for (k = 0; k < g->ntex; k++) if (!strcmp(jstr(ts->u.arr.v[k]), jstr(jkey(o, "tex")))) b->tex = g->tex[k]; if (m->voff + (size_t)m->nv * 32 > bl || b->off + (size_t)b->n * 2 > bl) { snprintf(D->err, sizeof D->err, "data/%s/%s: model %s runs past the end of the file", base, tag, m->name); free_node(root); return 0; } } }
  free_node(root); return 1;
miss: snprintf(D->err, sizeof D->err, "%s is missing or cannot be read", n); return 0;
}
static int modelNo(const Group *g, const char *name) { int i; for (i = 0; i < g->n; i++) if (!strcmp(g->m[i].name, name)) return i; return -1; }
static void kindsFree(KDraw *D) { int i; if (D->kindFrames) for (i = 0; D->kindFrames[i]; i++) free(D->kindFrames[i]); free(D->kindFrames); free(D->kindModel); D->kindFrames = NULL; D->kindModel = NULL; }
int kdraw_stage(KDraw *D, KFiles *f, const KPlay *P) {
  static const float Q[32] = { -50,0,-50, 0,1,0, 0.015625f,0.984375f, 50,0,-50, 0,1,0, 0.984375f,0.984375f, 50,0,50, 0,1,0, 0.984375f,0.015625f, -50,0,50, 0,1,0, 0.015625f,0.015625f }; static const uint16_t QI[6] = { 0, 1, 2, 0, 2, 3 };
  const KSim *S = P->S; char n[32]; int i, j, no; Model *m; float *v; double r = 0; D->err[0] = 0;
  if (!groupLoad(D, f, P->stage, "map", &D->map) || !groupLoad(D, f, P->stage, "obj", &D->obj)) return 0; if (!D->core.n && !groupLoad(D, f, "common", "core", &D->core)) return 0; if (!D->ouji.n && !groupLoad(D, f, "common", "ouji", &D->ouji)) return 0;
  snprintf(n, sizeof n, "GiCorM%02d", atoi(P->stage + 1)); no = modelNo(&D->core, n); if (no < 0) no = modelNo(&D->core, "GiCorM01"); if (no < 0) { strcpy(D->err, "the ball's model is missing"); return 0; } m = &D->core.m[no];
  v = malloc((size_t)m->nv * 32); memcpy(v, D->core.blob + m->voff, (size_t)m->nv * 32); for (i = 0; i < m->nv; i++) r += sqrt((double)v[i*8] * v[i*8] + (double)v[i*8+1] * v[i*8+1] + (double)v[i*8+2] * v[i*8+2]); r /= m->nv; for (i = 0; i < m->nv; i++) for (j = 0; j < 3; j++) v[i*8+j] = (float)(v[i*8+j] / r);   /* mean radius 1 (A69) */
  if (D->ballV) { D->gl.DeleteBuffers(1, &D->ballV); D->gl.DeleteBuffers(1, &D->ballI); } D->ball = m->sub[0]; D->ballV = buffer(D, GL_ARRAY_BUFFER, v, (size_t)m->nv * 32); free(v); D->ballI = buffer(D, GL_ELEMENT_ARRAY_BUFFER, D->core.blob + D->ball.off, (size_t)D->ball.n * 2);
  if (!D->ripV) { D->ripV = buffer(D, GL_ARRAY_BUFFER, Q, sizeof Q); D->ripI = buffer(D, GL_ELEMENT_ARRAY_BUFFER, QI, sizeof QI); D->ripTex = texLoad(D, f, "ui/GAMEDT2x/GiFx02.png"); }
  kindsFree(D); D->S = S; D->kindModel = calloc((size_t)S->ninfos + 1, sizeof(int)); D->kindFrames = calloc((size_t)S->ninfos + 1, sizeof(int *));
  for (i = 0; i < S->ninfos; i++) { const KInfo *k = &S->infos[i]; D->kindModel[i] = modelNo(&D->obj, k->model); D->kindFrames[i] = calloc((size_t)k->nframes + 1, sizeof(int)); for (j = 0; j < k->nframes; j++) { D->kindFrames[i][j] = modelNo(&D->obj, k->frames[j]); if (D->kindFrames[i][j] < 0) D->kindFrames[i][j] = D->kindModel[i]; } }
  { static const float C[3] = { 0.55f, 0.75f, 0.95f }; for (i = 0; i < 3; i++) D->clear[i] = (float)ksim_mission(S, "clear", i, C[i]); } D->far = ksim_mission(S, "far", 0, 800); if (D->far == 0) D->far = 800;
  if (P->far) { double lo[3] = { 1e9, 1e9, 1e9 }, hi[3] = { -1e9, -1e9, -1e9 }, q; for (i = 0; i < S->nobjs; i++) for (j = 0; j < 3; j++) { lo[j] = fmin(lo[j], S->objs[i].pos[j]); hi[j] = fmax(hi[j], S->objs[i].pos[j]); } q = sqrt((hi[0]-lo[0])*(hi[0]-lo[0]) + (hi[1]-lo[1])*(hi[1]-lo[1]) + (hi[2]-lo[2])*(hi[2]-lo[2])) * 1.2; if (q > D->far) D->far = q; }
  return 1;
}
/* ---- matrices, column-major ---- */
static void mul4(const double *a, const double *b, double *o) { int c, r, k; for (c = 0; c < 4; c++) for (r = 0; r < 4; r++) { double s = 0; for (k = 0; k < 4; k++) s += a[k*4+r] * b[c*4+k]; o[c*4+r] = s; } }
static void look(const double *e, const double *t, double *o) { double z[3], x[3], y[3], l; int i; for (i = 0; i < 3; i++) z[i] = e[i] - t[i]; l = sqrt(z[0]*z[0] + z[1]*z[1] + z[2]*z[2]); for (i = 0; i < 3; i++) z[i] /= l; x[0] = z[2]; x[1] = 0; x[2] = -z[0]; l = sqrt(x[0]*x[0] + x[2]*x[2]); for (i = 0; i < 3; i++) x[i] /= l; y[0] = z[1]*x[2] - z[2]*x[1]; y[1] = z[2]*x[0] - z[0]*x[2]; y[2] = z[0]*x[1] - z[1]*x[0];
  for (i = 0; i < 3; i++) { o[i*4] = x[i]; o[i*4+1] = y[i]; o[i*4+2] = z[i]; o[i*4+3] = 0; } o[12] = -(x[0]*e[0] + x[1]*e[1] + x[2]*e[2]); o[13] = -(y[0]*e[0] + y[1]*e[1] + y[2]*e[2]); o[14] = -(z[0]*e[0] + z[1]*e[1] + z[2]*e[2]); o[15] = 1; }
static void mat3(const double *a, const double *b, double *o) { int i, j; double t[9]; for (i = 0; i < 3; i++) for (j = 0; j < 3; j++) t[i*3+j] = a[i*3]*b[j] + a[i*3+1]*b[3+j] + a[i*3+2]*b[6+j]; memcpy(o, t, sizeof t); }
static void setModel(KDraw *D, const double *R, const double *t, double s) { float m[16]; int i, j; for (i = 0; i < 3; i++) { for (j = 0; j < 3; j++) m[i*4+j] = (float)(R[j*3+i] * s); m[i*4+3] = 0; m[12+i] = (float)t[i]; } m[15] = 1; D->gl.UniformMatrix4fv(D->model, 1, GL_FALSE, m); }
static void verts(KDraw *D, size_t o) { D->gl.VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 32, (const void *)o); D->gl.VertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 32, (const void *)(o + 12)); D->gl.VertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 32, (const void *)(o + 24)); }
static void bind(KDraw *D, GLuint v, GLuint i) { D->gl.BindBuffer(GL_ARRAY_BUFFER, v); D->gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER, i); }
static void drawModel(KDraw *D, const Model *m, const double *R, const double *t, double s) { int i; setModel(D, R, t, s); verts(D, m->voff); for (i = 0; i < m->nsub; i++) { D->gl.Uniform1f(D->use, m->sub[i].tex ? 1.f : 0.f); D->gl.Uniform3f(D->tint, 1, 0, 1); if (m->sub[i].tex) D->gl.BindTexture(GL_TEXTURE_2D, m->sub[i].tex); D->gl.DrawElements(GL_TRIANGLES, m->sub[i].n, GL_UNSIGNED_SHORT, (const void *)m->sub[i].off); } }
static const Model *objModel(const KDraw *D, const KObj *o, double alpha, int fast) { int k = (int)(o->info - D->S->infos), m = D->kindModel[k]; if (o->info->nframes) m = D->kindFrames[k][(int)fmod(floor(o->aph + alpha * o->info->animSpeed * fast), o->info->nframes)]; return m < 0 ? NULL : &D->obj.m[m]; }

void kdraw_frame(KDraw *D, KPlay *P, int w, int h, double alpha) {
  static const double I[9] = { 1,0,0, 0,1,0, 0,0,1 }, Z[3] = { 0, 0, 0 }; KSim *S = P->S; GLT *g = &D->gl; double C[6], R = S->diam / 2, pos[3], yaw, fx, fz, full[3], tgt[3], rb[3], lb, d0[3], len0, hz, e0, e, eye[3], a, fy, tn, nr, nf, pj[16] = { 0 }, lk[16], vp[16], t; float f16[16]; int i, k;
  g->Viewport(0, 0, w, h); g->ClearColor(D->clear[0], D->clear[1], D->clear[2], 1); g->Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); g->Enable(GL_DEPTH_TEST); g->DepthFunc(GL_LESS); g->DepthMask(GL_TRUE); g->Enable(GL_BLEND); g->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); g->Enable(GL_CULL_FACE); g->CullFace(GL_BACK); g->FrontFace(GL_CCW);
  for (i = 0; i < 3; i++) pos[i] = P->prevPos[i] + (S->pos[i] - P->prevPos[i]) * alpha; yaw = P->prevYaw + (S->yaw - P->prevYaw) * alpha; fx = sin(yaw); fz = cos(yaw);
  { double *c = &C[0], *q = &P->cam.back, *r = &P->camPrev.back; for (i = 0; i < 6; i++) c[i] = r[i] + (q[i] - r[i]) * alpha; }   /* back, up, ahead, lookUp, far, hop */
  full[0] = pos[0] - fx * C[0]; full[1] = pos[1] + C[1]; full[2] = pos[2] - fz * C[0]; a = C[2] * (1 - fmin(1, C[5])); tgt[0] = pos[0] + fx * a; tgt[1] = pos[1] + C[3]; tgt[2] = pos[2] + fz * a;   /* the camera: A102, A112, A220 */
  for (i = 0; i < 3; i++) { rb[i] = full[i] - pos[i]; d0[i] = full[i] - tgt[i]; } lb = sqrt(rb[0]*rb[0] + rb[1]*rb[1] + rb[2]*rb[2]); if (lb == 0) lb = 1; len0 = sqrt(d0[0]*d0[0] + d0[1]*d0[1] + d0[2]*d0[2]); if (len0 == 0) len0 = 1; hz = sqrt(d0[0]*d0[0] + d0[2]*d0[2]); if (hz == 0) hz = 1; e = e0 = atan2(d0[1], hz);
  for (i = 0; i < 3; i++) rb[i] /= lb; if (ksim_ray(S, pos, rb, lb, 1, &t)) { double sw = fmin(10 + 75 * fmin(1, fmax(0, 1 - t / lb)), 85 - e0 * 180 / PI); e = e0 + fmax(0, sw) * PI / 180; } if (C[5] > 0.001) e = fmax(e, e + (82 * PI / 180 - e) * C[5]);
  eye[0] = tgt[0] + d0[0] / hz * cos(e) * len0; eye[1] = fmax(pos[1] - R + 0.1, tgt[1] + sin(e) * len0); eye[2] = tgt[2] + d0[2] / hz * cos(e) * len0;
  tn = tan(24 * PI / 180); fy = 2 * atan(tn * h / w); if (P->wide) fy = fmax(fy, 2 * atan(tn / 1.5)); nr = fmax(R * 0.03, 0.05); nf = 1 / (nr - D->far); pj[5] = 1 / tan(fy / 2); pj[0] = -pj[5] / ((double)w / h); pj[10] = (D->far + nr) * nf; pj[11] = -1; pj[14] = 2 * D->far * nr * nf; look(eye, tgt, lk); mul4(pj, lk, vp); for (i = 0; i < 16; i++) f16[i] = (float)vp[i];
  g->UseProgram(D->prog); g->Uniform1f(D->alpha, 1); g->Uniform1f(D->flat, 0); g->Uniform3f(D->light, 0.5f, 1, 1); g->UniformMatrix4fv(D->vp, 1, GL_FALSE, f16); g->Uniform1i(D->tex, 0); g->ActiveTexture(GL_TEXTURE0); for (i = 0; i < 3; i++) g->EnableVertexAttribArray((GLuint)i);
  bind(D, D->map.vbo, D->map.ibo); for (i = 0; i < D->map.n; i++) drawModel(D, &D->map.m[i], I, Z, 1);
  bind(D, D->obj.vbo, D->obj.ibo);
  for (i = 0; i < S->nobjs; i++) { const KObj *o = &S->objs[i]; const Model *m; double p[3], sc = 1; if ((o->state != KO_MAP && o->state != KO_FLY) || o->stopped || !(m = objModel(D, o, alpha, 1))) continue;
    if (o->born) { double q = (S->frame + alpha - o->born - fmin(hypot(o->pos[0] - pos[0], o->pos[2] - pos[2]) / 40, 24)) / 10; if (q <= 0) continue; if (q < 1) { double c = 1.70158, x = q - 1; sc = 1 + (c + 1) * x * x * x + c * x * x; } }
    for (k = 0; k < 3; k++) p[k] = o->hasPpos ? o->ppos[k] + (o->pos[k] - o->ppos[k]) * alpha : o->pos[k]; drawModel(D, m, o->rot, p, sc); }
  if (S->nripples && D->ripTex) { bind(D, D->ripV, D->ripI); verts(D, 0); g->BindTexture(GL_TEXTURE_2D, D->ripTex); g->Uniform1f(D->use, 1); g->Uniform1f(D->flat, 1); g->Disable(GL_CULL_FACE); g->DepthFunc(GL_ALWAYS); g->DepthMask(GL_FALSE);
    for (i = 0; i < S->nripples; i++) { g->Uniform1f(D->alpha, (float)S->ripples[i].alpha); setModel(D, I, S->ripples[i].pos, S->ripples[i].scale); g->DrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, (const void *)0); }
    g->DepthMask(GL_TRUE); g->DepthFunc(GL_LESS); g->Uniform1f(D->alpha, 1); g->Uniform1f(D->flat, 0); g->Enable(GL_CULL_FACE); bind(D, D->obj.vbo, D->obj.ibo); }
  P->pulse *= 0.86;
  for (i = 0; i < S->nattached; i++) { const KObj *o = S->attached[i]; const Model *m = objModel(D, o, alpha, 3); double wr[9], p[3]; if (!m) continue; mat3(S->R, o->lrot, wr); for (k = 0; k < 3; k++) p[k] = pos[k] + (S->R[k*3] * o->lpos[0] + S->R[k*3+1] * o->lpos[1] + S->R[k*3+2] * o->lpos[2]); drawModel(D, m, wr, p, 1); }
  if (S->diam < 100 && lb > R * 3.5) {   /* the prince */
    static const char *NM[4] = { "GiOujiM0", "GiOujiM1", "GiOujiM0", "GiOujiM2" }; int no = modelNo(&D->ouji, NM[S->flipT > 0 ? 0 : P->walk % 4]); KTab tp; double off, q0[3], q1[3], c = cos(yaw), s = sin(yaw), Ry[9] = { 0 }, Ml[9] = { 0 }, pp[3], lean = S->dash ? 0.28 : S->speed > 0.05 ? fmin(0.1, S->speed * 0.03) : 0; ksim_table(S, &tp); off = tp.oujiZ;
    q0[0] = pos[0]; q0[1] = pos[1] - R * 0.5; q0[2] = pos[2]; q1[0] = -fx; q1[1] = 0; q1[2] = -fz; if (ksim_ray(S, q0, q1, off + 1.5, 0, &t)) off = fmax(R * 0.6, t - 1.5); pp[0] = pos[0] - fx * off; pp[1] = pos[1] - R; pp[2] = pos[2] - fz * off;
    if (S->flipT > 0) { double u = fmax(0, fmin(1, 1 - (S->flipT - alpha) / S->flipN)); pp[0] = pos[0] + sin(S->flipYaw0) * tp.oujiZ * (2 * u - 1); pp[2] = pos[2] + cos(S->flipYaw0) * tp.oujiZ * (2 * u - 1); pp[1] += sin(PI * u) * 2 * S->diam; }
    Ry[0] = -c; Ry[2] = -s; Ry[4] = 1; Ry[6] = s; Ry[8] = -c; Ml[0] = 1; Ml[4] = Ml[8] = cos(lean); Ml[5] = -sin(lean); Ml[7] = sin(lean); mat3(Ry, Ml, Ry); bind(D, D->ouji.vbo, D->ouji.ibo); if (no >= 0) drawModel(D, &D->ouji.m[no], Ry, pp, 1); }
  { double R0 = S->startDiam / 2; bind(D, D->ballV, D->ballI); verts(D, 0); setModel(D, S->R, pos, (R0 + (R - R0) * 0.38) * (1 + 0.05 * P->pulse)); g->Uniform1f(D->use, 1); g->Uniform1f(D->flat, P->ballFlat ? 1.f : 0.f); g->BindTexture(GL_TEXTURE_2D, D->ball.tex); g->DrawElements(GL_TRIANGLES, D->ball.n, GL_UNSIGNED_SHORT, (const void *)0); g->Uniform1f(D->flat, 0); }
}
unsigned kdraw_texture(KDraw *D, KFiles *f, const char *name) { return texLoad(D, f, name); }
void kdraw_2d(KDraw *D, double w, double h) {
  static const double I[9] = { 1,0,0, 0,1,0, 0,0,1 }, Z[3] = { 0, 0, 0 }; float m[16] = { 0 }; uint16_t q[90]; int i; GLT *g = &D->gl; m[0] = (float)(2 / w); m[5] = (float)(-2 / h); m[10] = 1; m[12] = -1; m[13] = 1; m[15] = 1;
  if (!D->uiV) { for (i = 0; i < 30; i++) { q[i*3] = 0; q[i*3+1] = (uint16_t)(i + 1); q[i*3+2] = (uint16_t)(i + 2); } g->GenBuffers(1, &D->uiV); D->uiI = buffer(D, GL_ELEMENT_ARRAY_BUFFER, q, sizeof q); }
  g->UseProgram(D->prog); g->Disable(GL_DEPTH_TEST); g->Disable(GL_CULL_FACE); g->Enable(GL_BLEND); g->UniformMatrix4fv(D->vp, 1, GL_FALSE, m); setModel(D, I, Z, 1); g->Uniform1f(D->flat, 1); bind(D, D->uiV, D->uiI);
}
static void fan(KDraw *D, const float *v, int n, double alpha) { bind(D, D->uiV, D->uiI); D->gl.BufferData(GL_ARRAY_BUFFER, (GLsizeiptr)n * 32, v, GL_DYNAMIC_DRAW); verts(D, 0); D->gl.Uniform1f(D->alpha, (float)alpha); D->gl.DrawElements(GL_TRIANGLES, (n - 2) * 3, GL_UNSIGNED_SHORT, (const void *)0); }
void kdraw_quad(KDraw *D, unsigned tex, const double *s, const double *d, double alpha) { float v[32] = { 0 }; int i; if (!tex) return; for (i = 0; i < 4; i++) { int r = i == 1 || i == 2, b = i > 1; v[i*8] = (float)(d[0] + r * d[2]); v[i*8+1] = (float)(d[1] + b * d[3]); v[i*8+5] = 1; v[i*8+6] = (float)(s[0] + r * s[2]); v[i*8+7] = (float)(s[1] + b * s[3]); } D->gl.Uniform1f(D->use, 1); D->gl.BindTexture(GL_TEXTURE_2D, tex); fan(D, v, 4, alpha); }
void kdraw_quad_turn(KDraw *D, unsigned tex, const double *s, double x, double y, double w, double h, double px, double py, double ang) { float v[32] = { 0 }; int i; double c = cos(ang), n = sin(ang); if (!tex) return; for (i = 0; i < 4; i++) { int r = i == 1 || i == 2, b = i > 1; double dx = r * w - px, dy = b * h - py; v[i*8] = (float)(x + dx * c - dy * n); v[i*8+1] = (float)(y + dx * n + dy * c); v[i*8+5] = 1; v[i*8+6] = (float)(s[0] + r * s[2]); v[i*8+7] = (float)(s[1] + b * s[3]); } D->gl.Uniform1f(D->use, 1); D->gl.BindTexture(GL_TEXTURE_2D, tex); fan(D, v, 4, 1); }
void kdraw_quad_gray(KDraw *D, unsigned tex, const double *s, const double *d, double b) { float v[32] = { 0 }; int i; if (!tex) return; for (i = 0; i < 4; i++) { int r = i == 1 || i == 2, q = i > 1; v[i*8] = (float)(d[0] + r * d[2]); v[i*8+1] = (float)(d[1] + q * d[3]); v[i*8+5] = 1; v[i*8+6] = (float)(s[0] + r * s[2]); v[i*8+7] = (float)(s[1] + q * s[3]); } D->gl.Uniform1f(D->use, 3); D->gl.Uniform3f(D->tint, (float)b, (float)b, (float)b); D->gl.BindTexture(GL_TEXTURE_2D, tex); fan(D, v, 4, 1); }
void kdraw_place(KDraw *D, double x, double y, double s) { static const double I[9] = { 1,0,0, 0,1,0, 0,0,1 }; double t[3]; t[0] = x; t[1] = y; t[2] = 0; setModel(D, I, t, s); }
void kdraw_clip(KDraw *D, int x, int y, int w, int h) { if (w > 0) { D->gl.Enable(GL_SCISSOR_TEST); D->gl.Scissor(x, y, w, h); } else D->gl.Disable(GL_SCISSOR_TEST); }
void kdraw_clear(KDraw *D, int w, int h, double r, double g, double b) { D->gl.Viewport(0, 0, w, h); D->gl.ClearColor((float)r, (float)g, (float)b, 1); D->gl.Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); D->gl.BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); D->gl.ActiveTexture(GL_TEXTURE0); D->gl.UseProgram(D->prog); D->gl.Uniform1i(D->tex, 0); { int i; for (i = 0; i < 3; i++) D->gl.EnableVertexAttribArray((GLuint)i); } }
unsigned kdraw_texture_mem(KDraw *D, const unsigned char *png, size_t len) { return texMake(D, (unsigned char *)png, len); }
unsigned kdraw_mask(KDraw *D, int w, int h) { GLuint t; unsigned char *z = calloc((size_t)w, (size_t)h); D->gl.GenTextures(1, &t); D->gl.BindTexture(GL_TEXTURE_2D, t); D->gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1); D->gl.TexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, w, h, 0, GL_ALPHA, GL_UNSIGNED_BYTE, z); D->gl.PixelStorei(GL_UNPACK_ALIGNMENT, 4); free(z); D->gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); D->gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); D->gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); D->gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); return t; }
void kdraw_mask_put(KDraw *D, unsigned t, int x, int y, int w, int h, const unsigned char *px) { D->gl.BindTexture(GL_TEXTURE_2D, t); D->gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1); D->gl.TexSubImage2D(GL_TEXTURE_2D, 0, x, y, w, h, GL_ALPHA, GL_UNSIGNED_BYTE, px); D->gl.PixelStorei(GL_UNPACK_ALIGNMENT, 4); }
void kdraw_glyphs(KDraw *D, unsigned mask, const float *q, int n, const double *c) {
  static float v[256 * 32]; int i, k; if (n < 1) return; if (n > 256) n = 256; if (!D->quadI) { uint16_t *x = malloc(256 * 6 * sizeof *x); for (i = 0; i < 256; i++) { static const int O[6] = { 0, 1, 2, 0, 2, 3 }; for (k = 0; k < 6; k++) x[i*6+k] = (uint16_t)(i * 4 + O[k]); } D->quadI = buffer(D, GL_ELEMENT_ARRAY_BUFFER, x, 256 * 6 * sizeof *x); free(x); }
  for (i = 0; i < n; i++) for (k = 0; k < 4; k++) { int r = k == 1 || k == 2, b = k > 1; float *o = v + (i * 4 + k) * 8; const float *s = q + i * 8; o[0] = s[0] + (float)r * s[2]; o[1] = s[1] + (float)b * s[3]; o[2] = o[3] = o[4] = 0; o[5] = 1; o[6] = s[4] + (float)r * s[6]; o[7] = s[5] + (float)b * s[7]; }
  bind(D, D->uiV, D->quadI); D->gl.BufferData(GL_ARRAY_BUFFER, (GLsizeiptr)n * 128, v, GL_DYNAMIC_DRAW); verts(D, 0); D->gl.Uniform1f(D->use, 2); D->gl.Uniform3f(D->tint, (float)c[0], (float)c[1], (float)c[2]); D->gl.Uniform1f(D->alpha, (float)c[3]); D->gl.BindTexture(GL_TEXTURE_2D, mask); D->gl.DrawElements(GL_TRIANGLES, n * 6, GL_UNSIGNED_SHORT, (const void *)0);
}
void kdraw_shape(KDraw *D, const double *xy, int n, const double *c) { float v[32 * 8] = { 0 }; int i; if (n < 3 || n > 32) return; for (i = 0; i < n; i++) { v[i*8] = (float)xy[i*2]; v[i*8+1] = (float)xy[i*2+1]; v[i*8+5] = 1; } D->gl.Uniform1f(D->use, 0); D->gl.Uniform3f(D->tint, (float)c[0], (float)c[1], (float)c[2]); fan(D, v, n, c[3]); }
void kdraw_close(KDraw *D) { if (!D) return; if (D->prog) { groupFree(D, &D->map); groupFree(D, &D->obj); groupFree(D, &D->core); groupFree(D, &D->ouji); } kindsFree(D); free(D); }
