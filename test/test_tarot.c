/* Host tests for the Tarot Oracle (simulated: the plugin's own C code with fake firmware calls; NOT hardware).
 *   make -C test        (or: see test/Makefile)
 * Covers: data integrity, the shuffle, the Shift + T2 chord, encoder flows, text fit for every card / orientation /
 * position / depth / facet and for synthesis, plus screenshot scenarios for tools/render_host.py. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/tarot_screen.c"

void host_record(const char *path);
void host_dump_fb(const char *path);
extern uint32_t host_hash;

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void frame(int dt) { ta_update(my_scr, dt); }
static void settle(void) { for (int i = 0; i < 40; i++) frame(30); }   /* past the deal animation */

static void joined(int first, int n, char *out)
{
    out[0] = 0;
    for (int i = 0; i < n; i++) if (tbuf[first + i][0]) { if (out[0]) strcat(out, " "); strcat(out, tbuf[first + i]); }
}
static void norm(const char *s, char *o)          /* collapse spaces */
{
    int k = 0, sp = 0;
    while (*s == ' ') s++;
    for (; *s; s++) { if (*s == ' ') { sp = 1; continue; } if (sp && k) o[k++] = ' '; sp = 0; o[k++] = *s; }
    o[k] = 0;
}
static int fits(int first, int n, const char *text, int maxw)
{
    char a[600], b[600], c[600];
    joined(first, n, a); norm(a, b); norm(text, c);
    if (strcmp(b, c)) return 0;                     /* something did not fit in the lines */
    for (int i = 0; i < n; i++) {
        int32_t k, *p = text_pos(txt[first + i], &k);
        if (k && p[k - 1] - p[0] + 6 > maxw + 1) return 0;
    }
    return 1;
}

static void test_data(void)
{
    static uint8_t a[TAROT_ART_BYTES];
    static char t[TAROT_TEXT_MAX];
    for (int c = 0; c < TAROT_NCARDS; c++) {
        const tarot_card_t *k = &tarot_cards[c];
        CHECK(tarot_inflate(tarot_art + k->art_off, k->art_len, a, sizeof a) == TAROT_ART_BYTES, "art of card %d", c);
        int n = tarot_inflate(tarot_text + k->text_off, k->text_len, (uint8_t *)t, sizeof t);
        CHECK(n == (int)k->text_raw, "text of card %d: %d vs %u", c, n, k->text_raw);
        int fields = 0;
        for (int i = 0; i < n; i++) fields += t[i] == 0;
        CHECK(fields == TAROT_NFIELDS, "card %d has %d fields", c, fields);
        for (int f = 0; f < TAROT_NFIELDS; f++) CHECK(tarot_field(t, f)[0], "card %d field %d empty", c, f);
        for (int o = 0; o < 2; o++) { char tone = tarot_ofield(t, o, O_TONE)[0]; CHECK(tone == 'L' || tone == 'S' || tone == 'T', "tone"); }
    }
    uint8_t bad[3] = { 0xFF, 0xFF, 0xFF };
    CHECK(tarot_inflate(bad, 3, a, sizeof a) < 0, "garbage input is refused");
    CHECK(tarot_inflate(tarot_art, tarot_cards[0].art_len, a, 100) < 0, "oversized output is refused");
}

static void test_shuffle(void)
{
    tarot_reading_t r = { { 0 }, { 0 }, 0 }, prev;
    static int seen[TAROT_NCARDS][3];
    int revs = 0, same = 0, N = 200000;
    tarot_seed(12345);
    for (int i = 0; i < N; i++) {
        prev = r;
        tarot_draw(&r);
        CHECK(r.card[0] != r.card[1] && r.card[0] != r.card[2] && r.card[1] != r.card[2], "duplicate card in a reading");
        for (int k = 0; k < 3; k++) { CHECK(r.card[k] < TAROT_NCARDS, "card index"); seen[r.card[k]][k]++; revs += r.rev[k]; }
        if (i && !memcmp(prev.card, r.card, 3)) same++;
        if (fails > 20) return;
    }
    double exp = N / (double)TAROT_NCARDS, chi = 0;
    int mn = N, mx = 0;
    for (int c = 0; c < TAROT_NCARDS; c++) for (int k = 0; k < 3; k++) {
        double d = seen[c][k] - exp; chi += d * d / exp;
        if (seen[c][k] < mn) mn = seen[c][k];
        if (seen[c][k] > mx) mx = seen[c][k];
    }
    /* 3 x 77 degrees of freedom: mean 231, sd ~21.5; anything under 360 is comfortably uniform */
    CHECK(chi < 360, "card x position frequencies not uniform: chi2 %.1f", chi);
    CHECK(revs > N * 3 * 0.48 && revs < N * 3 * 0.52, "reversed share %d of %d", revs, N * 3);
    CHECK(same < 5, "%d consecutive identical readings", same);
    printf("shuffle: %d readings, chi2 %.1f (dof 231), per card/position %d..%d (expect %.0f), reversed %.3f, repeats %d\n",
           N, chi, mn, mx, exp, revs / (3.0 * N), same);
}

static void test_chord(void)
{
    tarot_chord_t c = { 0, 0, 0 };
    int d;
    /* visible: Shift + T2 draws once, consumes press and release */
    CHECK(tarot_chord(&c, 0x07, 1, 1, 0x0C, 1, &d) == CH_CONSUME && d == 1, "shift+t2 on the oracle");
    CHECK(tarot_chord(&c, 0x07, 1, 1, 0x0C, 1, &d) == CH_CONSUME && d == 0, "held: a repeated press does not draw");
    CHECK(tarot_chord(&c, 0x07, 0, 1, 0x0C, 1, &d) == CH_CONSUME && d == 0, "release consumed with its press");
    CHECK(tarot_chord(&c, 0x07, 1, 1, 0x0C, 1, &d) == CH_CONSUME && d == 1, "release and press again: draws again");
    tarot_chord(&c, 0x07, 0, 0, 0x0C, 1, &d);
    /* not visible, clock mode: draw requested, press passes on (the core opens the page) */
    CHECK(tarot_chord(&c, 0x07, 1, 1, 0x0C, 0, &d) == CH_PASS && d == 1, "shift+t2 elsewhere in clock opens + draws");
    CHECK(tarot_chord(&c, 0x07, 0, 1, 0x0C, 1, &d) == CH_PASS && d == 0, "its release passes on too");
    /* not the chord */
    CHECK(tarot_chord(&c, 0x07, 1, 0, 0x0C, 1, &d) == CH_PASS && d == 0, "t2 alone: the core's toggle");
    tarot_chord(&c, 0x07, 0, 0, 0x0C, 1, &d);
    CHECK(tarot_chord(&c, 0x06, 1, 1, 0x0C, 1, &d) == CH_PASS && d == 0, "shift+t1: untouched");
    CHECK(tarot_chord(&c, 0x00, 1, 1, 0x0C, 1, &d) == CH_PASS && d == 0, "shift+help: untouched (oblique)");
    for (int m = 0; m < 0x20; m++) if (m != 0x0C) {
        CHECK(tarot_chord(&c, 0x07, 1, 1, m, 0, &d) == CH_PASS && d == 0, "shift+t2 in mode %#x untouched", m);
        tarot_chord(&c, 0x07, 0, 1, m, 0, &d);
    }
    /* T2 pressed first, then Shift: no draw (Shift + T2 means Shift held when T2 goes down) */
    CHECK(tarot_chord(&c, 0x07, 1, 0, 0x0C, 1, &d) == CH_PASS && d == 0, "t2 before shift");
    tarot_chord(&c, 0x07, 0, 1, 0x0C, 1, &d);
}

static void open_page(void) { host_screen_table[CLOCK_SCREEN_ID] = my_scr; host_mode = 0x0C; tarot_push(-1); }

static void test_flow(void)
{
    open_page();
    frame(10);
    CHECK(view == V_START, "startup view first");
    tarot_turn(1, 1024); tarot_turn(2, 1024); frame(10);
    CHECK(view == V_START && sel == 1 && depth == 0, "turns do nothing before the first reading");
    tarot_push(0); frame(10);
    CHECK(anim >= 0 && rd.number == 1, "blue draws and animates");
    tarot_push(1); frame(10);
    CHECK(view == V_READING, "green ignored while dealing");
    settle();
    CHECK(anim < 0 && view == V_READING, "reading after the deal");
    tarot_reading_t keep = rd;
    tarot_turn(1, 512); frame(10); CHECK(sel == 1, "half a detent: no move");
    tarot_turn(1, 512); frame(10); CHECK(sel == 2, "a full detent: next position");
    tarot_turn(1, 4096); frame(10); CHECK(sel == 3, "green stops at WHOLE");
    tarot_turn(1, -1024 * 9); frame(10); CHECK(sel == 0, "and at PAST");
    tarot_turn(2, 1024); frame(10); CHECK(depth == 1, "white: depth");
    tarot_turn(2, 1024 * 5); frame(10); CHECK(depth == 2, "depth stops at meditation");
    CHECK(!memcmp(&keep, &rd, sizeof rd), "depth and selection never change the cards");
    tarot_push(1); frame(10); CHECK(view == V_FOCUS, "green push opens the card");
    tarot_turn(1, 1024 * 8); frame(10); CHECK(sel == 2, "in focus, green moves among the three cards only");
    tarot_push(3); frame(10); CHECK(view == V_REVEAL && facet == 0, "orange: the secret");
    tarot_turn(3, -1024); frame(10); CHECK(facet == 4, "orange turn wraps round the five facets");
    tarot_push(3); frame(10); CHECK(view == V_FOCUS, "orange again closes, back where it was");
    tarot_push(1); frame(10); CHECK(view == V_READING, "green push: back to the reading");
    tarot_turn(1, 1024); frame(10); CHECK(sel == 3, "whole reading");
    tarot_push(3); frame(10); CHECK(view == V_SYNTH, "orange on the whole: the synthesis");
    tarot_push(3); frame(10); CHECK(view == V_READING, "closes");
    tarot_push(1); frame(10); CHECK(view == V_SYNTH, "green push on the whole: the synthesis too");
    tarot_push(1); frame(10); CHECK(view == V_READING, "green closes it");
    CHECK(!memcmp(&keep, &rd, sizeof rd), "navigation never changes the cards");
    /* the chord while visible */
    uint16_t n = rd.number;
    CHECK(tarot_input_key(0x07, 1, 1, 0x0C) == 1, "shift+t2 consumed on the oracle");
    frame(10);
    CHECK(rd.number == n + 1, "shift+t2 drew a new reading");
    tarot_input_key(0x07, 1, 1, 0x0C); frame(10);
    CHECK(rd.number == n + 1, "holding: no second reading");
    tarot_input_key(0x07, 0, 1, 0x0C);
    settle();
    /* the chord while the page is hidden (another clock page on screen) */
    host_screen_table[CLOCK_SCREEN_ID] = (void *)&fails;
    CHECK(tarot_input_key(0x07, 1, 1, 0x0C) == 0, "hidden: press passes to the core");
    tarot_input_key(0x07, 0, 1, 0x0C);
    open_page(); frame(10);
    CHECK(rd.number == n + 2, "the page drew when it was shown");
    settle();
    /* blue from deep views returns to the reading */
    tarot_push(1); frame(10); tarot_push(3); frame(10);
    tarot_push(0); settle();
    CHECK(view == V_READING, "a new reading from the secret view lands on the reading");
}

static void test_fit(void)
{
    open_page();
    int worst_lines[4] = { 0 };
    for (int c = 0; c < TAROT_NCARDS; c++) for (int o = 0; o < 2; o++) for (int p = 0; p < 3; p++) {
        rd.card[p] = (uint8_t)c; rd.rev[p] = (uint8_t)o; loaded[p] = -1; load_card(p, c);
        sel = (uint8_t)p; anim = -1;
        const char *bl = blob[p];
        view = V_FOCUS;
        for (int d = 0; d < 3; d++) {
            depth = (uint8_t)d; laid = ~0u; layout();
            const char *t = tarot_ofield(bl, o, d == 0 ? O_GLANCE : d == 1 ? O_REFLECT : O_ASK);
            CHECK(fits(T_F_BODY, 6, t, 228), "%s %s depth %d does not fit: %s", tarot_field(bl, 0), o ? "rev" : "up", d, t);
            int32_t k; text_pos(txt[T_F_KW], &k);
            int32_t *q = text_pos(txt[T_F_KW], &k);
            CHECK(!k || q[k - 1] + 6 <= 314, "%s keywords too wide", tarot_field(bl, 0));
            q = text_pos(txt[T_F_NAME], &k);
            CHECK(!k || q[k - 1] + 8 <= 314, "%s name too wide", tarot_field(bl, 0));
            for (int l = 0; l < 6; l++) if (tbuf[T_F_BODY + l][0] && l + 1 > worst_lines[d]) worst_lines[d] = l + 1;
        }
        view = V_REVEAL;
        for (int f = 0; f < 5; f++) {
            facet = (uint8_t)f; laid = ~0u; layout();
            const char *t = f == 0 ? tarot_ofield(bl, o, O_PAST + p) : tarot_field(bl, F_EXPLAIN + f - 1);
            CHECK(fits(T_R_BODY, 4, t, 288), "%s %s %s facet %d does not fit: %s", tarot_field(bl, 0), o ? "rev" : "up", POS[p], f, t);
            for (int l = 0; l < 4; l++) if (tbuf[T_R_BODY + l][0] && l + 1 > worst_lines[3]) worst_lines[3] = l + 1;
            int32_t k, *q = text_pos(txt[T_R_SUB], &k);
            CHECK(!k || q[k - 1] < 268, "%s reveal subtitle runs into the facet dots", tarot_field(bl, 0));
        }
        if (fails > 30) return;
    }
    printf("fit: lines used at most: glance %d, reflection %d, meditation %d (of 6), secret/facets %d (of 4)\n",
           worst_lines[0], worst_lines[1], worst_lines[2], worst_lines[3]);
    /* synthesis over many random readings, every tone pattern */
    int pats[27] = { 0 }, maxl = 0;
    view = V_SYNTH; sel = 3;
    for (int i = 0; i < 20000; i++) {
        tarot_draw(&rd);
        for (int k = 0; k < 3; k++) load_card(k, rd.card[k]);
        laid = ~0u; layout();
        char s[300]; const char *const bl[3] = { blob[0], blob[1], blob[2] };
        tarot_synthesis(s, sizeof s, bl, &rd);
        CHECK(!strstr(s, "{"), "unfilled slot: %s", s);
        CHECK(fits(T_S_BODY, 4, s, 288), "synthesis does not fit: %s", s);
        int32_t k, *q = text_pos(txt[T_S_WORDS], &k);
        CHECK(!k || (q[0] >= 6 && q[k - 1] <= 312), "synthesis words too wide: %s", tbuf[T_S_WORDS]);
        int l = 0; for (int j = 0; j < 4; j++) if (tbuf[T_S_BODY + j][0]) l = j + 1;
        if (l > maxl) maxl = l;
        int t[3]; for (int k2 = 0; k2 < 3; k2++) { char c2 = tarot_ofield(bl[k2], rd.rev[k2], O_TONE)[0]; t[k2] = c2 == 'L' ? 0 : c2 == 'S' ? 1 : 2; }
        pats[t[0] * 9 + t[1] * 3 + t[2]]++;
        if (fails > 30) return;
    }
    int covered = 0; for (int i = 0; i < 27; i++) covered += pats[i] > 0;
    CHECK(covered == 27, "synthesis: only %d of 27 tone patterns reached", covered);
    printf("synthesis: 20000 readings, %d/27 tone patterns, at most %d of 4 lines\n", covered, maxl);
}

static void shot(const char *name)
{
    char p[256];
    snprintf(p, sizeof p, "build/host/%s.dl", name); host_record(p);
    frame(10);
    host_record(0);
    snprintf(p, sizeof p, "build/host/%s.fb", name); host_dump_fb(p);
}

static void screenshots(void)
{
    /* a fixed reading so the shots are reproducible: Three of Cups / The High Priestess / The Tower reversed */
    open_page();
    view = V_START; rd.number = 0; anim = -1; laid = ~0u; shot("01_startup");
    want_draw = 1; frame(10); for (int i = 0; i < 9; i++) frame(30);
    shot("02_anim_riffle");
    for (int i = 0; i < 10; i++) frame(30);
    shot("02_anim_deal");
    settle();
    int pick[3] = { 0, 0, 0 };
    for (int c = 0; c < TAROT_NCARDS; c++) {
        load_card(0, c); const char *n = tarot_field(blob[0], 0);
        if (!strcmp(n, "three of cups")) pick[0] = c;
        if (!strcmp(n, "the high priestess")) pick[1] = c;
        if (!strcmp(n, "the tower")) pick[2] = c;
    }
    for (int i = 0; i < 3; i++) { rd.card[i] = (uint8_t)pick[i]; rd.rev[i] = i == 2; loaded[i] = -1; load_card(i, pick[i]); }
    rd.number = 7; view = V_READING; sel = 1; depth = 0; laid = ~0u; shot("03_reading");
    view = V_FOCUS; laid = ~0u; shot("04_focus_glance");
    depth = 1; laid = ~0u; shot("05_focus_reflection");
    depth = 2; laid = ~0u; shot("05b_focus_meditation");
    sel = 2; depth = 1; laid = ~0u; shot("05c_focus_reversed");
    view = V_REVEAL; facet = 0; laid = ~0u; shot("06_reveal_secret");
    facet = 4; laid = ~0u; shot("06b_reveal_shadow");
    view = V_READING; sel = 3; laid = ~0u; shot("08_whole");
    view = V_SYNTH; laid = ~0u; shot("09_synthesis");
    /* the other panels */
    host_set_rows(376); view = V_READING; sel = 1; laid = ~0u; shot("p376_reading");
    host_set_rows(320); shot("p320_reading");
    host_set_rows(400);
}

int main(int argc, char **argv)
{
    ta_init((void *)0x1234);
    test_data();
    test_shuffle();
    test_chord();
    test_flow();
    test_fit();
    if (argc > 1 && !strcmp(argv[1], "--shots")) screenshots();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}
