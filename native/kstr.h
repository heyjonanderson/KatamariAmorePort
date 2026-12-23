/* The game's own texts (data/strings_XX.json) and the port's (klang.h), after text.js and lang.js */
#ifndef KSTR_H
#define KSTR_H
#include "kfiles.h"
typedef struct KStr KStr;
typedef struct { const char *goal, *time, *size, *score; } KFill;
typedef struct { char *text[24]; int big[24], n; } KPages;                     /* big: the page with the big number line (F1) */
enum { KLANGS = 7 };
extern const char *const KLANG_ID[KLANGS], *const KLANG_NAME[KLANGS];
KStr *kstr_open(KFiles *f, int lang);                                          /* NULL if the file is missing */
void kstr_close(KStr *K);
int  kstr_lang(const KStr *K);
void kstr_pack(KStr *K, int pack);                                             /* packs 2 and 3 have their own version of many texts */
const char *kstr_get(KStr *K, const char *group, int i);                       /* "" when there is none. A leading = skips the pack */
int  kstr_count(KStr *K, const char *group);
const char *kstr_text(int lang, const char *english);                          /* the same without an open KStr */
const char *kstr_ko(const char *english);                                      /* an object's name or Collection text in Korean, or the same back. The app has no Korean: kko.h lies over the English */
const char *kstr_tr(const KStr *K, const char *english);
void kstr_time(KStr *K, double seconds, char *out, size_t n);                  /* 3 minutes and 20 seconds */
void kpages_add(KPages *P, KStr *K, const char *group, int from, int to, const KFill *v);   /* cleans the markers out and fills in goal, time, size. to -1: the whole group */
void kpages_text(KPages *P, const char *text);                                 /* a page as it is */
void kpages_clear(KPages *P);
#endif
