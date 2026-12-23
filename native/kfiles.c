#include "kfiles.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <limits.h>

struct Ent { char *name; uint32_t off, size; };
struct KFiles { char *dir; FILE *f; struct Ent *e; size_t n; uint64_t base; };
static uint32_t u32le(const unsigned char *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static int byName(const void *a, const void *b) { return strcmp(((const struct Ent *)a)->name, ((const struct Ent *)b)->name); }
KFiles *kfiles_open(const char *path) {
  KFiles *k = calloc(1, sizeof *k); unsigned char h[12], *ix = NULL; FILE *f = fopen(path, "rb"); size_t i, p = 0, il; if (!k) { if (f) fclose(f); return NULL; }
  if (!f || fread(h, 1, 12, f) != 12) { size_t l = strlen(path); char *q; if (f) fclose(f); q = malloc(l + 32); if (!q) { free(k); return NULL; } memcpy(q, path, l); strcpy(q + l, "/data/S001/play.json"); f = fopen(q, "rb"); if (!f) { free(q); free(k); return NULL; } fclose(f); q[l] = 0; k->dir = q; return k; }
  if (memcmp(h, "KPK1", 4)) { fclose(f); free(k); return NULL; } k->f = f; k->n = u32le(h + 4); il = u32le(h + 8); k->base = 12 + (uint64_t)il;
  if (k->n > il / 10 || !(ix = malloc(il + 1)) || fread(ix, 1, il, f) != il || !(k->e = calloc(k->n + 1, sizeof *k->e))) goto bad;
  for (i = 0; i < k->n; i++) { size_t nl; if (il - p < 2) goto bad; nl = ix[p] | (size_t)ix[p+1] << 8; p += 2; if (il - p < nl + 8) goto bad; if (!(k->e[i].name = malloc(nl + 1))) goto bad; memcpy(k->e[i].name, ix + p, nl); k->e[i].name[nl] = 0; k->e[i].off = u32le(ix + p + nl); k->e[i].size = u32le(ix + p + nl + 4); p += nl + 8; }
  free(ix); qsort(k->e, k->n, sizeof *k->e, byName); return k;
bad: free(ix); kfiles_close(k); return NULL;
}
unsigned char *kfiles_read(KFiles *k, const char *name, size_t *len) {
  FILE *f = k->f; unsigned char *b; size_t n; if (len) *len = 0;
  if (k->dir) { char *q; long s; if (strstr(name, "..")) return NULL; q = malloc(strlen(k->dir) + strlen(name) + 2); if (!q) return NULL; sprintf(q, "%s/%s", k->dir, name); f = fopen(q, "rb"); free(q); if (!f) return NULL; if (fseek(f, 0, SEEK_END) || (s = ftell(f)) < 0) { fclose(f); return NULL; } rewind(f); n = (size_t)s; }
  else { struct Ent key, *e; uint64_t at; key.name = (char *)name; e = bsearch(&key, k->e, k->n, sizeof *k->e, byName); if (!e) return NULL; at = k->base + e->off; n = e->size; if (at > LONG_MAX || fseek(f, (long)at, SEEK_SET)) return NULL; }
  b = malloc(n + 1); if (b && fread(b, 1, n, f) != n) { free(b); b = NULL; } if (b) { b[n] = 0; if (len) *len = n; } if (k->dir) fclose(f); return b;
}
void kfiles_close(KFiles *k) { size_t i; if (!k) return; if (k->f) fclose(k->f); if (k->e) for (i = 0; i < k->n; i++) free(k->e[i].name); free(k->e); free(k->dir); free(k); }

/* ---- deflate ---- */
typedef struct { const unsigned char *p, *e; uint32_t b; int n, bad; } Bits;
static unsigned bits(Bits *s, int n) { unsigned v; while (s->n < n) { if (s->p < s->e) s->b |= (uint32_t)*s->p++ << s->n; else if (s->n + 8 > 24 + n) s->bad = 1; else s->bad |= s->p++ > s->e + 4; s->n += 8; } v = s->b & ((1u << n) - 1); s->b >>= n; s->n -= n; return v; }
typedef struct { uint16_t cnt[16], sym[288]; } Huff;
static int build(Huff *h, const unsigned char *l, int n) { int i, left = 1; uint16_t o[16]; memset(h->cnt, 0, sizeof h->cnt); for (i = 0; i < n; i++) h->cnt[l[i]]++; h->cnt[0] = 0; for (i = 1; i < 16; i++) { left = left * 2 - h->cnt[i]; if (left < 0) return 0; } o[1] = 0; for (i = 1; i < 15; i++) o[i+1] = (uint16_t)(o[i] + h->cnt[i]); for (i = 0; i < n; i++) if (l[i]) h->sym[o[l[i]]++] = (uint16_t)i; return 1; }
static int sym(Bits *s, const Huff *h) { int c = 0, f = 0, i = 0, l; for (l = 1; l < 16; l++) { c |= (int)bits(s, 1); if (c - h->cnt[l] < f) return h->sym[i + c - f]; i += h->cnt[l]; f = (f + h->cnt[l]) << 1; c <<= 1; if (s->bad) break; } s->bad = 1; return -1; }
int kinflate(const unsigned char *src, size_t n, unsigned char *dst, size_t cap, size_t *out) {
  static const uint16_t LB[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 }, DB[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 };
  static const unsigned char LX[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 }, DX[30] = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 }, ORD[19] = { 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15 };
  Bits s; size_t o = 0; int last, i; s.p = src; s.e = src + n; s.b = 0; s.n = 0; s.bad = 0;
  do { int type; last = (int)bits(&s, 1); type = (int)bits(&s, 2); if (s.bad) return 0;
    if (type == 0) { unsigned l; s.p -= s.n / 8; s.n = 0; s.b = 0; if (s.p > s.e || s.e - s.p < 4) return 0; l = s.p[0] | (unsigned)s.p[1] << 8; if ((l ^ 0xffff) != (s.p[2] | (unsigned)s.p[3] << 8)) return 0; s.p += 4; if ((size_t)(s.e - s.p) < l || cap - o < l) return 0; memcpy(dst + o, s.p, l); o += l; s.p += l; }
    else if (type < 3) { Huff L, D; unsigned char q[320]; memset(q, 0, sizeof q);
      if (type == 1) { for (i = 0; i < 288; i++) q[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8; build(&L, q, 288); for (i = 0; i < 30; i++) q[i] = 5; build(&D, q, 30); }
      else { int nl = (int)bits(&s, 5) + 257, nd = (int)bits(&s, 5) + 1, nc = (int)bits(&s, 4) + 4; if (nl > 286 || nd > 30) return 0; for (i = 0; i < nc; i++) q[ORD[i]] = (unsigned char)bits(&s, 3); if (!build(&L, q, 19)) return 0; memset(q, 0, sizeof q);
        for (i = 0; i < nl + nd;) { int c = sym(&s, &L), r, v = 0; if (c < 0) return 0; if (c < 16) { q[i++] = (unsigned char)c; continue; } if (c == 16) { if (!i) return 0; v = q[i-1]; r = 3 + (int)bits(&s, 2); } else r = c == 17 ? 3 + (int)bits(&s, 3) : 11 + (int)bits(&s, 7); if (i + r > nl + nd) return 0; while (r--) q[i++] = (unsigned char)v; }
        if (!build(&D, q + nl, nd) || !build(&L, q, nl)) return 0; }
      for (;;) { int c = sym(&s, &L); if (c < 0) return 0; if (c < 256) { if (o == cap) return 0; dst[o++] = (unsigned char)c; continue; } if (c == 256) break; c -= 257; if (c > 28) return 0;
        { size_t l = LB[c] + bits(&s, LX[c]), d; c = sym(&s, &D); if (c < 0 || c > 29) return 0; d = DB[c] + (size_t)bits(&s, DX[c]); if (s.bad || d > o || cap - o < l) return 0; while (l--) { dst[o] = dst[o - d]; o++; } } } }
    else return 0;
  } while (!last && !s.bad); if (out) *out = o; return !s.bad;
}

/* ---- PNG ---- */
static uint32_t be(const unsigned char *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
unsigned char *kpng_decode(const unsigned char *p, size_t len, int *pw, int *ph) {
  static const int CH[7] = { 1, 0, 3, 1, 2, 0, 4 }; const unsigned char *pal = NULL, *trn = NULL, *e = p + len; unsigned char *z = NULL, *raw = NULL, *out = NULL; size_t zn = 0, got, st; uint32_t w = 0, h = 0, npal = 0, ntrn = 0, x, y; int type = -1, ch;
  if (len < 33 || memcmp(p, "\211PNG\r\n\032\n", 8) || !(z = malloc(len))) return NULL; p += 8;
  while (e - p >= 12) { uint32_t l = be(p); const unsigned char *d = p + 8; if (l > (size_t)(e - d) - 4) break;
    if (!memcmp(p + 4, "IHDR", 4) && l == 13) { w = be(d); h = be(d + 4); type = d[9]; if (d[8] != 8 || d[12] || type > 6) goto done; } else if (!memcmp(p + 4, "PLTE", 4)) { pal = d; npal = l / 3; } else if (!memcmp(p + 4, "tRNS", 4)) { trn = d; ntrn = l; } else if (!memcmp(p + 4, "IDAT", 4)) { memcpy(z + zn, d, l); zn += l; } else if (!memcmp(p + 4, "IEND", 4)) break;
    p = d + l + 4; }
  if (type < 0 || !w || !h || w > 8192 || h > 8192 || !(ch = CH[type]) || (type == 3 && !pal) || zn < 6) goto done; st = (size_t)w * (size_t)ch; raw = malloc((st + 1) * h); if (!raw || !kinflate(z + 2, zn - 2, raw, (st + 1) * h, &got) || got != (st + 1) * h) goto done; out = malloc((size_t)w * h * 4); if (!out) goto done;
  for (y = 0; y < h; y++) { unsigned char *r = raw + y * (st + 1) + 1, *u = y ? r - (st + 1) : NULL; int f = r[-1]; size_t i;
    for (i = 0; i < st; i++) { int a = i >= (size_t)ch ? r[i - (size_t)ch] : 0, b = u ? u[i] : 0, c = u && i >= (size_t)ch ? u[i - (size_t)ch] : 0, v = 0; if (f == 1) v = a; else if (f == 2) v = b; else if (f == 3) v = (a + b) / 2; else if (f == 4) { int q = a + b - c, pa = abs(q - a), pb = abs(q - b), pc = abs(q - c); v = pa <= pb && pa <= pc ? a : pb <= pc ? b : c; } r[i] = (unsigned char)(r[i] + v); }
    for (x = 0; x < w; x++) { const unsigned char *s = r + x * (uint32_t)ch; unsigned char *o = out + ((size_t)y * w + x) * 4; if (type == 3) { unsigned k = s[0]; if (k >= npal) k = 0; o[0] = pal[k*3]; o[1] = pal[k*3+1]; o[2] = pal[k*3+2]; o[3] = k < ntrn ? trn[k] : 255; } else if (type == 0 || type == 4) { o[0] = o[1] = o[2] = s[0]; o[3] = type ? s[1] : 255; } else { o[0] = s[0]; o[1] = s[1]; o[2] = s[2]; o[3] = type == 6 ? s[3] : 255; } } }
  *pw = (int)w; *ph = (int)h;
done: free(z); free(raw); return out;
}
#ifdef __ANDROID__
#include <SDL3/SDL.h>
unsigned char *kfiles_slurp(const char *path, size_t *len) { size_t n; void *s = SDL_LoadFile(path, &n); unsigned char *b; if (!s) return NULL; if ((b = malloc(n + 1))) { memcpy(b, s, n); b[n] = 0; *len = n; } SDL_free(s); return b; }
#else
unsigned char *kfiles_slurp(const char *path, size_t *len) { FILE *f = fopen(path, "rb"); long n; unsigned char *b = NULL; if (!f) return NULL; if (!fseek(f, 0, SEEK_END) && (n = ftell(f)) > 0 && (b = malloc((size_t)n + 1))) { rewind(f); if (fread(b, 1, (size_t)n, f) == (size_t)n) { b[n] = 0; *len = (size_t)n; } else { free(b); b = NULL; } } fclose(f); return b; }
#endif
