/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* dubify: a small ink-and-paint drawing kit for the FM-1's 240x240 screen.
 * Everything is drawn into a band of rows, so the device never needs a full
 * frame in RAM: call the screen once per band. Integers only. */
#ifndef GFX_H
#define GFX_H
#include <stdint.h>

#define GFX_W 240
#define GFX_H_PX 240
#define GFX_NONE ((uint16_t)0x0001)   /* "no colour": skip the fill, the shadow or the ink */
#define RGB(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

typedef struct { uint16_t *px; int y0, y1; } gfx_t;      /* rows y0..y1-1 */
typedef struct { uint8_t w, h; int8_t x, y; uint8_t adv; uint16_t off; } gfx_glyph;
typedef struct { uint8_t first, count, height; const gfx_glyph *glyph; const uint8_t *bits; } gfx_font;

int gfx_sin(int a);                 /* a: 256 steps a turn; result Q12 */
int gfx_cos(int a);
int gfx_wobble(unsigned seed, int t);   /* smooth, -256..256; t in 1/256 lattice steps */

void gfx_rect(gfx_t *g, int x, int y, int w, int h, uint16_t c);
void gfx_disc(gfx_t *g, int cx, int cy, int r, uint16_t c);
/* a brush stroke: a line of the given radius that wanders by up to `wob` pixels */
void gfx_stroke(gfx_t *g, int x0, int y0, int x1, int y1, int r, int wob, unsigned seed, uint16_t c);
void gfx_poly(gfx_t *g, const int16_t *xy, int n, uint16_t c);
void gfx_poly_ink(gfx_t *g, const int16_t *xy, int n, int r, int wob, unsigned seed, uint16_t c);
/* a hand-drawn circle; rx, ry in pixels */
void gfx_blob(gfx_t *g, int cx, int cy, int rx, int ry, int wob, unsigned seed, uint16_t fill, uint16_t ink, int ink_r);
/* a comic burst with `points` spikes */
void gfx_burst(gfx_t *g, int cx, int cy, int rx, int ry, int inner_pc, int points, unsigned seed, uint16_t fill, uint16_t ink, int ink_r);
/* half-tone dots over a rectangle, thinning out from left to right when fade is set */
void gfx_dots(gfx_t *g, int x, int y, int w, int h, int pitch, int size, int fade, uint16_t c);

int gfx_text_width(const gfx_font *f, const char *s);
int gfx_text(gfx_t *g, const gfx_font *f, int x, int y, const char *s, uint16_t c, unsigned jitter);
/* comic lettering: ink outline, a drop shadow, then the fill. align: 0 left, 1 centre, 2 right */
void gfx_comic(gfx_t *g, const gfx_font *f, int x, int y, const char *s, int align,
               uint16_t fill, uint16_t shadow, uint16_t ink, unsigned jitter);
#endif
