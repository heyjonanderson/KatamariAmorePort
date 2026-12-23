#include "kimport.h"
#include "kfiles.h"
#include "kimport_js.h"
#include "quickjs.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#define fseek64 _fseeki64
#define ftell64 _ftelli64
#else
#define fseek64 fseeko
#define ftell64 ftello
#endif
#ifdef __ANDROID__
#include <SDL3/SDL.h>
static SDL_IOStream *IPAIO;   /* the file the player picked is a content:// address: SDL opens it and hands out the FILE */
static FILE *ipaOpen(const char *p) { FILE *f; if (!(IPAIO = SDL_IOFromFile(p, "rb"))) return NULL; f = SDL_GetPointerProperty(SDL_GetIOProperties(IPAIO), SDL_PROP_IOSTREAM_STDIO_FILE_POINTER, NULL); if (!f || fseek64(f, 0, SEEK_END)) { SDL_CloseIO(IPAIO); return NULL; } return f; }
static void ipaClose(FILE *f) { (void)f; SDL_CloseIO(IPAIO); }
#else
static FILE *ipaOpen(const char *p) { return fopen(p, "rb"); }
static void ipaClose(FILE *f) { fclose(f); }
#endif
typedef struct { char *name; uint32_t off, n; } Entry;
typedef struct { FILE *in, *tmp; int64_t size, at; Entry *e; int n, cap, bad; KImport *I; } Job;
static Job *job(JSContext *c) { return JS_GetContextOpaque(c); }
static void *resize(JSRuntime *r, void *o, void *p, size_t n) { (void)r; (void)o; if (!n) { free(p); return NULL; } return realloc(p, n); }   /* the engine frees with size 0 */
static JSValue bytes(JSContext *c, uint8_t *p, size_t n) { return JS_NewUint8Array(c, p, n, resize, NULL, false); }
static const uint8_t *arg(JSContext *c, JSValueConst v, size_t *n) { return JS_GetUint8Array(c, n, v); }

/* ---- deflate for the PNGs: matches from hash chains, the fixed codes. The pictures have few colours, so this is close to zlib and fast ---- */
typedef struct { uint8_t *p; size_t n, cap; uint32_t b; int k; } Out;
static void byte(Out *o, int v) { if (o->n == o->cap) { o->cap = o->cap * 2 + 1024; o->p = realloc(o->p, o->cap); } o->p[o->n++] = (uint8_t)v; }
static void bitsOut(Out *o, uint32_t v, int n) { o->b |= v << o->k; o->k += n; while (o->k >= 8) { byte(o, (int)(o->b & 255)); o->b >>= 8; o->k -= 8; } }
static uint32_t rev(uint32_t v, int n) { uint32_t r = 0; while (n--) { r = r << 1 | (v & 1); v >>= 1; } return r; }
static void symOut(Out *o, int s) { if (s < 144) bitsOut(o, rev((uint32_t)(48 + s), 8), 8); else if (s < 256) bitsOut(o, rev((uint32_t)(400 + s - 144), 9), 9); else if (s < 280) bitsOut(o, rev((uint32_t)(s - 256), 7), 7); else bitsOut(o, rev((uint32_t)(192 + s - 280), 8), 8); }
static void deflate(Out *o, const uint8_t *s, size_t n) {
  static const uint16_t LB[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 }, DB[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 }; static const uint8_t LX[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 }, DX[30] = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 };
  int32_t *head = malloc(32768 * sizeof *head), *prev = malloc(32768 * sizeof *prev); size_t i = 0, j; uint32_t a = 1, b = 0; for (j = 0; j < 32768; j++) head[j] = -1; byte(o, 0x78); byte(o, 0x9c); bitsOut(o, 1, 1); bitsOut(o, 1, 2);
#define HASH(q) (((uint32_t)s[q] << 10 ^ (uint32_t)s[(q)+1] << 5 ^ s[(q)+2] ^ (uint32_t)s[(q)+3] << 7) & 32767)
  while (i < n) { size_t best = 0, dist = 0, max = n - i < 258 ? n - i : 258; if (i + 4 <= n) { int32_t c = head[HASH(i)]; int tries = 48; while (c >= 0 && i - (size_t)c <= 32768 && tries--) { size_t l = 0; if (!best || s[(size_t)c + best] == s[i + best]) while (l < max && s[(size_t)c + l] == s[i + l]) l++; if (l > best) { best = l; dist = i - (size_t)c; if (l == max) break; } { int32_t q = prev[c & 32767]; if (q >= c) break; c = q; } } }
    if (best >= 4) { int l = 28, d = 29; while (LB[l] > best) l--; if (best == 258) l = 28; while (DB[d] > dist) d--; symOut(o, 257 + l); if (LX[l]) bitsOut(o, (uint32_t)(best - LB[l]), LX[l]); bitsOut(o, rev((uint32_t)d, 5), 5); if (DX[d]) bitsOut(o, (uint32_t)(dist - DB[d]), DX[d]); } else { best = 1; symOut(o, s[i]); }
    for (j = 0; j < best; j++, i++) if (i + 4 <= n) { uint32_t h = HASH(i); prev[i & 32767] = head[h]; head[h] = (int32_t)i; } }
  symOut(o, 256); if (o->k) bitsOut(o, 0, 8 - o->k); for (i = 0; i < n; i++) { a = (a + s[i]) % 65521; b = (b + a) % 65521; } byte(o, (int)(b >> 8)); byte(o, (int)(b & 255)); byte(o, (int)(a >> 8)); byte(o, (int)(a & 255)); free(head); free(prev);
}
static void be32(Out *o, uint32_t v) { byte(o, (int)(v >> 24)); byte(o, (int)(v >> 16 & 255)); byte(o, (int)(v >> 8 & 255)); byte(o, (int)(v & 255)); }
static void chunk(Out *o, const char *type, const uint8_t *p, size_t n) { static uint32_t T[256]; uint32_t c; size_t i, s; if (!T[1]) for (i = 0; i < 256; i++) { int k; c = (uint32_t)i; for (k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ c >> 1 : c >> 1; T[i] = c; } be32(o, (uint32_t)n); s = o->n; for (i = 0; i < 4; i++) byte(o, type[i]); for (i = 0; i < n; i++) byte(o, p[i]); for (c = ~0u, i = s; i < o->n; i++) c = T[(c ^ o->p[i]) & 255] ^ c >> 8; be32(o, ~c); }

/* ---- what the JavaScript may call ---- */
static JSValue jsRead(JSContext *c, JSValueConst t, int n, JSValueConst *v) { Job *J = job(c); double a, b; uint8_t *p; (void)t; (void)n; if (JS_ToFloat64(c, &a, v[0]) || JS_ToFloat64(c, &b, v[1])) return JS_EXCEPTION; if (a < 0 || b < a || b > (double)J->size) return JS_ThrowRangeError(c, "read outside the file"); p = malloc((size_t)(b - a) + 1); if (!p) return JS_ThrowOutOfMemory(c); if (fseek64(J->in, (int64_t)a, SEEK_SET) || fread(p, 1, (size_t)(b - a), J->in) != (size_t)(b - a)) { free(p); return JS_ThrowRangeError(c, "the file cannot be read"); } return bytes(c, p, (size_t)(b - a)); }
static JSValue jsInflate(JSContext *c, JSValueConst t, int n, JSValueConst *v) { size_t len, got = 0; const uint8_t *s = arg(c, v[0], &len); int64_t cap; uint8_t *p; (void)t; (void)n; if (!s || JS_ToInt64(c, &cap, v[1])) return JS_EXCEPTION; if (cap < 0 || cap > 1 << 30) return JS_ThrowRangeError(c, "size"); p = malloc((size_t)cap + 1); if (!p) return JS_ThrowOutOfMemory(c); if (!kinflate(s, len, p, (size_t)cap, &got)) { free(p); return JS_ThrowRangeError(c, "bad compressed data"); } return bytes(c, p, got); }
static JSValue jsPng(JSContext *c, JSValueConst t, int n, JSValueConst *v) {
  static const uint8_t SIG[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; int w, h, i; size_t len; const uint8_t *px; uint8_t *raw, ih[13] = { 0 }; Out z = { 0 }, o = { 0 }; (void)t; (void)n; if (JS_ToInt32(c, &w, v[0]) || JS_ToInt32(c, &h, v[1]) || !(px = arg(c, v[2], &len))) return JS_EXCEPTION; if (w < 1 || h < 1 || w > 8192 || h > 8192 || len < (size_t)w * (size_t)h * 4) return JS_ThrowRangeError(c, "picture size");
  raw = malloc((size_t)h * ((size_t)w * 4 + 1)); for (i = 0; i < h; i++) { uint8_t *q = raw + (size_t)i * ((size_t)w * 4 + 1); q[0] = 0; memcpy(q + 1, px + (size_t)i * (size_t)w * 4, (size_t)w * 4); } deflate(&z, raw, (size_t)h * ((size_t)w * 4 + 1)); free(raw); for (i = 0; i < 4; i++) { ih[i] = (uint8_t)(w >> (24 - i * 8)); ih[4+i] = (uint8_t)(h >> (24 - i * 8)); } ih[8] = 8; ih[9] = 6; for (i = 0; i < 8; i++) byte(&o, SIG[i]); chunk(&o, "IHDR", ih, 13); chunk(&o, "IDAT", z.p, z.n); chunk(&o, "IEND", NULL, 0); free(z.p); return bytes(c, o.p, o.n);
}
static JSValue jsImage(JSContext *c, JSValueConst t, int n, JSValueConst *v) {   /* ipa.js imageDecode */
  size_t len, i, p = 8, N; const uint8_t *s = arg(c, v[0], &len); uint8_t *o, pal[1024] = { 0 }; int flags, cnt, w, h, ps; JSValue r; (void)t; (void)n; if (!s) return JS_EXCEPTION; if (len < 8) return JS_ThrowRangeError(c, "picture"); flags = s[1]; cnt = s[2] << 8 | s[3]; w = s[4] << 8 | s[5]; h = s[6] << 8 | s[7]; N = (size_t)w * (size_t)h; ps = flags & 1 ? 4 : 3; o = calloc(N + 1, 4); if (!o) return JS_ThrowOutOfMemory(c);
#define AT(q) ((q) < len ? s[q] : 0)
  if (flags & 16) for (i = 0; i < N; i++, p += (size_t)ps) { o[i*4] = AT(p); o[i*4+1] = AT(p + 1); o[i*4+2] = AT(p + 2); o[i*4+3] = ps == 4 ? AT(p + 3) : 255; }
  else { if (!cnt) cnt = 256; for (i = 0; i < (size_t)cnt; i++, p += (size_t)ps) if (i < 256) { pal[i*4] = AT(p); pal[i*4+1] = AT(p + 1); pal[i*4+2] = AT(p + 2); pal[i*4+3] = ps == 4 ? AT(p + 3) : 255; } for (i = 0; i < N; i++) { int x = flags & 8 ? AT(p + i) : i & 1 ? AT(p + (i >> 1)) & 15 : AT(p + (i >> 1)) >> 4; memcpy(o + i * 4, pal + x * 4, 4); } }
  r = JS_NewObject(c); JS_SetPropertyStr(c, r, "w", JS_NewInt32(c, w)); JS_SetPropertyStr(c, r, "h", JS_NewInt32(c, h)); JS_SetPropertyStr(c, r, "rgba", bytes(c, o, N * 4)); return r;
}
static JSValue jsText(JSContext *c, JSValueConst t, int n, JSValueConst *v) {   /* bytes to a string; with a second argument Shift-JIS, where only the half-width letters are kept: nothing in this program shows those texts */
  size_t len, i, k = 0; const uint8_t *s = arg(c, v[0], &len); char *o; JSValue r; (void)t; if (!s) return JS_EXCEPTION; if (n < 2 || !JS_ToBool(c, v[1])) { if (len > 2 && s[0] == 0xef && s[1] == 0xbb && s[2] == 0xbf) { s += 3; len -= 3; } return JS_NewStringLen(c, (const char *)s, len); }
  o = malloc(len * 3 + 1); for (i = 0; i < len; i++) { int b = s[i]; if (b < 128) o[k++] = (char)b; else if (b >= 0xa1 && b <= 0xdf) { int u = 0xff61 + b - 0xa1; o[k++] = (char)(0xe0 | u >> 12); o[k++] = (char)(0x80 | (u >> 6 & 63)); o[k++] = (char)(0x80 | (u & 63)); } else { o[k++] = '?'; i++; } } r = JS_NewStringLen(c, o, k); free(o); return r;
}
static JSValue jsPut(JSContext *c, JSValueConst t, int n, JSValueConst *v) {   /* one file of the pack: text or bytes */
  Job *J = job(c); size_t len; const char *name = JS_ToCString(c, v[0]), *text = NULL; const uint8_t *p; Entry *e; (void)t; (void)n; if (!name) return JS_EXCEPTION; if (JS_IsString(v[1])) p = (const uint8_t *)(text = JS_ToCStringLen(c, &len, v[1])); else p = arg(c, v[1], &len); if (!p) { JS_FreeCString(c, name); return JS_EXCEPTION; }
  if (J->n == J->cap) { J->cap = J->cap * 2 + 256; J->e = realloc(J->e, (size_t)J->cap * sizeof *J->e); } e = &J->e[J->n++]; e->name = malloc(strlen(name) + 1); strcpy(e->name, name); e->off = (uint32_t)J->at; e->n = (uint32_t)len; J->at += (int64_t)len; if (len && fwrite(p, 1, len, J->tmp) != len) J->bad = 1; JS_FreeCString(c, name); if (text) JS_FreeCString(c, text); return J->bad ? JS_ThrowRangeError(c, "disk full") : JS_UNDEFINED;
}
static JSValue jsStep(JSContext *c, JSValueConst t, int n, JSValueConst *v) { KImport *I = job(c)->I; int a, b; (void)t; (void)n; if (JS_ToInt32(c, &a, v[0]) || JS_ToInt32(c, &b, v[1])) return JS_EXCEPTION; I->done = a; I->total = b; I->sounds = JS_ToBool(c, v[2]); return JS_UNDEFINED; }
static JSValue jsFail(JSContext *c, JSValueConst t, int n, JSValueConst *v) { const char *s = JS_ToCString(c, v[0]); (void)t; (void)n; if (s) { snprintf(job(c)->I->error, sizeof job(c)->I->error, "%s", s); JS_FreeCString(c, s); } return JS_UNDEFINED; }

/* the page's worker (import_worker.js), with the C functions in the place of the browser's */
static const char *const PRE = "globalThis.TextDecoder = class { constructor(l) { this.s = l === 'shift_jis'; } decode(u) { return __text(u instanceof Uint8Array ? u : new Uint8Array(u), this.s); } };\nglobalThis.console = { log() {}, warn() {}, error() {} }; globalThis.__src = {};\n"
  "globalThis.__mods = {}; globalThis.__need = f => { if (__mods[f]) return __mods[f].exports; const m = __mods[f] = { exports: {} }; new Function('module', 'exports', 'require', __src[f])(m, m.exports, p => __need(p.replace(/^\\.\\.\\//, '').replace(/^\\.\\//, 'imp/'))); return m.exports; };\n";
static const char *const RUN = "(async () => {\n"
  "const K = Object.assign({}, __need('ipa.js'), { pngEncode: async (w, h, p) => __png(w, h, p), imageDecode: __image }), size = __size, tail = __read(Math.max(0, size - 65600), size), tv = new DataView(tail.buffer); let e = tail.length - 22; while (e >= 0 && tv.getUint32(e, true) !== 0x06054b50) e--; if (e < 0) throw new Error('not a zip');\n"
  "const count = tv.getUint16(e + 10, true), dlen = tv.getUint32(e + 12, true), doff = tv.getUint32(e + 16, true), dir = __read(doff, doff + dlen), dv = new DataView(dir.buffer), ents = new Map(); let p = 0;\n"
  "for (let i = 0; i < count; i++) { if (dv.getUint32(p, true) !== 0x02014b50) throw new Error('bad zip directory'); const nl = dv.getUint16(p + 28, true); ents.set(__text(dir.subarray(p + 46, p + 46 + nl)), { method: dv.getUint16(p + 10, true), csize: dv.getUint32(p + 20, true), size: dv.getUint32(p + 24, true), off: dv.getUint32(p + 42, true) }); p += 46 + nl + dv.getUint16(p + 30, true) + dv.getUint16(p + 32, true); }\n"
  "const pre = [...ents.keys()].map(k => /^(Payload\\/[^/]+\\.app\\/)/.exec(k)).find(Boolean); if (!pre) throw new Error('no Payload/*.app in the zip');\n"
  "const list = [...ents.keys()].filter(k => k.startsWith(pre[1]) && !k.endsWith('/')).map(k => k.slice(pre[1].length)), app = { list: () => list, async read(k) { const z = ents.get(pre[1] + k); if (!z) throw new Error('not in zip: ' + k); const h = __read(z.off, z.off + 30), hv = new DataView(h.buffer), s = z.off + 30 + hv.getUint16(26, true) + hv.getUint16(28, true), raw = __read(s, s + z.csize); return z.method === 0 ? raw : __inflate(raw, z.size); } };\n"
  "if (!list.includes('S001MIS.dat') || !list.includes('S021MIS.dat')) throw new Error('This is not Katamari Amore 1.3.2.');\n"
  "const MODS = ['stage', 'models', 'strings', 'names', 'info', 'core', 'ui', 'play', 'extra'], cafs = list.filter(n => /^[^/]+\\.caf$/.test(n)).sort(), dats = list.filter(n => /\\.dat$/.test(n) && !n.includes('/')), total = dats.length + MODS.length * 20 + cafs.length; let done = 0; const step = (n, s) => __step(done += n, total, !!s); __step(0, total, false);\n"
  "await __need('imp_intro.js').executable(app); const tex = {}; for (const f of dats) { const stem = f.slice(0, -4); for (const c of K.datParse(await app.read(f))) if (c.type === 1) { const im = __image(c.payload); tex['tex/' + stem + '/' + c.name + '.png'] = __png(im.w, im.h, im.rgba); } step(1); }\n"
  "const all = {}; for (const m of MODS) { const f = await __need('imp/imp_' + m + '.js').build(app, K, m === 'models' || m === 'core' ? { tex } : {}); for (const k in f) all[k] = f[k]; step(20); }\n"
  "for (const k in all) __put(k, all[k]); for (const n of cafs) { __put('audio/' + n, await app.read(n)); step(1, true); }\n"
  "})().catch(err => { const t = String((err && err.message) || err); __fail(/encrypted/.test(t) ? 'This IPA is still encrypted. It has to be decrypted first.' : /not a zip|no Payload|bad zip/.test(t) ? 'That file is not an IPA.' : /not Katamari/.test(t) ? t : 'The import stopped. Please try again.'); __why = t + ' ' + (err && err.stack); });\n";
static int byName(const void *a, const void *b) { return strcmp(((const Entry *)a)->name, ((const Entry *)b)->name); }
static void le(FILE *f, uint32_t v, int n) { while (n--) { fputc((int)(v & 255), f); v >>= 8; } }
static int finish(Job *J, const char *out) {   /* the pack, its files in the order of their names like pack.js build() */
  FILE *f = fopen(out, "wb"); uint32_t idx = 0, off = 0; int i; char *b = malloc(1 << 20); if (!f || !b) { free(b); if (f) fclose(f); return 0; } qsort(J->e, (size_t)J->n, sizeof *J->e, byName); for (i = 0; i < J->n; i++) idx += 10 + (uint32_t)strlen(J->e[i].name); le(f, 0x314b504b, 4); le(f, (uint32_t)J->n, 4); le(f, idx, 4);
  for (i = 0; i < J->n; i++) { le(f, (uint32_t)strlen(J->e[i].name), 2); fputs(J->e[i].name, f); le(f, off, 4); le(f, J->e[i].n, 4); off += J->e[i].n; }
  for (i = 0; i < J->n && !J->bad; i++) { size_t left = J->e[i].n; if (fseek64(J->tmp, J->e[i].off, SEEK_SET)) J->bad = 1; while (left && !J->bad) { size_t n = left < 1 << 20 ? left : 1 << 20; if (fread(b, 1, n, J->tmp) != n || fwrite(b, 1, n, f) != n) J->bad = 1; left -= n; } } free(b); if (fclose(f)) J->bad = 1; return !J->bad;
}
int kimport_run(KImport *I, const char *ipa, const char *out) {
  static const struct { const char *n; JSCFunction *f; int a; } FN[] = { { "__read", jsRead, 2 }, { "__inflate", jsInflate, 2 }, { "__png", jsPng, 3 }, { "__image", jsImage, 1 }, { "__text", jsText, 2 }, { "__put", jsPut, 2 }, { "__step", jsStep, 3 }, { "__fail", jsFail, 1 } };
  Job J; JSRuntime *r; JSContext *c, *c2; JSValue g, v, src; char t1[1100], t2[1100]; size_t i; int ok = 0; memset(&J, 0, sizeof J); J.I = I; I->error[0] = 0; I->done = 0; I->total = 1; I->sounds = 0; snprintf(t1, sizeof t1, "%s.tmp", out); snprintf(t2, sizeof t2, "%s.new", out);
  if (!(J.in = ipaOpen(ipa))) { strcpy(I->error, "That file is not an IPA."); return 0; } fseek64(J.in, 0, SEEK_END); J.size = ftell64(J.in); if (!(J.tmp = fopen(t1, "wb+"))) { ipaClose(J.in); strcpy(I->error, "The import stopped. Please try again."); return 0; }
  r = JS_NewRuntime(); JS_SetMaxStackSize(r, 0); c = JS_NewContext(r); JS_SetContextOpaque(c, &J); g = JS_GetGlobalObject(c); for (i = 0; i < sizeof FN / sizeof *FN; i++) JS_SetPropertyStr(c, g, FN[i].n, JS_NewCFunction(c, FN[i].f, FN[i].n, FN[i].a)); JS_SetPropertyStr(c, g, "__size", JS_NewFloat64(c, (double)J.size)); JS_SetPropertyStr(c, g, "__why", JS_NewString(c, ""));
  v = JS_Eval(c, PRE, strlen(PRE), "pre", JS_EVAL_TYPE_GLOBAL); JS_FreeValue(c, v); src = JS_GetPropertyStr(c, g, "__src"); for (i = 0; i < sizeof KJS / sizeof *KJS; i++) JS_SetPropertyStr(c, src, KJS[i].name, JS_NewString(c, KJS[i].src)); JS_FreeValue(c, src);
  v = JS_Eval(c, RUN, strlen(RUN), "import", JS_EVAL_TYPE_GLOBAL); if (JS_IsException(v)) { JSValue x = JS_GetException(c); const char *s = JS_ToCString(c, x); strcpy(I->error, "The import stopped. Please try again."); if (s && getenv("KIMPORT_WHY")) fprintf(stderr, "%s\n", s); JS_FreeCString(c, s); JS_FreeValue(c, x); } JS_FreeValue(c, v); while (JS_ExecutePendingJob(r, &c2) > 0) ;
  if (I->error[0] && getenv("KIMPORT_WHY")) { v = JS_GetPropertyStr(c, g, "__why"); { const char *s = JS_ToCString(c, v); fprintf(stderr, "%s\n", s ? s : ""); JS_FreeCString(c, s); } JS_FreeValue(c, v); } JS_FreeValue(c, g); JS_FreeContext(c); JS_FreeRuntime(r);
  if (!I->error[0]) { ok = J.n > 0 && finish(&J, t2); if (!ok) strcpy(I->error, "The import stopped. Please try again."); } ipaClose(J.in); fclose(J.tmp); remove(t1); if (ok) { remove(out); ok = !rename(t2, out); } else remove(t2); I->files = J.n; I->mb = (double)J.at / 1e6; for (i = 0; i < (size_t)J.n; i++) free(J.e[i].name); free(J.e); return ok;
}
#ifdef KIMPORT_MAIN
int main(int argc, char **argv) { KImport I; int ok; memset(&I, 0, sizeof I); if (argc < 3) { fprintf(stderr, "kimport IPA out.kpk\n"); return 2; } ok = kimport_run(&I, argv[1], argv[2]); if (ok) printf("%d files, %.1f MB\n", I.files, I.mb); else printf("%s\n", I.error); return !ok; }
#endif
