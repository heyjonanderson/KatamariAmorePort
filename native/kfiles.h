/* Where the game's files come from: a folder (the web project) or a KPK1 pack made by the importer. Names are the web port's paths, like data/S001/map.bin */
#ifndef KFILES_H
#define KFILES_H
#include <stddef.h>
typedef struct KFiles KFiles;
KFiles *kfiles_open(const char *path);                                      /* NULL if it is neither a folder nor a pack */
unsigned char *kfiles_read(KFiles *f, const char *name, size_t *len);       /* malloc'd, with a zero byte after the end; NULL if it is not there */
void kfiles_close(KFiles *f);
unsigned char *kfiles_slurp(const char *path, size_t *len);                 /* a file of the program itself (the folder res); on Android it is inside the APK. malloc'd */
unsigned char *kpng_decode(const unsigned char *p, size_t len, int *w, int *h);   /* RGBA, malloc'd; NULL on anything it cannot read. 8 bit, not interlaced */
int kinflate(const unsigned char *src, size_t n, unsigned char *dst, size_t cap, size_t *out);   /* raw deflate; 0 on error */
#endif
