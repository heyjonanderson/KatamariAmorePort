#define KJSON_LIB
#include "kjson.c"
#include "kalbum.h"
#include <math.h>
#include "kstr.h"
static Node *load(KFiles *f, const char *stage, const char *name, const char *lang) { char p[80]; size_t n; unsigned char *b; Parser q; Node *r; snprintf(p, sizeof p, "data/%s/%s%s.json", stage, name, lang); if (!(b = kfiles_read(f, p, &n))) return NULL; q.p = (const char *)b; q.end = q.p + n; q.depth = 0; r = parse_value(&q); free(b); return r; }
static const Node *get(const Node *o, const char *k) { size_t i; if (o && o->type == N_OBJ) for (i = 0; i < o->u.obj.n; i++) if (!strcmp(o->u.obj.kv[i].k, k)) return o->u.obj.kv[i].val; return NULL; }
static const char *str(const Node *n) { return n && n->type == N_STR ? n->u.str.s : NULL; }
static char *copy(const char *s) { char *o = malloc(strlen(s) + 1); if (o) strcpy(o, s); return o; }
static char *flow(const char *s) { char *o = copy(s), *w = o; if (o) { for (; *s; s++) if (*s == ' ' || *s == '\n' || *s == '\r' || *s == '\t') { if (w == o || w[-1] != ' ') *w++ = ' '; } else *w++ = *s; *w = 0; } return o; }   /* line ends become spaces: the box breaks its own lines */
void kalbum_free(KAlbum *A) { int i; for (i = 0; i < A->n; i++) { free(A->item[i].name); free(A->item[i].text); free(A->item[i].model); } free(A->item); memset(A, 0, sizeof *A); }
int kalbum_load(KAlbum *A, KFiles *f, const char *stage, const char *lang, const unsigned char *got) {
  char l[8]; Node *st = load(f, stage, "stage", ""), *pl = load(f, stage, "play", ""), *en = load(f, stage, "names_en", ""), *nm, *tx; const Node *mono = get(st, "mono"), *info = get(pl, "info"); size_t i, j; int k, ko = !strcmp(lang, "ko"); kalbum_free(A); snprintf(l, sizeof l, "_%s", ko ? "en" : lang); nm = load(f, stage, "names", l); tx = load(f, stage, "info", l);
  if (mono && mono->type == N_ARR && info && info->type == N_OBJ) { A->item = calloc(mono->u.arr.n + 1, sizeof *A->item);
    for (i = 0; A->item && i < mono->u.arr.n; i++) { const char *id = str(get(mono->u.arr.v[i], "name")), *e = id ? str(get(en, id)) : NULL, *s; KAlbumItem *t = &A->item[A->n]; const Node *q, *fr; if (!id || !e) continue; for (k = -1, j = 0; j < info->u.obj.n; j++) if (!strcmp(info->u.obj.kv[j].k, id)) k = (int)j; if (k < 0) continue; for (j = 0; j < (size_t)A->n; j++) if (A->item[j].kind == k) break; if (j < (size_t)A->n) continue;
      t->kind = k; s = str(get(nm, id)); s = s ? s : e; t->name = copy(ko ? kstr_ko(s) : s); s = str(get(tx, id)); s = s ? s : ""; t->text = flow(ko ? kstr_ko(s) : s); q = info->u.obj.kv[k].val; fr = get(get(q, "anim"), "frames"); s = fr && fr->type == N_ARR && fr->u.arr.n ? str(fr->u.arr.v[0]) : str(get(q, "model")); t->model = copy(s ? s : ""); { const Node *v = get(q, "boxvol"), *w = get(q, "vol_ratio"); t->mm = v && w ? floor(2000 * cbrt(3 * v->u.num * w->u.num / 0.1 / (4 * 3.14159265358979323846))) : 0; }   /* the size that rolls it up (albMm in menu.js) */
      for (j = 0; j < info->u.obj.n && j < 128; j++) if (got[j]) { const char *o = str(get(en, info->u.obj.kv[j].k)); if ((int)j == k || (o && !strcmp(o, e))) t->got = 1; } A->n++; } }   /* two kinds with the same name count as one, as in the web version */
  if (st) free_node(st); if (pl) free_node(pl); if (en) free_node(en); if (nm) free_node(nm); if (tx) free_node(tx); return A->n;
}
void kalbum_name(KFiles *f, const char *stage, const char *lang, const char *id, char *out, size_t n) { char l[8]; int ko = !strcmp(lang, "ko"); Node *nm; const char *s; snprintf(l, sizeof l, "_%s", ko ? "en" : lang); nm = load(f, stage, "names", l); s = str(get(nm, id)); snprintf(out, n, "%s", s ? ko ? kstr_ko(s) : s : ""); if (nm) free_node(nm); }
