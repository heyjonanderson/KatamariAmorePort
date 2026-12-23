/* Records and settings: one small text file, a name and a number on each line (S001.story 183.4) */
#ifndef KSAVE_H
#define KSAVE_H
typedef struct { char path[512]; int n; struct { char k[32]; double v; } e[400]; } KSave;
void ksave_open(KSave *V, const char *path);
double ksave_get(const KSave *V, const char *key, double none);
void ksave_set(KSave *V, const char *key, double value);                       /* writes the file at once */
#endif
