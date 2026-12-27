/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* dubify on the bench.
 *
 * A bench build starts nothing of dubify after power-on: the audio interrupt renders
 * nothing, the sound core is not set up, the screen stays dark, PLAY blinks. The FM-1 is
 * on USB and takes updates as always. Each part is started from outside, one at a time
 * (file protocol command 40, see app/transfer.c), so that a part which stops the device
 * shows which one it is, and switching the FM-1 off and on brings it back.
 *
 * Bench builds live on lab/ branches. A release sets DUBIFY_BENCH_BUILD to 0, and then
 * nothing of this exists. The simulator never has a bench unless a test asks for it. */
#ifndef DUBIFY_BENCH_H
#define DUBIFY_BENCH_H
#include <stdint.h>
#define DUBIFY_BENCH_BUILD 1
#if DUBIFY_BENCH_BUILD && (!defined(FM1_HOST_TEST) || defined(DUBIFY_BENCH_TEST))
#define DUBIFY_BENCH 1
enum {
    DUBIFY_BENCH_MIX = 1,       /* the audio interrupt runs: the engine and the output mix, the desk bypassed */
    DUBIFY_BENCH_INIT = 2,      /* dubify_init(): the sound core is set up, not yet used */
    DUBIFY_BENCH_AUDIO = 4,     /* the sound core processes the audio */
    DUBIFY_BENCH_CONTROL = 8,   /* the panel: keys, knobs, lights, screen */
    DUBIFY_BENCH_DIVIDE = 16,   /* once, in the control task: a floating-point division by zero. Does the FM-1 stop? */
};
void dubify_bench_arm(unsigned stages);
void dubify_bench_report(uint8_t out[16]);
#endif
#endif
