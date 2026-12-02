/* TAROT ORACLE: a three-card tarot reading for the original OP-1 running Hundekraft (kennel feature plugin).
 * Shared declarations: generated data (tarot_data.c), inflate, and the firmware-independent core (tarot_core.c).
 * Copyright (C) 2026 Nola Drift. GPL-3.0-or-later with the OP-1 firmware permission (see LICENSE). */
#ifndef TAROT_H
#define TAROT_H
#include <stdint.h>
#include "tarot_gen.h"

/* ---- generated data (tools/build_assets.py -> tarot_data.c) ---- */
typedef struct {
    uint8_t arcana;                 /* 0 major, 1 wands, 2 cups, 3 swords, 4 pentacles */
    uint16_t pal[TAROT_NCOL];       /* RGB565 palette of this card's art */
    uint32_t art_off, art_len;      /* raw DEFLATE of 4-bit pixels, TAROT_ART_W x TAROT_ART_H, row major */
    uint32_t text_off, text_len, text_raw;   /* raw DEFLATE of the card's NUL-separated strings */
} tarot_card_t;
extern const tarot_card_t tarot_cards[TAROT_NCARDS];
extern const uint8_t tarot_art[];
extern const uint8_t tarot_text[];
extern const char *const tarot_synth[27][2];
extern const char *const tarot_notes[TAROT_NNOTES];

#define TAROT_ART_BYTES (TAROT_ART_W * TAROT_ART_H / 2)

/* ---- inflate.c: raw DEFLATE (RFC 1951) -> bytes written, or -1 on bad or oversized input ---- */
int tarot_inflate(const uint8_t *src, uint32_t srclen, uint8_t *dst, uint32_t dstlen);

/* ---- card text: field order in each card's string block ---- */
enum { F_NAME, F_EXPLAIN, F_SYMBOL, F_LIGHT, F_SHADOW, F_ORI };     /* F_ORI: first oriented field */
enum { O_WORD, O_THEME, O_TONE, O_KW, O_GLANCE, O_REFLECT, O_ASK, O_PAST, O_PRESENT, O_FUTURE, O_N };
#define TAROT_NFIELDS (F_ORI + 2 * O_N)
const char *tarot_field(const char *blob, int index);               /* the index-th string of a block */
const char *tarot_ofield(const char *blob, int reversed, int o);    /* an oriented field */

/* ---- the reading ---- */
typedef struct {
    uint8_t card[3];                /* Past, Present, Future: three different cards */
    uint8_t rev[3];                 /* 1 = reversed */
    uint16_t number;                /* readings drawn since the page was first opened */
} tarot_reading_t;
uint32_t tarot_rand(void);          /* xorshift, re-seeded from the cycle counter on every call */
void tarot_seed(uint32_t s);
void tarot_draw(tarot_reading_t *r);/* three cards without replacement, each upright or reversed */

/* ---- synthesis: the whole reading in one sentence, and the grey pattern note ---- */
int tarot_synthesis(char *out, int size, const char *const blob[3], const tarot_reading_t *r);
int tarot_note(char *out, int size, const char *const blob[3], const tarot_reading_t *r);

/* ---- the shortcut: Shift + T2 in clock mode (one reading per press; release T2 to fire again) ---- */
#define TAROT_KEY_T2    0x07
#define TAROT_MODE_CLOCK 0x0C
typedef struct { uint8_t t2_down, swallowed, fired; } tarot_chord_t;
enum { CH_PASS = 0, CH_CONSUME = 1 };
/* returns CH_CONSUME when the event must not reach the core's pages; *draw = 1 when a new reading is wanted */
int tarot_chord(tarot_chord_t *c, int code, int pressed, int shift, int mode, int visible, int *draw);

/* ---- encoder steps: 1024 delta per detent ---- */
int tarot_steps(int32_t *acc, int delta);

/* ---- strings ---- */
int tarot_cat(char *out, int size, int len, const char *s);         /* append, returns the new length */
#endif
