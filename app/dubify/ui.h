/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* dubify: the screen. One picture: a hand-painted speaker seen head-on.
 *
 * Radius is frequency: the bass is the dust cap in the middle (red), the mids are the
 * cone (gold), the highs are the surround (green). A kill blacks its ring out, the
 * sweep filter closes like an iris from the side it cuts, the echo leaves the middle
 * as rings that travel outward one repeat apart, the spring shakes the rim, a held
 * siren sweeps round like a lamp. Words pop up comic-style when something is hit. */
#ifndef UI_H
#define UI_H
#include "gfx.h"

enum { UI_WORD_HIT, UI_WORD_KILL, UI_WORD_ECHO, UI_WORD_BOIL, UI_WORD_NAME /* the name, lower case, own lettering */ };
enum { UI_KNOB_PLAIN, UI_KNOB_FEEDBACK, UI_KNOB_FILTER };
#define UI_SKINS 16
typedef struct {
    uint8_t level[3];        /* low, mid, high after the kills, 0..255 */
    uint8_t kill[3];
    uint8_t spring;          /* spring return, 0..255 */
    int8_t filter;           /* -127 low-pass .. 0 off .. 127 high-pass */
    uint8_t feedback;        /* 0..255 for 0..1.4; 182 is where it stops dying away */
    uint8_t hold, bt, bpm;
    uint8_t clean;           /* CLEAN is on: every effect off */
    uint8_t skin;            /* which studio's look, 0..UI_SKINS-1 */
    uint16_t echo_ms;
    uint8_t beam, beam_angle;        /* a held siren: on, and where it points (256 a turn) */
    const uint8_t *hist;             /* echo level over time, a ring buffer */
    uint16_t hist_len, hist_head;    /* head: the newest entry */
    uint16_t hist_per_px;            /* history steps per pixel of radius, Q8 */
    uint8_t stripe_shift;            /* a stripe is 2^this history steps; hist_len must be a multiple */
    const char *word;                /* 0: none */
    uint8_t word_age, word_slot, word_kind;
    const char *knob;                /* the knob being turned; 0: none */
    uint8_t knob_value, knob_kind, knob_index;
    uint16_t knob_number;            /* shown in place of 0..100 when not 0: a tempo, milliseconds */
    const char *const *page;         /* four knob names, shown briefly after a page button; 0: none */
    const char *page_title;          /* the name of that page */
    const char *machine;             /* bottom right corner; 0: none */
    uint16_t frame;
} ui_state;

void ui_prepare(const ui_state *s);            /* once per frame */
void ui_draw(gfx_t *g, const ui_state *s);     /* once per band of rows */
#endif
