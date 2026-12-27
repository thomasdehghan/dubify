/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* dubify: the screen. See ui.h. */
#include "ui.h"
#include "dubify.h"
#include "ui_data.h"
#include "ui_polar.h"

#define INK     RGB(12, 9, 9)
#define K_RED   RGB(222, 44, 30)        /* the meters keep their colours in every studio */
#define K_GOLD  RGB(250, 186, 0)
#define K_GREEN RGB(28, 156, 74)

/* A studio's look: one drawing, sixteen ways to paint it. Three zones from the middle
 * out (cap, cone, surround), the wall, the light colour (paper, numbers, echo stripes),
 * the label colour, the hot colour (titles on paper), and a style byte. */
enum { M_SPEAKER, M_DIAL, M_RECORD, M_SUN, M_SCOPE, M_REEL };      /* style bits 0..2: the motif */
#define RIDGES(n) ((n) << 3)                                         /* bits 3..4: 0: three, 1: none, 2: six, 3: eleven */
#define BARE 32                                                      /* bit 5: no paint and no marks on the wall */
typedef struct { uint8_t zone[3][3], wall[3], light[3], label[3], hot[3], style; } ui_skin;
#if DUBIFY_TECHNO
/* The techno machine's sixteen rooms: dark walls, one colour each, no paint on the wall. */
static const ui_skin skins[UI_SKINS] = {
    { { { 210, 230, 60 }, { 26, 70, 44 }, { 14, 36, 26 } }, { 6, 12, 9 }, { 226, 236, 200 }, { 190, 220, 70 }, { 60, 120, 50 }, M_SPEAKER | RIDGES(2) | BARE },
    { { { 255, 150, 40 }, { 120, 40, 24 }, { 50, 18, 14 } }, { 14, 8, 6 }, { 250, 232, 210 }, { 255, 160, 60 }, { 200, 70, 30 }, M_SUN | RIDGES(1) | BARE },
    { { { 150, 230, 220 }, { 20, 96, 110 }, { 10, 44, 60 } }, { 4, 14, 20 }, { 210, 240, 236 }, { 110, 210, 210 }, { 20, 110, 130 }, M_RECORD | RIDGES(2) | BARE },
    { { { 230, 238, 246 }, { 70, 84, 104 }, { 30, 38, 52 } }, { 8, 10, 14 }, { 226, 232, 240 }, { 160, 180, 210 }, { 90, 110, 150 }, M_SPEAKER | RIDGES(1) | BARE },
    { { { 220, 120, 255 }, { 70, 30, 120 }, { 30, 14, 60 } }, { 8, 4, 16 }, { 236, 226, 250 }, { 190, 130, 255 }, { 120, 50, 200 }, M_RECORD | RIDGES(3) | BARE },
    { { { 240, 240, 240 }, { 30, 30, 32 }, { 90, 90, 94 } }, { 4, 4, 5 }, { 236, 236, 236 }, { 200, 200, 200 }, { 110, 110, 116 }, M_SCOPE | RIDGES(2) | BARE },
    { { { 255, 90, 170 }, { 40, 40, 140 }, { 16, 18, 70 } }, { 6, 6, 22 }, { 240, 234, 250 }, { 255, 120, 190 }, { 200, 40, 130 }, M_SUN | RIDGES(1) | BARE },
    { { { 236, 40, 30 }, { 44, 44, 46 }, { 22, 22, 24 } }, { 6, 6, 6 }, { 236, 236, 232 }, { 236, 60, 44 }, { 200, 30, 24 }, M_SPEAKER | BARE },
    { { { 200, 200, 196 }, { 120, 120, 118 }, { 60, 60, 60 } }, { 16, 16, 16 }, { 230, 230, 226 }, { 190, 190, 186 }, { 100, 100, 98 }, M_DIAL | RIDGES(1) | BARE },
    { { { 120, 230, 255 }, { 20, 70, 130 }, { 10, 30, 70 } }, { 4, 8, 20 }, { 220, 240, 250 }, { 120, 220, 255 }, { 30, 120, 200 }, M_SCOPE | RIDGES(2) | BARE },
    { { { 250, 250, 250 }, { 16, 16, 18 }, { 40, 40, 44 } }, { 2, 2, 3 }, { 244, 244, 244 }, { 240, 60, 50 }, { 220, 40, 36 }, M_DIAL | RIDGES(1) | BARE },
    { { { 190, 255, 60 }, { 80, 30, 130 }, { 36, 14, 64 } }, { 10, 5, 18 }, { 236, 250, 210 }, { 190, 240, 80 }, { 130, 60, 200 }, M_SUN | RIDGES(1) | BARE },
    { { { 90, 150, 255 }, { 16, 36, 110 }, { 8, 16, 56 } }, { 2, 5, 18 }, { 210, 226, 250 }, { 110, 160, 255 }, { 40, 80, 200 }, M_RECORD | RIDGES(2) | BARE },
    { { { 250, 180, 40 }, { 96, 94, 90 }, { 52, 50, 48 } }, { 14, 13, 12 }, { 232, 228, 220 }, { 250, 180, 60 }, { 180, 120, 30 }, M_REEL | RIDGES(1) | BARE },
    { { { 220, 190, 130 }, { 110, 70, 40 }, { 50, 70, 40 } }, { 14, 12, 8 }, { 238, 228, 200 }, { 200, 170, 110 }, { 120, 90, 50 }, M_SPEAKER | RIDGES(2) | BARE },
    { { { 120, 255, 140 }, { 12, 60, 26 }, { 8, 30, 16 } }, { 2, 8, 4 }, { 200, 250, 206 }, { 110, 240, 130 }, { 40, 160, 70 }, M_SCOPE | RIDGES(2) | BARE },
};
#else
static const ui_skin skins[UI_SKINS] = {
    /* cap              cone             surround          wall          light            label            hot             style */
    { { { 236, 216, 168 }, { 124, 74, 40 }, { 232, 124, 30 } }, { 28, 19, 14 }, { 244, 228, 190 }, { 250, 170, 40 }, { 200, 60, 20 }, M_DIAL | RIDGES(1) },
    { { { 226, 44, 30 }, { 252, 188, 0 }, { 30, 160, 76 } }, { 24, 19, 17 }, { 246, 232, 196 }, { 250, 186, 0 }, { 222, 44, 30 }, M_SPEAKER },
    { { { 250, 236, 200 }, { 226, 110, 30 }, { 122, 66, 34 } }, { 30, 20, 14 }, { 250, 236, 200 }, { 255, 150, 40 }, { 190, 70, 20 }, M_RECORD | RIDGES(3) },
    { { { 226, 226, 240 }, { 70, 48, 140 }, { 40, 28, 84 } }, { 12, 10, 24 }, { 226, 226, 240 }, { 170, 150, 255 }, { 110, 60, 200 }, M_SPEAKER | RIDGES(1) | BARE },
    { { { 232, 50, 30 }, { 248, 146, 24 }, { 34, 70, 160 } }, { 12, 16, 36 }, { 252, 236, 200 }, { 250, 170, 40 }, { 220, 50, 30 }, M_SUN | RIDGES(1) },
    { { { 214, 44, 34 }, { 122, 136, 54 }, { 196, 176, 104 } }, { 22, 24, 14 }, { 236, 226, 186 }, { 200, 190, 90 }, { 200, 44, 34 }, M_SPEAKER },
    { { { 236, 50, 150 }, { 34, 196, 226 }, { 250, 222, 40 } }, { 12, 12, 40 }, { 240, 244, 255 }, { 250, 222, 40 }, { 226, 40, 140 }, M_SCOPE | RIDGES(2) | BARE },
    { { { 60, 84, 50 }, { 160, 190, 96 }, { 120, 132, 116 } }, { 18, 24, 18 }, { 206, 224, 164 }, { 160, 200, 96 }, { 50, 90, 40 }, M_SCOPE | RIDGES(2) | BARE },
    { { { 224, 190, 150 }, { 156, 62, 40 }, { 124, 118, 112 } }, { 24, 20, 20 }, { 232, 220, 200 }, { 220, 150, 110 }, { 170, 56, 36 }, M_RECORD | RIDGES(3) },
    { { { 252, 196, 0 }, { 214, 36, 28 }, { 28, 150, 70 } }, { 8, 8, 8 }, { 250, 240, 210 }, { 252, 196, 0 }, { 214, 36, 28 }, M_SUN | RIDGES(1) | BARE },
    { { { 255, 236, 220 }, { 242, 124, 164 }, { 156, 34, 76 } }, { 30, 14, 22 }, { 255, 236, 226 }, { 255, 150, 180 }, { 200, 40, 90 }, M_SPEAKER | RIDGES(2) | BARE },
    { { { 244, 244, 40 }, { 146, 54, 206 }, { 30, 204, 172 } }, { 20, 10, 34 }, { 250, 250, 220 }, { 240, 240, 60 }, { 150, 50, 210 }, M_SUN | RIDGES(1) | BARE },
    { { { 224, 30, 30 }, { 236, 236, 236 }, { 96, 96, 96 } }, { 10, 10, 10 }, { 240, 240, 240 }, { 240, 240, 240 }, { 214, 24, 24 }, M_SPEAKER | RIDGES(1) | BARE },
    { { { 190, 240, 236 }, { 22, 116, 136 }, { 18, 44, 96 } }, { 8, 14, 26 }, { 214, 244, 240 }, { 90, 210, 220 }, { 20, 110, 150 }, M_RECORD | RIDGES(2) | BARE },
    { { { 206, 206, 206 }, { 112, 114, 118 }, { 62, 64, 68 } }, { 18, 18, 20 }, { 226, 226, 222 }, { 180, 182, 186 }, { 90, 92, 96 }, M_REEL | RIDGES(1) | BARE },
    { { { 166, 64, 226 }, { 34, 34, 46 }, { 44, 96, 236 } }, { 8, 8, 14 }, { 230, 226, 250 }, { 150, 130, 255 }, { 120, 50, 210 }, M_SPEAKER | BARE },
};
#endif
static const ui_skin *sk = &skins[1];
static uint16_t c_wall, c_light, c_label, c_hot, c_splat, c_dark[4];
#define WALL    c_wall
#define PAPER   c_light
#define GOLD    c_label
#define RED     c_hot
#define SPLAT   c_splat
#define C3(p)   RGB((p)[0], (p)[1], (p)[2])

enum { PN = 480, CAP = 120, MID_OUT = 320, HIGH_OUT = 404, RIM_IN = 414, RIM_OUT = 440, INKW = 10 };

static uint16_t prof[PN];           /* colour by radius (quarter pixels) */
static uint8_t prof_alpha[PN];      /* 0..8 */
static uint8_t hatch[PN];           /* killed zone + 1, where the hatching shows */
static int8_t wob[256], zig[256];   /* by angle: the hand's wobble, the spring's shake */
static uint16_t hatch_col[3];
static int cap_q, mid_q, lp_q, hp_q;

static unsigned hash(unsigned x)
{
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x;
}
/* smooth noise round a circle: a in 0..255, `cells` lattice points, -256..256 */
static int ring_noise(unsigned seed, int a, int cells)
{
    int pos = a * cells, i = pos >> 8, f = pos & 255;
    int p = (int)(hash(seed * 2654435761U + (unsigned)(i % cells)) & 511U) - 256;
    int q = (int)(hash(seed * 2654435761U + (unsigned)((i + 1) % cells)) & 511U) - 256;
    f = (f * f * (768 - 2 * f)) >> 16;
    return p + (((q - p) * f) >> 8);
}
static inline uint16_t mix565(uint16_t a, uint16_t b, int t)      /* t: 0..32 */
{
    int ar = a >> 11, ag = (a >> 5) & 63, ab = a & 31, br = b >> 11, bg = (b >> 5) & 63, bb = b & 31;
    return (uint16_t)((ar + ((br - ar) * t >> 5)) << 11 | (ag + ((bg - ag) * t >> 5)) << 5 | (ab + ((bb - ab) * t >> 5)));
}

void ui_prepare(const ui_state *s)
{
    static uint8_t cr[PN], cg[PN], cb[PN], ca[PN];
    sk = &skins[s->skin < UI_SKINS ? s->skin : 1];
    const uint8_t (*bright)[3] = sk->zone, *L = sk->light;
    int motif = sk->style & 7, ridges = "\3\0\6\13"[(sk->style >> 3) & 3];
    c_wall = C3(sk->wall); c_light = C3(L); c_label = C3(sk->label); c_hot = C3(sk->hot);
    c_splat = mix565(c_wall, c_light, 11);
    for (int z = 0; z < 3; ++z) c_dark[z] = mix565(RGB(0, 0, 0), C3(bright[z]), 14);
    c_dark[3] = mix565(c_wall, c_light, 4);
    int boil = s->feedback > 182 ? s->feedback - 182 : 0;                  /* 0..73 */
    int pump = s->kill[0] ? 0 : s->level[0] * 36 / 255;                     /* the cap moves with the bass */
    int mid_out = MID_OUT + pump / 3;
    cap_q = CAP + pump;
    mid_q = mid_out;
    lp_q = s->filter < 0 ? RIM_OUT - (RIM_OUT - 72) * -s->filter / 127 : PN;
    hp_q = s->filter > 0 ? (RIM_OUT - 44) * s->filter / 127 : 0;
    for (int z = 0; z < 3; ++z)
        hatch_col[z] = RGB(bright[z][0] * 2 / 5, bright[z][1] * 2 / 5, bright[z][2] * 2 / 5);

    for (int r = 0; r < PN; ++r) {
        int zone = -1, R = 12, G = 9, B = 9, A = 8, shade = motif == M_SCOPE ? 84 : 256;     /* a scope is dark, its rings glow */
        hatch[r] = 0;
        if (r < cap_q) zone = 0;
        else if (r < cap_q + INKW) zone = -1;
        else if (r < mid_out) {
            int span = mid_out - cap_q - INKW;
            zone = 1;
            for (int k = 1; k <= ridges; ++k) {                             /* the cone's ridges, a record's grooves */
                int d = r - (cap_q + INKW + span * k / (ridges + 1)), wd = ridges > 4 ? 2 : 4;
                if (d > -wd && d < wd) shade = motif == M_SCOPE ? 300 : 176;
            }
        } else if (r < mid_out + INKW) zone = -1;
        else if (r < HIGH_OUT) { zone = 2; if (r > 366 && r < 376) shade = motif == M_SCOPE ? 300 : 330; }
        else if (r < RIM_IN) zone = -1;
        else if (r < RIM_OUT) { R = 58; G = 48; B = 42; if (r > 424 && r < 430) { R = 92; G = 78; B = 66; } }
        else A = 0;
        if (zone >= 0) {
            if (s->kill[zone]) { R = 20; G = 15; B = 14; hatch[r] = (uint8_t)(zone + 1); }
            else {
                int f = (112 + s->level[zone] * 144 / 255) * shade >> 8;     /* dim when quiet, full on a hit */
                f = f * (256 + ((int)(hash((unsigned)(r / 5 + zone * 97)) & 31U) - 16)) >> 8;   /* brush streaks */
                R = bright[zone][0] * f >> 8; G = bright[zone][1] * f >> 8; B = bright[zone][2] * f >> 8;
                if (R > 255) R = 255;
                if (G > 255) G = 255;
                if (B > 255) B = 255;
            }
        }
        /* the sweep filter closes like an iris: what it cuts goes dark */
        if (A && (r >= lp_q || r < hp_q)) {
            int edge = r >= lp_q ? r - lp_q : hp_q - 1 - r;
            hatch[r] = 0;
            if (edge < 7) { R = L[0]; G = L[1]; B = L[2]; } else { R = 9; G = 7; B = 7; }
        }
        /* The echo: its level a moment ago shows this far out, as stripes that travel
         * outward one repeat every 28 pixels. The louder, the broader the stripe; the
         * speaker stays visible between them. */
        if (A && s->hist && s->hist_len) {
            unsigned step = ((unsigned)r * s->hist_per_px) >> 10;
            if (step < s->hist_len) {
                unsigned at = (s->hist_head + s->hist_len - step) % s->hist_len;
                int e = s->hist[at];
                if (r > RIM_IN) e = e * (RIM_OUT - r) / (RIM_OUT - RIM_IN);
                if (e >= 22) {
                    int period = 1 << s->stripe_shift, edge = period >= 32 ? 3 : 1;
                    int on = (12 + (e > 200 ? 200 : e) * 32 / 200) * period / 64, pos = (int)(at & (unsigned)(period - 1));
                    if (on < 3) on = 3;
                    if (pos < on) {
                        int rr = L[0], rg = L[1], rb = L[2];                            /* the light colour */
                        if (boil) { if ((at >> s->stripe_shift) & 1U) { rr = 255; rg = 92; rb = 30; } else { rr = 252; rg = 204; rb = 24; } }
                        if (pos < edge || pos >= on - edge) { rr = 12; rg = 9; rb = 9; } /* inked edges */
                        R = rr; G = rg; B = rb;
                        hatch[r] = 0;
                    }
                }
            }
        }
        cr[r] = (uint8_t)R; cg[r] = (uint8_t)G; cb[r] = (uint8_t)B; ca[r] = (uint8_t)A;
    }
    for (int r = 0; r < PN; ++r) {                                           /* soften every edge by a pixel */
        int R = 0, G = 0, B = 0, A = 0;
        for (int k = -2; k < 2; ++k) {
            int i = r + k < 0 ? 0 : r + k >= PN ? PN - 1 : r + k;
            R += cr[i]; G += cg[i]; B += cb[i]; A += ca[i];
        }
        prof[r] = RGB(R >> 2, G >> 2, B >> 2);
        prof_alpha[r] = (uint8_t)(A >> 2);
    }
    /* the line is drawn by hand and never quite still; boiling, it thrashes */
    unsigned t = s->frame * (boil ? 3U : 1U);
    unsigned k1 = t / 24U, k2 = t / 9U;
    int f1 = (int)(t % 24U) * 256 / 24, f2 = (int)(t % 9U) * 256 / 9;
    int amp = 256 + boil * 9;
    for (int a = 0; a < 256; ++a) {
        int n1 = ring_noise(k1, a, 5), n1b = ring_noise(k1 + 1U, a, 5);
        int n2 = ring_noise(k2 + 77U, a, 13), n2b = ring_noise(k2 + 78U, a, 13);
        int w = (((n1 + ((n1b - n1) * f1 >> 8)) * 14 + (n2 + ((n2b - n2) * f2 >> 8)) * 7) >> 8) * amp >> 8;
        wob[a] = (int8_t)(w > 120 ? 120 : w < -120 ? -120 : w);
        int v = (a * 12 + (int)s->frame * 11) & 255;
        zig[a] = (int8_t)(((v < 128 ? v * 4 - 256 : 768 - v * 4) * s->spring / 255 * 11) >> 8);
    }
}

static void wall(gfx_t *g)
{
    gfx_rect(g, 0, 0, GFX_W, GFX_H_PX, WALL);
    if (sk->style & BARE) return;
    gfx_stroke(g, -14, 44, 52, -12, 13, 5, 1, c_dark[0]);      /* old paint in the corners */
    gfx_stroke(g, 190, 252, 252, 190, 13, 5, 2, c_dark[2]);
    gfx_stroke(g, -14, 198, 46, 252, 12, 5, 3, c_dark[1]);
    gfx_stroke(g, 196, -12, 252, 40, 11, 4, 4, c_dark[3]);
    static const uint8_t mark[6][2] = { { 44, 6 }, { 10, 40 }, { 196, 8 }, { 232, 44 }, { 8, 190 }, { 230, 196 } };
    for (int i = 0; i < 6; ++i) {                              /* marks scrawled on the wall */
        int x = mark[i][0], y = mark[i][1];
        gfx_stroke(g, x - 3, y - 3, x + 3, y + 3, 0, 0, 0, SPLAT);
        gfx_stroke(g, x - 3, y + 3, x + 3, y - 3, 0, 0, 0, SPLAT);
    }
}
static void polar(gfx_t *g, const ui_state *s)
{
    int hshift = s->frame >> 1, motif = sk->style & 7;
    /* rq: distance from the centre in quarter pixels, rounded. It is not looked up: it
     * moves by at most four from one pixel to the next, so it is nudged until
     * rq*(rq-1) < n <= rq*(rq+1), where n is the square of the true distance. */
    int rq = 480;
    for (int y = g->y0; y < g->y1; ++y) {
        int dy = y - 120, qy = dy >= 0 ? dy : -1 - dy;
        int ny = (2 * qy + 1) * (2 * qy + 1);
        uint16_t *row = g->px + (y - g->y0) * GFX_W;
        for (int x = 0; x < GFX_W; ++x) {
            int dx = x - 120, qx = dx >= 0 ? dx : -1 - dx;
            int n = 4 * ((2 * qx + 1) * (2 * qx + 1) + ny);
            while (n > rq * (rq + 1)) ++rq;
            while (n <= rq * (rq - 1)) --rq;
            if (rq > 474) continue;
            int a = polar_a[qy >> 1][qx >> 1];
            a = dx >= 0 ? (dy >= 0 ? a : (256 - a) & 255) : (dy >= 0 ? 128 - a : 128 + a);
            int r2 = rq + ((wob[a] * rq) >> 10);
            if (rq > 300) r2 += (zig[a] * (rq - 300)) >> 7;
            if (r2 < 0) r2 = 0;
            if (r2 >= PN) continue;
            int al = prof_alpha[r2];
            if (!al) continue;
            uint16_t c = prof[r2];
            int hz = hatch[r2];
            if (hz && ((x + y + hshift) & 7) < 2) c = hatch_col[hz - 1];
            /* light from the top left, comic-style: a crescent of shadow on the cap and the
             * cone, a crescent of light on the surround */
            if (r2 < cap_q) {
                int tx = dx + 7, ty = dy + 7, cp = cap_q / 4 - 1;
                if (tx * tx + ty * ty > cp * cp) c = mix565(c, INK, 7);
            } else if (r2 > cap_q + INKW && r2 < mid_q) {
                int tx = dx + 15, ty = dy + 15;
                if (tx * tx + ty * ty > 84 * 84) c = mix565(c, INK, 7);
            } else if (r2 > mid_q + INKW && r2 < HIGH_OUT) {
                int tx = dx - 10, ty = dy - 10;
                if (tx * tx + ty * ty > 103 * 103) c = mix565(c, PAPER, 6);
            }
            if (motif == M_DIAL) {                                  /* a pointer that follows the filter, marks round it */
                int d = (a - 192 - s->filter * 3 / 4) & 255;
                if (d > 128) d = 256 - d;
                if (d < 5 && r2 > 20 && r2 < cap_q - 8) c = r2 < hp_q ? c_light : INK;
                if (r2 > HIGH_OUT - 34 && r2 < HIGH_OUT && r2 < lp_q && (a & 15) < 2) c = c_light;
            } else if (motif && r2 < lp_q && r2 >= hp_q) {          /* what the studio adds to the drawing */
                int in_cone = r2 > cap_q + INKW && r2 < mid_q, in_ring = r2 > mid_q + INKW && r2 < HIGH_OUT;
                if (motif == M_REEL) {                              /* a tape reel: three windows, turning */
                    if (r2 > cap_q + INKW + 14 && r2 < mid_q - 14 && (((a + (int)s->frame * 2) * 3) & 255) < 104) c = c_wall;
                } else if (motif == M_SUN) {                        /* rays */
                    if ((in_cone || in_ring) && (a & 8)) c = mix565(c, INK, 8);
                } else if (motif == M_RECORD) {                     /* the light on a record */
                    if (in_cone && ((a - 218) & 127) < 7) c = mix565(c, c_light, 9);
                } else {                                            /* M_SCOPE: the sweep, and what it leaves behind */
                    int d = ((int)s->frame * 3 - a) & 255;
                    if ((in_cone || in_ring) && d < 48) c = mix565(c, c_light, d < 3 ? 26 : (48 - d) / 3);
                }
            }
            if (s->beam && r2 > cap_q + INKW && r2 < HIGH_OUT && r2 < lp_q) {
                int d = (a - s->beam_angle) & 255;
                if (d > 128) d = 256 - d;
                if (d < 13) c = d > 10 ? INK : mix565(c, PAPER, 20);
            }
            row[x] = al >= 8 ? c : mix565(row[x], c, al * 4);
        }
    }
}
static void number(char *out, unsigned v)
{
    char tmp[6]; int n = 0;
    do { tmp[n++] = (char)('0' + v % 10); v /= 10; } while (v && n < 5);
    while (n) *out++ = tmp[--n];
    *out = 0;
}
static void furniture(gfx_t *g, const ui_state *s)
{
    char text[8];
    if (lp_q > 430)
        for (int k = 0; k < 8; ++k) {                           /* the screws */
            int a = k * 32 + 16;
            gfx_disc(g, 120 + ((gfx_cos(a) * 107) >> 12), 120 + ((gfx_sin(a) * 107) >> 12), 2, INK);
        }
    if (!s->kill[0] && hp_q == 0) {                             /* the shine on the cap */
        int c = cap_q / 4;
        gfx_blob(g, 120 - c * 46 / 100, 120 - c * 48 / 100, c / 4, c / 7, 1, 5, PAPER, 0, -1);
    }
    /* the four corners. Nothing on this screen is set smaller than the 22 pixel face. */
    number(text, s->bpm);                                       /* the tempo: the face of the name, gold, a fat line */
    for (int k = 0; k < 25; ++k)
        if (k != 12 && k != 0 && k != 4 && k != 20 && k != 24) gfx_text(g, &ui_num, 6 + k % 5 - 2, 0 + k / 5 - 2, text, INK, 0);
    gfx_text(g, &ui_num, 6, 0, text, GOLD, 0);
    gfx_comic(g, &ui_mid, 5, 33, "BPM", 0, GOLD, GFX_NONE, INK, 0);
    gfx_blob(g, 220, 20, 18, 18, 1, 21, s->bt ? GOLD : WALL, PAPER, 0);
    gfx_comic(g, &ui_mid, 220, 8, "BT", 1, s->bt ? INK : SPLAT, GFX_NONE, GFX_NONE, 0);
    number(text, s->echo_ms);
    gfx_comic(g, &ui_mid, 4, 181, "MS", 0, GOLD, GFX_NONE, INK, 0);
    gfx_comic(g, &ui_big, 4, 202, text, 0, s->hold ? GOLD : PAPER, GFX_NONE, INK, 12);
    if (s->clean) {                                             /* a paper tag at the top while CLEAN is on */
        static const int16_t tag[8] = { 62, 3, 178, 1, 180, 41, 60, 43 };
        gfx_poly(g, tag, 4, PAPER);
        gfx_poly_ink(g, tag, 4, 1, 1, 44, INK);
        gfx_comic(g, &ui_big, 120, 2, "CLEAN", 1, RED, GFX_NONE, GFX_NONE, 9);
    }
    if (s->machine) {
        const gfx_font *f = gfx_text_width(&ui_big, s->machine) <= 74 ? &ui_big : &ui_mid;
        gfx_comic(g, f, 237, 237 - f->height, s->machine, 2, GOLD, GFX_NONE, INK, 13);
    }
}
static void word(gfx_t *g, const ui_state *s)
{
    static const uint8_t place[4][2] = { { 80, 178 }, { 160, 62 }, { 160, 178 }, { 80, 62 } };
    static const uint8_t grow[3] = { 62, 120, 106 };
    if (!s->word) return;
    int cx = place[s->word_slot & 3][0], cy = place[s->word_slot & 3][1];
    int k = s->word_age < 3 ? grow[s->word_age] : 100;
#if DUBIFY_TECHNO                                  /* no lettering of its own yet: the name in the big letters */
    const gfx_font *f = gfx_text_width(&ui_big, s->word) > 150 ? &ui_mid : &ui_big;
#else
    const gfx_font *f = s->word_kind == UI_WORD_NAME ? &ui_name : gfx_text_width(&ui_big, s->word) > 150 ? &ui_mid : &ui_big;
#endif
    int half = gfx_text_width(f, s->word) / 2 + 24;
    if (cx < half + 2) cx = half + 2;                           /* big letters: keep the burst on the screen */
    if (cx > 238 - half) cx = 238 - half;
    int rx = half * k / 100, ry = (f->height + 22) / 2 * k / 100;
    uint16_t fill = s->word_kind == UI_WORD_KILL || s->word_kind == UI_WORD_BOIL ? RED : s->word_kind == UI_WORD_ECHO ? PAPER : GOLD;
    uint16_t ink = s->word_kind == UI_WORD_BOIL ? GOLD : s->word_kind == UI_WORD_ECHO ? RED : PAPER;
    unsigned seed = 90U + s->word_slot;
    gfx_burst(g, cx + 3, cy + 4, rx, ry, 70, 11, seed, INK, GFX_NONE, -1);
    gfx_burst(g, cx, cy, rx, ry, 70, 11, seed, fill, INK, 1);
    if (s->word_age) gfx_comic(g, f, cx, cy - f->height / 2 - 1, s->word, 1, ink, GFX_NONE, INK, seed);
}
static const char *const digit[4] = { "1", "2", "3", "4" };
/* After a page button: a card over the speaker with the page's name and what the four
 * knobs do now, one to a line, in the big face. */
static void page_card(gfx_t *g, const ui_state *s)
{
    static const int16_t quad[8] = { 7, 14, 233, 10, 236, 228, 4, 231 };
    gfx_poly(g, quad, 4, PAPER);
    gfx_poly_ink(g, quad, 4, 1, 1, 40, INK);
    if (s->page_title) gfx_comic(g, &ui_big, 120, 13, s->page_title, 1, RED, GFX_NONE, GFX_NONE, 7);
    gfx_rect(g, 18, 53, 204, 3, INK);
    for (int i = 0; i < 4; ++i) {
        int y = 58 + 42 * i;
        if (!s->page[i]) continue;
        gfx_comic(g, &ui_big, 18, y, digit[i], 0, RED, GFX_NONE, GFX_NONE, 0);
        gfx_comic(g, &ui_big, 50, y, s->page[i], 0, INK, GFX_NONE, GFX_NONE, 42U + (unsigned)i);
    }
}
/* While a knob turns: its number and name in the big face, a thick bar, and the value. */
static void knob(gfx_t *g, const ui_state *s)
{
    static const int16_t quad[8] = { 6, 147, 234, 143, 237, 233, 3, 236 };
    char text[8];
    if (!s->knob) { if (s->page) page_card(g, s); return; }
    gfx_poly(g, quad, 4, PAPER);
    gfx_poly_ink(g, quad, 4, 1, 1, 40, INK);
    int tx = 14;
    if (s->knob_index < 4) { gfx_comic(g, &ui_big, tx, 147, digit[s->knob_index], 0, RED, GFX_NONE, GFX_NONE, 0); tx += 26; }
    gfx_comic(g, &ui_big, tx, 147, s->knob, 0, INK, GFX_NONE, GFX_NONE, 41);
    int x = 14, y = 197, h = 26, w = s->knob_kind == UI_KNOB_FILTER ? 212 : 150, v = s->knob_value * w / 255;
    gfx_rect(g, x - 3, y - 3, w + 6, h + 6, INK);
    gfx_rect(g, x, y, w, h, RGB(214, 196, 158));
    if (s->knob_kind == UI_KNOB_FEEDBACK) {
        int unity = 182 * w / 255;
        gfx_rect(g, x, y, v < unity / 2 ? v : unity / 2, h, K_GREEN);
        if (v > unity / 2) gfx_rect(g, x + unity / 2, y, (v < unity ? v : unity) - unity / 2, h, K_GOLD);
        if (v > unity) gfx_rect(g, x + unity, y, v - unity, h, K_RED);
        gfx_rect(g, x + unity - 1, y - 6, 3, h + 12, INK);
    } else if (s->knob_kind == UI_KNOB_FILTER) {
        int mid = x + w / 2;
        if (v < w / 2) gfx_rect(g, x + v, y, mid - x - v, h, K_RED); else gfx_rect(g, mid, y, x + v - mid, h, K_GREEN);
        gfx_rect(g, mid - 1, y - 6, 3, h + 12, INK);
    } else gfx_rect(g, x, y, v, h, K_GOLD);
    gfx_rect(g, x + v - 3, y - 5, 6, h + 10, INK);               /* the pointer */
    if (s->knob_kind != UI_KNOB_FILTER) {                        /* and the value as a number, 0 to 100 */
        number(text, s->knob_number ? s->knob_number : (s->knob_value * 100U + 127U) / 255U);
        gfx_comic(g, &ui_big, 229, 191, text, 2, INK, GFX_NONE, GFX_NONE, 0);
    }
}

void ui_draw(gfx_t *g, const ui_state *s)
{
    wall(g);
    polar(g, s);
    furniture(g, s);
    knob(g, s);
    word(g, s);
}
