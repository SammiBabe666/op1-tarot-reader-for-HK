/* TAROT ORACLE screen: clock mode T2 page (kennel kn_pages), drawn in code on the empty usbout.svg.
 * Card art: RGB565 pixels written straight into the raster (op1_panel_rows layout, as screens/soon.c), nearest-sampled
 * from 88 x 150 to whatever the running panel needs. Everything else: raster lines and firmware Text objects.
 * Threads: push / turn / the input filter run on the KeyHandler thread and only set state; all work (shuffle, inflate,
 * text layout, drawing) happens here on the Gfx thread in update(). No allocation; nothing runs while hidden.
 * Copyright (C) 2026 Nola Drift. GPL-3.0-or-later with the OP-1 firmware permission (see LICENSE). */
#pragma GCC optimize("no-tree-loop-distribute-patterns")      /* the firmware has no memcpy / memset */
#include "tarot.h"
#ifdef OP1_HOST
#include "../test/host_plat.h"
#else
#include "op1_synth.h"
#include "op1_feature.h"
#define SCREEN_TABLE    ((void *volatile *)0x01DF4E54)
#define CLOCK_SCREEN_ID 0x2A
#define CUR_MODE_ID     (*(volatile int *)0xFF907D58)
static int32_t *text_pos(void *t, int32_t *n)               /* Text +0x84 / +0x88: per-char x (units), as oblique.c */
{
    int32_t *p0 = *(int32_t **)((uint8_t *)t + 0x84), *p1 = *(int32_t **)((uint8_t *)t + 0x88);
    *n = (int32_t)(p1 - p0);
    return p0;
}
#endif

/* ---- colours: the firmware's encoder colours (the fourth is R246's red-orange) ---- */
static const uint8_t C_BLUE[4] = { 0x4D, 0x9E, 0xFF, 0xFF }, C_GREEN[4] = { 0x00, 0xED, 0x95, 0xFF },
                     C_WHITE[4] = { 0xFF, 0xFF, 0xFF, 0xFF }, C_ORANGE[4] = { 0xFF, 0x3A, 0x5D, 0xFF },
                     C_GREY[4] = { 0x7C, 0x79, 0x90, 0xFF }, C_DIM[4] = { 0x45, 0x43, 0x52, 0xFF },
                     C_LILAC[4] = { 0xDF, 0xD9, 0xFF, 0xFF };
static const uint8_t *const ENC[4] = { C_BLUE, C_GREEN, C_WHITE, C_ORANGE };

/* ---- state (written by the KeyHandler thread, read by Gfx) ---- */
enum { V_START, V_READING, V_FOCUS, V_REVEAL, V_SYNTH };
static volatile uint8_t view = V_START, sel = 1, depth = 0, facet = 0, back_view = V_READING;
static volatile uint8_t want_draw;                          /* a new reading was asked for */
static void *my_scr;
static int32_t acc[4];
static tarot_chord_t chord;

/* ---- the reading and its decoded cards (Gfx thread) ---- */
static tarot_reading_t rd;
static uint8_t art[3][TAROT_ART_BYTES];
static char blob[3][TAROT_TEXT_MAX];
static int16_t loaded[3] = { -1, -1, -1 };
static int32_t anim = -1;                                   /* audio blocks since the shuffle began, -1: none */
#define ANIM_END 760                                        /* ~1.1 s at 689 blocks / s */
#define FLIP_AT(i) (500 + 70 * (i))

static void load_card(int slot, int card)
{
    const tarot_card_t *c = &tarot_cards[card];
    if (loaded[slot] == card) return;
    if (tarot_inflate(tarot_art + c->art_off, c->art_len, art[slot], TAROT_ART_BYTES) != TAROT_ART_BYTES)
        for (int i = 0; i < TAROT_ART_BYTES; i++) art[slot][i] = 0;     /* never expected: blank rather than garbage */
    int n = tarot_inflate(tarot_text + c->text_off, c->text_len, (uint8_t *)blob[slot], TAROT_TEXT_MAX - 2);
    if (n < 0) n = 0;
    blob[slot][n] = 0; blob[slot][n + 1] = 0;
    loaded[slot] = (int16_t)card;
}

/* ---- text objects: built once at init, re-set only when the layout changes ---- */
enum {
    T_TITLE, T_WAIT, T_SHORT, T_HDR_L, T_HDR_R, T_STATUS, T_TOAST,
    T_LAB_G, T_LAB_D = T_LAB_G + 3, T_HINT = T_LAB_D + 3, T_FHINT = T_HINT + 4,
    T_F_POS = T_FHINT + 4, T_F_DEPTH, T_F_NAME, T_F_ORI, T_F_KW, T_F_BODY,
    T_R_FROM = T_F_BODY + 6, T_R_NAME, T_R_SUB, T_R_FACET, T_R_BODY, T_R_CLOSE = T_R_BODY + 4,
    T_S_WORDS, T_S_NOTE, T_S_BODY, T_MEASURE = T_S_BODY + 4, T_N
};
#define TLEN 80
static uint32_t txt[T_N][OP1_TEXT_SIZE / 4];
static char tbuf[T_N][TLEN];
static uint8_t tsize[T_N];
static const char *const POS[3] = { "past", "present", "future" };
static const char *const DEPTH[3] = { "glance", "reflection", "meditation" };
static const char *const FACET[5] = { "secret", "meaning", "symbol", "light", "shadow" };
static const int LAB_X[3] = { 52, 160, 268 }, CARD_X[3] = { 25, 133, 241 };

static void tctor(int i, int x, int y, int size, const uint8_t *c, int align)
{
    op1_text_ctor_a(txt[i], OP1_Q10(x), y, size, c, align);
    tsize[i] = (uint8_t)size;
    tbuf[i][0] = 0;
    op1_text_set(txt[i], tbuf[i]);
}
static void tset(int i, const char *s)
{
    int k = 0;
    for (; s[k] && k < TLEN - 1; k++) tbuf[i][k] = s[k];
    tbuf[i][k] = 0;
    op1_text_set(txt[i], tbuf[i]);
}
static void tdraw(void *r, int i)
{
    static const int32_t ident[9] = { 1024, 0, 0, 0, 1024, 0, 0, 0, 1024 };
    if (tbuf[i][0]) op1_text_draw(txt[i], r, ident);
}

/* greedy word wrap with the firmware's own glyph positions (the measure Text has the body size, 9) */
static int wrap(int first, int nslots, const char *s, int maxw)
{
    int32_t n, *p;
    tset(T_MEASURE, "");
    op1_text_set(txt[T_MEASURE], s);
    p = text_pos(txt[T_MEASURE], &n);
    int len = 0;
    while (s[len]) len++;
    if (n > len) n = len;
    int line = 0, start = 0;
    while (start < len && line < nslots) {
        while (s[start] == ' ') start++;
        int end = start, brk = -1;
        while (end < len) {
            int e = end;
            while (e < len && s[e] != ' ') e++;               /* the word ending at e */
            int w = (e - 1 < n ? p[e - 1] : p[n - 1]) - (start < n ? p[start] : 0) + 6;   /* + the last glyph */
            if (brk >= 0 && w > maxw) break;
            brk = e;
            end = e + 1;
            if (e - start >= TLEN - 2) break;
        }
        if (brk < 0) brk = len;
        int k = 0;
        for (int j = start; j < brk && k < TLEN - 1; j++) tbuf[first + line][k++] = s[j];
        tbuf[first + line][k] = 0;
        op1_text_set(txt[first + line], tbuf[first + line]);
        line++;
        start = brk;
    }
    for (int i = line; i < nslots; i++) tset(first + i, "");
    tbuf[T_MEASURE][0] = 0;
    return line;
}

static void init_text(void)
{
    tctor(T_TITLE, 160, 10, 14, C_LILAC, 1);
    tctor(T_WAIT, 160, 117, 9, C_GREY, 1);
    tctor(T_SHORT, 314, 130, 8, C_GREY, 2);
    tctor(T_HDR_L, 6, 5, 9, C_LILAC, 0);
    tctor(T_HDR_R, 314, 5, 9, C_GREY, 2);
    tctor(T_STATUS, 160, 116, 9, C_BLUE, 1);
    tctor(T_TOAST, 160, 62, 11, C_BLUE, 1);
    for (int i = 0; i < 3; i++) {
        tctor(T_LAB_G + i, LAB_X[i], 116, 9, C_GREEN, 1);
        tctor(T_LAB_D + i, LAB_X[i], 116, 9, C_GREY, 1);
    }
    for (int i = 0; i < 4; i++) {
        tctor(T_HINT + i, 17 + i * 79, 130, 9, ENC[i], 0);
        tctor(T_FHINT + i, 95 + i * 57, 130, 9, ENC[i], 0);
    }
    tctor(T_F_POS, 86, 5, 9, C_GREEN, 0);
    tctor(T_F_DEPTH, 314, 5, 9, C_WHITE, 2);
    tctor(T_F_NAME, 86, 16, 12, C_WHITE, 0);
    tctor(T_F_ORI, 86, 31, 9, C_GREY, 0);
    tctor(T_F_KW, 86, 43, 9, C_LILAC, 0);
    for (int i = 0; i < 6; i++) tctor(T_F_BODY + i, 86, 58 + 11 * i, 9, C_WHITE, 0);
    tctor(T_R_FROM, 46, 27, 9, C_GREY, 0);
    tctor(T_R_NAME, 46, 38, 12, C_WHITE, 0);
    tctor(T_R_SUB, 46, 52, 9, C_GREY, 0);
    tctor(T_R_FACET, 306, 27, 9, C_ORANGE, 2);
    for (int i = 0; i < 4; i++) tctor(T_R_BODY + i, 160, 76 + 12 * i, 9, C_WHITE, 1);
    tctor(T_R_CLOSE, 160, 126, 8, C_ORANGE, 1);
    tctor(T_S_WORDS, 160, 52, 8, C_GREY, 1);
    tctor(T_S_NOTE, 160, 62, 8, C_LILAC, 1);
    for (int i = 0; i < 4; i++) tctor(T_S_BODY + i, 160, 75 + 11 * i, 9, C_WHITE, 1);
    tctor(T_MEASURE, 0, -40, 9, C_WHITE, 0);
    tset(T_TITLE, "tarot oracle");
    tset(T_WAIT, "the deck is waiting");
    tset(T_SHORT, "shift + t2");
    tset(T_HDR_L, "tarot oracle");
    tset(T_R_FROM, "a secret from");
    tset(T_R_CLOSE, "push orange again to close");
    for (int i = 0; i < 3; i++) { tset(T_LAB_G + i, POS[i]); tset(T_LAB_D + i, POS[i]); }
}

/* the text of the current view, set when anything it shows has changed */
static uint32_t laid = 0xFFFFFFFFu;
static void layout(void)
{
    uint32_t key = view | sel << 4 | depth << 8 | facet << 12 | (uint32_t)rd.number << 16;
    if (key == laid) return;
    laid = key;
    static const char *const H_START[4] = { "draw", "", "", "" }, *const H_READ[4] = { "new", "pick", "depth", "reveal" },
                             *const H_WHOLE[4] = { "new", "whole", "", "reveal" }, *const H_FOCUS[4] = { "new", "back", "depth", "reveal" };
    const char *const *h = view == V_START ? H_START : sel == 3 ? H_WHOLE : H_READ;
    for (int i = 0; i < 4; i++) { tset(T_HINT + i, h[i]); tset(T_FHINT + i, H_FOCUS[i]); }
    char b[200];
    int n = tarot_cat(b, sizeof b, 0, "reading ");
    char d[6]; int k = 0; uint32_t v = rd.number;
    do { d[k++] = (char)('0' + v % 10); v /= 10; } while (v && k < 5);
    while (k) b[n++] = d[--k];
    b[n] = 0;
    tset(T_HDR_R, b);
    if (view == V_FOCUS || view == V_REVEAL) {
        int s = sel > 2 ? 1 : sel;
        const char *bl = blob[s];
        int rv = rd.rev[s];
        if (view == V_FOCUS) {
            tset(T_F_POS, POS[s]);
            tset(T_F_DEPTH, DEPTH[depth]);
            tset(T_F_NAME, tarot_field(bl, F_NAME));
            tset(T_F_ORI, rv ? "reversed" : "upright");
            tset(T_F_KW, tarot_ofield(bl, rv, O_KW));
            wrap(T_F_BODY, 6, tarot_ofield(bl, rv, depth == 0 ? O_GLANCE : depth == 1 ? O_REFLECT : O_ASK), 228);
        } else {
            tset(T_R_NAME, tarot_field(bl, F_NAME));
            n = tarot_cat(b, sizeof b, 0, POS[s]);
            n = tarot_cat(b, sizeof b, n, rv ? " - reversed" : " - upright");
            tset(T_R_SUB, b);
            tset(T_R_FACET, FACET[facet]);
            const char *f = facet == 0 ? tarot_ofield(bl, rv, O_PAST + s) : tarot_field(bl, F_EXPLAIN + facet - 1);
            wrap(T_R_BODY, 4, f, 288);
        }
    }
    if (view == V_SYNTH) {
        const char *const bl[3] = { blob[0], blob[1], blob[2] };
        n = 0;
        for (int i = 0; i < 3; i++) {
            if (i) n = tarot_cat(b, sizeof b, n, "  /  ");
            n = tarot_cat(b, sizeof b, n, tarot_ofield(bl[i], rd.rev[i], O_WORD));
        }
        tset(T_S_WORDS, b);
        tarot_note(b, sizeof b, bl, &rd);
        tset(T_S_NOTE, b);
        tarot_synthesis(b, sizeof b, bl, &rd);
        wrap(T_S_BODY, 4, b, 288);
    }
}

/* ---- drawing ---- */
static void *R;
static uint16_t *fb;
static int rows;                                             /* panel rows: 400, 376 or 320 */

static void ln(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t w, const uint8_t *c)   /* units Q10, width Q10 px */
{
    op1_pt a = { x0, y0 }, b = { x1, y1 };
    op1_raster_line(R, &a, &b, w, c);
}
#define U(v) OP1_Q10(v)
static void box(int x0, int y0, int x1, int y1, int32_t w, const uint8_t *c)
{
    ln(U(x0), U(y0), U(x1), U(y0), w, c); ln(U(x1), U(y0), U(x1), U(y1), w, c);
    ln(U(x1), U(y1), U(x0), U(y1), w, c); ln(U(x0), U(y1), U(x0), U(y0), w, c);
}
static void dot(int32_t x, int32_t y, const uint8_t *c)     /* Q10 units: a small square, ~4 units across */
{
    ln(x - 2048, y, x + 2048, y, 0x1000 * rows / 320, c);
}
static void ring(int32_t cx, int32_t cy, int32_t rx, int32_t ry, int32_t w, const uint8_t *c)   /* 16-gon, Q10 */
{
    static const int16_t co[17] = { 1024, 946, 724, 392, 0, -392, -724, -946, -1024, -946, -724, -392, 0, 392, 724, 946, 1024 };
    for (int i = 0; i < 16; i++) {
        int j = (i + 4) & 15, k = (i + 5) & 15;               /* sin = cos shifted a quarter */
        ln(cx + rx / 1024 * co[i], cy + ry / 1024 * co[j], cx + rx / 1024 * co[i + 1], cy + ry / 1024 * co[k], w, c);
    }
}

/* a card face: nearest sampling of the 88 x 150 art into the panel's pixels, clipped to x 2..318, y 3..138 */
static void card(int slot, int32_t xq, int32_t yq, int32_t wq, int dim, int rev)
{
    if (!fb || loaded[slot] < 0) return;
    const tarot_card_t *c = &tarot_cards[loaded[slot]];
    uint16_t pal[TAROT_NCOL];
    for (int i = 0; i < TAROT_NCOL; i++) {
        uint16_t p = c->pal[i];
        if (dim) p = (uint16_t)((((p >> 11) * 7 >> 4) << 11) | ((((p >> 5) & 63) * 7 >> 4) << 5) | ((p & 31) * 7 >> 4));
        pal[i] = p;
    }
    int x0 = (int)((int64_t)xq * rows / 320 >> 10), y0 = (int)((int64_t)yq * rows / 320 >> 10);
    int pw = (int)((int64_t)wq * rows / 320 >> 10), ph = pw * TAROT_ART_H / TAROT_ART_W;
    int cx0 = (2 * rows + 319) / 320, cx1 = 318 * rows / 320 - 1, cy0 = (3 * rows + 319) / 320, cy1 = 138 * rows / 320 - 1;
    const uint8_t *a = art[slot];
    for (int dx = 0; dx < pw; dx++) {
        int x = x0 + dx;
        if (x < cx0 || x > cx1) continue;
        int sx = dx * TAROT_ART_W / pw;
        if (rev) sx = TAROT_ART_W - 1 - sx;
        uint16_t *col = fb + (rows - 1 - x) * 256;
        for (int dy = 0; dy < ph; dy++) {
            int y = y0 + dy;
            if (y < cy0 || y > cy1) continue;
            int sy = dy * TAROT_ART_H / ph;
            if (rev) sy = TAROT_ART_H - 1 - sy;
            int i = sy * TAROT_ART_W + sx;
            uint8_t b = a[i >> 1];
            col[y] = pal[(i & 1) ? (b & 15) : (b >> 4)];
        }
    }
}
static int card_h(int w) { return w * TAROT_ART_H / TAROT_ART_W; }   /* units, rounded down */

/* a face-down card: lines only */
static void back(int x, int y, int w, int h, const uint8_t *edge)
{
    box(x, y, x + w, y + h, 0x600, edge);
    box(x + 3, y + 3, x + w - 3, y + h - 3, 0x400, C_DIM);
    int32_t cx = U(x) + U(w) / 2, cy = U(y) + U(h) / 2;
    for (int k = 1; k < (h - 6) / 9; k++) {
        int32_t yy = U(y + 3 + 9 * k);
        ln(cx - U(6), yy, cx, yy - U(4), 0x400, C_DIM); ln(cx, yy - U(4), cx + U(6), yy, 0x400, C_DIM);
        ln(cx + U(6), yy, cx, yy + U(4), 0x400, C_DIM); ln(cx, yy + U(4), cx - U(6), yy, 0x400, C_DIM);
    }
    ring(cx, cy, U(7), U(7), 0x500, edge);
    dot(cx, cy, edge);
}

static void hints(int first, int x0, int step)
{
    for (int i = 0; i < 4; i++)
        if (tbuf[first + i][0]) { dot(U(x0 + i * step - 6), U(133), ENC[i]); tdraw(R, first + i); }
}

static void eye(int cx, int cy)
{
    ring(U(cx), U(cy), U(14), U(5), 0x500, C_ORANGE);
    dot(U(cx), U(cy), C_ORANGE);
}

static void draw_start(void)
{
    tdraw(R, T_TITLE);
    ln(U(110), U(27), U(210), U(27), 0x400, C_DIM);
    for (int i = 0; i < 3; i++) back(160 + (i - 1) * 58 - 24, 36, 48, 78, i == 1 ? C_LILAC : C_GREY);
    tdraw(R, T_WAIT);
    tdraw(R, T_SHORT);
    hints(T_HINT, 17, 79);
}

static void header(void)
{
    tdraw(R, T_HDR_L);
    tdraw(R, T_HDR_R);
    ln(U(6), U(15) + 512, U(314), U(15) + 512, 0x400, C_DIM);
}

static void draw_anim(void)
{
    header();
    int t = anim;
    static const char *const ST[3] = { "cutting", "riffling", "dealing" };
    if (t < 200) {
        for (int i = 0; i < 5; i++) back(106 + i * (14 - t * 14 / 200) + i * 2, 22 + i * 2, 48, 78, C_GREY);
    } else if (t < 420) {
        int f = (t / 40) & 1;
        for (int i = 0; i < 7; i++) back(129 + ((i + f) & 1) * 14, 22 + i + i / 2, 48, 78, i == 6 ? C_BLUE : C_GREY);
    } else {
        for (int i = 0; i < 3; i++) {
            if (t >= FLIP_AT(i)) {
                card(i, U(CARD_X[i]), U(20), U(54), 0, rd.rev[i]);
            } else {
                int k = t - 420 > 80 ? 80 : t - 420;             /* dealt out from the centre */
                int x = 133 + (CARD_X[i] - 133) * k / 80;
                back(x + 3, 22, 48, 88, C_BLUE);
            }
        }
    }
    tset(T_STATUS, ST[t < 200 ? 0 : t < 420 ? 1 : 2]);
    tdraw(R, T_STATUS);
    if (t >= 420 && t < 620) tdraw(R, T_TOAST);
}

static void reversed_mark(int i, const uint8_t *c)            /* a small turned triangle right of the label */
{
    int32_t n, *p = text_pos(txt[(c == C_GREEN ? T_LAB_G : T_LAB_D) + i], &n);
    int32_t x = n > 0 ? U(p[n - 1]) + U(11) : U(LAB_X[i] + 30);
    ln(x - 2560, U(117), x + 2560, U(117), 0x500, c);
    ln(x - 2560, U(117), x, U(121) + 512, 0x500, c);
    ln(x + 2560, U(117), x, U(121) + 512, 0x500, c);
}

static void draw_reading(void)
{
    header();
    int h = card_h(54);
    for (int i = 0; i < 3; i++) {
        int on = sel == i || sel == 3;
        card(i, U(CARD_X[i]), U(20), U(54), !on, rd.rev[i]);
        if (sel == i) box(CARD_X[i] - 3, 17, CARD_X[i] + 57, 20 + h + 2, 0x600, C_GREEN);
        tdraw(R, (on ? T_LAB_G : T_LAB_D) + i);
        if (rd.rev[i]) reversed_mark(i, on ? C_GREEN : C_GREY);
    }
    if (sel == 3) {                                             /* the whole reading: Past -> Present -> Future */
        ln(U(25), U(112) + 512, U(295), U(112) + 512, 0x600, C_GREEN);
        for (int i = 0; i < 2; i++) {
            int32_t a = U(CARD_X[i] + 54 + 7), b = U(CARD_X[i + 1] - 7);
            ln(a, U(66), b, U(66), 0x500, C_GREEN);
            ln(b - U(4), U(62), b, U(66), 0x500, C_GREEN); ln(b - U(4), U(70), b, U(66), 0x500, C_GREEN);
        }
    }
    hints(T_HINT, 17, 79);
}

static void draw_focus(void)
{
    int s = sel > 2 ? 1 : sel;
    int h = card_h(70);
    card(s, U(6), U(5), U(70), 0, rd.rev[s]);
    box(4, 3, 78, 5 + h + 2, 0x600, C_GREEN);
    tdraw(R, T_F_POS);
    tdraw(R, T_F_DEPTH);
    {                                                          /* depth pips, left of the depth name */
        int32_t n, *p = text_pos(txt[T_F_DEPTH], &n);
        int32_t x = n > 0 ? U(p[0]) - U(26) : U(250);
        for (int i = 0; i < 3; i++) {
            if (i <= depth) dot(x + U(i * 8), U(8) + 512, C_WHITE);
            else ring(x + U(i * 8), U(8) + 512, U(2), U(2), 0x400, C_WHITE);
        }
    }
    tdraw(R, T_F_NAME);
    tdraw(R, T_F_ORI);
    {                                                          /* an arrow: up for upright, down for reversed */
        int32_t n, *p = text_pos(txt[T_F_ORI], &n);
        int32_t x = n > 0 ? U(p[n - 1]) + U(16) : U(150), t = U(31), b = U(37);
        if (rd.rev[s]) { int32_t k = t; t = b; b = k; }
        ln(x - U(3), b, x, t, 0x500, C_GREY); ln(x + U(3), b, x, t, 0x500, C_GREY);
    }
    tdraw(R, T_F_KW);
    ln(U(86), U(54) + 512, U(314), U(54) + 512, 0x400, C_DIM);
    for (int i = 0; i < 6; i++) tdraw(R, T_F_BODY + i);
    hints(T_FHINT, 95, 57);
}

static void draw_reveal(void)
{
    int s = sel > 2 ? 1 : sel;
    box(3, 3, 317, 138, 0x500, C_ORANGE);
    eye(160, 13);
    card(s, U(10), U(24), U(28), 0, rd.rev[s]);
    tdraw(R, T_R_FROM); tdraw(R, T_R_NAME); tdraw(R, T_R_SUB); tdraw(R, T_R_FACET);
    for (int i = 0; i < 5; i++) {
        int32_t x = U(270 + i * 8), y = U(56);
        if (i == facet) dot(x, y, C_ORANGE); else ring(x, y, U(2), U(2), 0x400, C_ORANGE);
    }
    for (int i = 0; i < 4; i++) tdraw(R, T_R_BODY + i);
    tdraw(R, T_R_CLOSE);
}

static void draw_synth(void)
{
    box(3, 3, 317, 138, 0x500, C_ORANGE);
    for (int i = 0; i < 3; i++) card(i, U(114 + 34 * i), U(6), U(24), 0, rd.rev[i]);
    tdraw(R, T_S_WORDS);
    tdraw(R, T_S_NOTE);
    for (int i = 0; i < 4; i++) tdraw(R, T_S_BODY + i);
    tdraw(R, T_R_CLOSE);
}

/* ---- screen callbacks ---- */
static void ta_init(void *scr)
{
    my_scr = scr;
    init_text();
}

static void ta_update(void *scr, int dt)
{
    if (want_draw) {                                         /* a new reading: shuffle, inflate the three cards */
        want_draw = 0;
        tarot_draw(&rd);
        for (int i = 0; i < 3; i++) load_card(i, rd.card[i]);
        anim = 0;
        if (view == V_START || view == V_REVEAL || view == V_SYNTH) view = V_READING;
        if (sel == 3 && view == V_FOCUS) sel = 1;
        laid = 0xFFFFFFFFu;
    }
    if (anim >= 0) { anim += dt > 0 ? dt : 1; if (anim >= ANIM_END) anim = -1; }
    layout();
    op1_screen_draw(scr, dt);                                /* the empty usbout.svg: a cleared frame */
    R = op1_raster();
#ifdef OP1_HOST
    fb = host_fb(); rows = host_rows();
#else
    fb = (uint16_t *)(uintptr_t)((const uint32_t *)R)[0];
    rows = op1_panel_rows(R);
#endif
    /* frame skip: the pixels written here are not seen by the core's hash; feed it what decides them */
    op1_screen_hash(scr, (uint32_t)view | (uint32_t)sel << 4 | (uint32_t)(anim < 0 ? 0xFFF : anim / 8) << 8
                         | (uint32_t)rd.number << 20 | (uint32_t)rd.card[0] << 24);
    op1_screen_hash(scr, (uint32_t)rd.card[1] | rd.card[2] << 8 | rd.rev[0] << 16 | rd.rev[1] << 17 | rd.rev[2] << 18
                         | (uint32_t)rows << 20);
    if (anim >= 0) draw_anim();
    else if (view == V_START) draw_start();
    else if (view == V_READING) draw_reading();
    else if (view == V_FOCUS) draw_focus();
    else if (view == V_REVEAL) draw_reveal();
    else draw_synth();
}

const op1_screen_t SCREEN_tarot = { ta_init, ta_update };

/* ---- controls (KeyHandler thread) ---- */
void tarot_push(int knob)
{
    if (knob < 0) {                                           /* the core has just shown the page */
        for (int i = 0; i < 4; i++) acc[i] = 0;
        return;
    }
    if (anim >= 0 && knob != 0) return;                       /* while dealing, only blue (a fresh shuffle) */
    switch (knob) {
    case 0:                                                   /* blue: a new reading */
        want_draw = 1;
        break;
    case 1:                                                   /* green: open the selected card / back */
        if (view == V_READING) { back_view = V_READING; view = sel == 3 ? V_SYNTH : V_FOCUS; }
        else if (view == V_FOCUS) view = V_READING;
        else if (view == V_REVEAL || view == V_SYNTH) view = back_view;
        break;
    case 3:                                                   /* orange: the secret / close */
        if (view == V_READING || view == V_FOCUS) {
            back_view = view;
            if (sel == 3) view = V_SYNTH; else { facet = 0; view = V_REVEAL; }
        } else if (view == V_REVEAL || view == V_SYNTH) {
            view = back_view;
        }
        break;
    default:                                                  /* white push: no action */
        break;
    }
}

void tarot_turn(int knob, int delta)
{
    if (knob < 0 || knob > 3) return;
    int n = tarot_steps(&acc[knob], delta);
    if (!n || anim >= 0 || view == V_START) return;
    if (knob == 1 && (view == V_READING || view == V_FOCUS)) {   /* green: Past / Present / Future (/ Whole) */
        int max = view == V_READING ? 3 : 2, s = sel + n;
        sel = (uint8_t)(s < 0 ? 0 : s > max ? max : s);
    } else if (knob == 2 && (view == V_READING || view == V_FOCUS)) {   /* white: depth */
        int d = depth + n;
        depth = (uint8_t)(d < 0 ? 0 : d > 2 ? 2 : d);
    } else if (knob == 3 && view == V_REVEAL) {                 /* orange: the facet, round */
        int f = (facet + n) % 5;
        facet = (uint8_t)(f < 0 ? f + 5 : f);
    }
}

/* the input filter: Shift + T2 in clock mode */
int tarot_input_key(int code, int pressed, int shift, int mode)
{
    int visible = mode == TAROT_MODE_CLOCK && my_scr && SCREEN_TABLE[CLOCK_SCREEN_ID] == my_scr, draw = 0;
    int r = tarot_chord(&chord, code, pressed, shift, mode, visible, &draw);
    if (draw) want_draw = 1;                                 /* drawn when the page is (next) on screen */
    return r;
}
