/* The Collection's page of one stage: its kinds in the original's order, with names and texts in the chosen language */
#ifndef KALBUM_H
#define KALBUM_H
#include "kfiles.h"
typedef struct { char *name, *text, *model; int kind, got; } KAlbumItem;       /* kind: its number in play.json, as in KPlay.got */
typedef struct { KAlbumItem *item; int n; } KAlbum;
int  kalbum_load(KAlbum *A, KFiles *f, const char *stage, const char *lang, const unsigned char *got);   /* got: 128 flags by kind */
void kalbum_free(KAlbum *A);
#endif
