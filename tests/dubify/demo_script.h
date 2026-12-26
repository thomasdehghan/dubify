/* The demo: a plain riddim that stands in for the music from the phone, and a script
 * that plays the desk on top of it. Shared by demo.c (sound) and film.c (sound and screen). */
#ifndef DEMO_SCRIPT_H
#define DEMO_SCRIPT_H
#include "dubify/dub.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N 128
#define BPM 72.0
#define BEAT (60.0 / BPM)
#define BEATS 80
#define TAIL 7.0

/* ------------------------------------------------------------ the riddim */
static unsigned rng = 12345;
static float white(void) { rng = rng * 1664525U + 1013904223U; return (float)(int32_t)rng / 2147483648.0f; }

static struct {
    double kick_t, rim_t, hat_t, bass_t, skank_t;
    float hat_amp, skank_amp, bass_hz, chord[3], bass_ph, kick_ph, sk_ph[3], sk_lp, rim_bp1, rim_bp2, hat_hp, rim_ph;
    int step;
} r = { .kick_t = 9, .rim_t = 9, .hat_t = 9, .bass_t = 9, .skank_t = 9, .step = -1 };

static const float bassline[2][16] = {    /* Hz, 0 = hold */
    { 55.0f, 0, 0, 55.0f, 0, 0, 65.41f, 0, 73.42f, 0, 0, 0, 82.41f, 0, 73.42f, 0 },
    { 55.0f, 0, 0, 0, 49.0f, 0, 55.0f, 0, 0, 0, 0, 0, 41.2f, 0, 49.0f, 0 },
};
static void riddim(float *l, float *rr, long n)
{
    const double dt = 1.0 / DUB_SR, s16 = BEAT / 4.0;
    double t = (double)n * dt;
    int step = (int)(t / s16);
    if (step != r.step && t < BEATS * BEAT) {
        r.step = step;
        int s = step & 15, bar = step / 16;
        float tr = (bar & 3) >= 2 ? 0.8909f : 1.0f;            /* two bars A minor, two bars G */
        if (s == 0 || s == 8 || (s == 14 && (bar & 1))) r.kick_t = 0;
        if (s == 8) r.rim_t = 0;
        if ((s & 1) == 0) { r.hat_t = 0; r.hat_amp = (s & 3) == 2 ? 1.0f : 0.45f; }
        if (s == 4 || s == 12) { r.skank_t = 0; r.skank_amp = 1.0f; }
        if (s == 6 || s == 14) { r.skank_t = 0; r.skank_amp = 0.5f; }
        r.chord[0] = 220.0f * tr; r.chord[1] = 261.63f * tr; r.chord[2] = 329.63f * tr;
        if (tr < 1.0f) { r.chord[0] = 196.0f; r.chord[1] = 246.94f; r.chord[2] = 293.66f; }
        float b = bassline[bar & 1][s];
        if (b > 0) { r.bass_hz = b * tr; r.bass_t = 0; }
    }
    /* kick */
    float kick = 0;
    if (r.kick_t < 0.6) {
        float hz = 45.0f + 75.0f * expf(-(float)r.kick_t / 0.035f);
        r.kick_ph += hz * (float)dt;
        kick = sinf(6.2831853f * r.kick_ph) * expf(-(float)r.kick_t / 0.17f);
        r.kick_t += dt;
    } else r.kick_ph = 0;
    /* rim */
    float rim = 0;
    if (r.rim_t < 0.4) {
        float e = expf(-(float)r.rim_t / 0.07f), x = white();
        r.rim_bp1 += 0.25f * (x - r.rim_bp1); r.rim_bp2 += 0.08f * (r.rim_bp1 - r.rim_bp2);
        r.rim_ph += 330.0f * (float)dt;
        rim = ((r.rim_bp1 - r.rim_bp2) * 1.6f + 0.5f * sinf(6.2831853f * r.rim_ph) * expf(-(float)r.rim_t / 0.03f)) * e;
        r.rim_t += dt;
    }
    /* hat */
    float hat = 0;
    if (r.hat_t < 0.15) {
        float x = white();
        r.hat_hp += 0.6f * (x - r.hat_hp);
        hat = (x - r.hat_hp) * expf(-(float)r.hat_t / 0.025f) * r.hat_amp;
        r.hat_t += dt;
    }
    /* bass */
    float bass = 0;
    if (r.bass_t < 0.6) {
        float e = (r.bass_t < 0.006 ? (float)(r.bass_t / 0.006) : 1.0f) * expf(-(float)r.bass_t / 0.28f);
        r.bass_ph += r.bass_hz * (float)dt;
        float w = 6.2831853f * r.bass_ph;
        bass = tanhf(1.6f * (sinf(w) + 0.3f * sinf(2 * w))) * e;
        r.bass_t += dt;
    }
    /* skank */
    float sk = 0;
    if (r.skank_t < 0.5) {
        float e = expf(-(float)r.skank_t / 0.085f) * r.skank_amp;
        for (int i = 0; i < 3; ++i) {
            r.sk_ph[i] += r.chord[i] * (float)dt;
            r.sk_ph[i] -= floorf(r.sk_ph[i]);
            sk += 2.0f * r.sk_ph[i] - 1.0f;
        }
        r.sk_lp += 0.22f * (sk - r.sk_lp);
        sk = r.sk_lp * e;
        r.skank_t += dt;
    }
    float c = 0.50f * kick + 0.36f * bass + 0.22f * rim;
    *l = 0.8f * (c + 0.07f * hat * 0.6f + 0.13f * sk * 1.2f);
    *rr = 0.8f * (c + 0.07f * hat * 1.4f + 0.13f * sk * 0.8f);
}

/* ------------------------------------------------------------ the script */
enum { SET, KNOB, FX, REED, HOLD, THROW };
struct ev { double beat; int kind, a, b; float v; };
#define S(beat, param, v) { beat, SET, param, 0, v }
#define ON(beat, m, variant) { beat, FX, m, variant, 1 }
#define OFF(beat, m, variant) { beat, FX, m, variant, 0 }
#define HIT(beat, len, m, variant) ON(beat, m, variant), OFF((beat) + (len), m, variant)
#define NOTE(beat, len, note) { beat, REED, note, 0, 1 }, { (beat) + (len), REED, note, 0, 0 }
#define THROWN(beat, len) { beat, THROW, 0, 0, 1 }, { (beat) + (len), THROW, 0, 0, 0 }

static struct ev script[] = {
    S(0, DUB_P_ECHO_TIME, (float)(0.75 * BEAT)), S(0, DUB_P_ECHO_FEEDBACK, 0.58f), S(0, DUB_P_ECHO_TONE, 0.45f),
    S(0, DUB_P_REV_LEVEL, 0.6f), S(0, DUB_P_MACH_ECHO, 0.6f), S(0, DUB_P_MACH_REV, 0.2f),
    /* bars 1-2: the riddim, untouched */
    /* bars 3-4: the skank thrown into the echo */
    THROWN(11.0, 0.3), THROWN(13.0, 0.3), THROWN(15.0, 0.3),
    /* bars 5-6: bass out, sirens over it */
    S(16, DUB_P_DECK_LOW, 0),
    HIT(16.5, 2.0, DUB_M_SIREN, 1), HIT(20.0, 1.0, DUB_M_SIREN, 0), THROWN(23.0, 0.3),
    /* bars 7-8: bass back, drops on the three */
    S(24, DUB_P_DECK_LOW, 1),
    ON(26.0, DUB_M_DROP, 0), ON(30.0, DUB_M_DROP, 0), ON(30.5, DUB_M_DROP, 2), ON(31.5, DUB_M_DROP, 1),
    /* bars 9-10: only the highs, soaked in echo, then a kick to the spring */
    S(32, DUB_P_DECK_LOW, 0), S(32, DUB_P_DECK_MID, 0), S(32, DUB_P_DECK_ECHO, 0.8f), S(32, DUB_P_ECHO_FEEDBACK, 0.8f), S(32, DUB_P_ECHO_TONE, 0.9f),
    S(38, DUB_P_DECK_ECHO, 0), S(38, DUB_P_ECHO_FEEDBACK, 0.58f), S(40, DUB_P_ECHO_TONE, 0.45f),
    ON(39.0, DUB_M_CRASH, 0),
    S(40, DUB_P_DECK_LOW, 1), S(40, DUB_P_DECK_MID, 1),
    /* bars 11-14: lasers, then the reed with the echo answering */
    ON(41.5, DUB_M_ZAP, 0), ON(43.5, DUB_M_ZAP, 0), ON(43.75, DUB_M_ZAP, 2),
    NOTE(44.0, 0.9, 69), NOTE(45.0, 0.45, 72), NOTE(45.5, 1.1, 76), NOTE(47.0, 0.45, 74), NOTE(47.5, 0.45, 72),
    NOTE(50.0, 0.9, 76), NOTE(51.0, 0.45, 79), NOTE(51.5, 1.3, 81),
    NOTE(54.0, 1.5, 72), NOTE(54.0, 1.5, 76),
    /* bars 15-16: the music out, the echo boils over and is bent, a motor siren on top */
    THROWN(55.0, 1.0),
    S(56, DUB_P_DECK_LOW, 0), S(56, DUB_P_DECK_MID, 0), S(56, DUB_P_DECK_HIGH, 0),
    S(56.5, DUB_P_ECHO_FEEDBACK, 1.22f),
    S(59, DUB_P_ECHO_TIME, 0.40f), S(60.5, DUB_P_ECHO_TIME, 0.80f),
    HIT(60.0, 2.6, DUB_M_MOTOR, 0),
    S(62.5, DUB_P_ECHO_FEEDBACK, 0.45f), S(63, DUB_P_ECHO_TIME, (float)(0.75 * BEAT)),
    /* bars 17-18: the riddim back through the filter, opening */
    S(64, DUB_P_DECK_LOW, 1), S(64, DUB_P_DECK_MID, 1), S(64, DUB_P_DECK_HIGH, 1),
    S(64, DUB_P_DECK_FILTER, 0.72f), ON(64.0, DUB_M_MOTOR, 1),
    S(65, DUB_P_DECK_FILTER, 0.62f), S(66, DUB_P_DECK_FILTER, 0.52f), S(67, DUB_P_DECK_FILTER, 0.42f),
    S(68, DUB_P_DECK_FILTER, 0.30f), S(69, DUB_P_DECK_FILTER, 0.18f), S(70, DUB_P_DECK_FILTER, 0.0f),
    HIT(66.0, 1.5, DUB_M_BANK, 4), ON(70.5, DUB_M_BANK, 10),
    /* bars 19-20: test tone bleeps, a last crash, the music sinks away, the echo rings out */
    S(72, DUB_P_ECHO_FEEDBACK, 0.66f),
    HIT(72.5, 0.12, DUB_M_TONE, 0), HIT(74.5, 0.12, DUB_M_TONE, 0), HIT(76.5, 0.12, DUB_M_TONE, 7),
    THROWN(75.0, 0.3),
    S(76, DUB_P_DECK_FILTER, -0.25f), S(77, DUB_P_DECK_FILTER, -0.45f), S(78, DUB_P_DECK_FILTER, -0.62f),
    ON(79.0, DUB_M_CRASH, 0), THROWN(79.0, 1.0),
    S(80, DUB_P_DECK_LEVEL, 0),
};

static void wav_header(FILE *f, long frames)
{
    unsigned bytes = (unsigned)(frames * 4);
    unsigned char h[44] = "RIFF....WAVEfmt ";
    unsigned v[] = { 36 + bytes, 16, 0x00020001, DUB_SR, DUB_SR * 4, 0x00100004, bytes };
    memcpy(h + 4, &v[0], 4); memcpy(h + 16, &v[1], 4); memcpy(h + 20, &v[2], 4); memcpy(h + 24, &v[3], 4);
    memcpy(h + 28, &v[4], 4); memcpy(h + 32, &v[5], 4); memcpy(h + 36, "data", 4); memcpy(h + 40, &v[6], 4);
    fwrite(h, 1, 44, f);
}
static int cmp(const void *a, const void *b)
{
    double x = ((const struct ev *)a)->beat, y = ((const struct ev *)b)->beat;
    return x < y ? -1 : x > y;
}

#endif
