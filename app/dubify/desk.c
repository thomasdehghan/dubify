/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* dubify owns the panel.
 *
 * The official FM1 Open app fills the FM-1's flash to within a few hundred bytes, so a
 * dub desk cannot sit next to the groovebox pages. This file takes the place of
 * app/screen.c (kept in the tree, not built): the two entry points the engine calls,
 * and the handful of functions other files expect from the panel. The sound engine,
 * MIDI, projects, samples and the transfer protocol are the official ones, untouched. */
#include "dubify.h"
#include "bench.h"
#if DUBIFY_OWNS_PANEL
#include "../instrument.h"

static uint16_t band[FM1_SCREEN_WIDTH * 16];        /* one strip of the screen, lent to the LCD */

static void transport(unsigned status)               /* 0xfb continue, 0xfc stop: also sent as MIDI clock */
{
    const uint8_t message[3] = { (uint8_t)status, 0, 0 };
    (void)groove_midi_local(message, 1);
}
#ifdef DUBIFY_BENCH
/* The start in parts (bench.h): which parts were asked for, which are running, the last
 * step begun (odd) or finished (even), and how this start goes: 0 not decided yet,
 * 1 by itself, 2 waiting to be told (a bench build, or REC held at power-on). */
static uint8_t bench_want, bench_have, bench_step, bench_mode;
static uint32_t bench_at, bench_passes, bench_boot;
#ifndef FM1_HOST_TEST
void fm1_audio_resume(void);
#endif
void dubify_bench_arm(unsigned stages)
{
    bench_want |= (uint8_t)(stages & 31U);
    bench_at = fm1_millis();
}
void dubify_bench_report(uint8_t out[16])
{
    uint32_t now = fm1_millis();
    out[0] = bench_want; out[1] = bench_have; out[2] = bench_step; out[3] = dubify_ready;
    for (unsigned i = 0; i < 4; ++i) { out[4 + i] = (uint8_t)(bench_passes >> (8U * i)); out[8 + i] = (uint8_t)(now >> (8U * i)); }
    out[12] = 'd'; out[13] = 'u'; out[14] = 'b'; out[15] = (uint8_t)(2U | (unsigned)bench_mode << 4);
}
/* Every pass of the control task. One part per call. A part asked for from outside starts
 * 300 ms after the request, so that the answer has left first: if the part stops the
 * device, the outside has seen that it was asked for. Returns 1 once the panel runs. */
static unsigned bench(uint32_t now, uint32_t buttons)
{
    unsigned gap = 300U;
    if (!bench_passes++) bench_boot = now;
#if DUBIFY_BENCH_AUTO
    if (bench_mode == 0) {
        if (buttons & (1U << DUBIFY_BENCH_KEY)) bench_mode = 2;               /* REC held while switching on: start nothing */
        else if (now - bench_boot >= 500U) { bench_mode = 1; bench_want |= 15U; bench_at = now - gap; }
    }
    if (bench_mode == 1) gap = 100U;
#else
    (void)buttons;
    bench_mode = 2;
#endif
    unsigned todo = bench_want & ~(unsigned)bench_have;
    if (todo && now - bench_at >= gap) {
        if (todo & DUBIFY_BENCH_MIX) {
            bench_step = 1;
#ifndef FM1_HOST_TEST
            fm1_audio_resume();
#endif
            bench_have |= DUBIFY_BENCH_MIX; bench_step = 2;
        } else if (todo & DUBIFY_BENCH_INIT) {
            bench_step = 3; dubify_init(); bench_have |= DUBIFY_BENCH_INIT; bench_step = 4;
        } else if ((todo & DUBIFY_BENCH_AUDIO) && (bench_have & DUBIFY_BENCH_INIT)) {
            bench_step = 5; dubify_ready = 1; bench_have |= DUBIFY_BENCH_AUDIO; bench_step = 6;
        } else if ((todo & DUBIFY_BENCH_CONTROL) && (bench_have & DUBIFY_BENCH_INIT)) {
            bench_step = 7; bench_have |= DUBIFY_BENCH_CONTROL;
#if DUBIFY_BENCH_BUILD
        } else if (todo & DUBIFY_BENCH_DIVIDE) {
            volatile float zero = 0.0f, one = 0.975f, result;
            bench_step = 9; result = one / zero; (void)result; bench_have |= DUBIFY_BENCH_DIVIDE; bench_step = 10;
#endif
        } else bench_want = bench_have;                  /* asked for before its turn, or not in this build: forgotten */
        bench_at = now;
    }
    if (bench_have & DUBIFY_BENCH_CONTROL) return 1;
    if (bench_mode == 2) fm1_led_set(12, (now >> 8) & 1U);   /* PLAY blinks: alive, waiting to be told */
    return 0;
}
#endif
void groove_screen_init(void)
{
    fm1_controls_init();
    for (unsigned key = 0; key < 41; ++key) fm1_led_set(key, 0);
    fm1_screen_init();
#ifdef DUBIFY_BENCH
    /* nothing of dubify yet: it starts in parts from the control task (bench.h) */
    dubify_ready = 0;
    bench_want = bench_have = bench_step = bench_mode = 0;
    bench_at = bench_passes = bench_boot = 0;
#else
    dubify_init();
#endif
}
void groove_screen_control(void)
{
    struct fm1_controls controls;
    fm1_controls_read(&controls);
    (void)groove_master_update(controls.knob);       /* the MASTER knob stays the output level */
#ifdef DUBIFY_BENCH
    if (!bench(fm1_millis(), controls.buttons)) return;
    if (bench_step == 7) bench_step = 8;             /* the first pass of the panel is about to run */
#endif
    struct groove_view view = {0};
    groove_get_view(0, 0, &view);
    unsigned desk = dubify_control(&controls, fm1_millis(), band, view.playing, view.tempo);
    if (desk & DUBIFY_TOGGLE_PLAY) transport(view.playing ? 0xfc : 0xfb);
}
/* MIDI machine control from outside: stop and play, as before. */
void groove_screen_mmc(unsigned command)
{
    if (command == 1 || command == 9) transport(0xfc);
    else if (command == 2 || command == 3 || command == 6) transport(0xfb);
}
void groove_screen_tap(uint32_t now) { (void)groove_tempo_tap(now); }
/* The build checks that the firmware still carries the official Bluetooth host and
 * project functions. The groovebox pages were their only callers, so they are named
 * here to stay linked. dubify itself has no page for them yet. */
typedef void (*kept)(void);
static const kept keep[] __attribute__((used)) = {
    (kept)fm1_ble_set_role, (kept)fm1_ble_scan, (kept)fm1_ble_connect, (kept)fm1_ble_disconnect,
    (kept)fm1_ble_get_status, (kept)fm1_ble_get_device,
    (kept)groove_tuning_capture, (kept)groove_tuning_apply, (kept)groove_project_apply_edit,
};
#if !defined(FM1_HOST_TEST) && defined(__GCC_PI32V2__)
/* The padding in dub.c that pins the engine's place in RAM (see RAMLAYOUT) stays linked. */
void dub_pad_code(void);
static const kept keep_pad[] __attribute__((used)) = { (kept)dub_pad_code };
#endif
#ifndef FM1_HOST_TEST
/* Ballast: bytes that do nothing, so that every version of dubify has the same size class.
 *
 * The packager rounds the firmware up to 4 KB and gives the settings area whatever lies
 * between the firmware and a fixed end. A version that crosses a 4 KB step therefore moves
 * and resizes the settings area on a device that already holds settings. On 27 Dec 2026 a
 * version that did so (10 sectors became 9) never started on a real FM-1.
 *
 * With the ballast the firmware is always 471040 bytes and the settings area 32768 bytes,
 * the arrangement of M-VAVE's own builds. The build fails if it is not (file LAYOUT).
 * When the code grows, take the same number of bytes away here. */
#if DUBIFY_TECHNO
#define DUBIFY_BALLAST 16          /* the techno machine's panel and rooms take the room the desk leaves */
#else
#define DUBIFY_BALLAST 5600
#endif
static const uint8_t ballast[DUBIFY_BALLAST] __attribute__((used)) = { 0xdb };
#endif
#ifdef FM1_HOST_TEST
/* The browser simulator asks the groovebox pages about themselves. There are none. */
struct web_target { int32_t x, y, w, h, action, index, owner, raw; char label[16], value[16]; };
int groove_screen_preset(unsigned slot) { (void)slot; return -1; }
unsigned groove_screen_preset_position(void) { return 0; }
int groove_screen_open(unsigned target) { (void)target; return -1; }
unsigned groove_screen_web_context(void) { return 0; }
unsigned groove_screen_web_mask(void) { return 0; }
const void *groove_screen_web_targets(void) { static const struct web_target none[32]; return none; }
unsigned groove_screen_web_target_count(void) { return 0; }
int groove_screen_web_adjust(unsigned context, unsigned action, unsigned index, unsigned owner, int delta)
{ (void)context; (void)action; (void)index; (void)owner; (void)delta; return -1; }
void groove_screen_web_fine(unsigned fine) { (void)fine; }
const char *groove_screen_web_knobs(void) { static const char none[4][2][16]; return &none[0][0][0]; }
unsigned groove_screen_web_first(void) { return 0; }
int groove_screen_web_step(unsigned step, unsigned toggle) { (void)step; (void)toggle; return -1; }
void groove_screen_snapshot(uint8_t state[8]) { for (unsigned i = 0; i < 8; ++i) state[i] = 0; state[7] = 24; }
#endif
#endif /* DUBIFY_OWNS_PANEL */
