/* Builds katamari.kpk from the player's decrypted IPA, with the same JavaScript modules as import.html (imp/), run by QuickJS. The slow parts (unzip, pictures, PNG) are C */
#ifndef KIMPORT_H
#define KIMPORT_H
typedef struct { volatile int done, total, sounds; char error[200]; int files; double mb; } KImport;   /* error: one of the texts of import.html, "" when all went well */
int kimport_run(KImport *I, const char *ipa, const char *out);                 /* 1 when the pack is written. Takes about half a minute: run it in a thread and watch done and total */
#endif
