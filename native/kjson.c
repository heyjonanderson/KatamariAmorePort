/* kjson.c - tiny JSON reader for a game port.
 *
 * Build:  gcc -O2 -Wall -Wextra -o kjson kjson.c
 *
 * Usage:
 *   kjson FILE get  PATH   print the value at PATH as compact JSON
 *   kjson FILE len  PATH   print element count (array) or key count (object)
 *   kjson FILE type PATH   print null|bool|number|string|array|object
 *
 * PATH is dot separated; a single "." means the root.
 * Parsing is linear in the file size; recursion depth equals JSON nesting
 * depth, which is capped at 64 levels.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_DEPTH 64

typedef struct Node Node;

enum { N_NULL, N_BOOL, N_NUM, N_STR, N_ARR, N_OBJ };

struct Node {
    int type;
    union {
        int b;
        double num;
        struct { char *s; size_t len; } str;
        struct { Node **v; size_t n, cap; } arr;
        struct { struct { char *k; size_t klen; Node *val; } *kv; size_t n, cap; } obj;
    } u;
};

static void die(const char *msg)
{
    fprintf(stderr, "kjson: %s\n", msg);
    exit(1);
}

static void *xmalloc(size_t n)
{
    void *p = malloc(n ? n : 1);
    if (!p) die("out of memory");
    return p;
}

static void *xrealloc(void *old, size_t n)
{
    void *p = realloc(old, n ? n : 1);
    if (!p) die("out of memory");
    return p;
}

static Node *new_node(int type)
{
    Node *n = xmalloc(sizeof *n);
    memset(n, 0, sizeof *n);
    n->type = type;
    return n;
}

/* ---- growable byte buffer ---- */

typedef struct { char *s; size_t len, cap; } Buf;

static void buf_push(Buf *b, char c)
{
    if (b->len + 1 > b->cap) {
        b->cap = b->cap ? b->cap * 2 : 64;
        b->s = xrealloc(b->s, b->cap);
    }
    b->s[b->len++] = c;
}

static void buf_utf8(Buf *b, unsigned long cp)
{
    if (cp < 0x80ul) {
        buf_push(b, (char)cp);
    } else if (cp < 0x800ul) {
        buf_push(b, (char)(0xC0ul | (cp >> 6)));
        buf_push(b, (char)(0x80ul | (cp & 0x3Ful)));
    } else if (cp < 0x10000ul) {
        buf_push(b, (char)(0xE0ul | (cp >> 12)));
        buf_push(b, (char)(0x80ul | ((cp >> 6) & 0x3Ful)));
        buf_push(b, (char)(0x80ul | (cp & 0x3Ful)));
    } else {
        buf_push(b, (char)(0xF0ul | (cp >> 18)));
        buf_push(b, (char)(0x80ul | ((cp >> 12) & 0x3Ful)));
        buf_push(b, (char)(0x80ul | ((cp >> 6) & 0x3Ful)));
        buf_push(b, (char)(0x80ul | (cp & 0x3Ful)));
    }
}

/* ---- parser ---- */

typedef struct {
    const char *p, *end;
    int depth;
} Parser;

static void skip_ws(Parser *ps)
{
    while (ps->p < ps->end) {
        char c = *ps->p;
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r')
            ps->p++;
        else
            break;
    }
}

static int hexval(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static unsigned long parse_hex4(Parser *ps)
{
    unsigned long v = 0;
    if (ps->p + 4 > ps->end) die("bad \\u escape");
    for (int i = 0; i < 4; i++) {
        int h = hexval(ps->p[i]);
        if (h < 0) die("bad \\u escape");
        v = v * 16ul + (unsigned long)h;
    }
    ps->p += 4;
    return v;
}

/* ps->p points at the opening quote. Returns a malloc'd buffer; *outlen is
 * the byte length (may contain embedded NULs). */
static char *parse_string(Parser *ps, size_t *outlen)
{
    ps->p++; /* opening quote */
    Buf b;
    b.s = NULL; b.len = 0; b.cap = 0;
    int closed = 0;

    while (ps->p < ps->end) {
        unsigned char c = (unsigned char)*ps->p++;
        if (c == '"') { closed = 1; break; }
        if (c < 0x20) die("control character in string");
        if (c == '\\') {
            if (ps->p >= ps->end) die("unterminated string");
            unsigned long cp;
            char e = *ps->p++;
            switch (e) {
            case '"':  cp = '"';  break;
            case '\\': cp = '\\'; break;
            case '/':  cp = '/';  break;
            case 'b':  cp = '\b'; break;
            case 'f':  cp = '\f'; break;
            case 'n':  cp = '\n'; break;
            case 'r':  cp = '\r'; break;
            case 't':  cp = '\t'; break;
            case 'u': {
                cp = parse_hex4(ps);
                if (cp >= 0xD800ul && cp <= 0xDBFFul) {
                    /* high surrogate: try to join a following low surrogate */
                    if (ps->p + 6 <= ps->end && ps->p[0] == '\\' && ps->p[1] == 'u') {
                        const char *save = ps->p;
                        ps->p += 2;
                        unsigned long lo = parse_hex4(ps);
                        if (lo >= 0xDC00ul && lo <= 0xDFFFul) {
                            cp = 0x10000ul + ((cp - 0xD800ul) << 10) + (lo - 0xDC00ul);
                        } else {
                            cp = 0xFFFDul;
                            ps->p = save; /* reparse the escape normally */
                        }
                    } else {
                        cp = 0xFFFDul;
                    }
                } else if (cp >= 0xD800ul && cp <= 0xDFFFul) {
                    cp = 0xFFFDul; /* lone low surrogate */
                }
                break;
            }
            default:
                die("invalid escape");
            }
            buf_utf8(&b, cp);
        } else {
            buf_push(&b, (char)c);
        }
    }
    if (!closed) die("unterminated string");
    buf_push(&b, '\0');
    *outlen = b.len - 1;
    return b.s;
}

static Node *parse_number(Parser *ps)
{
    const char *start = ps->p;

    if (ps->p < ps->end && *ps->p == '-')
        ps->p++;
    if (ps->p >= ps->end) die("bad number");
    if (*ps->p == '0') {
        ps->p++;
    } else if (*ps->p >= '1' && *ps->p <= '9') {
        while (ps->p < ps->end && *ps->p >= '0' && *ps->p <= '9')
            ps->p++;
    } else {
        die("bad number");
    }
    if (ps->p < ps->end && *ps->p == '.') {
        ps->p++;
        if (ps->p >= ps->end || *ps->p < '0' || *ps->p > '9')
            die("bad number");
        while (ps->p < ps->end && *ps->p >= '0' && *ps->p <= '9')
            ps->p++;
    }
    if (ps->p < ps->end && (*ps->p == 'e' || *ps->p == 'E')) {
        ps->p++;
        if (ps->p < ps->end && (*ps->p == '+' || *ps->p == '-'))
            ps->p++;
        if (ps->p >= ps->end || *ps->p < '0' || *ps->p > '9')
            die("bad number");
        while (ps->p < ps->end && *ps->p >= '0' && *ps->p <= '9')
            ps->p++;
    }

    char *endp;
    double v = strtod(start, &endp);
    if (endp != ps->p) die("bad number");

    Node *n = new_node(N_NUM);
    n->u.num = v;
    return n;
}

static Node *parse_value(Parser *ps);

static void arr_push(Node *n, Node *item)
{
    if (n->u.arr.n == n->u.arr.cap) {
        n->u.arr.cap = n->u.arr.cap ? n->u.arr.cap * 2 : 8;
        n->u.arr.v = xrealloc(n->u.arr.v, n->u.arr.cap * sizeof *n->u.arr.v);
    }
    n->u.arr.v[n->u.arr.n++] = item;
}

static void obj_push(Node *n, char *k, size_t klen, Node *val)
{
    if (n->u.obj.n == n->u.obj.cap) {
        n->u.obj.cap = n->u.obj.cap ? n->u.obj.cap * 2 : 8;
        n->u.obj.kv = xrealloc(n->u.obj.kv, n->u.obj.cap * sizeof *n->u.obj.kv);
    }
    n->u.obj.kv[n->u.obj.n].k = k;
    n->u.obj.kv[n->u.obj.n].klen = klen;
    n->u.obj.kv[n->u.obj.n].val = val;
    n->u.obj.n++;
}

static Node *parse_array(Parser *ps)
{
    if (++ps->depth > MAX_DEPTH) die("nesting too deep");
    ps->p++; /* [ */
    Node *n = new_node(N_ARR);
    skip_ws(ps);
    if (ps->p < ps->end && *ps->p == ']') {
        ps->p++;
        ps->depth--;
        return n;
    }
    for (;;) {
        arr_push(n, parse_value(ps));
        skip_ws(ps);
        if (ps->p >= ps->end) die("unterminated array");
        if (*ps->p == ',') { ps->p++; continue; }
        if (*ps->p == ']') { ps->p++; break; }
        die("expected , or ] in array");
    }
    ps->depth--;
    return n;
}

static Node *parse_object(Parser *ps)
{
    if (++ps->depth > MAX_DEPTH) die("nesting too deep");
    ps->p++; /* { */
    Node *n = new_node(N_OBJ);
    skip_ws(ps);
    if (ps->p < ps->end && *ps->p == '}') {
        ps->p++;
        ps->depth--;
        return n;
    }
    for (;;) {
        skip_ws(ps);
        if (ps->p >= ps->end || *ps->p != '"') die("expected string key");
        size_t klen;
        char *k = parse_string(ps, &klen);
        skip_ws(ps);
        if (ps->p >= ps->end || *ps->p != ':') die("expected : after key");
        ps->p++;
        Node *val = parse_value(ps);
        obj_push(n, k, klen, val);
        skip_ws(ps);
        if (ps->p >= ps->end) die("unterminated object");
        if (*ps->p == ',') { ps->p++; continue; }
        if (*ps->p == '}') { ps->p++; break; }
        die("expected , or } in object");
    }
    ps->depth--;
    return n;
}

static int lit_match(Parser *ps, const char *lit)
{
    size_t n = strlen(lit);
    if ((size_t)(ps->end - ps->p) >= n && memcmp(ps->p, lit, n) == 0) {
        ps->p += n;
        return 1;
    }
    return 0;
}

static Node *parse_value(Parser *ps)
{
    skip_ws(ps);
    if (ps->p >= ps->end) die("unexpected end of input");
    char c = *ps->p;
    if (c == '{') return parse_object(ps);
    if (c == '[') return parse_array(ps);
    if (c == '"') {
        Node *n = new_node(N_STR);
        n->u.str.s = parse_string(ps, &n->u.str.len);
        return n;
    }
    if (c == 't') {
        if (lit_match(ps, "true")) { Node *n = new_node(N_BOOL); n->u.b = 1; return n; }
        die("invalid literal");
    }
    if (c == 'f') {
        if (lit_match(ps, "false")) { Node *n = new_node(N_BOOL); n->u.b = 0; return n; }
        die("invalid literal");
    }
    if (c == 'n') {
        if (lit_match(ps, "null")) return new_node(N_NULL);
        die("invalid literal");
    }
    if (c == '-' || (c >= '0' && c <= '9')) return parse_number(ps);
    die("unexpected character");
    return NULL; /* not reached */
}

static void free_node(Node *n)
{
    if (!n) return;
    switch (n->type) {
    case N_STR:
        free(n->u.str.s);
        break;
    case N_ARR:
        for (size_t i = 0; i < n->u.arr.n; i++)
            free_node(n->u.arr.v[i]);
        free(n->u.arr.v);
        break;
    case N_OBJ:
        for (size_t i = 0; i < n->u.obj.n; i++) {
            free(n->u.obj.kv[i].k);
            free_node(n->u.obj.kv[i].val);
        }
        free(n->u.obj.kv);
        break;
    default:
        break;
    }
    free(n);
}

/* ---- main ---- */

#ifndef KJSON_LIB   /* the simulation includes this file for the parser only */

/* ---- path lookup ---- */

static Node *path_lookup(Node *root, const char *path)
{
    if (strcmp(path, ".") == 0)
        return root;

    Node *cur = root;
    const char *s = path;

    for (;;) {
        const char *dot = strchr(s, '.');
        size_t seglen = dot ? (size_t)(dot - s) : strlen(s);
        if (seglen == 0) die("empty path segment");

        if (cur->type == N_OBJ) {
            Node *found = NULL;
            for (size_t i = 0; i < cur->u.obj.n; i++) {
                if (cur->u.obj.kv[i].klen == seglen &&
                    memcmp(cur->u.obj.kv[i].k, s, seglen) == 0) {
                    found = cur->u.obj.kv[i].val;
                    break;
                }
            }
            if (!found) die("path not found");
            cur = found;
        } else if (cur->type == N_ARR) {
            size_t idx = 0;
            for (size_t i = 0; i < seglen; i++) {
                char c = s[i];
                if (c < '0' || c > '9') die("bad array index");
                if (idx < cur->u.arr.n)
                    idx = idx * 10 + (size_t)(c - '0');
            }
            if (idx >= cur->u.arr.n) die("array index out of range");
            cur = cur->u.arr.v[idx];
        } else {
            die("path not found");
        }

        if (!dot) break;
        s = dot + 1;
    }
    return cur;
}

/* ---- output ---- */

static void print_string(const char *s, size_t len)
{
    putchar('"');
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == '"')
            fputs("\\\"", stdout);
        else if (c == '\\')
            fputs("\\\\", stdout);
        else if (c < 0x20)
            printf("\\u%04x", (unsigned)c);
        else
            putchar(c);
    }
    putchar('"');
}

static void print_number(double v)
{
    if (v > -1e15 && v < 1e15 && v == (double)(long long)v) {
        printf("%lld", (long long)v);
        return;
    }
    char buf[64];
    snprintf(buf, sizeof buf, "%.15g", v);
    double back = strtod(buf, NULL);
    if (memcmp(&back, &v, sizeof v) != 0)
        snprintf(buf, sizeof buf, "%.17g", v);
    fputs(buf, stdout);
}

static void print_value(Node *n)
{
    switch (n->type) {
    case N_NULL:
        fputs("null", stdout);
        break;
    case N_BOOL:
        fputs(n->u.b ? "true" : "false", stdout);
        break;
    case N_NUM:
        print_number(n->u.num);
        break;
    case N_STR:
        print_string(n->u.str.s, n->u.str.len);
        break;
    case N_ARR:
        putchar('[');
        for (size_t i = 0; i < n->u.arr.n; i++) {
            if (i) putchar(',');
            print_value(n->u.arr.v[i]);
        }
        putchar(']');
        break;
    case N_OBJ:
        putchar('{');
        for (size_t i = 0; i < n->u.obj.n; i++) {
            if (i) putchar(',');
            print_string(n->u.obj.kv[i].k, n->u.obj.kv[i].klen);
            putchar(':');
            print_value(n->u.obj.kv[i].val);
        }
        putchar('}');
        break;
    }
}
int main(int argc, char **argv)
{
    if (argc != 4) {
        fprintf(stderr, "usage: %s FILE get|len|type PATH\n", argv[0]);
        return 1;
    }
    const char *filename = argv[1];
    const char *cmd = argv[2];
    const char *path = argv[3];

    FILE *f = fopen(filename, "rb");
    if (!f) die("cannot open file");
    if (fseek(f, 0, SEEK_END) != 0) die("cannot seek file");
    long sz = ftell(f);
    if (sz < 0) die("cannot size file");
    rewind(f);
    char *buf = xmalloc((size_t)sz + 1);
    size_t rd = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    if (rd != (size_t)sz) die("cannot read file");
    buf[sz] = '\0';

    Parser ps;
    ps.p = buf;
    ps.end = buf + (size_t)sz;
    ps.depth = 0;

    Node *root = parse_value(&ps);
    skip_ws(&ps);
    if (ps.p != ps.end) die("trailing characters after JSON");

    Node *n = path_lookup(root, path);

    if (strcmp(cmd, "get") == 0) {
        print_value(n);
        putchar('\n');
    } else if (strcmp(cmd, "len") == 0) {
        if (n->type == N_ARR)
            printf("%zu\n", n->u.arr.n);
        else if (n->type == N_OBJ)
            printf("%zu\n", n->u.obj.n);
        else
            die("len: value is not an array or object");
    } else if (strcmp(cmd, "type") == 0) {
        static const char *names[] = {
            "null", "bool", "number", "string", "array", "object"
        };
        printf("%s\n", names[n->type]);
    } else {
        die("unknown command (use get, len or type)");
    }

    free_node(root);
    free(buf);
    return 0;
}
#endif
