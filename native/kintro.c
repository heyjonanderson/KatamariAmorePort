/* The opening story of each pack, after intro.js. The script part (rows, sprites, ending) was translated by the local model and checked over 24,009 commands */
#define KJSON_LIB
#include "kjson.c"
#include "kintro.h"
#include <math.h>
#define PI 3.14159265358979323846

typedef struct {
    int di;                 /* index of the sprite record, -1 for none */
    int hid;
    double x, y, a, layer, rate, w, h;
    int flags;
    double px, py, rot, ox, oy, bw, bh, zoom, cx, cy;
    double fa;
    int fr;
} Sprite;

typedef struct {
    const double *r;        /* 14 numbers */
    int s;
} Row;

typedef struct {
    const double *spr;      /* stride 4: n0 n1 n2 n3 ; w = n2, h = n3 */
    int nspr;
    const double *rows;     /* stride 14 */
    int nrow;
} Pack;

typedef struct {
    Sprite S[67];
    Row *rows;
    int nrow;
    const Pack *P;
    int fade_mode;
    double fade_t, fade_rate;
    double rect_a, rect_x, rect_y, rect_w, rect_h, rect_c[3];
    int echo_on;
    double echo_s, echo_a;
    int echo_n;
    double echo_snap;
    double state, page, c8, c11;
    int finishing, done;
    double rotk;
} Inst;

static KSound *OUT;   /* where the running story's sounds go */
static void SE(double kind, double id);

static void show(Sprite *s) { s->hid = 0; }
static void hide(Sprite *s) { s->hid = 1; }
static void start_fade(Inst *I, int mode, double frames)
{ I->fade_mode = mode; I->fade_t = 0.0; I->fade_rate = 1.0 / frames; }

static void script(Inst *I, double now)
{
    static const int fadetab[4] = { 2, 3, 0, 1 };
    for (int i = 0; i < I->nrow; i++) {
        Row *R = &I->rows[i];
        const double *r = R->r;
        double op = r[0], si = r[1], pg = r[2], a0 = r[3], a1 = r[4];
        double x = r[5], y = r[6], p0 = r[7], p1 = r[8];
        double cr = r[9], cg = r[10], cb = r[11], layer = r[12], f6 = r[13];
        Sprite *s = &I->S[si < 0 ? 0 : (int)si];   /* -1: a row without a picture */
        if (op == 5.0) {
            if (R->s == 1) { if (now >= a1) { hide(s); R->s = 2; } }
            else if (R->s == 0 && a0 <= now) { s->layer = layer; s->a = 1.0; s->x = x; s->y = y; show(s); R->s = 1; }
        } else if (op == 6.0) {
            if (R->s == 1) { if (now >= a1) { if (I->page == pg) I->page = -1.0; R->s = 2; } }
            else if (R->s == 0 && a0 <= now) { I->page = pg - 1.0; R->s = 1; }
        } else if (op == 7.0) {
            if (R->s == 1) { if (now >= a1) { I->rect_a = 0.0; R->s = 2; } }
            else if (R->s == 0 && a0 <= now) {
                I->rect_x = x; I->rect_y = y; I->rect_w = p0; I->rect_h = p1;
                I->rect_c[0] = cr; I->rect_c[1] = cg; I->rect_c[2] = cb;
                I->rect_a = 1.0; R->s = 1;
            }
        } else if (op >= 8.0 && op <= 11.0) {
            if (R->s == 0 && a0 <= now) { start_fade(I, fadetab[(int)op - 8], 15.0 / f6); R->s = 1; }
        } else if (op == 12.0 || op == 13.0 || op == 14.0 || op == 15.0) {
            if (R->s == 0 && a0 <= now) {
                s->rate = f6;
                s->a = (op == 13.0) ? 1.0 : 0.0;
                s->flags |= (op == 14.0) ? 0x40 : ((op == 15.0) ? 0x20 : 0x10);
                if (op == 14.0) { s->ox = s->x; s->oy = s->y; s->bw = s->w; s->bh = s->h; s->zoom = 0.0; }
                show(s); R->s = 1;
            }
        } else if (op == 16.0) {
            if (R->s == 0 && a0 <= now) { I->echo_snap = 1.0; I->echo_on = 1; I->echo_s = 1.0; I->echo_a = 1.0; I->echo_n = 30; R->s = 1; }
        } else if (op == 17.0) {
            if (R->s == 0 && a0 <= now) { I->state = si; R->s = 1; }
        } else if (op == 18.0) {
            if (R->s == 0 && a0 <= now) { SE(1.0, si); R->s = 1; }
        } else if (op == 19.0) {
            if (R->s == 0 && a0 <= now) { SE(2.0, 0.0); R->s = 1; }
        } else if (op == 20.0) {
            if (R->s == 0 && a0 <= now) { SE(3.0, si); R->s = 1; }
        } else if (op == 21.0) {
            if (R->s == 0 && a0 <= now) R->s = 1;
        } else if (op == 24.0 || op == 25.0) {
            if (R->s == 0 && a0 <= now) {
                if (op == 24.0) { s->layer = layer; s->a = 1.0; s->x = x; s->y = y; }
                s->ox = (op == 24.0) ? x : s->x;
                s->oy = (op == 24.0) ? y : s->y;
                show(s); R->s = 1;
            } else if (R->s == 1) {
                if (now >= a1) { hide(s); R->s = 2; }
                else {
                    double u = (now - a0) / (a1 - a0);
                    if (op == 24.0) { s->x = x + (p0 - x) * u; s->y = y + (p1 - y) * u; }
                    else { s->x = s->ox + x * u; s->y = s->oy + y * u; }
                }
            }
        } else if (op == 26.0 || op == 27.0 || op == 28.0) {
            if (R->s == 0 && a0 <= now) {
                s->layer = layer; s->a = 1.0;
                if (op == 28.0) { s->x = 0.0; s->y = 0.0; } else { s->x = x; s->y = y; }
                s->cx = p0; s->cy = p1; s->bw = s->w; s->bh = s->h;
                show(s); R->s = 1;
            } else if (R->s == 1) {
                if (now >= a1) { hide(s); R->s = 2; }
                else {
                    double u = (now - a0) / (a1 - a0);
                    double k = (op == 26.0) ? 1.0 + u * f6
                             : ((op == 27.0) ? fmax(1.0, 1.2 - u * f6) : 0.5 + u * f6);
                    s->w = s->bw * k; s->h = s->bh * k;
                    s->x = s->cx - s->bw * 0.5 * k; s->y = s->cy - s->bh * 0.5 * k;
                    if (op == 28.0) { s->x += x * (k - 0.5); s->y += y * (k - 0.5); }
                }
            }
        } else if (op == 29.0) {
            if (R->s == 0 && a0 <= now) { show(s); R->s = 1; }
            if (R->s == 1 && now >= a1) { s->ox = s->x; s->oy = s->y; hide(s); R->s = 2; }
        }
    }
}

static void update(Sprite *s, const Pack *P)
{
    if (s->hid) return;
    if (s->flags & 2) {
        s->fa += 0.0625;
        if (s->fa >= 1.0) { s->fa -= 1.0; s->fr = (s->fr + 1) % 4; }
        int di = 9 + s->fr;
        if (di >= 0 && di < P->nspr) { s->di = di; s->w = P->spr[(size_t)di * 4 + 2]; s->h = P->spr[(size_t)di * 4 + 3]; }
        else s->di = -1;
    }
    if (s->flags & 0x10) {
        s->a += s->rate;
        if (s->rate < 0.0) { if (s->a < 0.0) s->a = 0.0; }
        else if (s->a >= 1.0) s->a = 1.0;
    }
    if (s->flags & 0x20) {
        s->a += s->rate;
        if ((s->rate < 0.0) ? (s->a < 0.0) : (s->a >= 1.0)) { s->a = (s->rate < 0.0) ? 0.0 : 1.0; s->rate = -s->rate; }
    }
    if (s->flags & 0x40) {
        s->a += s->rate; s->zoom += 0.01;
        s->w = s->bw * s->zoom; s->h = s->bh * s->zoom;
        s->x = s->ox - s->bw * 0.5 * s->zoom; s->y = s->oy - s->bh * 0.5 * s->zoom;
        if (s->rate >= 0.0) { if (s->a >= 1.0) { s->a = 1.0; s->rate = -s->rate; } }
        else if (s->a < 0.0) s->a = 0.0;
    }
}

static void ending(Inst *I)
{
    if (I->state == 0x17) {
        show(&I->S[9]); show(&I->S[21]); show(&I->S[42]);
        I->S[42].layer = 0.0; I->c8 = 0.0; I->page += 1.0; I->state = 0x18;
    } else if (I->state == 0x18) {
        I->c8 += 1.0;
        if (I->c8 == 160.0) I->page += 1.0;
        I->rotk += PI / 16.0; I->S[21].rot = I->rotk;
        I->c11 += 1.0;
        if (I->c11 > 0x220) { I->c11 = 0x220; if (!I->finishing) { start_fade(I, 3, 15.0); I->finishing = 1; } }
        I->S[42].x = -I->c11;
    }
}

static void tickfn(Inst *I, double now)
{
    if (I->state == 4.0) script(I, now); else ending(I);
    for (int i = 0; i < 67; i++) update(&I->S[i], I->P);
    if (I->fade_mode >= 0) {
        I->fade_t = fmin(1.0, I->fade_t + I->fade_rate);
        if ((I->fade_mode == 0 || I->fade_mode == 2) && I->fade_t >= 1.0) I->fade_mode = -1;
    }
    if (I->echo_on) {
        I->echo_s += 2.0 / 30.0; I->echo_a -= 1.0 / 30.0;
        I->echo_n -= 1;
        if (I->echo_n <= 0) I->echo_on = 0;
    }
    if (I->finishing && I->fade_t >= 1.0 && I->fade_mode == 3 && !I->done) I->done = 1;
}

static void skipfn(Inst *I)
{
    if (!I->finishing) { I->finishing = 1; start_fade(I, 3, 15.0); }
}

static Inst *make(const Pack *P)
{
    Inst *I = (Inst *)calloc(1, sizeof(Inst));
    I->P = P;
    for (int i = 0; i < 67; i++) {
        Sprite *s = &I->S[i];
        s->di = -1; s->hid = 1; s->a = 1.0; s->layer = 0.0; s->flags = 0; s->rate = 0.0;
        if (i < P->nspr) { s->di = i; s->w = P->spr[(size_t)i * 4 + 2]; s->h = P->spr[(size_t)i * 4 + 3]; }
        else { s->w = 0.0; s->h = 0.0; }
    }
    I->S[9].flags |= 2; I->S[9].x = 131.0; I->S[9].y = 91.0;
    I->S[21].px = 64.0; I->S[21].py = 64.0; I->S[21].x = 285.0; I->S[21].y = 160.0;
    I->rows = (Row *)malloc(sizeof(Row) * (size_t)(P->nrow > 0 ? P->nrow : 1));
    for (int i = 0; i < P->nrow; i++) { I->rows[i].r = P->rows + (size_t)i * 14; I->rows[i].s = 0; }
    I->nrow = P->nrow;
    I->fade_mode = -1; I->fade_t = 0.0; I->fade_rate = 0.0;
    I->rect_a = 0.0; I->rect_x = 0.0; I->rect_y = 0.0; I->rect_w = 0.0; I->rect_h = 0.0;
    I->rect_c[0] = I->rect_c[1] = I->rect_c[2] = 255.0;
    I->echo_on = 0; I->echo_s = 1.0; I->echo_a = 1.0; I->echo_n = 0; I->echo_snap = 0.0;
    I->state = 4.0; I->page = -1.0; I->c8 = 0.0; I->c11 = 0.0;
    I->finishing = 0; I->done = 0; I->rotk = 0.0;
    return I;
}

/* ---- loading, sound, drawing ---- */
struct KIntro { Inst *I; Pack P; char (*names)[24]; double *spr, *rows, *src; unsigned *tex; double (*size)[2]; unsigned bal, grab; int pack, n; double t, acc; };
static void SE(double kind, double id) {
  char n[24]; int i = (int)id; if (kind == 2) { ksound_bgm(OUT, NULL); return; }
  if (kind == 1) { if (i <= 2 || (i >= 4 && i <= 6)) snprintf(n, sizeof n, "KD_BGM_%02d", i); else snprintf(n, sizeof n, "BGM_ST%02d", i == 3 ? 0 : i <= 12 ? i - 6 : i - 5); ksound_bgm(OUT, n); return; }
  if (i <= 2) snprintf(n, sizeof n, "KD_SE_common_%02d", i); else if (i <= 5 && i > 3) snprintf(n, sizeof n, "KD_SE_oujih_%02d", i - 4); else if (i <= 29) snprintf(n, sizeof n, "KD_SE_game_%02d", i == 3 ? 21 : i <= 25 ? i - 6 : i + 1); else if (i == 81) strcpy(n, "KD_SE_game_20"); else if (i == 82 || i == 83) snprintf(n, sizeof n, "KD_SE_res_%02d", i - 82); else if (i >= 84 && i <= 86) strcpy(n, i == 84 ? "KD_SE_over_00" : i == 85 ? "KD_SE_over_00_2" : "KD_SE_over_01"); else return; ksound_se(OUT, n);
}
static const Node *get(const Node *o, const char *k) { size_t i; if (o && o->type == N_OBJ) for (i = 0; i < o->u.obj.n; i++) if (!strcmp(o->u.obj.kv[i].k, k)) return o->u.obj.kv[i].val; return NULL; }
static int len(const Node *n) { return n && n->type == N_ARR ? (int)n->u.arr.n : 0; }
static double num(const Node *n, int i) { return i < len(n) && n->u.arr.v[i]->type == N_NUM ? n->u.arr.v[i]->u.num : 0; }
KIntro *kintro_open(KDraw *D, KFiles *f, int pack) {
  size_t n; unsigned char *b = kfiles_read(f, "data/intro.json", &n); Parser p; Node *r; const Node *q, *s, *w; KIntro *K; char k[2]; int i, j; if (!b) return NULL; p.p = (const char *)b; p.end = p.p + n; p.depth = 0; r = parse_value(&p); free(b); k[0] = (char)('0' + pack); k[1] = 0; q = get(r, k); s = get(q, "sprites"); w = get(q, "rows"); if (!len(s) || !len(w)) { if (r) free_node(r); return NULL; }
  K = calloc(1, sizeof *K); K->pack = pack; K->n = K->P.nspr = len(s); K->P.nrow = len(w); K->spr = calloc((size_t)K->n * 4, sizeof(double)); K->src = calloc((size_t)K->n * 4, sizeof(double)); K->rows = calloc((size_t)K->P.nrow * 14, sizeof(double)); K->tex = calloc((size_t)K->n, sizeof *K->tex); K->size = calloc((size_t)K->n, sizeof *K->size); K->names = calloc((size_t)K->n, sizeof *K->names); K->P.spr = K->spr; K->P.rows = K->rows;
  for (i = 0; i < K->n; i++) { const Node *e = s->u.arr.v[i]; char t[64]; if (len(e) && e->u.arr.v[0]->type == N_STR) snprintf(K->names[i], sizeof K->names[i], "%s", e->u.arr.v[0]->u.str.s); for (j = 0; j < 4; j++) K->spr[i*4+j] = K->src[i*4+j] = num(e, j + 1);
    for (j = 0; j < i; j++) if (!strcmp(K->names[j], K->names[i])) break; if (j < i) { K->tex[i] = K->tex[j]; K->size[i][0] = K->size[j][0]; K->size[i][1] = K->size[j][1]; continue; }
    snprintf(t, sizeof t, "ui/OP%d/%s.png", pack, K->names[i]); K->tex[i] = kdraw_texture(D, f, t); b = kfiles_read(f, t, &n); if (b && n > 24) { K->size[i][0] = b[16] * 16777216.0 + b[17] * 65536.0 + b[18] * 256.0 + b[19]; K->size[i][1] = b[20] * 16777216.0 + b[21] * 65536.0 + b[22] * 256.0 + b[23]; } free(b); }
  for (i = 0; i < K->P.nrow; i++) for (j = 0; j < 14; j++) K->rows[i*14+j] = num(w->u.arr.v[i], j); free_node(r); K->bal = kdraw_texture(D, f, "ui/IMAGE/SYSBAL.png"); K->I = make(&K->P); return K;
}
void kintro_skip(KIntro *K) { skipfn(K->I); }
int kintro_step(KIntro *K, KSound *A, double dt) { OUT = A; K->t += dt * 1000; K->acc += dt; while (K->acc >= 1 / 30.0 - 1e-9 && !K->I->done) { K->acc -= 1 / 30.0; tickfn(K->I, K->t); } return K->I->done; }
void kintro_close(KIntro *K, KDraw *D) { int i, j; if (!K) return; for (i = 0; i < K->n; i++) { for (j = 0; j < i; j++) if (K->tex[j] == K->tex[i]) break; if (j == i) kdraw_forget(D, K->tex[i]); } kdraw_forget(D, K->bal); kdraw_forget(D, K->grab); free(K->I->rows); free(K->I); free(K->names); free(K->spr); free(K->src); free(K->rows); free(K->tex); free(K->size); free(K); }
static void rect(KDraw *D, double x, double y, double w, double h, double v, double a) { double p[8], c[4]; p[0] = p[6] = x; p[1] = p[3] = y; p[2] = p[4] = x + w; p[5] = p[7] = y + h; c[0] = c[1] = c[2] = v; c[3] = a; kdraw_shape(D, p, 4, c); }
static void sprite(const KIntro *K, KDraw *D, const Sprite *s) {
  double q[4]; const double *r; if (s->hid || s->di < 0 || s->a <= 0 || !K->tex[s->di]) return; r = K->src + s->di * 4; q[0] = r[0] / K->size[s->di][0]; q[1] = r[1] / K->size[s->di][1]; q[2] = r[2] / K->size[s->di][0]; q[3] = r[3] / K->size[s->di][1];
  if (s->rot != 0) kdraw_quad_turn(D, K->tex[s->di], q, s->x, s->y, s->w, s->h, s->px, s->py, s->rot); else { double d[4]; d[0] = s->x - s->px; d[1] = s->y - s->py; d[2] = s->w; d[3] = s->h; kdraw_quad(D, K->tex[s->di], q, d, fmin(1, s->a)); }
}
static void balloon(const KIntro *K, KDraw *D) {   /* corners and a plain tile from the sheet, in the colour of the row */
  const Inst *I = K->I; double l = floor(I->rect_x - I->rect_w / 2 + 0.5), t = floor(I->rect_y - I->rect_h / 2 + 0.5), r = l + I->rect_w, b = t + I->rect_h, w = I->rect_w, h = I->rect_h, c[4], T[9][8] = { {1,10,10,10}, {12,10,10,10}, {1,21,10,10}, {21,21,10,10}, {13,22,6,6}, {13,22,6,6}, {13,22,6,6}, {13,22,6,6}, {13,22,6,6} }, P[9][4]; float q[72]; int i, k;
#define AT(n, x, y, ww, hh) P[n][0] = x; P[n][1] = y; P[n][2] = ww; P[n][3] = hh
  AT(0, l - 10, t - 10, 10, 10); AT(1, r, t - 10, 10, 10); AT(2, l - 10, b, 10, 10); AT(3, r, b, 10, 10); AT(4, l, t - 10, w, 10); AT(5, l, b, w, 10); AT(6, l - 10, t, 10, h); AT(7, r, t, 10, h); AT(8, l, t, w, h); for (i = 0; i < 9; i++) for (k = 0; k < 4; k++) { q[i*8+k] = (float)P[i][k]; q[i*8+4+k] = (float)(T[i][k] / 32); } for (k = 0; k < 3; k++) c[k] = I->rect_c[k] / 255; c[3] = I->rect_a; if (K->bal) kdraw_glyphs(D, K->bal, q, 9, c);
}
void kintro_draw(KIntro *K, KDraw *D, KText *T, KStr *S, const int *view) {   /* on a page of 480 x 320; view: that page in pixels from the lower left, for the echo */
  static const int COUNT[4] = { 0, 16, 18, 16 }; Inst *I = K->I; int L, i, pg = (int)I->page; rect(D, 0, 0, 480, 320, 0, 1);
  for (L = 0; L < 10; L++) for (i = 66; i >= 0; i--) if (I->S[i].layer == L) sprite(K, D, &I->S[i]); if (I->rect_a > 0) balloon(K, D); sprite(K, D, &I->S[41]); sprite(K, D, &I->S[6]); sprite(K, D, &I->S[7]); rect(D, 0, 254, 480, 66, 0, 1);
  if (pg >= 0 && pg < COUNT[K->pack]) { char s[600]; const char *q; size_t n = 0; KStyle st = ktext_style(15, 1, 1, 1, 1); double h; kstr_pack(S, K->pack); for (q = kstr_get(S, "STORY_DEMO", pg); *q && n < sizeof s - 1; q++) if (*q != '&' && *q != '$' && *q != '#') s[n++] = *q; while (n && (s[n-1] == '\n' || s[n-1] == ' ')) n--; s[n] = 0; st.lead = 19; h = ktext_lines(T, s, 460, 15) * 19; ktext_draw(T, s, 10, 287 - h / 2, 460, &st, -1); }
  if (I->echo_on) { if (I->echo_snap > 0) { kdraw_forget(D, K->grab); K->grab = kdraw_grab(D, view[0], view[1], view[2], view[3]); I->echo_snap = 0; } if (K->grab) for (i = 4; i >= 1; i--) { static const double Q[4] = { 0, 1, 1, -1 }; double k = fmax(1, I->echo_s - i / 10.0), d[4]; d[0] = 240 - 240 * k; d[1] = 160 - 160 * k; d[2] = 480 * k; d[3] = 320 * k; kdraw_quad(D, K->grab, Q, d, fmax(0, I->echo_a) * 0.25); } }
  if (I->fade_mode >= 0) rect(D, 0, 0, 480, 320, I->fade_mode < 2 ? 1 : 0, I->fade_mode == 0 || I->fade_mode == 2 ? 1 - I->fade_t : I->fade_t);
}
