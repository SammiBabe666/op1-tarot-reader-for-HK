/* Raw DEFLATE decoder (RFC 1951) for the Tarot Oracle's art and text: stored, fixed and dynamic blocks.
 * Small and bounded: no allocation, every read and write is range-checked, about 1.3 KiB of tables on the stack.
 * Written for this plugin in the manner of the classic "tinf" design (canonical Huffman decode by code length counts).
 * Copyright (C) 2026 Nola Drift. GPL-3.0-or-later with the OP-1 firmware permission (see LICENSE). */
#pragma GCC optimize("no-tree-loop-distribute-patterns")      /* the firmware has no memcpy / memset */
#include "tarot.h"

typedef struct { uint16_t count[16], sym[288]; } huff_t;
typedef struct {
    const uint8_t *src, *end;
    uint32_t bits; int nbits;
    uint8_t *dst; uint32_t pos, cap;
    int err;
} inf_t;

static int getbit(inf_t *s)
{
    if (!s->nbits) {
        if (s->src >= s->end) { s->err = 1; return 0; }
        s->bits = *s->src++; s->nbits = 8;
    }
    int b = (int)(s->bits & 1);
    s->bits >>= 1; s->nbits--;
    return b;
}

static uint32_t getbits(inf_t *s, int n)
{
    uint32_t v = 0;
    for (int i = 0; i < n; i++) v |= (uint32_t)getbit(s) << i;
    return v;
}

static int build(huff_t *h, const uint8_t *len, int n)
{
    uint16_t offs[16];
    for (int i = 0; i < 16; i++) h->count[i] = 0;
    for (int i = 0; i < n; i++) h->count[len[i]]++;
    h->count[0] = 0;
    int left = 1;                                        /* over-subscribed sets are refused */
    for (int i = 1; i < 16; i++) { left <<= 1; left -= h->count[i]; if (left < 0) return -1; }
    offs[1] = 0;
    for (int i = 1; i < 15; i++) offs[i + 1] = (uint16_t)(offs[i] + h->count[i]);
    for (int i = 0; i < n; i++) if (len[i]) h->sym[offs[len[i]]++] = (uint16_t)i;
    return 0;
}

static int decode(inf_t *s, const huff_t *h)
{
    int code = 0, first = 0, index = 0;
    for (int l = 1; l < 16; l++) {
        code |= getbit(s);
        int c = h->count[l];
        if (code - first < c) return h->sym[index + code - first];
        index += c; first += c; first <<= 1; code <<= 1;
        if (s->err) return -1;
    }
    s->err = 1;
    return -1;
}

static const uint16_t lbase[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 };
static const uint8_t lextra[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
static const uint16_t dbase[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,
                                    4097,6145,8193,12289,16385,24577 };
static const uint8_t dextra[30] = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 };

static int codes(inf_t *s, const huff_t *lt, const huff_t *dt)
{
    for (;;) {
        int sym = decode(s, lt);
        if (s->err || sym < 0) return -1;
        if (sym < 256) {
            if (s->pos >= s->cap) return -1;
            s->dst[s->pos++] = (uint8_t)sym;
        } else if (sym == 256) {
            return 0;
        } else {
            sym -= 257;
            if (sym >= 29) return -1;
            uint32_t len = lbase[sym] + getbits(s, lextra[sym]);
            int ds = decode(s, dt);
            if (s->err || ds < 0 || ds >= 30) return -1;
            uint32_t dist = dbase[ds] + getbits(s, dextra[ds]);
            if (dist > s->pos || s->pos + len > s->cap) return -1;
            for (uint32_t i = 0; i < len; i++, s->pos++) s->dst[s->pos] = s->dst[s->pos - dist];
        }
    }
}

int tarot_inflate(const uint8_t *src, uint32_t srclen, uint8_t *dst, uint32_t dstlen)
{
    inf_t s;
    huff_t lt, dt;
    uint8_t len[320];
    s.src = src; s.end = src + srclen; s.bits = 0; s.nbits = 0; s.dst = dst; s.pos = 0; s.cap = dstlen; s.err = 0;
    int last;
    do {
        last = getbit(&s);
        int type = (int)getbits(&s, 2);
        if (s.err) return -1;
        if (type == 0) {                                 /* stored */
            s.nbits = 0;
            if (s.end - s.src < 4) return -1;
            uint32_t n = s.src[0] | (uint32_t)s.src[1] << 8, nn = s.src[2] | (uint32_t)s.src[3] << 8;
            s.src += 4;
            if ((n ^ 0xFFFF) != nn || (uint32_t)(s.end - s.src) < n || s.pos + n > s.cap) return -1;
            for (uint32_t i = 0; i < n; i++) s.dst[s.pos++] = *s.src++;
        } else if (type == 1) {                          /* fixed Huffman */
            int i = 0;
            for (; i < 144; i++) len[i] = 8;
            for (; i < 256; i++) len[i] = 9;
            for (; i < 280; i++) len[i] = 7;
            for (; i < 288; i++) len[i] = 8;
            build(&lt, len, 288);
            for (i = 0; i < 30; i++) len[i] = 5;
            build(&dt, len, 30);
            if (codes(&s, &lt, &dt)) return -1;
        } else if (type == 2) {                          /* dynamic Huffman */
            static const uint8_t order[19] = { 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15 };
            int nlen = (int)getbits(&s, 5) + 257, ndist = (int)getbits(&s, 5) + 1, ncode = (int)getbits(&s, 4) + 4;
            if (s.err || nlen > 286 || ndist > 30) return -1;
            for (int i = 0; i < 19; i++) len[i] = 0;
            for (int i = 0; i < ncode; i++) len[order[i]] = (uint8_t)getbits(&s, 3);
            if (build(&lt, len, 19)) return -1;
            int i = 0;
            while (i < nlen + ndist) {
                int sym = decode(&s, &lt), rep = 0, val = 0;
                if (s.err || sym < 0) return -1;
                if (sym < 16) { len[i++] = (uint8_t)sym; continue; }
                if (sym == 16) { if (!i) return -1; val = len[i - 1]; rep = 3 + (int)getbits(&s, 2); }
                else if (sym == 17) rep = 3 + (int)getbits(&s, 3);
                else rep = 11 + (int)getbits(&s, 7);
                if (i + rep > nlen + ndist) return -1;
                while (rep--) len[i++] = (uint8_t)val;
            }
            if (len[256] == 0) return -1;
            if (build(&lt, len, nlen) || build(&dt, len + nlen, ndist)) return -1;
            if (codes(&s, &lt, &dt)) return -1;
        } else {
            return -1;
        }
    } while (!last);
    return (int)s.pos;
}
