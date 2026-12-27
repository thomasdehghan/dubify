/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* dubify: the sound core's other half. See dub.h.
 *
 * What the control task calls: setting the core up, setting its parameters, posting its
 * triggers and reading its meters. None of it runs in the audio interrupt, so none of it
 * has to live in the FM-1's RAM; dub.c, which does, stays as small as it can be. */
#include "dub.h"
#include "dub_small.h"
#include <string.h>

/* ------------------------------------------------------------ filters */
/* Second-order Butterworth sections; two in series make a Linkwitz-Riley 4. */
static void design(float hz, dub_bq *lp, dub_bq *hp, dub_bq *ap)
{
    const float q = 0.70710678f;
    float k = tan_rad(3.14159265f * hz / DUB_SR);
    float n = 1.0f / (1.0f + k / q + k * k);                    /* div: q is 0.707; k is a tangent, not negative: the sum is at least 1 */
    float a1 = 2.0f * (k * k - 1.0f) * n, a2 = (1.0f - k / q + k * k) * n;     /* div: q is 0.707 */
    if (lp) { lp->b0 = k * k * n; lp->b1 = 2.0f * lp->b0; lp->b2 = lp->b0; lp->a1 = a1; lp->a2 = a2; }
    if (hp) { hp->b0 = n; hp->b1 = -2.0f * n; hp->b2 = n; hp->a1 = a1; hp->a2 = a2; }
    if (ap) { ap->b0 = a2; ap->b1 = a1; ap->b2 = 1.0f; ap->a1 = a1; ap->a2 = a2; }
}

/* ------------------------------------------------------------ setup */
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

/* What the echo and the spring get from the music is the music without its bass: a whole
 * track thrown into an echo otherwise comes back as rumble. Second order below, first
 * order above (which also keeps the half-rate bus free of what it cannot carry). */
#define SEND_HP_HZ 280.0f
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

/* The corner below which the echo and the spring get nothing of the music. Set from the
 * control task while the sound runs: a handful of numbers, written one after the other. */
void dub_send_corner(dub_t *d, float hz)
{
    if (!d) return;
    design(f_clamp(hz, 100.0f, 2000.0f), 0, &d->send_hp, 0);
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

/* ------------------------------------------------------------ meters */
void dub_meters(dub_t *d, float out[DUB_METERS])
{
    if (!d || !out) return;
    for (int i = 0; i < DUB_METERS; ++i) { out[i] = d->meter[i]; d->meter[i] = 0.0f; }
}
