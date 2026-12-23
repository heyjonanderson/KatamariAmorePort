#include "ktext.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "third_party/stb_truetype.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
#define ATLAS 1024
#define SLOTS 4096
typedef struct { unsigned key; short x, y, w, h, ox, oy; } Glyph;
struct KText { KDraw *D; stbtt_fontinfo f[3]; unsigned char *buf[3]; int nf; unsigned tex; int ax, ay, ah, count; Glyph g[SLOTS]; double scale; };
static int next(const char **p) { const unsigned char *s = (const unsigned char *)*p; int c = *s, n = c < 0x80 ? 0 : (c & 0xe0) == 0xc0 ? 1 : (c & 0xf0) == 0xe0 ? 2 : (c & 0xf8) == 0xf0 ? 3 : -1, i; if (!c) return 0; if (n < 0) { *p += 1; return 0xfffd; } if (n) c &= 0x3f >> n; for (i = 1; i <= n; i++) { if ((s[i] & 0xc0) != 0x80) { *p += i; return 0xfffd; } c = c << 6 | (s[i] & 0x3f); } *p += n + 1; return c; }
KText *ktext_open(KDraw *D, const char *dir) {
  static const char *N[3] = { "MPLUSRounded1c-Bold.ttf", "NotoSansJP-Bold.ttf", "NotoSansKR-Bold.ttf" }; KText *T = calloc(1, sizeof *T); int i; if (!T) return NULL; T->D = D; T->scale = 1;
  for (i = 0; i < 3; i++) { char p[600]; FILE *f; long n; snprintf(p, sizeof p, "%s%s", dir, N[i]); f = fopen(p, "rb"); if (f && !fseek(f, 0, SEEK_END) && (n = ftell(f)) > 0) { rewind(f); T->buf[T->nf] = malloc((size_t)n); if (T->buf[T->nf] && fread(T->buf[T->nf], 1, (size_t)n, f) == (size_t)n && stbtt_InitFont(&T->f[T->nf], T->buf[T->nf], stbtt_GetFontOffsetForIndex(T->buf[T->nf], 0))) T->nf++; else { free(T->buf[T->nf]); T->buf[T->nf] = NULL; } } if (f) fclose(f); if (!i && !T->nf) { free(T); return NULL; } }
  T->tex = kdraw_mask(D, ATLAS, ATLAS); return T;
}
void ktext_close(KText *T) { int i; if (!T) return; for (i = 0; i < 3; i++) free(T->buf[i]); free(T); }
void ktext_scale(KText *T, double s) { T->scale = s; }
int ktext_length(const char *s) { int n = 0; while (next(&s)) n++; return n; }
static int fontOf(const KText *T, int c, int *g) { int i; for (i = 0; i < T->nf; i++) if ((*g = stbtt_FindGlyphIndex(&T->f[i], c))) return i; *g = 0; return 0; }
static double advance(const KText *T, int c, double size) { int g, a, i = fontOf(T, c, &g); stbtt_GetGlyphHMetrics(&T->f[i], g, &a, NULL); return a * stbtt_ScaleForMappingEmToPixels(&T->f[i], (float)size); }
static const Glyph *glyph(KText *T, int c, int px) {   /* NULL: the texture was full and has been emptied, so everything drawn so far must go out first */
  unsigned key = (unsigned)c | (unsigned)px << 21, h = key * 2654435761u >> 20; Glyph *q; int g, i, x0, y0, x1, y1, w, hh; float sc; unsigned char *b;
  while (T->g[h].key && T->g[h].key != key) h = (h + 1) % SLOTS; q = &T->g[h]; if (q->key) return q; i = fontOf(T, c, &g); sc = stbtt_ScaleForMappingEmToPixels(&T->f[i], (float)px); stbtt_GetGlyphBitmapBox(&T->f[i], g, sc, sc, &x0, &y0, &x1, &y1); w = x1 - x0; hh = y1 - y0;
  if (T->ax + w + 1 > ATLAS) { T->ax = 0; T->ay += T->ah + 1; T->ah = 0; } if (T->ay + hh + 1 > ATLAS || T->count > SLOTS * 3 / 4) { memset(T->g, 0, sizeof T->g); T->ax = T->ay = T->ah = T->count = 0; return NULL; }
  q->key = key; q->x = (short)T->ax; q->y = (short)T->ay; q->w = (short)w; q->h = (short)hh; q->ox = (short)x0; q->oy = (short)y0; T->count++;
  if (w > 0 && hh > 0 && (b = calloc((size_t)(w + 1), (size_t)(hh + 1)))) { stbtt_MakeGlyphBitmap(&T->f[i], b, w, hh, w + 1, sc, sc, g); kdraw_mask_put(T->D, T->tex, T->ax, T->ay, w + 1 < ATLAS - T->ax ? w + 1 : w, hh + 1 < ATLAS - T->ay ? hh + 1 : hh, b); free(b); } T->ax += w + 1; if (hh > T->ah) T->ah = hh; return q;
}
static int wide(int c) { return (c >= 0x2e80 && c < 0xa000) || (c >= 0xac00 && c < 0xd7a4) || (c >= 0xff00 && c < 0xffe0); }
static int noStart(int c) { return c == 0x3001 || c == 0x3002 || c == 0x300d || c == 0x300f || c == 0x30fc || c == 0x2026 || c == 0xff01 || c == 0xff1f || c == 0xff09 || c == 0x3063 || c == 0x30c3 || (c >= 0x3083 && c <= 0x3087) || (c >= 0x30e3 && c <= 0x30e7); }   /* these do not begin a line */
/* the end of the line that starts at s, and where the next one starts. Breaks at spaces, and between Japanese characters */
static const char *lineEnd(const KText *T, const char *s, double width, double size, double space, const char **after, double *w) {
  const char *p = s, *best = NULL, *bestNext = NULL; double x = 0, bw = 0; int c, prev = 0;
  for (;;) { const char *at = p; c = next(&p); if (!c || c == '\n') { *after = c ? p : NULL; *w = x; return at; }
    if (c == ' ') { best = at; bestNext = p; bw = x; } else if (at != s && (wide(c) || wide(prev)) && !noStart(c) && prev != 0x300c && prev != ' ') { best = at; bestNext = at; bw = x; }
    x += advance(T, c, size) + space; if (width > 0 && x > width + 0.01 && c != ' ' && best) { *after = bestNext; *w = bw; return best; } prev = c; }
}
double ktext_width(KText *T, const char *s, double size) { double m = 0, w; while (s) { lineEnd(T, s, 0, size, 0, &s, &w); if (w > m) m = w; } return m; }
int ktext_lines(KText *T, const char *s, double width, double size) { int n = 0; double w; while (s) { lineEnd(T, s, width, size, 0, &s, &w); n++; } return n; }
static void run(KText *T, const char *s, const char *e, double x, double y, const KStyle *st, const double *rgba, int show) {   /* y: baseline. Glyphs sit on whole pixels */
  float q[256 * 8]; int n = 0, px = (int)floor(st->size * T->scale + 0.5), c, k = 0; double u = 1 / T->scale; if (px < 4) px = 4; if (px > 400) px = 400;
  while (s < e && (show < 0 || k < show)) { const Glyph *g; c = next(&s); k++; g = glyph(T, c, px); if (!g) { kdraw_glyphs(T->D, T->tex, q, n, rgba); n = 0; g = glyph(T, c, px); }
    if (g && g->w) { float *o = q + n * 8; o[0] = (float)((floor(x * T->scale + 0.5) + g->ox) * u); o[1] = (float)((floor(y * T->scale + 0.5) + g->oy) * u); o[2] = (float)(g->w * u); o[3] = (float)(g->h * u); o[4] = (float)g->x / ATLAS; o[5] = (float)g->y / ATLAS; o[6] = (float)g->w / ATLAS; o[7] = (float)g->h / ATLAS; if (++n == 256) { kdraw_glyphs(T->D, T->tex, q, n, rgba); n = 0; } }
    x += advance(T, c, st->size) + st->space; }
  kdraw_glyphs(T->D, T->tex, q, n, rgba);
}
double ktext_draw(KText *T, const char *s, double x, double y, double width, const KStyle *st, int show) {
  double lead = st->lead > 0 ? st->lead : st->size * 1.25, y0 = y; int a, d, g, left = show; stbtt_GetFontVMetrics(&T->f[0], &a, &d, &g);
  while (s) { const char *e, *nx; double w, x1, base; int i; e = lineEnd(T, s, width, st->size, st->space, &nx, &w); x1 = st->align == 1 ? x + (width - w) / 2 : st->align == 2 ? x + width - w : x; base = y + lead / 2 + st->size * 0.36;   /* the middle of the capitals on the middle of the line */
    if (st->shadow[3] > 0) run(T, s, e, x1 + st->sx, base + st->sy, st, st->shadow, left);
    if (st->edge > 0) for (i = 0; i < 16; i++) run(T, s, e, x1 + cos(i * 0.3926990817) * st->edge, base + sin(i * 0.3926990817) * st->edge, st, st->edgeRgba, left);
    run(T, s, e, x1, base, st, st->rgba, left); if (left >= 0) { const char *p = s; while (p < nx || (!nx && p < e)) { if (!next(&p)) break; left--; } if (left < 0) left = 0; } y += lead; s = nx; }
  return y - y0;
}
KStyle ktext_style(double size, double r, double g, double b, int align) { KStyle s; memset(&s, 0, sizeof s); s.size = size; s.rgba[0] = r; s.rgba[1] = g; s.rgba[2] = b; s.rgba[3] = 1; s.align = align; s.shadow[2] = 0.15; s.shadow[3] = 0.55; s.sy = 1; return s; }
