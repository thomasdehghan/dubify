/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* dubify: ink-and-paint drawing kit. See gfx.h. */
#include "gfx.h"

static const int16_t sin_q[65] = { 0,101,201,301,401,501,601,700,799,897,995,1092,1189,1285,1380,1474,1567,1660,1751,1842,1931,2019,2106,2191,2276,2359,2440,2520,2598,2675,2751,2824,2896,2967,3035,3102,3166,3229,3290,3349,3406,3461,3513,3564,3612,3659,3703,3745,3784,3822,3857,3889,3920,3948,3973,3996,4017,4036,4052,4065,4076,4085,4091,4095,4096 };

int gfx_sin(int a)
{
    a &= 255;
    int i = a & 63;
    switch (a >> 6) {
    case 0: return sin_q[i];
    case 1: return sin_q[64 - i];
    case 2: return -sin_q[i];
    default: return -sin_q[64 - i];
    }
}
int gfx_cos(int a) { return gfx_sin(a + 64); }

static unsigned hash(unsigned x)
{
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x;
}
int gfx_wobble(unsigned seed, int t)
{
    int i = t >> 8, f = t & 255;
    int a = (int)(hash(seed * 7919U + (unsigned)i) & 511U) - 256;
    int b = (int)(hash(seed * 7919U + (unsigned)i + 1U) & 511U) - 256;
    f = (f * f * (768 - 2 * f)) >> 16;
    return a + (((b - a) * f) >> 8);
}

static inline void span(gfx_t *g, int x0, int x1, int y, uint16_t c)    /* x0..x1-1 */
{
    if (y < g->y0 || y >= g->y1) return;
    if (x0 < 0) x0 = 0;
    if (x1 > GFX_W) x1 = GFX_W;
    uint16_t *p = g->px + (y - g->y0) * GFX_W + x0;
    for (int x = x0; x < x1; ++x) *p++ = c;
}
void gfx_rect(gfx_t *g, int x, int y, int w, int h, uint16_t c)
{
    int ya = y < g->y0 ? g->y0 : y, yb = y + h > g->y1 ? g->y1 : y + h;
    for (int yy = ya; yy < yb; ++yy) span(g, x, x + w, yy, c);
}
void gfx_disc(gfx_t *g, int cx, int cy, int r, uint16_t c)
{
    if (cy + r < g->y0 || cy - r >= g->y1) return;
    int w = r, rr = r * r + r;
    for (int dy = 0; dy <= r; ++dy) {
        while (w * w + dy * dy > rr) --w;
        span(g, cx - w, cx + w + 1, cy + dy, c);
        if (dy) span(g, cx - w, cx + w + 1, cy - dy, c);
    }
}
static int length(int dx, int dy)
{
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    int hi = dx > dy ? dx : dy, lo = dx > dy ? dy : dx;
    return hi + (lo * 3 >> 3) + 1;           /* close enough for a brush */
}
void gfx_stroke(gfx_t *g, int x0, int y0, int x1, int y1, int r, int wob, unsigned seed, uint16_t c)
{
    int pad = r + wob + 1;
    if ((y0 > y1 ? y0 : y1) + pad < g->y0 || (y0 < y1 ? y0 : y1) - pad >= g->y1) return;
    int dx = x1 - x0, dy = y1 - y0;
    int n = (dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy) ? (dx < 0 ? -dx : dx) : (dy < 0 ? -dy : dy);
    if (!n) { gfx_disc(g, x0, y0, r, c); return; }
    int len = length(dx, dy);
    for (int i = 0; i <= n; ++i) {
        int x = x0 + dx * i / n, y = y0 + dy * i / n;
        if (wob) {
            int end = i < n - i ? i : n - i;                 /* ends stay put, so corners meet */
            int w = gfx_wobble(seed, i * 22) * wob * (end > 8 ? 8 : end) / 8;
            x += (-dy * w / len) >> 8;
            y += (dx * w / len) >> 8;
        }
        gfx_disc(g, x, y, r, c);
    }
}
void gfx_poly(gfx_t *g, const int16_t *xy, int n, uint16_t c)
{
    int ymin = xy[1], ymax = xy[1];
    for (int i = 1; i < n; ++i) {
        if (xy[2 * i + 1] < ymin) ymin = xy[2 * i + 1];
        if (xy[2 * i + 1] > ymax) ymax = xy[2 * i + 1];
    }
    if (ymin < g->y0) ymin = g->y0;
    if (ymax > g->y1) ymax = g->y1;
    for (int y = ymin; y < ymax; ++y) {
        int xs[64], k = 0;
        for (int i = 0, j = n - 1; i < n && k < 64; j = i++) {
            int xa = xy[2 * j], ya = xy[2 * j + 1], xb = xy[2 * i], yb = xy[2 * i + 1];
            if ((ya <= y && yb > y) || (yb <= y && ya > y))
                xs[k++] = xa + (xb - xa) * (y - ya) / (yb - ya);
        }
        for (int i = 1; i < k; ++i) {                        /* few crossings: insertion sort */
            int v = xs[i], j = i - 1;
            while (j >= 0 && xs[j] > v) { xs[j + 1] = xs[j]; --j; }
            xs[j + 1] = v;
        }
        for (int i = 0; i + 1 < k; i += 2) span(g, xs[i], xs[i + 1] + 1, y, c);
    }
}
void gfx_poly_ink(gfx_t *g, const int16_t *xy, int n, int r, int wob, unsigned seed, uint16_t c)
{
    for (int i = 0, j = n - 1; i < n; j = i++)
        gfx_stroke(g, xy[2 * j], xy[2 * j + 1], xy[2 * i], xy[2 * i + 1], r, wob, seed + (unsigned)i, c);
}
void gfx_blob(gfx_t *g, int cx, int cy, int rx, int ry, int wob, unsigned seed, uint16_t fill, uint16_t ink, int ink_r)
{
    enum { N = 24 };
    int16_t xy[2 * N];
    if (cy + ry + wob + ink_r + 1 < g->y0 || cy - ry - wob - ink_r - 1 >= g->y1) return;
    for (int i = 0; i < N; ++i) {
        int a = i * 256 / N, w = gfx_wobble(seed, i * 90) * wob;       /* 1/256 px */
        xy[2 * i] = (int16_t)(cx + ((gfx_sin(a) * (rx * 256 + w)) >> 20));
        xy[2 * i + 1] = (int16_t)(cy - ((gfx_cos(a) * (ry * 256 + w)) >> 20));
    }
    if (fill != GFX_NONE) gfx_poly(g, xy, N, fill);
    if (ink_r >= 0) gfx_poly_ink(g, xy, N, ink_r, 0, seed, ink);
}
void gfx_burst(gfx_t *g, int cx, int cy, int rx, int ry, int inner_pc, int points, unsigned seed, uint16_t fill, uint16_t ink, int ink_r)
{
    int16_t xy[64];
    int n = points * 2;
    if (n > 32) n = 32;
    if (cy + ry + 6 < g->y0 || cy - ry - 6 >= g->y1) return;
    for (int i = 0; i < n; ++i) {
        int a = i * 256 / n + (gfx_wobble(seed, i * 256) >> 6);
        int k = (i & 1 ? inner_pc : 100) * (256 + (gfx_wobble(seed + 9U, i * 256) >> 3));    /* percent, Q8 */
        xy[2 * i] = (int16_t)(cx + ((gfx_sin(a) * (rx * k / 100)) >> 20));
        xy[2 * i + 1] = (int16_t)(cy - ((gfx_cos(a) * (ry * k / 100)) >> 20));
    }
    if (fill != GFX_NONE) gfx_poly(g, xy, n, fill);
    if (ink_r >= 0) gfx_poly_ink(g, xy, n, ink_r, 0, seed, ink);
}
void gfx_dots(gfx_t *g, int x, int y, int w, int h, int pitch, int size, int fade, uint16_t c)
{
    for (int row = 0, yy = y; yy < y + h; yy += pitch, ++row) {
        if (yy + size < g->y0 || yy >= g->y1) continue;
        for (int xx = x + (row & 1 ? pitch / 2 : 0); xx < x + w; xx += pitch) {
            int s = fade ? size * (w - (xx - x)) / w : size;
            if (s < 1) continue;
            if (s <= 2) gfx_rect(g, xx, yy, s, s, c);
            else gfx_disc(g, xx + s / 2, yy + s / 2, s / 2, c);
        }
    }
}

int gfx_text_width(const gfx_font *f, const char *s)
{
    int w = 0;
    for (; *s; ++s) {
        unsigned ch = (unsigned char)*s;
        if (ch >= 'a' && ch <= 'z' && f->first + f->count <= 'a') ch -= 32;
        if (ch >= f->first && ch < (unsigned)(f->first + f->count)) w += f->glyph[ch - f->first].adv;
    }
    return w;
}
int gfx_text(gfx_t *g, const gfx_font *f, int x, int y, const char *s, uint16_t c, unsigned jitter)
{
    unsigned cr = c >> 11, cg = (c >> 5) & 63, cb = c & 31;
    for (int n = 0; *s; ++s, ++n) {
        unsigned ch = (unsigned char)*s;
        if (ch >= 'a' && ch <= 'z' && f->first + f->count <= 'a') ch -= 32;
        if (ch < f->first || ch >= (unsigned)(f->first + f->count)) continue;
        const gfx_glyph *gl = &f->glyph[ch - f->first];
        int gy = y + gl->y + (jitter ? (gfx_wobble(jitter, n * 256) + 128) >> 8 : 0);
        if (gl->w && gy < g->y1 && gy + gl->h > g->y0) {
            int stride = (gl->w + 3) >> 2;                      /* two bits a pixel */
            for (int row = 0; row < gl->h; ++row) {
                int yy = gy + row;
                if (yy < g->y0 || yy >= g->y1) continue;
                const uint8_t *bits = f->bits + gl->off + row * stride;
                uint16_t *p = g->px + (yy - g->y0) * GFX_W;
                for (int col = 0; col < gl->w; ++col) {
                    unsigned a = (bits[col >> 2] >> (6 - 2 * (col & 3))) & 3U;
                    int xx = x + gl->x + col;
                    if (!a || xx < 0 || xx >= GFX_W) continue;
                    if (a == 3U) { p[xx] = c; continue; }
                    int d = p[xx], dr = d >> 11, dg = (d >> 5) & 63, db = d & 31, k = (int)a;
                    dr += ((int)cr - dr) * k / 3; dg += ((int)cg - dg) * k / 3; db += ((int)cb - db) * k / 3;
                    p[xx] = (uint16_t)(dr << 11 | dg << 5 | db);
                }
            }
        }
        x += gl->adv;
    }
    return x;
}
void gfx_comic(gfx_t *g, const gfx_font *f, int x, int y, const char *s, int align,
               uint16_t fill, uint16_t shadow, uint16_t ink, unsigned jitter)
{
    static const int8_t ring[8][2] = { {-1,-1},{0,-1},{1,-1},{-1,0},{1,0},{-1,1},{0,1},{1,1} };
    if (y + f->height + 6 < g->y0 || y - 6 >= g->y1) return;
    if (align) x -= gfx_text_width(f, s) * align / 2;
    if (ink != GFX_NONE) {
        for (int i = 0; i < 8; ++i) {
            gfx_text(g, f, x + ring[i][0], y + ring[i][1], s, ink, jitter);
            if (shadow != GFX_NONE) gfx_text(g, f, x + 2 + ring[i][0], y + 2 + ring[i][1], s, ink, jitter);
        }
    }
    if (shadow != GFX_NONE) gfx_text(g, f, x + 2, y + 2, s, shadow, jitter);
    gfx_text(g, f, x, y, s, fill, jitter);
}
