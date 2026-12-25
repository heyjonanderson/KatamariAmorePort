#include "ksave.h"
#include <stdio.h>
#include <string.h>
static int load(KSave *V, const char *path) {   /* a line that cannot be read is left out, the rest stays */
  char l[200]; double v; FILE *f = fopen(path, "r"); if (!f) return 0; V->n = 0; while (V->n < KSAVE_MAX && fgets(l, sizeof l, f)) if (sscanf(l, "%31s %lf", V->e[V->n].k, &v) == 2) V->e[V->n++].v = v; if (V->n < KSAVE_MAX) V->e[V->n].k[0] = 0; fclose(f); return V->n > 0;
}
void ksave_open(KSave *V, const char *path) { char t[520]; memset(V, 0, sizeof *V); snprintf(V->path, sizeof V->path, "%s", path); snprintf(t, sizeof t, "%s.new", V->path); if (!load(V, path)) load(V, t); }   /* .new: the program was stopped between the two steps at the end of ksave_set */
double ksave_get(const KSave *V, const char *k, double d) { int i; for (i = 0; i < V->n; i++) if (!strcmp(V->e[i].k, k)) return V->e[i].v; return d; }
void ksave_set(KSave *V, const char *k, double v) {   /* written beside the old file first, so a crash in between loses nothing */
  char t[520]; FILE *f; int i; for (i = 0; i < V->n; i++) if (!strcmp(V->e[i].k, k)) break; if (i == V->n) { if (V->n == KSAVE_MAX) return; snprintf(V->e[i].k, sizeof V->e[i].k, "%s", k); V->n++; } else if (V->e[i].v == v) return; V->e[i].v = v;
  if (!V->path[0]) return; snprintf(t, sizeof t, "%s.new", V->path); f = fopen(t, "w"); if (!f) return; for (i = 0; i < V->n; i++) fprintf(f, "%s %.17g\n", V->e[i].k, V->e[i].v); i = ferror(f); if (fclose(f) || i) { remove(t); return; } if (rename(t, V->path)) { remove(V->path); rename(t, V->path); }   /* a full disk leaves the old file alone; Windows does not rename over a file */
}
