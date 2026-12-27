/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* How dubify starts on the FM-1: in parts, and never before the FM-1 itself is up.
 *
 * After power-on nothing of dubify runs: the audio interrupt renders nothing, the sound
 * core is not set up, the screen is dark. The FM-1 is on USB and takes updates as always.
 * Then the parts are started one after the other: the audio interrupt with the engine and
 * the output mix (the desk bypassed), the set-up of the sound core, the sound core itself,
 * the panel. A fault in any of them cannot keep the FM-1 from coming up far enough to
 * take another firmware, which is what happened four times on 27 Dec 2026.
 *
 * A release (DUBIFY_BENCH_BUILD 0) starts the parts by itself, about a second after
 * power-on. Hold REC while switching on and it starts none: PLAY blinks, the FM-1 waits,
 * an update can be installed. That is the way out if a version ever misbehaves.
 *
 * A bench build (DUBIFY_BENCH_BUILD 1, on lab/ branches) starts nothing by itself. The
 * parts are started from outside, one at a time, so that a part which stops the device
 * shows which one it was; switching off and on brings the FM-1 back.
 *
 * Either way the state can be read, and parts started, over the file protocol: command 40
 * (app/transfer.c), no payload to read, one byte to start parts. The simulator starts
 * dubify at once, as before, unless a test asks for this (DUBIFY_BENCH_TEST: 1 bench,
 * 2 release). */
#ifndef DUBIFY_BENCH_H
#define DUBIFY_BENCH_H
#include <stdint.h>
#define DUBIFY_BENCH_BUILD 0
#if !defined(FM1_HOST_TEST)
#define DUBIFY_BENCH 1
#define DUBIFY_BENCH_AUTO (!DUBIFY_BENCH_BUILD)
#elif defined(DUBIFY_BENCH_TEST)
#define DUBIFY_BENCH 1
#define DUBIFY_BENCH_AUTO (DUBIFY_BENCH_TEST == 2)
#endif
#ifdef DUBIFY_BENCH
enum {
    DUBIFY_BENCH_MIX = 1,       /* the audio interrupt runs: the engine and the output mix, the desk bypassed */
    DUBIFY_BENCH_INIT = 2,      /* dubify_init(): the sound core is set up, not yet used */
    DUBIFY_BENCH_AUDIO = 4,     /* the sound core processes the audio */
    DUBIFY_BENCH_CONTROL = 8,   /* the panel: keys, knobs, lights, screen */
    DUBIFY_BENCH_DIVIDE = 16,   /* bench builds only: once, in the control task, a floating-point division by zero */
};
enum { DUBIFY_BENCH_KEY = 13 };  /* REC: held at power-on, a release starts nothing */
void dubify_bench_arm(unsigned stages);
void dubify_bench_report(uint8_t out[16]);
#endif
#endif
