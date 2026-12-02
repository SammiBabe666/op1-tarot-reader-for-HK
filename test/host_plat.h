/* Host stand-ins for the firmware calls the Tarot Oracle screen uses (test builds only, -DOP1_HOST).
 * The panel framebuffer has the firmware layout (pixels[(rows - 1 - x) * 256 + y], RGB565, 512-byte stride);
 * Text and raster lines are recorded in a display list that tools/render_host.py turns into a PNG.
 * Text widths: test/host_widths.h, a width model of the stock font (estimate; the device uses its own font). */
#ifndef HOST_PLAT_H
#define HOST_PLAT_H
#include <stdint.h>

#define OP1_Q10(v) ((int32_t)((v) * 1024))
#define OP1_TEXT_SIZE 0xA4
typedef struct { int32_t x, y; } op1_pt;
typedef struct { void (*init)(void *scr); void (*update)(void *scr, int dt); } op1_screen_t;

void op1_text_ctor_a(void *t, int32_t xq, int32_t y, int32_t size, const uint8_t *rgba, int32_t align);
void op1_text_set(void *t, const char *s);
void op1_text_draw(void *t, void *r, const int32_t *m9);
int32_t *text_pos(void *t, int32_t *n);
void op1_raster_line(void *r, const op1_pt *a, const op1_pt *b, int32_t w, const uint8_t *rgba);
void op1_screen_draw(void *scr, int dt);
void *op1_raster(void);
void op1_screen_hash(void *scr, uint32_t v);
uint16_t *host_fb(void);
int host_rows(void);
void host_set_rows(int rows);

extern void *host_screen_table[0x40];
extern int host_mode;
#define SCREEN_TABLE    host_screen_table
#define CLOCK_SCREEN_ID 0x2A
#define CUR_MODE_ID     host_mode
#endif
