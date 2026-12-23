#define KJSON_LIB
#include "kjson.c"
#include "kstr.h"
#include "klang.h"
#include "kko.h"
#include <math.h>
const char *const KLANG_ID[KLANGS] = { "en", "fr", "de", "it", "es", "ja", "ko" }, *const KLANG_NAME[KLANGS] = { "English", "Français", "Deutsch", "Italiano", "Español", "日本語", "한국어" };
struct KStr { Node *root, *names, *strings; int lang, pack; };
/* slips of the original: single full-width letters in the Western texts, as in "High Schoo l" (A247) */
static void narrow(char *s) { char *o = s; while (*s) { const unsigned char *u = (const unsigned char *)s; if (u[0] == 0xef && (u[1] == 0xbc || u[1] == 0xbd) && u[2]) { int c = (u[1] & 63) << 6 | (u[2] & 63); if (c >= 0xf01 - 0 && c <= 0xf5e) { *o++ = (char)(c - 0xf00 + 0x20); s += 3; continue; } } *o++ = *s++; } *o = 0; }
KStr *kstr_open(KFiles *f, int lang) {
  char n[40]; size_t len, i; unsigned char *b; Parser ps; KStr *K; snprintf(n, sizeof n, "data/strings_%s.json", KLANG_ID[lang == 6 ? 0 : lang]); if (!(b = kfiles_read(f, n, &len))) return NULL; K = calloc(1, sizeof *K); if (!K) { free(b); return NULL; } ps.p = (const char *)b; ps.end = ps.p + len; ps.depth = 0; K->root = parse_value(&ps); free(b); K->lang = lang; K->pack = 1; if (!K->root) { free(K); return NULL; }
  if (K->root->type == N_OBJ) for (i = 0; i < K->root->u.obj.n; i++) { if (!strcmp(K->root->u.obj.kv[i].k, "names")) K->names = K->root->u.obj.kv[i].val; if (!strcmp(K->root->u.obj.kv[i].k, "strings")) K->strings = K->root->u.obj.kv[i].val; }
  if (!K->names || !K->strings || K->names->type != N_ARR || K->strings->type != N_ARR) { kstr_close(K); return NULL; } if (lang != 5) for (i = 0; i < K->strings->u.arr.n; i++) if (K->strings->u.arr.v[i]->type == N_STR) narrow(K->strings->u.arr.v[i]->u.str.s); return K;
}
void kstr_close(KStr *K) { if (K) { free_node(K->root); free(K); } }
int kstr_lang(const KStr *K) { return K->lang; }
void kstr_pack(KStr *K, int p) { K->pack = p; }
static int start(const Node *e) { return e->type == N_ARR && e->u.arr.n > 1 && e->u.arr.v[1]->type == N_NUM ? (int)e->u.arr.v[1]->u.num : 0; }
static int findName(const KStr *K, const char *n) { size_t i, l = strlen(n); for (i = 0; i < K->names->u.arr.n; i++) { const Node *e = K->names->u.arr.v[i]; if (e->type == N_ARR && e->u.arr.n && e->u.arr.v[0]->type == N_STR && !strncmp(e->u.arr.v[0]->u.str.s, n, l)) return (int)i; } return -1; }
static int range(KStr *K, const char *g, int *a) { char n[48]; int i = -1, b; if (*g == '=') g++; else if (K->pack > 1) { snprintf(n, sizeof n, "%s%d", g, K->pack); i = findName(K, n); } if (i < 0) i = findName(K, g); if (i < 0) return 0; *a = start(K->names->u.arr.v[i]); b = i + 1 < (int)K->names->u.arr.n ? start(K->names->u.arr.v[i+1]) : (int)K->strings->u.arr.n; return b > *a ? b - *a : 0; }
int kstr_count(KStr *K, const char *g) { int a; return range(K, g, &a); }
const char *kstr_get(KStr *K, const char *g, int i) { int a, n = range(K, g, &a); const Node *s; if (i < 0 || i >= n || a + i >= (int)K->strings->u.arr.n) return ""; if (K->lang == 6 && a + i < KKO_N && KKO_STR[a + i]) return KKO_STR[a + i]; s = K->strings->u.arr.v[a + i]; return s->type == N_STR ? s->u.str.s : ""; }
const char *kstr_text(int lang, const char *e) { size_t i; if (lang) for (i = 0; i < sizeof KLANG / sizeof *KLANG; i++) if (!strcmp(KLANG[i][0], e)) return KLANG[i][lang]; return e; }
const char *kstr_ko(const char *e) { unsigned h = 0x811c9dc5u; int lo = 0, hi = KKO_T - 1; size_t n; const char *s = e; while (*s == ' ' || *s == '\n' || *s == '\t' || *s == '\r') s++; n = strlen(s); while (n && (s[n-1] == ' ' || s[n-1] == '\n' || s[n-1] == '\t' || s[n-1] == '\r')) n--; while (n--) h = (h ^ (unsigned char)*s++) * 0x01000193u; while (lo <= hi) { int m = (lo + hi) / 2; if (KKO_TEXT[m].h == h) return KKO_TEXT[m].t; if (KKO_TEXT[m].h < h) lo = m + 1; else hi = m - 1; } return e; }
const char *kstr_tr(const KStr *K, const char *e) { return kstr_text(K->lang, e); }
void kstr_time(KStr *K, double sec, char *o, size_t n) { int t = (int)floor(sec + 1e-6), m = t / 60, s = t % 60; char a[24] = "", b[24] = ""; if (m) snprintf(a, sizeof a, "%d", m); if (s || !m) snprintf(b, sizeof b, "%d", s); snprintf(o, n, "%s%s%s%s%s", a, m ? kstr_get(K, "TIME_MIN", 0) : "", m && s ? kstr_get(K, "TIME_AND", 0) : "", b, s || !m ? kstr_get(K, "TIME_SEC", 0) : ""); }
/* & waits for a tap, $ ends the block, F1 marks a big number, # surrounds a coloured word: none of them is shown */
static char *clean(const char *s, const KFill *v, int *big, int latin) {
  size_t cap = strlen(s) + 1, n = 0, l; char *o, *e; const char *in[4] = { "[GOAL]", "[TIME]", "[SIZE]", "[SCORE]" }, *to[4]; int i; to[0] = v && v->goal ? v->goal : ""; to[1] = v && v->time ? v->time : ""; to[2] = v && v->size ? v->size : ""; to[3] = v && v->score ? v->score : ""; for (i = 0; i < 4; i++) cap += 4 * strlen(to[i]); o = malloc(cap + 16); *big = 0; if (!o) return NULL;
#define NL() do { if (n && o[n-1] == '\n') n--; } while (0)
  while (*s && n < cap) { int hit = 0; if (*s == '&') { NL(); s++; if (*s == '\n') s++; if (*s == '$') s++; continue; } if (*s == '$') { NL(); s++; continue; } if (*s == '#') { s++; continue; } if (*s == 'F' && s[1] == '1' && (!n || o[n-1] == '\n')) { *big = 1; s += 2; if (*s == '\n') s++; continue; }
    if (!strncmp(s, "\xe3\x80\x80", 3)) { o[n++] = ' '; s += 3; continue; } if (latin && !strncmp(s, "\xe2\x80\xa6", 3)) { memcpy(o + n, "...", 3); n += 3; s += 3; continue; }   /* this font has its dots in the middle of the line, the Japanese way */
    for (i = 0; i < 4; i++) if (!strncmp(s, in[i], strlen(in[i]))) { l = strlen(to[i]); if (n + l < cap) { memcpy(o + n, to[i], l); n += l; } s += strlen(in[i]); hit = 1; break; } if (!hit) o[n++] = *s++; }
  while (n && (o[n-1] == ' ' || o[n-1] == '\n')) n--; o[n] = 0; for (e = o; *e == ' ' || *e == '\n'; e++) ; memmove(o, e, strlen(e) + 1); return o;
}
void kpages_add(KPages *P, KStr *K, const char *g, int from, int to, const KFill *v) { int i, n = kstr_count(K, g); if (to < 0 || to > n) to = n; for (i = from; i < to && P->n < 24; i++) { int big; char *s = clean(kstr_get(K, g, i), v, &big, K->lang != 5); if (!s) continue; if (!*s) { free(s); continue; } P->text[P->n] = s; P->big[P->n++] = big; } }
void kpages_text(KPages *P, const char *t) { char *s; if (P->n >= 24 || !(s = malloc(strlen(t) + 1))) return; strcpy(s, t); P->big[P->n] = 0; P->text[P->n++] = s; }
void kpages_clear(KPages *P) { int i; for (i = 0; i < P->n; i++) free(P->text[i]); memset(P, 0, sizeof *P); }
