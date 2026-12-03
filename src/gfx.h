/* Tiny software renderer: everything is drawn into a 320x170 RGB565
 * buffer which the platform layer copies to the screen. */
#ifndef GFX_H
#define GFX_H

#include <stdint.h>

#define SW 320
#define SH 170

#define RGB(r, g, b) \
    ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

extern uint16_t g_fb[SW * SH];

void gfx_clip(int x0, int y0, int x1, int y1); /* x1,y1 exclusive */
void gfx_noclip(void);
void gfx_clear(uint16_t c);
void gfx_px(int x, int y, uint16_t c);
void gfx_rect(int x, int y, int w, int h, uint16_t c);
void gfx_blend(int x, int y, int w, int h, uint16_t c, int a); /* a 0..255 */
void gfx_frame(int x, int y, int w, int h, uint16_t c);
void gfx_circ(int cx, int cy, int r, uint16_t c);
void gfx_circ_a(int cx, int cy, int r, uint16_t c, int a);
void gfx_ell(int cx, int cy, int rx, int ry, uint16_t c, int dash);
void gfx_line(int x0, int y0, int x1, int y1, uint16_t c);

/* Text: 5x7 font, upper case. '*' is a star, '^' a heart, '~' a divide sign. */
void gfx_text(int x, int y, const char *s, uint16_t c, int scale);
int gfx_textw(const char *s, int scale);
void gfx_text_center(int cx, int y, const char *s, uint16_t c, int scale);
void gfx_text_right(int xr, int y, const char *s, uint16_t c, int scale);
/* Word-wraps s into width w; returns the number of lines. With draw = 0 it
 * only counts. Lines are centred on x + w/2 when center is set. */
int gfx_text_wrap(int x, int y, int w, const char *s, uint16_t c, int scale,
                  int center, int draw);
int gfx_has_glyph(char ch);

#endif
