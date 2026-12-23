#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include <math.h>
#include <errno.h>

static const int32_t IMA_STEP[89] = {
     7,   8,   9,  10,  11,  12,  13,  14,  16,  17,  19,
    21,  23,  25,  28,  31,  34,  37,  41,  45,  50,  55,
    60,  66,  73,  80,  88,  97, 107, 118, 130, 143, 157,
   173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449,
   494, 544, 598, 658, 724, 796, 876, 963,1060,1166,1282,
  1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,
  4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,
 11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,
 32767
};
static const int32_t IMA_INDEX[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };

static void fail(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    printf("ERR ");
    vprintf(fmt, ap);
    printf("\n");
    va_end(ap);
    exit(1);
}

static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8)  | (uint32_t)p[3];
}

static void *xmalloc(size_t n)
{
    void *p = malloc(n ? n : 1);
    if (!p) fail("decodeCaf: out of memory");
    return p;
}

int main(int argc, char **argv)
{
    if (argc < 2) fail("decodeCaf: missing file argument");
    FILE *f = fopen(argv[1], "rb");
    if (!f) fail("decodeCaf: cannot open %s: %s", argv[1], strerror(errno));
    if (fseek(f, 0, SEEK_END) != 0) fail("decodeCaf: seek error");
    long long fsz = ftell(f);
    if (fsz < 0) fail("decodeCaf: size error");
    rewind(f);
    uint8_t *buf = (uint8_t *)xmalloc((size_t)fsz);
    size_t rd = fread(buf, 1, (size_t)fsz, f);
    fclose(f);
    if (rd != (size_t)fsz) fail("decodeCaf: read error");

    size_t len = rd;
    if (len < 8) fail("decodeCaf: file too small");

    int haveDesc = 0;
    double sampleRate = 0.0;
    uint8_t fmtTag[4] = { 0, 0, 0, 0 };
    uint32_t formatFlags = 0, bytesPerPacket = 0, framesPerPacket = 0;
    uint32_t channels = 0, bits = 0;
    long long audioOff = -1;
    size_t audioLen = 0;
    (void)bytesPerPacket; (void)framesPerPacket;

    size_t pos = 8;
    while (pos + 12 <= len) {
        uint32_t type = be32(buf + pos);
        int32_t hi = (int32_t)be32(buf + pos + 4);
        uint32_t lo = be32(buf + pos + 8);
        int64_t size = (int64_t)hi * (int64_t)4294967296LL + (int64_t)lo;
        size_t body = pos + 12;
        size_t bodyLen;
        if (size < 0) {
            if (type == 0x64617461u) bodyLen = len - body;
            else bodyLen = 0;
        } else {
            bodyLen = (size_t)size;
        }
        if (bodyLen > len - body) bodyLen = len - body;

        if (type == 0x64657363u) { /* 'desc' */
            if (!haveDesc) {
                if (bodyLen < 32) fail("decodeCaf: truncated desc chunk");
                uint64_t fb = 0;
                for (int i = 0; i < 8; i++) fb = (fb << 8) | (uint64_t)buf[body + i];
                double sr;
                memcpy(&sr, &fb, sizeof(sr));
                sampleRate = sr;
                memcpy(fmtTag, buf + body + 8, 4);
                formatFlags = be32(buf + body + 12);
                bytesPerPacket = be32(buf + body + 16);
                framesPerPacket = be32(buf + body + 20);
                channels = be32(buf + body + 24);
                bits = be32(buf + body + 28);
                haveDesc = 1;
            }
        } else if (type == 0x64617461u) { /* 'data' */
            if (audioOff < 0) {
                if (bodyLen < 4) fail("decodeCaf: truncated data chunk");
                audioOff = (long long)(body + 4);
                audioLen = bodyLen - 4;
            }
        }
        if (size < 0 && type != 0x64617461u) break;
        pos = body + bodyLen;
    }

    if (!haveDesc) fail("decodeCaf: missing desc chunk");
    if (audioOff < 0) fail("decodeCaf: missing data chunk");
    if (!(sampleRate > 0.0)) fail("decodeCaf: invalid sample rate");
    if (!(channels > 0)) fail("decodeCaf: invalid channel count");

    uint32_t formatID = be32(fmtTag);
    size_t frames = 0;
    int32_t **data = NULL;

    if (formatID == 0x6c70636du) { /* 'lpcm' */
        if (bits == 16) {
            frames = audioLen / ((size_t)channels * 2u);
            int little = (formatFlags & 2u) != 0;
            data = (int32_t **)xmalloc((size_t)channels * sizeof(int32_t *));
            for (size_t c = 0; c < channels; c++)
                data[c] = (int32_t *)xmalloc(frames * sizeof(int32_t));
            for (size_t i = 0; i < frames; i++) {
                const uint8_t *off = buf + (size_t)audioOff + i * (size_t)channels * 2u;
                for (size_t c = 0; c < channels; c++) {
                    int v;
                    if (little)
                        v = (int)(int16_t)((unsigned)off[c * 2] | ((unsigned)off[c * 2 + 1] << 8));
                    else
                        v = (int)(int16_t)(((unsigned)off[c * 2] << 8) | (unsigned)off[c * 2 + 1]);
                    data[c][i] = v;
                }
            }
        } else if (bits == 8) {
            frames = audioLen / (size_t)channels;
            data = (int32_t **)xmalloc((size_t)channels * sizeof(int32_t *));
            for (size_t c = 0; c < channels; c++)
                data[c] = (int32_t *)xmalloc(frames * sizeof(int32_t));
            for (size_t i = 0; i < frames; i++) {
                const uint8_t *off = buf + (size_t)audioOff + i * (size_t)channels;
                for (size_t c = 0; c < channels; c++) {
                    int v = (int)(int8_t)off[c];
                    data[c][i] = v * 256;
                }
            }
        } else {
            fail("decodeCaf: unsupported lpcm bit depth %u", bits);
        }
    } else if (formatID == 0x696d6134u) { /* 'ima4' */
        size_t groups = audioLen / ((size_t)channels * 34u);
        frames = groups * 64u;
        data = (int32_t **)xmalloc((size_t)channels * sizeof(int32_t *));
        int32_t *pred = (int32_t *)xmalloc((size_t)channels * sizeof(int32_t));
        int32_t *idx = (int32_t *)xmalloc((size_t)channels * sizeof(int32_t));
        memset(pred, 0, (size_t)channels * sizeof(int32_t));
        memset(idx, 0, (size_t)channels * sizeof(int32_t));
        for (size_t c = 0; c < channels; c++)
            data[c] = (int32_t *)xmalloc(frames * sizeof(int32_t));
        for (size_t g = 0; g < groups; g++) {
            for (size_t c = 0; c < channels; c++) {
                const uint8_t *src = buf + (size_t)audioOff + (g * channels + c) * 34u;
                int32_t *dst = data[c] + g * 64u;
                int header = ((int)src[0] << 8) | (int)src[1];
                int p9 = header >> 7;
                if (p9 > 255) p9 -= 512;
                int32_t pr = (int32_t)p9 << 7;
                int32_t ix = header & 0x7f;
                if (ix > 88) ix = 88;
                if (!(ix == idx[c] && abs((int)(pr - pred[c])) <= 0x7f)) {
                    idx[c] = ix;
                    pred[c] = pr;
                }
                pr = pred[c];
                ix = idx[c];
                for (int fr = 0; fr < 64; fr++) {
                    uint8_t b = src[2 + (fr >> 1)];
                    int nib = (fr & 1) ? (b >> 4) : (b & 0x0f);
                    int32_t step = IMA_STEP[ix];
                    int32_t diff = step >> 3;
                    if (nib & 4) diff += step;
                    if (nib & 2) diff += step >> 1;
                    if (nib & 1) diff += step >> 2;
                    if (nib & 8) pr -= diff; else pr += diff;
                    if (pr > 32767) pr = 32767;
                    else if (pr < -32768) pr = -32768;
                    ix += IMA_INDEX[nib & 7];
                    if (ix < 0) ix = 0;
                    else if (ix > 88) ix = 88;
                    dst[fr] = pr;
                }
                pred[c] = pr;
                idx[c] = ix;
            }
        }
    } else {
        printf("ERR decodeCaf: unsupported formatID \"");
        fwrite(fmtTag, 1, 4, stdout);
        printf("\"\n");
        return 1;
    }

    uint64_t h = 14695981039346656037ULL;
    for (size_t c = 0; c < channels; c++) {
        for (size_t i = 0; i < frames; i++) {
            int32_t v = data[c][i];
            if (v > 32767) v = 32767;
            else if (v < -32768) v = -32768;
            uint32_t u = (uint32_t)v & 0xffffu;
            h ^= (uint64_t)(u & 0xffu);
            h *= 1099511628211ULL;
            h ^= (uint64_t)((u >> 8) & 0xffu);
            h *= 1099511628211ULL;
        }
    }

    if (sampleRate == floor(sampleRate) && fabs(sampleRate) < 9.0e18)
        printf("%lld", (long long)sampleRate);
    else
        printf("%.17g", sampleRate);
    printf(" %u %llu %016llx\n", channels, (unsigned long long)frames,
           (unsigned long long)h);
    return 0;
}
