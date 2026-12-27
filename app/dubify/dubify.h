/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* dubify: a dub desk and siren box for the FM-1, built on FM1 Open. Everything that
 * sounds (music from a phone over Bluetooth, USB audio, the FM-1's own engine) runs
 * through the desk. dubify owns the panel: the official groovebox pages are not built,
 * because the FM-1's flash has no room for both (see desk.c). */
#ifndef DUBIFY_H
#define DUBIFY_H
#include "fm1.h"
#include "dub.h"

#define DUBIFY_VERSION "0.1"
#define DUBIFY_OWNS_PANEL 1
/* Which instrument this firmware is. 0: dubify, the dub desk for music from outside.
 * 1: the techno machine: the same desk, and in front of it the FM-1's own engine playing
 * one of sixteen rooms of hypnotic techno (techno.inc, techno_presets.inc). */
#ifndef DUBIFY_TECHNO
#define DUBIFY_TECHNO 1
#endif

enum { DUBIFY_ACTIVE = 1, DUBIFY_TOGGLE_PLAY = 2 };

extern dub_t dubify_dub;                 /* the sound core, run by the audio interrupt */
extern volatile uint8_t dubify_ready;    /* set once the core is initialised */

void dubify_init(void);
/* Control task, every pass. `band` is a 240x16 pixel buffer the screen may borrow.
 * `playing` and `tempo` are the engine's sequencer. Returns DUBIFY_ACTIVE, with
 * DUBIFY_TOGGLE_PLAY when PLAY was pressed. */
unsigned dubify_control(const struct fm1_controls *c, uint32_t now, uint16_t *band,
                        unsigned playing, unsigned tempo);
#endif
