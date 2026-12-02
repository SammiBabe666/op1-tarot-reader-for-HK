/* Host implementation of test/host_plat.h: a recording fake of the firmware's Text, raster and screen calls. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "host_plat.h"
#include "host_widths.h"

typedef struct { double x; int y, size, align; uint8_t c[4]; char *s; int32_t *pos; int n; } htext;
void *host_screen_table[0x40];
int host_mode = 0x0C;
static int rows = 400;
static uint16_t fb[400 * 256];
static FILE *dl;                                     /* display list, when host_record() opened one */

void host_set_rows(int r) { rows = r; }
uint16_t *host_fb(void) { return fb; }
int host_rows(void) { return rows; }
void host_record(const char *path) { if (dl) fclose(dl); dl = path ? fopen(path, "w") : 0; }

static htext *H(void *t) { htext *h; memcpy(&h, t, sizeof h); return h; }

void op1_text_ctor_a(void *t, int32_t xq, int32_t y, int32_t size, const uint8_t *rgba, int32_t align)
{
    htext *h = calloc(1, sizeof *h);
    h->x = xq / 1024.0; h->y = y; h->size = size; h->align = align; memcpy(h->c, rgba, 4);
    memcpy(t, &h, sizeof h);
}

static double adv(int ch, int size) { return host_adv[ch & 127] * size / 1000.0; }

void op1_text_set(void *t, const char *s)
{
    htext *h = H(t);
    free(h->s); free(h->pos);
    h->s = strdup(s);
    h->n = (int)strlen(s);
    h->pos = malloc(sizeof(int32_t) * (h->n + 1));
    double w = 0;
    for (int i = 0; i < h->n; i++) w += adv(s[i], h->size);
    double x = h->align == 1 ? h->x - w / 2 : h->align == 2 ? h->x - w : h->x;
    for (int i = 0; i < h->n; i++) { h->pos[i] = (int32_t)(x + 0.5); x += adv(s[i], h->size); }
}

int32_t *text_pos(void *t, int32_t *n) { *n = H(t)->n; return H(t)->pos; }

void op1_text_draw(void *t, void *r, const int32_t *m9)
{
    (void)r; (void)m9;
    htext *h = H(t);
    if (!dl || !h->n) return;
    double w = 0;
    for (int i = 0; i < h->n; i++) w += adv(h->s[i], h->size);
    double x = h->align == 1 ? h->x - w / 2 : h->align == 2 ? h->x - w : h->x;
    fprintf(dl, "T %.2f %d %d %d %d %d %.2f ", x, h->y, h->size, h->c[0], h->c[1], h->c[2], w);
    fputs(h->s, dl);
    fputc('\n', dl);
}

void op1_raster_line(void *r, const op1_pt *a, const op1_pt *b, int32_t w, const uint8_t *c)
{
    (void)r;
    if (dl) fprintf(dl, "L %.3f %.3f %.3f %.3f %.3f %d %d %d\n", a->x / 1024.0, a->y / 1024.0, b->x / 1024.0,
                    b->y / 1024.0, w / 1024.0, c[0], c[1], c[2]);
}

void op1_screen_draw(void *scr, int dt) { (void)scr; (void)dt; memset(fb, 0, sizeof fb); }
void *op1_raster(void) { static int r; return &r; }
uint32_t host_hash;
void op1_screen_hash(void *scr, uint32_t v) { (void)scr; host_hash = host_hash * 31 + v; }

void host_dump_fb(const char *path)                  /* the panel pixels: rows x (rows/2), RGB565 little endian */
{
    FILE *f = fopen(path, "wb");
    for (int y = 0; y < rows / 2; y++)
        for (int x = 0; x < rows; x++) fwrite(&fb[(rows - 1 - x) * 256 + y], 2, 1, f);
    fclose(f);
}
