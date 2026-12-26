/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* dubify: a dub desk on top of FM1 Open. Everything the FM-1 plays (its own eight
 * tracks, Bluetooth music, USB audio) runs through the desk; this file is the panel:
 * what the keys, buttons and knobs do, and what the screen shows. */
#ifndef DUBIFY_H
#define DUBIFY_H
#include "fm1.h"
#include "dub.h"

#define DUBIFY_VERSION "0.1"

enum { DUBIFY_ACTIVE = 1, DUBIFY_TOGGLE_PLAY = 2, DUBIFY_LEFT = 4 };

extern dub_t dubify_dub;                 /* the sound core, run by the audio interrupt */
extern volatile uint8_t dubify_ready;    /* set once the core is initialised */

void dubify_init(void);
/* Control task, every pass. `band` is a 240x16 pixel buffer the screen may borrow.
 * `playing` and `tempo` are the sequencer's. Returns DUBIFY_ACTIVE when the desk has
 * the panel (the caller then does nothing else with the controls), with
 * DUBIFY_TOGGLE_PLAY when PLAY was pressed; DUBIFY_LEFT once when the desk has just
 * handed the panel back. OCT- and OCT+ together switch between desk and groovebox. */
unsigned dubify_control(const struct fm1_controls *c, uint32_t now, uint16_t *band,
                        unsigned playing, unsigned tempo);
#endif
