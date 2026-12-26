/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* dubify: the sound core. See dub.h. */
#if !defined(FM1_HOST_TEST) && defined(__GCC_PI32V2__)
/* On the FM-1 the audio interrupt and everything it calls live in RAM, as the
 * SDK asks: flash is not readable while a sector is being written. */
#pragma code_seg(".volatile_ram_code")
#pragma const_seg(".volatile_ram.fm1")
#endif
#include "dub.h"
#include <string.h>

#define TICK      16                      /* control rate: every 16 samples */
#define TWO_PI    6.2831853f
#define TT        ((float)TICK / DUB_SR)  /* seconds per control tick */

enum { W_SQUARE, W_SAW, W_TRI, W_SINE };
enum { L_NONE, L_SQUARE, L_TRI, L_UP, L_DOWN, L_SH };

/* ------------------------------------------------------------ small math */
static inline void zero(void *p, unsigned bytes)        /* no libc call from the audio side */
{
    unsigned char *c = (unsigned char *)p;
    while (bytes--) *c++ = 0;
}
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
/* tan(x), 0 <= x < 1.5 */
static float tan_rad(float x)
{
    float t = x * (1.0f / TWO_PI);
    return sin_turn(t) / sin_turn(t + 0.25f);
}
static inline float exp2_fast(float x)
{
    union { float f; uint32_t u; } s;
    int i = (int)x;
    if ((float)i > x) --i;
    float f = x - (float)i;
    float p = 1.0f + f * (0.69314718f + f * (0.24022651f + f * (0.05550411f +
              f * (0.00961813f + f * 0.00133336f))));
    if (i < -126) i = -126;
    if (i > 127) i = 127;
    s.u = (uint32_t)(i + 127) << 23;
    return p * s.f;
}
/* log2(x), x > 0; used when a sound starts, never per sample */
static float log2_fast(float x)
{
    union { float f; uint32_t u; } s;
    s.f = x;
    int e = (int)((s.u >> 23) & 255U) - 127;
    s.u = (s.u & 0x007fffffU) | 0x3f800000U;
    float m = s.f;
    float ln = -1.7417939f + (2.8212026f + (-1.4699568f + (0.44717955f - 0.056570851f * m) * m) * m) * m;
    return (float)e + ln * 1.44269504f;
}
/* tanh-like, exactly +-1 beyond +-3 */
static inline float sat(float x)
{
    if (x > 3.0f) return 1.0f;
    if (x < -3.0f) return -1.0f;
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}
/* The output limiter. Under the threshold nothing happens to the signal at all: a loud
 * finished track passes sample for sample. Above it the level is turned down, both sides
 * together, by a gain that moves slowly compared with the music, so nothing is bent the
 * way a clipper bends it. It looks 1.1 ms ahead, so the gain is already down when the
 * peak arrives. */
#define LIM_T     0.975f        /* threshold */
#define LIM_CEIL  0.99f         /* nothing leaves above this */
#define LIM_ATT   0.1f          /* per sample: down within the look-ahead */
#define LIM_REL   1.5e-4f       /* per sample: back in about 150 ms */
#define LIM_HOLD  (DUB_SR / 50 + DUB_LOOKAHEAD)     /* 20 ms: bass does not ride the gain */
static inline void limit(dub_t *d, float l, float r, float *out)
{
    float pk = f_abs(l), b = f_abs(r);
    if (b > pk) pk = b;
    if (pk >= d->lim_env) { d->lim_env = pk; d->lim_hold = LIM_HOLD; }
    else if (d->lim_hold) --d->lim_hold;
    else {
        d->lim_env += (pk - d->lim_env) * LIM_REL;
        if (d->lim_env < 1e-6f) d->lim_env = 0.0f;      /* silence: rest at nothing, not at a vanishing number */
    }
    float want = d->lim_env > LIM_T ? LIM_T / d->lim_env : 1.0f;
    d->lim_g = want < d->lim_g ? d->lim_g + (want - d->lim_g) * LIM_ATT : want;
    unsigned at = d->lim_pos;
    out[0] = f_clamp(d->lim_l[at] * d->lim_g, -LIM_CEIL, LIM_CEIL);
    out[1] = f_clamp(d->lim_r[at] * d->lim_g, -LIM_CEIL, LIM_CEIL);
    d->lim_l[at] = l; d->lim_r[at] = r;
    d->lim_pos = at + 1U >= DUB_LOOKAHEAD ? 0U : at + 1U;
}
static inline float noise(dub_t *d)
{
    d->rng = d->rng * 1664525U + 1013904223U;
    return (float)(int32_t)d->rng * (1.0f / 2147483648.0f);
}
/* Coefficient for the plain one-pole y += c * (x - y), corner at hz. */
static inline float pole(float hz, float rate) { return 1.0f - exp2_fast(-9.0647f * hz / rate); }
/* The spring's damping keeps its older coefficient, which with the same plain update puts
 * the corner near half of hz; its decay was tuned that way. */
static inline float one_pole(float hz, float rate)
{
    float g = tan_rad(3.14159265f * hz / rate);
    return g / (1.0f + g);
}
static inline float coef_tau(float seconds) { return TT / (seconds + TT); }

/* ------------------------------------------------------------ ramps, biquads */
static inline void ramp_to(dub_ramp *r, float target, int n)
{
    /* a ramp ends a hair beside its target; the next block puts it exactly on it, so a
     * gain of 1 is 1 and the music under it is not changed in its last bit */
    float diff = target - r->cur;
    r->target = target;
    if (diff < 1e-5f && diff > -1e-5f) { r->cur = target; r->step = 0.0f; }
    else r->step = diff / (float)n;
}
static inline float ramp_next(dub_ramp *r) { r->cur += r->step; return r->cur; }

static inline float bq(const dub_bq *c, dub_bqs *s, float x)
{
    float y = c->b0 * x + s->z1;
    s->z1 = c->b1 * x - c->a1 * y + s->z2;
    s->z2 = c->b2 * x - c->a2 * y;
    return y;
}
/* Second-order Butterworth sections; two in series make a Linkwitz-Riley 4. */
static void design(float hz, dub_bq *lp, dub_bq *hp, dub_bq *ap)
{
    const float q = 0.70710678f;
    float k = tan_rad(3.14159265f * hz / DUB_SR);
    float n = 1.0f / (1.0f + k / q + k * k);
    float a1 = 2.0f * (k * k - 1.0f) * n, a2 = (1.0f - k / q + k * k) * n;
    if (lp) { lp->b0 = k * k * n; lp->b1 = 2.0f * lp->b0; lp->b2 = lp->b0; lp->a1 = a1; lp->a2 = a2; }
    if (hp) { hp->b0 = n; hp->b1 = -2.0f * n; hp->b2 = n; hp->a1 = a1; hp->a2 = a2; }
    if (ap) { ap->b0 = a2; ap->b1 = a1; ap->b2 = 1.0f; ap->a1 = a1; ap->a2 = a2; }
}

/* ------------------------------------------------------------ oscillators */
static inline float blep(float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}
static inline float osc(unsigned wave, float ph, float inc)
{
    switch (wave) {
    case W_SAW: return 2.0f * ph - 1.0f - blep(ph, inc);
    case W_TRI: return 4.0f * f_abs(ph - 0.5f) - 1.0f;
    case W_SINE: return sin_turn(ph);
    default: {
        float p2 = ph + 0.5f;
        if (p2 >= 1.0f) p2 -= 1.0f;
        return (ph < 0.5f ? 1.0f : -1.0f) + blep(ph, inc) - blep(p2, inc);
    }
    }
}

/* ------------------------------------------------------------ the bank */
struct preset {
    uint8_t wave, lfo;
    float hz, hz_end, sweep;     /* sweep seconds; 0: no sweep */
    float lfo_hz, lfo_oct, noise;
    float length;                /* seconds of decay; 0: held */
};
static const struct preset bank[16] = {
    { W_SQUARE, L_TRI,    700,  700, 0,     0.8f, 0.50f, 0,     0 },      /* wail */
    { W_SQUARE, L_SQUARE, 800,  800, 0,     2.5f, 0.30f, 0,     0 },      /* hi-lo */
    { W_SQUARE, L_UP,     600,  600, 0,     3.0f, 0.60f, 0,     0 },      /* whoop */
    { W_SQUARE, L_DOWN,   900,  900, 0,     4.0f, 0.60f, 0,     0 },      /* fall */
    { W_SINE,   L_SH,     700,  700, 0,    11.0f, 0.90f, 0,     0 },      /* bubble */
    { W_SQUARE, L_SQUARE, 1300, 1300, 0,   22.0f, 0.12f, 0,     0 },      /* trill */
    { W_SAW,    L_UP,     1000, 1000, 0,    8.0f, 0.35f, 0,     0 },      /* alarm */
    { W_TRI,    L_TRI,    500,  500, 0,     0.25f, 1.20f, 0,    0 },      /* slow sweep */
    { W_TRI,    L_NONE,   400,   60, 0.25f, 0,    0,     0,     0.5f },   /* tom drop */
    { W_TRI,    L_NONE,   1200,  50, 0.90f, 0,    0,     0,     1.4f },   /* long drop */
    { W_SAW,    L_NONE,   120, 3000, 0.70f, 0,    0,     0,     0.9f },   /* rise */
    { W_SAW,    L_NONE,   5000,  90, 0.06f, 0,    0,     0,     0.25f },  /* pew */
    { W_SQUARE, L_SQUARE, 2500, 200, 0.25f, 45.0f, 0.40f, 0,    0.5f },   /* ray */
    { W_SAW,    L_NONE,   2000, 1500, 0.10f, 0,   0,     1.0f,  0.2f },   /* splash */
    { W_SAW,    L_TRI,    900,  900, 0,     0.3f, 1.50f, 0.95f, 0 },      /* wind */
    { W_SINE,   L_NONE,   1760, 1760, 0,    0,    0,     0,     0.08f },  /* blip */
};

/* ------------------------------------------------------------ effect voices */
static dub_voice *voice_get(dub_t *d)
{
    for (unsigned i = 0; i < DUB_VOICES; ++i)
        if (!d->voice[i].on) return &d->voice[i];
    return &d->voice[d->next_voice++ % DUB_VOICES];
}
static void voice_clear(dub_voice *v, int machine, int variant)
{
    float lp = v->lp;
    zero(v, sizeof *v);
    v->lp = lp;
    v->on = 1; v->gate = 1;
    v->machine = (uint8_t)machine; v->variant = (uint8_t)variant;
    v->atk = coef_tau(0.003f); v->rel = coef_tau(0.02f);
    v->p_coef = 1.0f; v->p_coef_rel = 1.0f;
    v->lp_c = 0.352f;        /* about 7 kHz */
    v->gain = 0.5f;
}
/* Held voices follow their machine's knobs while they sound. */
static void siren_knobs(dub_t *d, dub_voice *v)
{
    const float *k = d->knob[DUB_M_SIREN];
    v->p_end = 7.2288f + k[DUB_K_PITCH] * 4.0f;                    /* 150..2400 Hz */
    v->lfo_inc = 0.25f * exp2_fast(k[DUB_K_RATE] * 6.3f) * TT;     /* 0.25..20 Hz */
    v->lfo_depth = k[DUB_K_DEPTH];                                 /* up to +-1 octave */
}
static void tone_knobs(dub_t *d, dub_voice *v)
{
    v->p_end = 9.9658f + (float)v->variant * (1.0f / 12.0f) + (d->knob[DUB_M_TONE][DUB_K_PITCH] - 0.5f) * 2.0f;
}
static void voice_begin(dub_voice *v)
{
    v->inc = exp2_fast(v->p) * (1.0f / DUB_SR);
    if (v->inc > 0.45f) v->inc = 0.45f;
    v->ph = v->wave == W_SAW ? 0.5f : v->wave == W_TRI ? 0.25f : 0.0f;   /* start at zero */
}

static void fx_now(dub_t *d, int machine, int variant, int on)
{
    if (!on) {
        for (unsigned i = 0; i < DUB_VOICES; ++i) {
            dub_voice *v = &d->voice[i];
            if (v->on && !v->oneshot && v->machine == machine && v->variant == variant) v->gate = 0;
        }
        return;
    }
    const float *k = d->knob[machine];
    if (machine == DUB_M_CRASH) {
        d->crash = 1.0f;
        d->crash_gain = 0.6f + 2.4f * k[DUB_K_DEPTH];
        return;
    }
    dub_voice *v = voice_get(d);
    voice_clear(v, machine, variant);
    switch (machine) {
    case DUB_M_SIREN:
        v->wave = W_SQUARE;
        v->lfo_shape = (uint8_t)(L_SQUARE + (variant & 3));
        siren_knobs(d, v);
        v->p = v->p_end; v->p_coef = coef_tau(0.02f);
        v->gain = 0.32f;
        break;
    case DUB_M_DROP: {
        float tau = 0.04f * exp2_fast(k[DUB_K_RATE] * 5.0f);       /* 0.04..1.28 s */
        float fall = k[DUB_K_DEPTH] * 5.0f;                        /* octaves */
        v->oneshot = 1;
        v->wave = (variant & 3) == 3 ? W_SQUARE : W_TRI;
        v->p = 6.6439f + k[DUB_K_PITCH] * 4.0f;                    /* 100..1600 Hz */
        v->p_end = (variant & 3) == 1 ? v->p + fall * 0.6f : v->p - fall;
        v->p_coef = coef_tau(tau);
        v->dec = 1.0f - coef_tau(tau * 1.5f + 0.08f);
        v->noise = (variant & 3) == 2 ? 0.5f : 0.0f;
        v->gain = 0.5f;
        break;
    }
    case DUB_M_ZAP: {
        float tau = 0.02f * exp2_fast(k[DUB_K_RATE] * 4.0f);       /* 20..320 ms */
        v->oneshot = 1;
        v->wave = W_SAW;
        v->p = 11.5507f + (k[DUB_K_PITCH] - 0.5f) * 2.0f;          /* around 3 kHz */
        v->p_end = 6.1293f;                                        /* 70 Hz */
        if ((variant & 3) == 1) { v->p_end = v->p + 1.4f; v->p = 7.6439f; }
        if ((variant & 3) == 2) { v->lfo_shape = L_SQUARE; v->lfo_inc = 45.0f * TT; v->lfo_depth = k[DUB_K_DEPTH]; }
        if ((variant & 3) == 3) { v->wave = W_SQUARE; tau *= 0.4f; }
        v->p_coef = coef_tau(tau);
        v->dec = 1.0f - coef_tau(tau * 2.2f);
        v->gain = 0.4f;
        break;
    }
    case DUB_M_BANK: {
        const struct preset *b = &bank[variant & 15];
        float shift = (k[DUB_K_PITCH] - 0.5f) * 2.0f;              /* +-1 octave */
        float speed = exp2_fast((k[DUB_K_RATE] - 0.5f) * 2.0f);    /* half..double */
        v->wave = b->wave; v->lfo_shape = b->lfo;
        v->p = log2_fast(b->hz) + shift;
        v->p_end = log2_fast(b->hz_end) + shift;
        v->p_coef = b->sweep > 0 ? coef_tau(b->sweep / speed) : 1.0f;
        v->lfo_inc = b->lfo_hz * speed * TT;
        v->lfo_depth = b->lfo_oct * 2.0f * k[DUB_K_DEPTH];
        v->noise = b->noise;
        if (b->length > 0) { v->oneshot = 1; v->dec = 1.0f - coef_tau(b->length / speed); }
        v->gain = b->noise > 0.5f ? 0.5f : b->length > 0 ? 0.42f : 0.32f;
        break;
    }
    case DUB_M_MOTOR:
        if (variant & 1) {                                         /* sub boom */
            v->oneshot = 1; v->wave = W_SINE;
            v->p = 6.6439f + k[DUB_K_PITCH];                       /* 100..200 Hz */
            v->p_end = 5.2479f;                                    /* 38 Hz */
            v->p_coef = coef_tau(0.15f);
            v->dec = 1.0f - coef_tau(0.8f);
            v->gain = 0.8f;
        } else {                                                   /* motor siren */
            float rise = 0.3f * exp2_fast(k[DUB_K_RATE] * 3.0f);   /* 0.3..2.4 s */
            v->motor = 1; v->wave = W_SAW;
            v->p_low = 6.4919f;                                    /* 90 Hz */
            v->p = v->p_low;
            v->p_end = 7.2288f + k[DUB_K_PITCH] * 3.0f;            /* 150..1200 Hz */
            v->p_coef = coef_tau(rise); v->p_coef_rel = coef_tau(rise * 1.6f);
            v->atk = coef_tau(0.03f); v->rel = coef_tau(rise * 1.2f);
            v->lp_c = 0.178f;                                      /* about 3 kHz */
            v->gain = 0.45f;
        }
        break;
    case DUB_M_TONE:
        v->wave = W_SINE;
        tone_knobs(d, v);
        v->p = v->p_end;
        v->gain = 0.4f;
        break;
    default: break;
    }
    voice_begin(v);
}

static void voice_tick(dub_t *d, dub_voice *v)
{
    if (v->on == 2) { v->on = 0; v->env = 0; v->env_step = 0; return; }
    if (v->motor) {
        float target = v->gate ? v->p_end : v->p_low;
        v->p += (target - v->p) * (v->gate ? v->p_coef : v->p_coef_rel);
    } else v->p += (v->p_end - v->p) * v->p_coef;

    float l = 0.0f;
    if (v->lfo_shape) {
        v->lfo_ph += v->lfo_inc;
        if (v->lfo_ph >= 1.0f) { v->lfo_ph -= 1.0f; v->sh = noise(d); }
        switch (v->lfo_shape) {
        case L_SQUARE: l = v->lfo_ph < 0.5f ? 1.0f : -1.0f; break;
        case L_TRI: l = 1.0f - 4.0f * f_abs(v->lfo_ph - 0.5f); break;
        case L_UP: l = 2.0f * v->lfo_ph - 1.0f; break;
        case L_DOWN: l = 1.0f - 2.0f * v->lfo_ph; break;
        default: l = v->sh; break;
        }
    }
    float inc = exp2_fast(v->p + v->lfo_depth * l) * (1.0f / DUB_SR);
    if (inc > 0.45f) inc = 0.45f;
    v->inc_step = (inc - v->inc) * (1.0f / TICK);
    v->nz_c = f_clamp(inc * 20.0f, 0.004f, 0.9f);

    float target;
    if (v->oneshot) {
        if (v->gate) { target = 1.0f; v->gate = 0; }
        else { target = v->env * v->dec; if (target < 1e-4f) { target = 0.0f; v->on = 2; } }
    } else {
        target = v->env + ((v->gate ? 1.0f : 0.0f) - v->env) * (v->gate ? v->atk : v->rel);
        if (!v->gate && target < 1e-4f) { target = 0.0f; v->on = 2; }
    }
    v->env_step = (target - v->env) * (1.0f / TICK);
}
static inline float voice_sample(dub_t *d, dub_voice *v)
{
    v->inc += v->inc_step;
    v->ph += v->inc;
    if (v->ph >= 1.0f) v->ph -= 1.0f;
    v->env += v->env_step;
    float o = osc(v->wave, v->ph, v->inc);
    if (v->noise > 0.0f) {
        v->nz += v->nz_c * (noise(d) - v->nz);
        o += (v->nz * 2.5f - o) * v->noise;
    }
    v->lp += v->lp_c * (o - v->lp);
    return v->lp * v->env * v->gain;
}

/* ------------------------------------------------------------ the reed */
static void reed_now(dub_t *d, int note, int on)
{
    if (!on) {
        for (unsigned i = 0; i < DUB_REEDS; ++i)
            if (d->reed[i].on && d->reed[i].gate && d->reed[i].note == note) d->reed[i].gate = 0;
        return;
    }
    dub_reed_voice *r = 0;
    for (unsigned i = 0; i < DUB_REEDS && !r; ++i) if (!d->reed[i].on) r = &d->reed[i];
    if (!r) {                       /* take the quietest released one, else the first */
        r = &d->reed[0];
        for (unsigned i = 1; i < DUB_REEDS; ++i)
            if (!d->reed[i].gate && (r->gate || d->reed[i].env < r->env)) r = &d->reed[i];
    }
    float lp = r->lp, lp2 = r->lp2;
    zero(r, sizeof *r);
    r->lp = lp; r->lp2 = lp2;
    r->on = 1; r->gate = 1; r->note = (uint8_t)note;
    r->inc = exp2_fast(((float)note - 69.0f) * (1.0f / 12.0f) + 8.78136f) * (1.0f / DUB_SR);  /* 440 Hz at 69 */
    r->inc_eff = r->inc;
    r->breath = 1.0f;
}
static void reed_tick(dub_reed_voice *r)
{
    if (r->on == 2) { r->on = 0; r->env = 0; r->env_step = 0; return; }
    float target = r->env + ((r->gate ? 1.0f : 0.0f) - r->env) * (r->gate ? coef_tau(0.03f) : coef_tau(0.09f));
    if (!r->gate && target < 1e-4f) { target = 0.0f; r->on = 2; }
    r->env_step = (target - r->env) * (1.0f / TICK);
    r->breath *= 1.0f - coef_tau(0.05f);
    r->age += TT;
    r->vib += 5.3f * TT;
    if (r->vib >= 1.0f) r->vib -= 1.0f;
    float depth = f_clamp((r->age - 0.25f) * 2.0f, 0.0f, 1.0f) * 0.007f;   /* about 12 cents */
    r->inc_eff = r->inc * (1.0f + depth * sin_turn(r->vib));
}
static inline float reed_sample(dub_t *d, dub_reed_voice *r)
{
    r->ph += r->inc_eff;
    if (r->ph >= 1.0f) r->ph -= 1.0f;
    r->env += r->env_step;
    float p2 = r->ph + 0.68f;
    if (p2 >= 1.0f) p2 -= 1.0f;
    float pulse = (r->ph < 0.32f ? 1.36f : -0.64f) + blep(r->ph, r->inc_eff) - blep(p2, r->inc_eff);   /* 32 % duty, no DC */
    float saw = 2.0f * r->ph - 1.0f - blep(r->ph, r->inc_eff);
    float x = 0.6f * pulse + 0.4f * saw + noise(d) * (0.04f + 0.5f * r->breath);
    r->lp += 0.30f * (x - r->lp);
    r->lp2 += 0.45f * (r->lp - r->lp2);
    return r->lp2 * r->env * 0.24f;
}

/* ------------------------------------------------------------ triggers */
static void post(dub_t *d, int kind, int a, int b, int on)
{
    unsigned w = d->q_write, next = (w + 1U) & 31U;
    if (next == d->q_read) return;                        /* full: drop it rather than wait */
    d->queue[w].kind = (uint8_t)kind; d->queue[w].a = (uint8_t)a; d->queue[w].b = (uint8_t)b; d->queue[w].on = (uint8_t)on;
    d->q_write = (uint8_t)next;
}
void dub_fx(dub_t *d, int machine, int variant, int on)
{
    if (!d || machine < 0 || machine >= DUB_M_COUNT || variant < 0 || variant > 255) return;
    post(d, 0, machine, variant, on != 0);
}
void dub_reed(dub_t *d, int note, int on)
{
    if (!d || note < 0 || note > 127) return;
    post(d, 1, note, 0, on != 0);
}
static void take_posted(dub_t *d)
{
    while (d->q_read != d->q_write) {
        unsigned r = d->q_read;
        if (d->queue[r].kind) reed_now(d, d->queue[r].a, d->queue[r].on);
        else fx_now(d, d->queue[r].a, d->queue[r].b, d->queue[r].on);
        d->q_read = (uint8_t)((r + 1U) & 31U);
    }
}

/* ------------------------------------------------------------ tape echo */
/* The loop loses its bass (two poles at LOOP_HP_HZ) and its top (two poles at the tone)
 * with every pass, so a repeat is thinner than the one before, and what is left when the
 * feedback is at the top is the middle: 550 Hz with the tone dark, 1.5 kHz with it bright. */
#define LOOP_HP_HZ 200.0f
#define ECHO_RETURN 2.0f        /* with the level at 65 the first repeat of a throw is as loud as what was thrown; above, louder */
#define MAKEUP_A   1.1005f      /* 1 / (the loop's best gain), fitted over the tone: A + dark * (B + dark * C) */
#define MAKEUP_B   0.0311f
#define MAKEUP_C   0.2179f
static inline float echo_step(dub_t *d, float in, float lp_c, float makeup, float hp_c, float rec, float play)
{
    const int n = DUB_ECHO_MAX;
    float y;
    float want = d->par[DUB_P_ECHO_FEEDBACK];
    if (d->push && want < 1.25f) want = 1.25f;
    d->e_fb += (want * makeup - d->e_fb) * 0.002f;
    /* the motor takes its time: changing the delay bends the pitch */
    d->e_delay += (d->par[DUB_P_ECHO_TIME] * (float)DUB_FX_SR - d->e_delay) * 3.5e-4f;
    d->e_wow += 0.55f / DUB_FX_SR;
    if (d->e_wow >= 1.0f) d->e_wow -= 1.0f;
    d->e_flut += 6.3f / DUB_FX_SR;
    if (d->e_flut >= 1.0f) d->e_flut -= 1.0f;
    float delay = d->e_delay + d->par[DUB_P_ECHO_WOW] * (19.0f * sin_turn(d->e_wow) + 0.56f * sin_turn(d->e_flut));
    delay = f_clamp(delay, 4.0f, (float)(n - 4));

    if (d->hold) {
        /* Hold: the loop is copied onto itself, sample for sample, so it
         * neither fades nor dulls however long it is held. */
        if (!d->holding) { d->holding = 1; d->hold_d = (int)(delay + 0.5f); }
        int from = d->ew - d->hold_d;
        if (from < 0) from += n;
        int16_t raw = d->tape[from];
        d->tape[d->ew] = raw;
        y = (float)raw * (1.0f / 32768.0f);
    } else {
        d->holding = 0;
        float pos = (float)d->ew - delay;
        if (pos < 0.0f) pos += (float)n;
        int i1 = (int)pos;
        if (i1 >= n) i1 = 0;
        float fr = pos - (float)i1;
        int i0 = i1 ? i1 - 1 : n - 1, i2 = i1 + 1 < n ? i1 + 1 : 0, i3 = i2 + 1 < n ? i2 + 1 : 0;
        float y0 = d->tape[i0], y1 = d->tape[i1], y2 = d->tape[i2], y3 = d->tape[i3];
        float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        y = (((c3 * fr + c2) * fr + c1) * fr + y1) * (1.0f / 32768.0f);
    }
    d->e_hp += hp_c * (y - d->e_hp);
    y -= d->e_hp;
    d->e_hp2 += hp_c * (y - d->e_hp2);
    y -= d->e_hp2;
    d->e_lp1 += lp_c * (y - d->e_lp1);
    d->e_lp2 += lp_c * (d->e_lp1 - d->e_lp2);
    y = d->e_lp2;
    if (!d->hold) {
        float hiss = d->e_fb > 1.0f ? noise(d) * 6e-4f : 0.0f;   /* lets it start by itself */
        d->tape[d->ew] = (int16_t)(sat(in * rec + y * d->e_fb + hiss) * 32767.0f);
    }
    if (++d->ew >= n) d->ew = 0;
    return y * play;
}

/* ------------------------------------------------------------ spring */
static inline float spring_run(dub_spring *s, float x, float a, float g, float damp_c)
{
    float in = x + s->fb * g;
    int pos = s->ap;
    for (unsigned i = 0; i < DUB_AP_STAGES; ++i) {        /* highs arrive late: the chirp */
        float *st = &s->v[i][pos];
        float v = in - a * *st;
        in = a * v + *st;
        *st = v;
    }
    s->ap = pos + 1 >= s->k ? 0 : pos + 1;
    float y = s->line[s->w];
    s->line[s->w] = in;
    if (++s->w >= s->len) s->w = 0;
    s->damp += damp_c * (y - s->damp);
    s->fb = s->damp;
    return y;
}

/* ------------------------------------------------------------ setup */
/* What the echo and the spring get from the music is the music without its bass: a whole
 * track thrown into an echo otherwise comes back as rumble. Second order below, first
 * order above (which also keeps the half-rate bus free of what it cannot carry). */
#define SEND_HP_HZ 280.0f
#define SEND_LP_C  0.6311f      /* 7 kHz */
void dub_set(dub_t *d, int param, float value)
{
    if (!d || param < 0 || param >= DUB_P_COUNT) return;
    switch (param) {
    case DUB_P_DECK_FILTER: value = f_clamp(value, -1.0f, 1.0f); break;
    case DUB_P_ECHO_TIME: value = f_clamp(value, 0.03f, 1.19f); break;
    case DUB_P_ECHO_FEEDBACK: value = f_clamp(value, 0.0f, 1.4f); break;
    default: value = f_clamp(value, 0.0f, 1.0f); break;
    }
    d->par[param] = value;
}
void dub_knob(dub_t *d, int machine, int knob, float value)
{
    if (!d || machine < 0 || machine >= DUB_M_COUNT || knob < 0 || knob >= DUB_KNOBS) return;
    d->knob[machine][knob] = f_clamp(value, 0.0f, 1.0f);
}
void dub_hold(dub_t *d, int on) { if (d) d->hold = on ? 1 : 0; }
void dub_throw(dub_t *d, int on) { if (d) d->throw_on = on ? 1 : 0; }
void dub_cut(dub_t *d, int on) { if (d) d->cut = on ? 1 : 0; }
void dub_push(dub_t *d, int on) { if (d) d->push = on ? 1 : 0; }

void dub_init(dub_t *d)
{
    static const float defaults[DUB_P_COUNT] = {
        [DUB_P_DECK_LEVEL] = 1.0f, [DUB_P_DECK_LOW] = 1.0f, [DUB_P_DECK_MID] = 1.0f, [DUB_P_DECK_HIGH] = 1.0f,
        [DUB_P_MACH_LEVEL] = 0.7f, [DUB_P_MACH_ECHO] = 0.5f, [DUB_P_MACH_REV] = 0.15f,
        [DUB_P_ECHO_TIME] = 0.375f, [DUB_P_ECHO_FEEDBACK] = 0.5f, [DUB_P_ECHO_TONE] = 0.5f,
        [DUB_P_ECHO_WOW] = 0.3f, [DUB_P_ECHO_LEVEL] = 0.65f, [DUB_P_ECHO_TO_REV] = 0.1f,
        [DUB_P_REV_DECAY] = 0.5f, [DUB_P_REV_TONE] = 0.5f, [DUB_P_REV_LEVEL] = 0.7f,
        [DUB_P_MASTER] = 0.9f,
    };
    static const float knobs[DUB_M_COUNT][DUB_KNOBS] = {
        [DUB_M_SIREN] = { 0.50f, 0.45f, 0.45f }, [DUB_M_DROP] = { 0.45f, 0.55f, 0.60f },
        [DUB_M_ZAP] = { 0.50f, 0.40f, 0.50f },   [DUB_M_BANK] = { 0.50f, 0.50f, 0.50f },
        [DUB_M_MOTOR] = { 0.50f, 0.40f, 0.50f }, [DUB_M_CRASH] = { 0.50f, 0.50f, 0.70f },
        [DUB_M_TONE] = { 0.50f, 0.50f, 0.50f },
    };
    if (!d) return;
    memset(d, 0, sizeof *d);
    memcpy(d->par, defaults, sizeof defaults);
    memcpy(d->knob, knobs, sizeof knobs);
    d->rng = 0x2545f491U;
    design(220.0f, &d->lp1, &d->hp1, 0);
    design(2400.0f, &d->lp2, &d->hp2, &d->ap2);
    design(SEND_HP_HZ, 0, &d->send_hp, 0);
    d->lim_g = 1.0f;
    d->g_deck.cur = d->par[DUB_P_DECK_LEVEL];
    d->g_low.cur = d->g_mid.cur = d->g_high.cur = 1.0f;
    d->g_mach.cur = d->par[DUB_P_MACH_LEVEL];
    d->g_msend.cur = d->par[DUB_P_MACH_ECHO];
    d->g_mrev.cur = d->par[DUB_P_MACH_REV];
    d->g_echo.cur = d->par[DUB_P_ECHO_LEVEL];
    d->g_rev.cur = d->par[DUB_P_REV_LEVEL];
    d->g_master.cur = d->par[DUB_P_MASTER];
    d->g_e2r.cur = d->par[DUB_P_ECHO_TO_REV];
    d->e_delay = d->par[DUB_P_ECHO_TIME] * (float)DUB_FX_SR;
    d->e_fb = d->par[DUB_P_ECHO_FEEDBACK];
    d->spring[0].len = 728; d->spring[0].k = 2;     /* 33 ms */
    d->spring[1].len = 904; d->spring[1].k = 2;     /* 41 ms */
}

/* ------------------------------------------------------------ the block */
static void control_tick(dub_t *d)
{
    for (unsigned i = 0; i < DUB_VOICES; ++i) {
        dub_voice *v = &d->voice[i];
        if (!v->on) continue;
        if (v->gate && !v->oneshot) {
            if (v->machine == DUB_M_SIREN) siren_knobs(d, v);
            else if (v->machine == DUB_M_TONE) tone_knobs(d, v);
        }
        voice_tick(d, v);
    }
    for (unsigned i = 0; i < DUB_REEDS; ++i)
        if (d->reed[i].on) reed_tick(&d->reed[i]);
}
static inline float decimate(const float *h, unsigned pos)
{
    /* half-band, seven taps: -1 0 9 16 9 0 -1 over 32 */
    return (16.0f * h[(pos - 4) & 7] + 9.0f * (h[(pos - 3) & 7] + h[(pos - 5) & 7])
            - (h[(pos - 1) & 7] + h[(pos - 7) & 7])) * (1.0f / 32.0f);
}

void dub_process(dub_t *d, const float *in, float *out, int frames)
{
    if (!d || !out || frames <= 0 || (frames & 1)) return;
    const float *p = d->par;
    take_posted(d);
    ramp_to(&d->g_deck, p[DUB_P_DECK_LEVEL], frames);
    ramp_to(&d->g_low, p[DUB_P_DECK_LOW], frames);
    ramp_to(&d->g_mid, p[DUB_P_DECK_MID], frames);
    ramp_to(&d->g_high, p[DUB_P_DECK_HIGH], frames);
    ramp_to(&d->g_dsend, d->throw_on ? 1.0f : p[DUB_P_DECK_ECHO], frames);
    ramp_to(&d->g_drev, p[DUB_P_DECK_REV], frames);
    ramp_to(&d->g_mach, p[DUB_P_MACH_LEVEL], frames);
    ramp_to(&d->g_msend, p[DUB_P_MACH_ECHO], frames);
    ramp_to(&d->g_mrev, p[DUB_P_MACH_REV], frames);
    ramp_to(&d->g_echo, d->cut ? 0.0f : p[DUB_P_ECHO_LEVEL], frames);
    ramp_to(&d->g_phaser, p[DUB_P_PHASER], frames);
    ramp_to(&d->g_rev, p[DUB_P_REV_LEVEL], frames);
    ramp_to(&d->g_master, p[DUB_P_MASTER], frames);
    ramp_to(&d->g_e2r, p[DUB_P_ECHO_TO_REV], frames);

    /* the deck's sweep filter: left of the middle a low-pass, right a high-pass */
    d->f_cur += (p[DUB_P_DECK_FILTER] - d->f_cur) * 0.25f;
    {
        float a = f_abs(d->f_cur);
        float mix = f_clamp((a - 0.03f) * 20.0f, 0.0f, 1.0f);
        float t = f_clamp((a - 0.03f) * (1.0f / 0.97f), 0.0f, 1.0f);
        float hz = d->f_cur < 0 ? 18000.0f * exp2_fast(-7.2f * t) : 25.0f * exp2_fast(7.9f * t);
        float g = tan_rad(3.14159265f * f_clamp(hz, 20.0f, 18000.0f) / DUB_SR);
        d->f_hp = d->f_cur > 0;
        d->f_k = 0.83f;
        d->f_a1 = 1.0f / (1.0f + g * (g + d->f_k));
        d->f_a2 = g * d->f_a1;
        d->f_a3 = g * d->f_a2;
        d->f_mix = mix;
    }
    /* the phaser: four all-passes a side, swept slowly, the two sides a quarter turn apart */
    const int phasing = d->g_phaser.cur > 0.0005f || p[DUB_P_PHASER] > 0.0005f;
    if (phasing) {
        d->ph_lfo += 0.17f * (float)frames / DUB_SR;
        if (d->ph_lfo >= 1.0f) d->ph_lfo -= 1.0f;
        for (int c = 0; c < 2; ++c) {
            float t = d->ph_lfo + 0.25f * (float)c;
            if (t >= 1.0f) t -= 1.0f;
            float g = tan_rad(3.14159265f * 340.0f * exp2_fast(1.3f + 1.3f * sin_turn(t)) / DUB_SR);
            d->ph_a[c] = (1.0f - g) / (1.0f + g);
        }
    }
    const float e_lp = pole(1500.0f * exp2_fast(2.6f * p[DUB_P_ECHO_TONE]), DUB_FX_SR);    /* 1.5 .. 9 kHz */
    const float e_hp = pole(LOOP_HP_HZ, DUB_FX_SR);
    /* the loop's filters cost a little level; make it up so that 1 means 1 */
    const float dark = 1.0f - p[DUB_P_ECHO_TONE];
    const float e_makeup = MAKEUP_A + dark * (MAKEUP_B + dark * MAKEUP_C);
    /* echo drive: the tape recorded hotter and played back quieter, so that a throw at an
     * everyday level comes back as loud as it would clean, only thicker */
    const float e_rec = 1.0f + 2.5f * p[DUB_P_ECHO_DRIVE], e_play = ECHO_RETURN * 0.25f / sat(0.25f * e_rec);
    const float rt = 0.6f * exp2_fast(2.9f * p[DUB_P_REV_DECAY]);            /* seconds */
    const float g0 = exp2_fast(-9.966f * 0.040f / rt), g1 = -exp2_fast(-9.966f * 0.048f / rt);
    const float damp = one_pole(3000.0f * exp2_fast(p[DUB_P_REV_TONE]), DUB_FX_SR);
    const float r_out = pole(2200.0f * exp2_fast(1.2f * p[DUB_P_REV_TONE]), DUB_FX_SR);     /* 2.2 .. 5 kHz */
    /* drive: bass and middle pushed into the curve each on their own (so the bass does not
     * pump the rest), the top left clean; turned back down so that music at an everyday
     * level comes out as loud as it went in. At 0 the music is not touched. */
    d->drv += (p[DUB_P_DRIVE] - d->drv) * 0.2f;
    const int driving = d->drv > 0.002f;
    const float drive_in = 1.0f + 3.0f * d->drv, drive_out = 0.2f / sat(0.2f * drive_in);
    const float hiss = p[DUB_P_HISS] * 0.012f;
    /* With all three bands in and nothing driven, the music takes the straight way and
     * leaves exactly as it came. The bands sum to the same loudness at every pitch but
     * turn the phase, and a loud finished track, flat-topped as it is, comes out of that
     * with higher peaks than it went in with: so they are in the way only while a kill
     * (or the drive) needs them. They keep running. Into the bands it goes at once, in
     * the block in which the kill moves; back to the straight way it goes over 30 ms,
     * slowly enough that the turning phase is not heard as a tick. */
    const int banded = p[DUB_P_DECK_LOW] < 1.0f || p[DUB_P_DECK_MID] < 1.0f || p[DUB_P_DECK_HIGH] < 1.0f
                    || d->g_low.cur < 0.9999f || d->g_mid.cur < 0.9999f || d->g_high.cur < 0.9999f || driving;
    ramp_to(&d->g_iso, banded ? 1.0f : d->g_iso.cur > 0.1f ? d->g_iso.cur - 0.1f : 0.0f, frames);

    for (int i = 0; i < frames; i += 2) {
        float dl[2], dr[2];
        for (int j = 0; j < 2; ++j) {
            if ((d->tick++ & (TICK - 1)) == 0) control_tick(d);
            float x[2] = { in ? in[2 * (i + j)] : 0.0f, in ? in[2 * (i + j) + 1] : 0.0f };
            float gl = ramp_next(&d->g_low), gm = ramp_next(&d->g_mid), gh = ramp_next(&d->g_high);
            float gd = ramp_next(&d->g_deck), gp = ramp_next(&d->g_phaser), iso = ramp_next(&d->g_iso);
            float send = 0.0f;
            for (int c = 0; c < 2; ++c) {
                /* the sweep filter first: it shapes the music for the desk and for the sends alike */
                float y = x[c];
                float v3 = y - d->f_ic2[c];
                float v1 = d->f_a1 * d->f_ic1[c] + d->f_a2 * v3;
                float v2 = d->f_ic2[c] + d->f_a2 * d->f_ic1[c] + d->f_a3 * v3;
                d->f_ic1[c] = 2.0f * v1 - d->f_ic1[c];
                d->f_ic2[c] = 2.0f * v2 - d->f_ic2[c];
                float f = d->f_hp ? y - d->f_k * v1 - v2 : v2;
                y += (f - y) * d->f_mix;
                send += y;                              /* the sends leave here, before the kills */
                /* three bands, each with its kill */
                float low = bq(&d->lp1, &d->s_lp1[c][1], bq(&d->lp1, &d->s_lp1[c][0], y));
                low = bq(&d->ap2, &d->s_ap2[c], low);
                float rest = bq(&d->hp1, &d->s_hp1[c][1], bq(&d->hp1, &d->s_hp1[c][0], y));
                float mid = bq(&d->lp2, &d->s_lp2[c][1], bq(&d->lp2, &d->s_lp2[c][0], rest));
                float high = bq(&d->hp2, &d->s_hp2[c][1], bq(&d->hp2, &d->s_hp2[c][0], rest));
                low *= gl; mid *= gm; high *= gh;
                if (c == 0) {
                    float t = f_abs(low) * gd; if (t > d->meter[DUB_MT_LOW]) d->meter[DUB_MT_LOW] = t;
                    t = f_abs(mid) * gd; if (t > d->meter[DUB_MT_MID]) d->meter[DUB_MT_MID] = t;
                    t = f_abs(high) * gd; if (t > d->meter[DUB_MT_HIGH]) d->meter[DUB_MT_HIGH] = t;
                }
                if (driving) { low = sat(low * drive_in) * drive_out; mid = sat(mid * drive_in) * drive_out; }
                y += (low + mid + high - y) * iso;
                if (phasing) {
                    float in = y + d->ph_fb[c] * 0.45f, a = d->ph_a[c];
                    for (int k = 0; k < 4; ++k) {
                        float o = d->ph_z[c][k] - a * in;
                        d->ph_z[c][k] = in + a * o;
                        in = o;
                    }
                    d->ph_fb[c] = in;
                    y += (in - y) * 0.5f * gp;
                }
                x[c] = y * gd;
            }
            float m = 0.0f;
            for (unsigned v = 0; v < DUB_VOICES; ++v)
                if (d->voice[v].on) m += voice_sample(d, &d->voice[v]);
            for (unsigned v = 0; v < DUB_REEDS; ++v)
                if (d->reed[v].on) m += reed_sample(d, &d->reed[v]);
            m *= ramp_next(&d->g_mach);
            if (f_abs(m) > d->meter[DUB_MT_MACHINES]) d->meter[DUB_MT_MACHINES] = f_abs(m);
            send = bq(&d->send_hp, &d->s_send, 0.5f * send);
            d->send_lp += SEND_LP_C * (send - d->send_lp);
            d->eb[d->bpos & 7] = d->send_lp * ramp_next(&d->g_dsend) + m * ramp_next(&d->g_msend);
            d->rb[d->bpos & 7] = d->send_lp * ramp_next(&d->g_drev) + m * ramp_next(&d->g_mrev);
            ++d->bpos;
            dl[j] = x[0] + m;
            dr[j] = x[1] + m;
        }
        /* echo and spring, once per pair */
        float n = noise(d);
        float e = echo_step(d, decimate(d->eb, d->bpos) + n * hiss, e_lp, e_makeup, e_hp, e_rec, e_play);
        float e2r = d->g_e2r.cur;
        d->crash *= 0.99819f;                              /* 25 ms */
        d->crash_lp += 0.1f * (n - d->crash_lp);
        float rin = decimate(d->rb, d->bpos) + e * e2r + n * hiss * 0.5f
                  + (d->crash_lp * 3.0f + n * 0.4f) * d->crash * d->crash_gain;
        d->r_hp += 0.0209f * (rin - d->r_hp);              /* 75 Hz: springs carry no sub; the crash keeps its thump */
        rin = (rin - d->r_hp) * 0.5f;
        float s0 = spring_run(&d->spring[0], rin, 0.62f, g0, damp);
        float s1 = spring_run(&d->spring[1], rin, 0.55f, g1, damp);
        float rl = s0 + 0.25f * s1, rr = s1 + 0.25f * s0;
        d->r_olp[0] += r_out * (rl - d->r_olp[0]); d->r_olp2[0] += r_out * (d->r_olp[0] - d->r_olp2[0]);
        d->r_olp[1] += r_out * (rr - d->r_olp[1]); d->r_olp2[1] += r_out * (d->r_olp[1] - d->r_olp2[1]);
        d->ret_e[1] = e; d->ret_l[1] = d->r_olp2[0]; d->ret_r[1] = d->r_olp2[1];
        {
            float t = f_abs(e) * d->g_echo.cur; if (t > d->meter[DUB_MT_ECHO]) d->meter[DUB_MT_ECHO] = t;
            t = f_abs(d->r_olp2[0]) * d->g_rev.cur; if (t > d->meter[DUB_MT_SPRING]) d->meter[DUB_MT_SPRING] = t;
        }

        for (int j = 0; j < 2; ++j) {
            float t = j ? 1.0f : 0.5f;
            float ev = d->ret_e[0] + (d->ret_e[1] - d->ret_e[0]) * t;
            float lv = d->ret_l[0] + (d->ret_l[1] - d->ret_l[0]) * t;
            float rv = d->ret_r[0] + (d->ret_r[1] - d->ret_r[0]) * t;
            float ge = ramp_next(&d->g_echo), gr = ramp_next(&d->g_rev), gm = ramp_next(&d->g_master);
            ramp_next(&d->g_e2r);
            limit(d, (dl[j] + ev * ge + lv * gr) * gm, (dr[j] + ev * ge + rv * gr) * gm, &out[2 * (i + j)]);
        }
        d->ret_e[0] = d->ret_e[1]; d->ret_l[0] = d->ret_l[1]; d->ret_r[0] = d->ret_r[1];
    }
}

void dub_meters(dub_t *d, float out[DUB_METERS])
{
    if (!d || !out) return;
    for (int i = 0; i < DUB_METERS; ++i) { out[i] = d->meter[i]; d->meter[i] = 0.0f; }
}
