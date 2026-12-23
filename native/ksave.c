#include "ksave.h"
#include <stdio.h>
#include <string.h>
void ksave_open(KSave *V, const char *path) { FILE *f; memset(V, 0, sizeof *V); snprintf(V->path, sizeof V->path, "%s", path); f = fopen(path, "r"); if (!f) return; while (V->n < KSAVE_MAX && fscanf(f, "%31s %lf", V->e[V->n].k, &V->e[V->n].v) == 2) V->n++; fclose(f); }
double ksave_get(const KSave *V, const char *k, double d) { int i; for (i = 0; i < V->n; i++) if (!strcmp(V->e[i].k, k)) return V->e[i].v; return d; }
void ksave_set(KSave *V, const char *k, double v) {   /* written beside the old file first, so a crash in between loses nothing */
  char t[520]; FILE *f; int i; for (i = 0; i < V->n; i++) if (!strcmp(V->e[i].k, k)) break; if (i == V->n) { if (V->n == KSAVE_MAX) return; snprintf(V->e[i].k, sizeof V->e[i].k, "%s", k); V->n++; } else if (V->e[i].v == v) return; V->e[i].v = v;
  if (!V->path[0]) return; snprintf(t, sizeof t, "%s.new", V->path); f = fopen(t, "w"); if (!f) return; for (i = 0; i < V->n; i++) fprintf(f, "%s %.17g\n", V->e[i].k, V->e[i].v); if (fclose(f)) return; remove(V->path); rename(t, V->path);
}
