/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* dubify: the small math both halves of the sound core use (dub.c, which lives in the
 * FM-1's RAM, and dub_setup.c, which does not). */
#ifndef DUB_SMALL_H
#define DUB_SMALL_H
#define TWO_PI    6.2831853f
static inline float f_abs(float x) { return x < 0 ? -x : x; }
static inline float f_clamp(float x, float a, float b) { return x < a ? a : x > b ? b : x; }

/* sin(2 pi t), t in [0,1) */
static inline float sin_turn(float t)
{
    float u = t - 0.5f;
    float y = u * (8.0f - 16.0f * f_abs(u));
    y = y * (0.775f + 0.225f * f_abs(y));
    return -y;
}
/* tan(x), 0 <= x < 1.5. Every caller stays well below a quarter turn, where the cosine
 * is above 0.07; it is held there, so that the divisor cannot be zero for any x. */
static float tan_rad(float x)
{
    float t = x * (1.0f / TWO_PI), c = sin_turn(t + 0.25f);
    return sin_turn(t) / (c > 0.05f ? c : 0.05f);              /* div: at least 0.05 */
}
#endif
