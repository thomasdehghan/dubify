/* Host tests for the dub core. Build: see Makefile. */
#include "dubify/dub.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define N 128
static dub_t d;
static float in[2 * N], out[2 * N];
static int failures;

static void check(int ok, const char *what, double value, const char *unit)
{
    printf("%-4s %-58s %10.3f %s\n", ok ? "ok" : "FAIL", what, value, unit);
    if (!ok) ++failures;
}
static double db(double x) { return 20.0 * log10(x > 1e-12 ? x : 1e-12); }

/* gain of the deck at one frequency, dB */
static double deck_gain(double hz)
{
    double ph = 0, si = 0, so = 0;
    for (int b = 0; b < 700; ++b) {
        for (int i = 0; i < N; ++i) {
            float x = 0.3f * (float)sin(ph);
            ph += 2 * M_PI * hz / DUB_SR;
            in[2 * i] = in[2 * i + 1] = x;
        }
        dub_process(&d, in, out, N);
        if (b >= 350) for (int i = 0; i < N; ++i) { si += in[2 * i] * in[2 * i]; so += out[2 * i] * out[2 * i]; }
    }
    return db(sqrt(so / si));
}
/* a stand-in for a loud finished track: bass, middle, top, flat-topped; the sides differ */
static float music(long n, int side)
{
    double t = (double)n / DUB_SR;
    double x = 0.7 * sin(2 * M_PI * 55.0 * t) + 0.5 * sin(2 * M_PI * 440.3 * t + 0.4 * side) + 0.3 * sin(2 * M_PI * 3301.0 * t)
             + 0.2 * sin(2 * M_PI * 9007.0 * t + 1.1 * side);
    return (float)(x > 0.97 ? 0.97 : x < -0.97 ? -0.97 : x);
}
/* amplitude of one frequency in a stretch of sound */
static double tone_level(const float *x, long n, double hz)
{
    double a = 0, b = 0;
    for (long i = 0; i < n; ++i) {
        double w = 0.5 - 0.5 * cos(2 * M_PI * i / (n - 1));
        a += w * x[i] * sin(2 * M_PI * hz * i / DUB_SR); b += w * x[i] * cos(2 * M_PI * hz * i / DUB_SR);
    }
    return 4.0 * sqrt(a * a + b * b) / n;
}
static void fresh(void)
{
    dub_init(&d);
    dub_set(&d, DUB_P_MASTER, 1.0f);
    dub_set(&d, DUB_P_ECHO_WOW, 0.0f);
}
/* run seconds of silence (or a burst at the start), return rms of the last `tail` seconds and the peak */
static double run(double seconds, int burst, double tail, double *peak, int *finite)
{
    long total = (long)(seconds * DUB_SR / N), from = total - (long)(tail * DUB_SR / N);
    double s = 0, pk = 0; long n = 0;
    for (long b = 0; b < total; ++b) {
        memset(in, 0, sizeof in);
        if (burst && b < 8)
            for (int i = 0; i < N; ++i) in[2 * i] = in[2 * i + 1] = 0.5f * (float)sin(2 * M_PI * 440.0 * (b * N + i) / DUB_SR);
        dub_process(&d, in, out, N);
        for (int i = 0; i < 2 * N; ++i) {
            if (!isfinite(out[i])) { if (finite) *finite = 0; }
            double a = fabs(out[i]);
            if (a > pk) pk = a;
            if (b >= from) { s += a * a; ++n; }
        }
    }
    if (peak) *peak = pk;
    return sqrt(s / (n ? n : 1));
}

int main(void)
{
    static const double freqs[] = { 40, 100, 220, 500, 1000, 2400, 5000, 12000 };
    double worst = 0, pk; int fin = 1;

    /* 1. unity: the deck must not colour the music */
    for (unsigned i = 0; i < 8; ++i) { fresh(); double g = fabs(deck_gain(freqs[i])); if (g > worst) worst = g; }
    check(worst < 0.3, "deck at unity: worst deviation, 40 Hz..12 kHz", worst, "dB");

    /* 2. kills */
    fresh(); dub_set(&d, DUB_P_DECK_LOW, 0); double g = deck_gain(60);
    check(g < -40, "bass kill at 60 Hz", g, "dB");
    fresh(); dub_set(&d, DUB_P_DECK_LOW, 0); g = deck_gain(1000);
    check(fabs(g) < 0.5, "bass kill leaves 1 kHz alone", g, "dB");
    fresh(); dub_set(&d, DUB_P_DECK_MID, 0); g = deck_gain(800);
    check(g < -30, "mid kill at 800 Hz", g, "dB");
    fresh(); dub_set(&d, DUB_P_DECK_HIGH, 0); g = deck_gain(10000);
    check(g < -40, "treble kill at 10 kHz", g, "dB");
    fresh(); dub_set(&d, DUB_P_DECK_FILTER, -1.0f); g = deck_gain(5000);
    check(g < -40, "sweep filter fully left (low-pass) at 5 kHz", g, "dB");
    fresh(); dub_set(&d, DUB_P_DECK_FILTER, 1.0f); g = deck_gain(100);
    check(g < -40, "sweep filter fully right (high-pass) at 100 Hz", g, "dB");

    /* 3. echo timing: a click on the deck, thrown into the echo */
    fresh();
    dub_set(&d, DUB_P_DECK_ECHO, 1.0f); dub_set(&d, DUB_P_ECHO_TIME, 0.5f);
    dub_set(&d, DUB_P_ECHO_FEEDBACK, 0.5f); dub_set(&d, DUB_P_REV_LEVEL, 0);
    {
        static float env[3 * DUB_SR];
        long total = 3L * DUB_SR / N;
        for (long b = 0; b < total; ++b) {
            memset(in, 0, sizeof in);
            if (b == 0) for (int i = 0; i < 64; ++i) in[2 * i] = in[2 * i + 1] = 0.6f * (float)sin(2 * M_PI * 1000.0 * i / DUB_SR);
            dub_process(&d, in, out, N);
            for (int i = 0; i < N; ++i) env[b * N + i] = fabsf(out[2 * i]);
        }
        long p1 = 0, p2 = 0;
        for (long i = (long)(0.25 * DUB_SR); i < (long)(0.75 * DUB_SR); ++i) if (env[i] > env[p1]) p1 = i;
        for (long i = (long)(0.75 * DUB_SR); i < (long)(1.25 * DUB_SR); ++i) if (env[i] > env[p2]) p2 = i;
        check(fabs(p1 / (double)DUB_SR - 0.5) < 0.006, "echo: first repeat (set to 500 ms)", 1000.0 * p1 / DUB_SR, "ms");
        check(fabs((p2 - p1) / (double)DUB_SR - 0.5) < 0.006, "echo: spacing of the repeats", 1000.0 * (p2 - p1) / DUB_SR, "ms");
        check(env[p2] < env[p1] && env[p2] > 0.2 * env[p1], "echo: second repeat against the first", db(env[p2] / env[p1]), "dB");
    }

    /* 4. boiling over stays bounded, and comes back down */
    fresh(); dub_set(&d, DUB_P_DECK_ECHO, 1.0f); dub_set(&d, DUB_P_ECHO_FEEDBACK, 1.4f);
    fin = 1; g = run(30, 1, 5, &pk, &fin);
    check(fin && pk <= 0.991, "feedback at maximum, 30 s: peak stays under full scale", pk, "");
    check(g > 0.05, "feedback at maximum: it howls (level of the last 5 s)", db(g), "dBFS");
    dub_set(&d, DUB_P_ECHO_FEEDBACK, 0.3f);
    g = run(10, 0, 1, &pk, &fin);
    check(fin && db(g) < -60, "feedback pulled back: gone after 10 s", db(g), "dBFS");

    /* 5. the echo starts howling by itself from silence */
    fresh(); dub_set(&d, DUB_P_ECHO_FEEDBACK, 1.4f);
    g = run(20, 0, 2, &pk, &fin);
    check(g > 0.02, "feedback at maximum from silence: howls within 20 s", db(g), "dBFS");

    /* 6. spring */
    {
        double rt[2];
        for (int k = 0; k < 2; ++k) {
            fresh(); dub_set(&d, DUB_P_REV_DECAY, k ? 0.9f : 0.2f); dub_set(&d, DUB_P_REV_LEVEL, 1.0f);
            dub_fx(&d, DUB_M_CRASH, 0, 1);
            double first = 0; rt[k] = -1; fin = 1;
            for (int w = 0; w < 100; ++w) {            /* 100 ms windows */
                double s = 0; long n = 0;
                for (int b = 0; b < DUB_SR / 10 / N; ++b) {
                    dub_process(&d, 0, out, N);
                    for (int i = 0; i < 2 * N; ++i) { if (!isfinite(out[i])) fin = 0; s += out[i] * out[i]; ++n; }
                }
                s = sqrt(s / n);
                if (w == 1) first = s;
                if (w > 1 && rt[k] < 0 && s < first * 0.001) rt[k] = w * 0.1;
            }
            if (k == 0) check(first > 0.01, "spring crash: it sounds (level after 100 ms)", db(first), "dBFS");
        }
        check(rt[0] > 0.3 && rt[0] < 3.0, "spring, short setting: time to fall 60 dB", rt[0], "s");
        check(rt[1] > rt[0] && rt[1] < 9.9 && fin, "spring, long setting: longer, and it does end", rt[1], "s");
    }

    /* 7. silence in, silence out */
    fresh(); g = run(5, 0, 5, &pk, &fin);
    check(pk < 1e-6, "nothing in, nothing out", db(pk), "dBFS");

    /* 8. every machine and variant: sane level, and the one-shots end */
    {
        double hottest = 0, quietest = 9; int bad = 0, stuck = 0;
        static const int variants[DUB_M_COUNT] = { 4, 4, 4, 16, 2, 1, 12 };
        for (int m = 0; m < DUB_M_COUNT; ++m)
            for (int v = 0; v < variants[m]; ++v) {
                fresh(); dub_set(&d, DUB_P_ECHO_LEVEL, 0); dub_set(&d, DUB_P_REV_LEVEL, m == DUB_M_CRASH ? 1.0f : 0.0f);
                dub_fx(&d, m, v, 1);
                double p1 = 0; fin = 1;
                for (int b = 0; b < DUB_SR / N; ++b) {           /* one second held */
                    dub_process(&d, 0, out, N);
                    for (int i = 0; i < 2 * N; ++i) { if (!isfinite(out[i])) fin = 0; if (fabs(out[i]) > p1) p1 = fabs(out[i]); }
                }
                dub_fx(&d, m, v, 0);
                for (int b = 0; b < 12 * DUB_SR / N; ++b) dub_process(&d, 0, out, N);
                for (int i = 0; i < DUB_VOICES; ++i) if (d.voice[i].on) ++stuck;
                if (!fin || p1 > 0.95) ++bad;
                if (p1 > hottest) hottest = p1;
                if (p1 < quietest) quietest = p1;
            }
        check(!bad, "43 machine sounds: none clips or breaks", db(hottest), "dBFS peak (hottest)");
        check(quietest > 0.05, "43 machine sounds: none is silent", db(quietest), "dBFS peak (quietest)");
        check(!stuck, "43 machine sounds: all end after release", stuck, "stuck");
    }

    /* 9. the reed: four notes, released */
    fresh(); dub_set(&d, DUB_P_ECHO_LEVEL, 0); dub_set(&d, DUB_P_REV_LEVEL, 0);
    dub_reed(&d, 69, 1); dub_reed(&d, 72, 1); dub_reed(&d, 76, 1); dub_reed(&d, 81, 1);
    g = run(1, 0, 0.5, &pk, &fin);
    check(fin && pk < 0.95 && g > 0.03, "reed, four notes held: level", db(g), "dBFS rms");
    dub_reed(&d, 69, 0); dub_reed(&d, 72, 0); dub_reed(&d, 76, 0); dub_reed(&d, 81, 0);
    g = run(2, 0, 0.5, &pk, &fin);
    check(g < 1e-6, "reed released: silent after 2 s", db(g), "dBFS");

    /* 10. hold keeps the echo, letting go ends it */
    fresh(); dub_set(&d, DUB_P_DECK_ECHO, 1.0f); dub_set(&d, DUB_P_ECHO_FEEDBACK, 0.4f); dub_set(&d, DUB_P_REV_LEVEL, 0);
    run(0.3, 1, 0.1, &pk, &fin);
    dub_hold(&d, 1);
    g = run(60, 0, 2, &pk, &fin);
    check(g > 0.003 && pk < 0.99, "echo hold: still there after 60 s", db(g), "dBFS");
    dub_hold(&d, 0);
    g = run(8, 0, 1, &pk, &fin);
    check(db(g) < -60, "echo hold released: gone after 8 s", db(g), "dBFS");

    /* 11. echo cut mutes the return, the loop keeps running underneath */
    fresh(); dub_set(&d, DUB_P_DECK_ECHO, 1.0f); dub_set(&d, DUB_P_ECHO_FEEDBACK, 0.9f); dub_set(&d, DUB_P_REV_LEVEL, 0);
    run(1.0, 1, 0.1, &pk, &fin);
    dub_cut(&d, 1); g = run(1.0, 0, 0.5, &pk, &fin);
    check(db(g) < -70, "echo cut held: return silent", db(g), "dBFS");
    dub_cut(&d, 0); g = run(1.0, 0, 0.5, &pk, &fin);
    check(g > 0.005, "echo cut released: the echo is still there", db(g), "dBFS");

    /* 12. push: the feedback goes over the edge while held, and comes back */
    fresh(); dub_set(&d, DUB_P_DECK_ECHO, 1.0f); dub_set(&d, DUB_P_ECHO_FEEDBACK, 0.3f); dub_set(&d, DUB_P_REV_LEVEL, 0);
    run(0.3, 1, 0.1, &pk, &fin);
    dub_push(&d, 1); g = run(12, 0, 2, &pk, &fin);
    check(g > 0.05 && pk < 0.991, "push held 12 s: it howls, bounded", db(g), "dBFS");
    dub_push(&d, 0); g = run(8, 0, 1, &pk, &fin);
    check(db(g) < -60, "push released: gone after 8 s", db(g), "dBFS");

    /* 13. the phaser moves the sound and does not blow it up */
    fresh(); dub_set(&d, DUB_P_PHASER, 1.0f);
    {
        double lo = 99, hi = -99;
        for (int k = 0; k < 6; ++k) { double v = deck_gain(900.0); if (v < lo) lo = v; if (v > hi) hi = v; }
        check(hi - lo > 1.5 && hi < 6.5, "phaser on: level at 900 Hz moves over time (spread)", hi - lo, "dB");
    }

    /* 14. the music itself. A stand-in for a finished track: bass, middle and top, flat-topped
     * the way a loud master is, the two sides different. Untouched it must leave as it came. */
    {
        fresh();
        long bad = 0; double worst_diff = 0;
        for (int b = 0; b < 2 * DUB_SR / N; ++b) {
            for (int i = 0; i < N; ++i) { in[2 * i] = music((long)b * N + i, 0); in[2 * i + 1] = music((long)b * N + i, 1); }
            dub_process(&d, in, out, N);
            for (int i = 0; i < N; ++i) {
                long n = (long)b * N + i - DUB_LOOKAHEAD;
                if (b < 4) continue;                                /* the master level set a moment ago is still arriving */
                double dl = fabs(out[2 * i] - music(n, 0)), dr = fabs(out[2 * i + 1] - music(n, 1));
                if (dl > 0 || dr > 0) ++bad;
                if (dl > worst_diff) worst_diff = dl;
                if (dr > worst_diff) worst_diff = dr;
            }
        }
        check(bad == 0, "a loud track, nothing touched: samples that differ from the input", (double)bad, "");
        /* a kill and back: the straight way again once the kill is out */
        dub_set(&d, DUB_P_DECK_LOW, 0.0f);
        long base = 2L * DUB_SR / N; double killed = 0, there = 0;
        for (int b = 0; b < DUB_SR / N; ++b) {
            for (int i = 0; i < N; ++i) { in[2 * i] = music((base + b) * N + i, 0); in[2 * i + 1] = music((base + b) * N + i, 1); }
            dub_process(&d, in, out, N);
            if (b > 40) for (int i = 0; i < N; ++i) { killed += out[2 * i] * out[2 * i]; there += in[2 * i] * in[2 * i]; }
        }
        check(db(sqrt(killed / there)) < -3.0, "bass killed: the track loses level", db(sqrt(killed / there)), "dB");
        dub_set(&d, DUB_P_DECK_LOW, 1.0f);
        base += DUB_SR / N; bad = 0;
        for (int b = 0; b < DUB_SR / N; ++b) {
            for (int i = 0; i < N; ++i) { in[2 * i] = music((base + b) * N + i, 0); in[2 * i + 1] = music((base + b) * N + i, 1); }
            dub_process(&d, in, out, N);
            if (b >= DUB_SR / N / 4) for (int i = 0; i < N; ++i) {
                long n = (base + b) * N + i - DUB_LOOKAHEAD;
                if (out[2 * i] != music(n, 0) || out[2 * i + 1] != music(n, 1)) ++bad;
            }
        }
        check(bad == 0, "kill released: a quarter second on, samples that differ again", (double)bad, "");
    }

    /* 15. the limiter: a tone 6 dB over comes out under the ceiling, turned down, not bent */
    {
        fresh();
        static float cap[DUB_SR];
        double peak = 0;
        for (int b = 0; b < 3 * DUB_SR / N; ++b) {
            for (int i = 0; i < N; ++i) in[2 * i] = in[2 * i + 1] = 1.95f * (float)sin(2 * M_PI * 1000.0 * ((long)b * N + i) / DUB_SR);
            dub_process(&d, in, out, N);
            long at = (long)b * N - 2L * DUB_SR;
            for (int i = 0; i < N; ++i) {
                if (fabs(out[2 * i]) > peak) peak = fabs(out[2 * i]);
                if (at + i >= 0 && at + i < DUB_SR) cap[at + i] = out[2 * i];
            }
        }
        double f1 = tone_level(cap, DUB_SR, 1000.0), rest = 0;
        for (int k = 2; k <= 9; ++k) { double h = tone_level(cap, DUB_SR, 1000.0 * k); rest += h * h; }
        check(peak <= 0.9901, "limiter, 1 kHz at 6 dB over: peak", peak, "");
        check(db(sqrt(rest) / f1) < -60.0, "limiter, 1 kHz at 6 dB over: harmonics against the tone", db(sqrt(rest) / f1), "dB");
        /* bass and a tone together, 3.5 dB over: the bass must not print itself onto the tone */
        fresh();
        for (int b = 0; b < 3 * DUB_SR / N; ++b) {
            for (int i = 0; i < N; ++i) {
                long n = (long)b * N + i;
                in[2 * i] = in[2 * i + 1] = (float)(1.0 * sin(2 * M_PI * 60.0 * n / DUB_SR) + 0.45 * sin(2 * M_PI * 1000.0 * n / DUB_SR));
            }
            dub_process(&d, in, out, N);
            long at = (long)b * N - 2L * DUB_SR;
            for (int i = 0; i < N; ++i) if (at + i >= 0 && at + i < DUB_SR) cap[at + i] = out[2 * i];
        }
        f1 = tone_level(cap, DUB_SR, 1000.0); rest = 0;
        for (int k = -3; k <= 3; ++k) if (k) { double h = tone_level(cap, DUB_SR, 1000.0 + 60.0 * k); rest += h * h; }
        check(db(sqrt(rest) / f1) < -50.0, "limiter, 60 Hz + 1 kHz over: the bass on the tone (sidebands)", db(sqrt(rest) / f1), "dB");
    }

    /* 16. the sends. A whole track thrown into the echo must come back without its bass,
     * and the kills must not starve the echo. */
    {
        static float cap[DUB_SR / 2];
        fresh(); dub_set(&d, DUB_P_ECHO_TIME, 0.5f); dub_set(&d, DUB_P_ECHO_FEEDBACK, 0.5f);
        (void)run(2, 0, 1, &pk, &fin);                              /* the tape motor settles on its speed */
        dub_throw(&d, 1);
        for (int b = 0; b < DUB_SR / N; ++b) {                       /* one second: half thrown, half the first repeat */
            if (b == DUB_SR / N / 2) dub_throw(&d, 0);
            for (int i = 0; i < N; ++i) {
                long n = (long)b * N + i;
                float x = b < DUB_SR / N / 2 ? (float)(0.3 * sin(2 * M_PI * 60.0 * n / DUB_SR) + 0.3 * sin(2 * M_PI * 1000.0 * n / DUB_SR)) : 0.0f;
                in[2 * i] = in[2 * i + 1] = x;
            }
            dub_process(&d, in, out, N);
            long at = (long)b * N - DUB_SR / 2 - 2000;
            for (int i = 0; i < N; ++i) if (at + i >= 0 && at + i < DUB_SR / 2 - 4000) cap[at + i] = out[2 * i];
        }
        double lo = tone_level(cap, DUB_SR / 2 - 4000, 60.0), mid = tone_level(cap, DUB_SR / 2 - 4000, 1000.0);
        check(db(mid / 0.3) > -4.0 && db(mid / 0.3) < 3.0, "throw: the first repeat of a 1 kHz tone against the tone", db(mid / 0.3), "dB");
        check(db(lo / mid) < -25.0, "throw: 60 Hz in the echo against 1 kHz (both thrown alike)", db(lo / mid), "dB");
        /* the middle killed: nothing of the tone on the desk, but a throw still echoes it */
        fresh(); dub_set(&d, DUB_P_ECHO_TIME, 0.5f); dub_set(&d, DUB_P_DECK_MID, 0.0f);
        (void)run(2, 0, 1, &pk, &fin);
        double dry = 0; long nd = 0;
        for (int b = 0; b < DUB_SR / N; ++b) {
            if (b == DUB_SR / N / 4) dub_throw(&d, 1);
            if (b == DUB_SR / N / 2) dub_throw(&d, 0);
            for (int i = 0; i < N; ++i) {
                long n = (long)b * N + i;
                in[2 * i] = in[2 * i + 1] = b < DUB_SR / N / 2 ? (float)(0.3 * sin(2 * M_PI * 1000.0 * n / DUB_SR)) : 0.0f;
            }
            dub_process(&d, in, out, N);
            if (b > 20 && b < DUB_SR / N / 4) for (int i = 0; i < N; ++i) { dry += out[2 * i] * out[2 * i]; ++nd; }
            long at = (long)b * N - 3L * DUB_SR / 4 - 2000;
            for (int i = 0; i < N; ++i) if (at + i >= 0 && at + i < DUB_SR / 4 - 4000) cap[at + i] = out[2 * i];
        }
        mid = tone_level(cap, DUB_SR / 4 - 4000, 1000.0);
        check(db(sqrt(dry / nd) / 0.212) < -30.0, "middle killed: the 1 kHz tone on the desk", db(sqrt(dry / nd) / 0.212), "dB");
        check(db(mid / 0.3) > -6.0, "middle killed, then thrown: the echo still carries the tone", db(mid / 0.3), "dB");
    }

    /* 17. cost on this machine (the FM-1 itself has to be measured on the device) */
    fresh(); dub_set(&d, DUB_P_DECK_ECHO, 0.5f); dub_set(&d, DUB_P_DECK_REV, 0.3f);
    for (int i = 0; i < 4; ++i) dub_fx(&d, DUB_M_SIREN, i, 1);
    for (int i = 0; i < 4; ++i) dub_reed(&d, 60 + 3 * i, 1);
    for (int i = 0; i < 2 * N; ++i) in[i] = 0.2f * (float)sin(i * 0.05);
    clock_t t0 = clock();
    for (int b = 0; b < 60 * DUB_SR / N; ++b) dub_process(&d, in, out, N);
    double used = (double)(clock() - t0) / CLOCKS_PER_SEC;
    printf("info everything running at once, 60 s of audio took %.2f s here (%.0fx real time)\n", used, 60.0 / used);
    printf("info state size: %lu bytes\n", (unsigned long)sizeof(dub_t));

    printf("\n%s (%d failed)\n", failures ? "FAILED" : "ALL OK", failures);
    return failures ? 1 : 0;
}
