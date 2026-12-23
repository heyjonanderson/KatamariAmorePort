/* What an importer piece in C may use: the app's files, .dat containers, a growing text buffer with JavaScript's number and string formats, and emit() for a finished file */
#ifndef IMPHOST_H
#define IMPHOST_H
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { const uint8_t *p; size_t n; } Bytes;                        /* p is NULL when there is no such file */
typedef struct { char name[17]; int type; const uint8_t *payload; size_t n; } Chunk;
typedef struct { char *s; size_t n, cap; } Buf;                              /* start with Buf b = {0}; */
int   app_list(char ***names);                                               /* every file name of the app, in the order of app.list(); returns how many */
Bytes app_read(const char *name);                                            /* like app.read; the bytes stay valid until the program ends */
int   dat_parse(Bytes file, Chunk **chunks);                                 /* like K.datParse; returns how many */
void  bput(Buf *b, const char *format, ...);                                 /* printf to the end */
void  bnum(Buf *b, double v);                                                /* a number exactly as JSON.stringify writes it (-0 as 0, NaN as null) */
void  bstr(Buf *b, const char *utf8, size_t n);                              /* a string exactly as JSON.stringify writes it, with the quotes */
char *sjis_utf8(const uint8_t *p, size_t n, size_t *out);                    /* new TextDecoder('shift_jis').decode as UTF-8, malloc'ed */
void  emit(const char *path, const Buf *b);                                  /* files[path] = text */
static inline uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static inline uint32_t be16(const uint8_t *p) { return (uint32_t)p[0] << 8 | p[1]; }
static inline uint32_t le32(const uint8_t *p) { return (uint32_t)p[3] << 24 | (uint32_t)p[2] << 16 | (uint32_t)p[1] << 8 | p[0]; }
static inline uint32_t le16(const uint8_t *p) { return (uint32_t)p[1] << 8 | p[0]; }
static inline double f32le(const uint8_t *p) { uint32_t u = le32(p); float f; memcpy(&f, &u, 4); return f; }
static inline double f32be(const uint8_t *p) { uint32_t u = be32(p); float f; memcpy(&f, &u, 4); return f; }
static inline double js_round(double v) { return floor(v + 0.5); }           /* Math.round */
void build(void);                                                            /* the piece: emits every file */
#endif
