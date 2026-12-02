/* TAROT ORACLE core: the shuffle, card text access, the whole-reading synthesis and the Shift + T2 chord.
 * No firmware calls here, so the host tests (test/) run this file unchanged.
 * Copyright (C) 2026 Nola Drift. GPL-3.0-or-later with the OP-1 firmware permission (see LICENSE). */
#pragma GCC optimize("no-tree-loop-distribute-patterns")      /* the firmware has no memcpy / memset */
#include "tarot.h"

/* ---- randomness: xorshift32, stirred with the Blackfin cycle counter on every call ---- */
static uint32_t rng = 0x9E3779B9u;

static uint32_t cycles(void)
{
#ifdef OP1_HOST
    static uint32_t k;
    return k += 0x6D2B79F5u;
#else
    uint32_t c;
    __asm__ volatile ("%0 = CYCLES;" : "=d"(c));
    return c;
#endif
}

void tarot_seed(uint32_t s) { rng = s ? s : 0x9E3779B9u; }

uint32_t tarot_rand(void)
{
    uint32_t x = rng ^ (cycles() * 0x9E3779B1u);
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    if (!x) x = 0x2545F491u;
    rng = x;
    return x;
}

static uint32_t below(uint32_t n)                    /* uniform 0..n-1, no modulo bias (rejection) */
{
    uint32_t lim = 0xFFFFFFFFu - (0xFFFFFFFFu % n + 1) % n, v;
    do v = tarot_rand(); while (v > lim);
    return v % n;
}

/* three cards without replacement: the first three steps of a Fisher-Yates shuffle of the whole deck */
void tarot_draw(tarot_reading_t *r)
{
    uint8_t deck[TAROT_NCARDS];
    for (int i = 0; i < TAROT_NCARDS; i++) deck[i] = (uint8_t)i;
    for (int i = 0; i < 3; i++) {
        int j = i + (int)below((uint32_t)(TAROT_NCARDS - i));
        uint8_t t = deck[i]; deck[i] = deck[j]; deck[j] = t;
        r->card[i] = deck[i];
        r->rev[i] = (uint8_t)(tarot_rand() >> 31);
    }
    r->number++;
}

/* ---- card text ---- */
const char *tarot_field(const char *blob, int index)
{
    if (!blob) return "";
    while (index-- > 0) { while (*blob) blob++; blob++; }
    return blob;
}

const char *tarot_ofield(const char *blob, int reversed, int o)
{
    return tarot_field(blob, F_ORI + (reversed ? O_N : 0) + o);
}

int tarot_cat(char *out, int size, int len, const char *s)
{
    while (*s && len < size - 1) out[len++] = *s++;
    out[len] = 0;
    return len;
}

/* ---- synthesis ---- */
static int tone(const char *blob, int rev)
{
    char t = tarot_ofield(blob, rev, O_TONE)[0];
    return t == 'L' ? 0 : t == 'S' ? 1 : 2;
}

int tarot_synthesis(char *out, int size, const char *const blob[3], const tarot_reading_t *r)
{
    int pat = tone(blob[0], r->rev[0]) * 9 + tone(blob[1], r->rev[1]) * 3 + tone(blob[2], r->rev[2]);
    int var = (r->card[0] + 3 * r->card[1] + 7 * r->card[2] + r->rev[0] + r->rev[1] + r->rev[2]) & 1;
    const char *t = tarot_synth[pat][var];
    int len = 0;
    out[0] = 0;
    while (*t && len < size - 1) {
        if (t[0] == '{' && t[1] && t[2] == '}') {
            int k = t[1] == 'p' ? 0 : t[1] == 'n' ? 1 : 2;
            len = tarot_cat(out, size, len, tarot_ofield(blob[k], r->rev[k], O_THEME));
            t += 3;
        } else {
            out[len++] = *t++;
            out[len] = 0;
        }
    }
    return len;
}

/* the grey line of the synthesis view: the first rule that matches (data/synthesis.txt "Pattern notes") */
enum { N_MAJ3, N_REV3, N_SUIT3, N_MAJ2 = N_SUIT3 + 4, N_SUIT2, N_REV2 = N_SUIT2 + 4, N_ELEM };
int tarot_note(char *out, int size, const char *const blob[3], const tarot_reading_t *r)
{
    int count[5] = { 0, 0, 0, 0, 0 }, revs = r->rev[0] + r->rev[1] + r->rev[2];
    for (int i = 0; i < 3; i++) count[tarot_cards[r->card[i]].arcana]++;
    (void)blob;
    out[0] = 0;
    if (count[0] == 3) return tarot_cat(out, size, 0, tarot_notes[N_MAJ3]);
    if (revs == 3) return tarot_cat(out, size, 0, tarot_notes[N_REV3]);
    for (int s = 1; s < 5; s++) if (count[s] == 3) return tarot_cat(out, size, 0, tarot_notes[N_SUIT3 + s - 1]);
    if (count[0] == 2) return tarot_cat(out, size, 0, tarot_notes[N_MAJ2]);
    for (int s = 1; s < 5; s++) if (count[s] == 2) return tarot_cat(out, size, 0, tarot_notes[N_SUIT2 + s - 1]);
    if (revs == 2) return tarot_cat(out, size, 0, tarot_notes[N_REV2]);
    int len = 0;                                        /* three different elements: name them */
    for (int i = 0; i < 3; i++) {
        if (i) len = tarot_cat(out, size, len, " / ");
        len = tarot_cat(out, size, len, tarot_notes[N_ELEM + tarot_cards[r->card[i]].arcana]);
    }
    return len;
}

/* ---- Shift + T2 in clock mode ----
 * Oracle on screen: the press is consumed (the core would otherwise toggle the page away) and a reading is drawn.
 * Elsewhere in clock mode: the press goes on, the core opens the page, and the page draws when it is shown.
 * One reading per press: `fired` holds until T2 is released; a release is consumed only if its press was. */
int tarot_chord(tarot_chord_t *c, int code, int pressed, int shift, int mode, int visible, int *draw)
{
    *draw = 0;
    if (code != TAROT_KEY_T2) return CH_PASS;
    if (!pressed) {
        int sw = c->swallowed;
        c->t2_down = 0; c->fired = 0; c->swallowed = 0;
        return sw ? CH_CONSUME : CH_PASS;
    }
    c->t2_down = 1;
    if (!shift || mode != TAROT_MODE_CLOCK) return CH_PASS;
    if (c->fired) return c->swallowed ? CH_CONSUME : CH_PASS;   /* a repeated press without release: once only */
    c->fired = 1;
    *draw = 1;
    if (visible) { c->swallowed = 1; return CH_CONSUME; }
    return CH_PASS;
}

int tarot_steps(int32_t *acc, int delta)
{
    *acc += delta;
    int n = 0;
    while (*acc >= 1024) { *acc -= 1024; n++; }
    while (*acc <= -1024) { *acc += 1024; n--; }
    return n;
}
