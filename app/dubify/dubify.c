/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* dubify: the panel. See dubify.h.
 *
 * White keys, left to right:
 *   1 KILL LOW   2 KILL MID   3 KILL HIGH   4 THROW (the deck into the echo while held)
 *   5 HOLD (takes a piece of the music if no echo rings, and loops it)
 *   6 ECHO CUT   7 PUSH (the deck into a boiling echo)   8 CRASH (a kick to the spring)
 * While the echo or the spring is loud, the middle and top of the music step back (make_room).
 *   9..16        the eight sounds of the studio (OCT+: eight more)
 * A kill or HOLD tapped stays; held longer, it lets go with the key.
 * Black keys, left to right:
 *   ONLY LOW, ONLY MID, ONLY HIGH (while held)   ECHO NOTE VALUE, TAP TEMPO
 *   SIREN, DROP, ZAP, MOTOR, BOOM, TONE (always there, whatever the studio)
 * Knobs 1-4 follow the page: HOME perform, FX echo, ENV spring, LFO machine, EDIT mix.
 * SELECT: the sweep filter (SEL: off; SEQ: Big Knob, stepped high-pass).
 * PRESETS: tempo. ALGORITHM: the studio, sixteen of them (sound, machines and look). ARP: phaser. GLO: CLEAN, every effect off, again brings them back.
 * PLAY: the engine's sequencer and MIDI clock.
 * OCT-/OCT+: the studio's first and second bank of eight sounds. */
#include "dubify.h"
#include "bench.h"
#include "ui.h"
#include <string.h>

dub_t dubify_dub;
volatile uint8_t dubify_ready;

enum { B_OCT_DOWN, B_OCT_UP, B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO, B_HOME, B_SAVE, B_ARP, B_SEQ, B_PLAY, B_REC };
enum { E_SELECT = 0, E_ALGORITHM = 1, E_KNOB1 = 2, E_PRESETS = 6 };
enum { V_DSEND, V_TIME, V_FEEDBACK, V_DREV, V_TONE, V_WOW, V_ELEVEL, V_E2R, V_RDECAY, V_RTONE, V_RLEVEL,
       V_PHASER, V_PITCH, V_RATE, V_DEPTH, V_MLEVEL, V_MSEND, V_MREV, V_DLEVEL, V_DRIVE, V_HISS, V_GRIT, V_NONE, V_COUNT };
enum { HIST = 1024, PAGES = 5 };
enum { TAP_MS = 350 };      /* a kill or HOLD key let go sooner than this stays on; held longer, it springs back */

static const uint8_t white[16] = { 0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26 };
static const uint8_t black[11] = { 1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25 };
/* a sound on a key: the machine in the high half, its variant in the low */
#define S(v) (DUB_M_SIREN << 4 | (v))       /* held sirens: hi-lo, wail, whoop, fall */
#define D(v) (DUB_M_DROP << 4 | (v))        /* drum-synth drops */
#define Z(v) (DUB_M_ZAP << 4 | (v))         /* lasers */
#define B(v) (DUB_M_BANK << 4 | (v))        /* the bank: 0 wail 1 hi-lo 2 whoop 3 fall 4 bubble 5 trill 6 alarm 7 slow sweep
                                               8 tom drop 9 long drop 10 rise 11 pew 12 ray 13 splash 14 wind 15 blip */
#define M(v) (DUB_M_MOTOR << 4 | (v))       /* 0 motor siren, 1 sub boom */
#define T(v) (DUB_M_TONE << 4 | (v))        /* test tone, semitones above 1 kHz */
#define R(v) (0xF0 | (v))                   /* the reed, semitones above A (bank 1: A4, bank 2: an octave down) */
/* where the machine knobs sit when they read 50: pitch, rate, depth */
static const float machine_mid[DUB_M_TONE + 1][3] = {
    [DUB_M_SIREN] = { 0.50f, 0.45f, 0.45f }, [DUB_M_DROP] = { 0.45f, 0.55f, 0.60f }, [DUB_M_ZAP] = { 0.50f, 0.40f, 0.50f },
    [DUB_M_BANK] = { 0.50f, 0.50f, 0.50f }, [DUB_M_MOTOR] = { 0.50f, 0.40f, 0.50f }, [DUB_M_TONE] = { 0.50f, 0.50f, 0.50f } };
static const struct { uint8_t machine, variant; } quick[6] = {
    { DUB_M_SIREN, 1 }, { DUB_M_DROP, 0 }, { DUB_M_ZAP, 0 }, { DUB_M_MOTOR, 0 }, { DUB_M_MOTOR, 1 }, { DUB_M_TONE, 0 } };
static const char *const hit_word[DUB_M_COUNT] = { "WHEEOO!", "DOOOM!", "PEW!", "WHOOP!", "WOOOO!", "KRRANG!", "BEEP!" };
static const char *const bank_word[16] = { "WHEEOO!", "NEE-NAW!", "WHOOP!", "PEEOOW!", "BLUB!", "TRRR!", "ALARM!", "WOOOO!",
                                           "DOOM!", "DOOOM!", "WHOOP!", "PEW!", "ZAP!", "SPLASH!", "WHOOSH!", "BLIP!" };
static const char *const v_name[V_COUNT] = {
    "ECHO SEND", "ECHO TIME", "FEEDBACK", "SPRING SEND", "ECHO TONE", "ECHO WOBBLE", "ECHO LEVEL", "ECHO TO SPRING",
    "SPRING DECAY", "SPRING TONE", "SPRING LEVEL", "PHASER DEPTH", "PITCH", "RATE", "DEPTH", "MACHINE LEVEL",
    "MACHINE ECHO", "MACHINE SPRING", "MUSIC LEVEL", "DRIVE", "HISS", "ECHO DRIVE", "" };
static const char *const v_short[V_COUNT] = {
    "ECHO SEND", "ECHO TIME", "FEEDBACK", "SPRING SEND", "TONE", "WOBBLE", "LEVEL", "TO SPRING", "DECAY", "TONE", "LEVEL",
    "PHASER DEPTH", "PITCH", "RATE", "DEPTH", "LEVEL", "MACHINE ECHO", "MACHINE SPRING", "MUSIC LEVEL", "DRIVE", "HISS", "ECHO DRIVE", 0 };
static const uint8_t page_value[PAGES][4] = {
    { V_DSEND, V_TIME, V_FEEDBACK, V_DREV },       /* HOME: perform */
    { V_TONE, V_WOW, V_ELEVEL, V_E2R },            /* FX: echo */
    { V_RDECAY, V_RTONE, V_RLEVEL, V_PHASER },     /* ENV: spring */
    { V_PITCH, V_RATE, V_DEPTH, V_MLEVEL },        /* LFO: machine */
    { V_MSEND, V_MREV, V_DLEVEL, V_DRIVE },        /* EDIT: mix */
};
static const uint8_t page_button[PAGES] = { B_HOME, B_FX, B_ENV, B_LFO, B_EDIT };
static const char *const page_title[PAGES] = { "PERFORM", "ECHO", "SPRING", "MACHINE", "MIX" };
/* The sixteen studios. Each is a way of mixing: how the echo sounds and how long it runs,
 * what the spring does, how hot the echo's tape is recorded, how much it hisses, which
 * machines are on the keys, and how the screen is painted (ui.c, same order). A studio
 * colours the effects and never the music itself: untouched, a track leaves every one of
 * them exactly as it came in. They are dubify's own takes on schools of dub, from the
 * first desks in Kingston to the present; the names are dubify's. Values in percent. */
enum { STUDIOS = UI_SKINS, STUDIO_HOME = 1 };
static const struct studio {
    const char *name;
    uint8_t division, big;
    uint8_t set[10];        /* feedback, echo tone, wow, echo to spring, spring decay, tone, level, phaser, echo drive, hiss */
    uint8_t key[16];        /* what the eight sound keys play: the first bank, then the second */
} studios[STUDIOS] = {
    /* name       time big   fb tone wow >spr dec  tone lvl  phas grit hiss     the eight sounds, and eight more on OCT+ */
    { "BIG KNOB",  0, 1,    { 45, 40, 30, 20,  65, 55, 100,   50, 25,  5 },
      { T(0), T(3), T(5), T(7), T(10), T(12), M(1), B(15),   S(0), S(1), S(2), S(3), B(8), B(13), M(0), B(7) } },  /* stepped high-pass, spring crashes, test tones */
    { "ARK",       0, 0,    { 46, 35, 55, 22,  55, 40, 81,   85, 45,  6 },
      { S(0), S(1), S(2), S(3), B(4), B(5), B(6), B(7),   B(14), B(13), B(8), B(9), D(0), D(2), M(0), M(1) } },  /* a worn, hot tape echo and a deep phaser */
    { "DOORBELL",  1, 0,    { 38, 50, 20, 10,  45, 55, 75,   50, 15,  5 },
      { B(1), B(5), B(6), B(15), B(4), B(13), B(14), B(2),   B(0), B(3), B(7), B(10), B(11), B(12), B(8), B(9) } },  /* sound effects thrown over the rhythm */
    { "MIDNIGHT",  2, 0,    { 42, 25, 35, 22,  70, 25, 75,   40, 30,  8 },
      { D(0), D(1), D(2), D(3), B(9), B(8), M(1), B(14),   B(7), B(4), T(0), T(5), S(1), S(3), B(13), B(15) } },  /* sparse and dark */
    { "FAR EAST",  0, 0,    { 44, 45, 30, 15,  60, 50, 88,   50, 15,  5 },
      { R(0), R(2), R(3), R(5), R(7), R(8), R(10), R(12),   R(0), R(2), R(3), R(5), R(7), R(8), R(10), R(12) } },  /* the reed, in a minor key */
    { "MILITANT",  3, 0,    { 36, 70, 10,  8,  35, 75, 75,   40, 15,  3 },
      { Z(0), Z(1), Z(2), Z(3), B(8), B(11), D(0), D(1),   B(9), B(12), B(13), D(2), D(3), B(15), S(0), S(2) } },  /* crisp, short echoes, drum synth */
    { "LAB",       0, 0,    { 52, 60, 10, 30,  75, 60, 94,   50,  5,  3 },
      { B(12), B(11), Z(0), Z(2), B(15), B(10), B(4), T(12),   Z(1), Z(3), B(5), B(6), T(0), T(7), B(9), B(13) } },  /* clean and wide open, echo explosions, rays */
    { "DIGITAL",   3, 0,    { 32, 90,  0,  4,  25, 80, 50,   30,  0,  0 },
      { B(15), T(0), T(4), T(7), B(5), B(1), Z(1), B(11),   B(6), B(12), T(12), T(10), Z(0), Z(3), B(8), D(1) } },  /* 1985: dry, bright, computerised */
    { "BRONX",     1, 0,    { 46, 20, 60, 22,  60, 20, 81,   50, 55, 22 },
      { D(0), D(2), B(9), M(1), B(14), B(7), S(1), B(8),   D(1), D(3), B(4), B(13), T(0), T(3), S(3), M(0) } },  /* murky, hissing, deep */
    { "WARRIOR",   0, 0,    { 54, 55, 15, 14,  50, 50, 69,   50, 35,  5 },
      { S(0), S(1), S(2), S(3), M(0), B(6), B(0), M(1),   B(1), B(2), B(3), B(5), B(7), B(10), B(12), B(9) } },  /* the sound system: siren and a long, hot echo */
    { "LOVERS",    1, 0,    { 34, 65, 10, 10,  55, 65, 75,   30,  0,  0 },
      { R(3), R(5), R(7), R(8), R(10), R(12), R(14), R(15),   R(3), R(5), R(7), R(8), R(10), R(12), R(14), R(15) } },  /* polished and sweet */
    { "CRAZY",     4, 0,    { 50, 85,  5, 18,  45, 90, 69,   80, 10,  0 },
      { Z(0), Z(1), B(12), B(10), B(4), B(5), B(2), B(11),   Z(2), Z(3), B(3), B(7), B(13), B(15), S(2), T(12) } },  /* bright triplet echoes, phasing, effects to the limit */
    { "NOISE",     3, 0,    { 44, 80,  0, 15,  20, 85, 100,   60, 90,  8 },
      { M(0), M(1), B(6), B(13), B(12), T(0), B(14), Z(3),   T(3), T(7), T(10), B(11), B(10), D(3), S(0), B(5) } },  /* hard: a distorted echo, a short loud room */
    { "DEEP",      2, 0,    { 50, 35, 20, 45,  95, 35, 100,   40,  5,  5 },
      { D(0), D(1), B(9), B(7), B(14), M(1), B(4), T(0),   D(2), D(3), B(8), B(10), S(1), T(5), T(7), B(15) } },  /* ambient: echoes dissolving in a very long room */
    { "BERLIN",    0, 0,    { 54, 30, 25, 38,  80, 30, 88,   40, 25, 40 },
      { T(0), T(3), T(7), T(10), T(12), B(14), M(1), B(15),   B(7), B(4), D(0), D(2), B(9), B(13), S(1), M(0) } },  /* dub techno: dark echoes, a bed of hiss */
    { "HALFSTEP",  2, 0,    { 42, 50,  5, 15,  60, 40, 75,   40, 40,  3 },
      { M(1), D(0), D(1), D(3), B(9), B(7), S(1), B(0),   D(2), B(8), B(10), B(11), Z(0), B(14), T(0), M(0) } },  /* sub weight, space, a dark room */
};
static const float beats[5] = { 0.75f, 1.0f, 1.5f, 0.5f, 0.6667f };
static const char *const beat_word[5] = { "3/16", "1/4", "3/8", "1/8", "TRIPLET" };
/* Big Knob: fixed high-pass steps (off, 70 Hz .. 5 kHz), as on the old consoles */
static const float big_knob[10] = { 0.0f, 0.212f, 0.276f, 0.347f, 0.438f, 0.561f, 0.684f, 0.806f, 0.878f, 0.969f };

static ui_state ui;
static uint8_t hist[HIST];
static const char *page_names[4];
static float val[V_COUNT];
static float bpm, filter, lvl[3], spring, echo_env, rate_hz;
static uint32_t prev_keys, prev_buttons, led_keys, led_buttons, led_at, held_sound;
static uint32_t kill_since[3], hold_since, tap_at, tap_first, frame_at, word_until, knob_until, page_until, bt_at, last_call;
static uint8_t page, bank, division, synced, big, big_step, phaser_on;
static uint8_t greeted, clean, studio, bt_playing, taps;
static uint8_t kill_latched[3], kill_down[3], hold_latched, hold_down, band_next, beams;
/* The music makes room: how much of its middle and top is left while an echo or the spring
 * is loud against it (1: all of it), and what that is worked out from. */
static float room, room_was, wet_env, top_env;
static uint32_t grab_until, sent_at;
static uint8_t grabbing;
/* A listening test (27 Dec 2026). What an echo on a finished track has to sound like is for
 * ears to decide, and the ears are at the FM-1: twice a version built from measurements
 * alone missed (an echo nobody heard, then a dull one). SAVE steps through four voicings,
 * the screen says which.
 *   SOUND 1  as it was: the studio's echo under the running track, nothing steps back
 *   SOUND 2  a clear echo: bright, thin (nothing below 650 Hz goes in), clean (no drive, no
 *            wobble, no hiss), twice as loud, a little longer; the track is left alone
 *   SOUND 3  the same echo, and the middle of the track steps back a little while it rings
 *   SOUND 4  the studio's own echo (dark, hot, wobbling as the studio says), only twice as
 *            loud; the track is left alone. Against 2 it says whether the voicing matters
 *            or the level alone
 * In 2, 3 and 4 HOLD takes a piece of the music and PUSH throws it in; in 1 they work on
 * what is in the echo, as they did. The version of 27 Dec, 15:56, in which middle and top of
 * the track stepped back by up to 16 dB for a dark echo, was dull ("only muddier") and is
 * not among them. */
#ifndef DUBIFY_VOICING
#define DUBIFY_VOICING 1        /* at power-on: SOUND 2 */
#endif
#ifndef CLEAR_HZ
#define CLEAR_HZ    650.0f      /* the clear echo gets the music above this */
#define CLEAR_TONE  0.80f       /* and is at least this bright (the loop's low-pass at 6 kHz) */
#define CLEAR_LEVEL 1.55f       /* return level against the knob: at 85, twice the level a throw comes back with at 65 */
#define CLEAR_FB    0.10f       /* a little longer than the studio's */
#endif
enum { VOICINGS = 4 };
static const struct voicing {
    const char *word;
    uint8_t clear, take;
    float echo, spring;             /* return levels against the knobs */
    float floor_mid, floor_high;    /* how far the music's middle and top may step back; 1: not at all */
} voicings[VOICINGS] = {
    { "SOUND 1", 0, 0, 0.765f, 0.8f, 1.0f, 1.0f },
    { "SOUND 2", 1, 1, CLEAR_LEVEL, 1.0f, 1.0f, 1.0f },
    { "SOUND 3", 1, 1, CLEAR_LEVEL, 1.0f, 0.5f, 1.0f },
    { "SOUND 4", 0, 1, CLEAR_LEVEL, 1.0f, 1.0f, 1.0f },
};
static uint8_t voicing;
static float band_room(float r, float floor) { return floor >= 1.0f ? 1.0f : r > floor ? r : floor; }
static uint8_t sound_machine[27], sound_variant[27];

static float clamp01(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }

/* The encoders. A slow click is exactly one step, so a value can be set to the digit; the
 * quicker the clicks follow each other, the further each one goes, so half a turn of the
 * wrist crosses the whole range. Returns steps for the detents just read. */
static int steps(unsigned e, int turn, uint32_t now)
{
    static uint32_t at[7];
    uint32_t gap = now - at[e];
    int n = turn < 0 ? -turn : turn;
    at[e] = now;
    return turn * (n > 1 || gap < 35U ? 7 : gap < 60U ? 4 : gap < 110U ? 2 : 1);
}

static void say(const char *word, int kind, uint32_t now)
{
    ui.word = word; ui.word_kind = (uint8_t)kind; ui.word_age = 0; ui.word_slot = (uint8_t)(ui.word_slot + 1);
    word_until = now + 750U;
}
static float time_seconds(void)
{
    /* 30 ms .. 1.2 s, evenly spaced to the ear: 0.03 * 40^v, without libm */
    float v = val[V_TIME] * 5.322f, r = 1.0f;
    int whole = (int)v;
    float f = v - (float)whole;
    while (whole-- > 0) r *= 2.0f;
    return 0.03f * r * (1.0f + f * (0.6931f + f * (0.2402f + f * 0.0555f + f * f * 0.0113f)));
}
static void set_time(float seconds)
{
    /* the inverse, by bisection (control task, rarely) */
    float lo = 0.0f, hi = 1.0f;
    if (seconds > 1.19f) seconds = 1.19f;
    for (int i = 0; i < 14; ++i) {
        val[V_TIME] = 0.5f * (lo + hi);
        if (time_seconds() < seconds) lo = val[V_TIME]; else hi = val[V_TIME];
    }
}
/* bpm is 120 from the start and is held between 40 and 200 wherever it is set */
static void sync_time(void) { if (synced) set_time(60.0f / bpm * beats[division]); }   /* div: bpm is 40 to 200 */
static void apply(unsigned v)
{
    dub_t *d = &dubify_dub;
    switch (v) {
    case V_DSEND: dub_set(d, DUB_P_DECK_ECHO, clean ? 0.0f : val[v]); break;
    case V_TIME: dub_set(d, DUB_P_ECHO_TIME, time_seconds()); break;
    case V_FEEDBACK: dub_set(d, DUB_P_ECHO_FEEDBACK, clean ? 0.0f : val[v] * 1.4f + (voicings[voicing].clear ? CLEAR_FB : 0.0f)); break;   /* clean: the tape empties */
    case V_DREV: dub_set(d, DUB_P_DECK_REV, clean ? 0.0f : val[v]); break;
    case V_TONE: dub_set(d, DUB_P_ECHO_TONE, voicings[voicing].clear && val[v] < CLEAR_TONE ? CLEAR_TONE : val[v]); break;
    case V_WOW: dub_set(d, DUB_P_ECHO_WOW, voicings[voicing].clear && val[v] > 0.1f ? 0.1f : val[v]); break;
    case V_ELEVEL: d->par[DUB_P_ECHO_LEVEL] = clean ? 0.0f : clamp01(val[v]) * voicings[voicing].echo; break;   /* may be above 1: the core takes it as a gain */
    case V_E2R: dub_set(d, DUB_P_ECHO_TO_REV, val[v]); break;
    case V_RDECAY: dub_set(d, DUB_P_REV_DECAY, clean ? 0.0f : val[v]); break;
    case V_RTONE: dub_set(d, DUB_P_REV_TONE, val[v]); break;
    case V_RLEVEL: dub_set(d, DUB_P_REV_LEVEL, clean ? 0.0f : val[v] * voicings[voicing].spring); break;
    case V_PHASER: dub_set(d, DUB_P_PHASER, phaser_on && !clean ? val[v] : 0.0f); break;
    case V_PITCH: case V_RATE: case V_DEPTH:
        /* one set of knobs for whatever is on the keys: every machine moves from its own
         * middle; the reed takes its pitch from the knob when a key goes down */
        for (int m = 0; m <= DUB_M_TONE; ++m)
            if (m != DUB_M_CRASH) dub_knob(d, m, (int)(v - V_PITCH), clamp01(machine_mid[m][v - V_PITCH] + val[v] - 0.5f));
        break;
    case V_MLEVEL: dub_set(d, DUB_P_MACH_LEVEL, val[v]); break;
    case V_MSEND: dub_set(d, DUB_P_MACH_ECHO, clean ? 0.0f : val[v]); break;
    case V_MREV: dub_set(d, DUB_P_MACH_REV, clean ? 0.0f : val[v]); break;
    case V_DLEVEL: dub_set(d, DUB_P_DECK_LEVEL, val[v]); break;
    case V_DRIVE: dub_set(d, DUB_P_DRIVE, clean ? 0.0f : val[v]); break;
    case V_HISS: dub_set(d, DUB_P_HISS, voicings[voicing].clear ? 0.0f : val[v]); break;
    case V_GRIT: dub_set(d, DUB_P_ECHO_DRIVE, voicings[voicing].clear ? 0.0f : val[v]); break;
    default: break;
    }
}
static void show_knob(unsigned v, int index, uint32_t now)
{
    ui.knob = v_name[v];
    ui.knob_kind = v == V_FEEDBACK ? UI_KNOB_FEEDBACK : UI_KNOB_PLAIN;
    ui.knob_index = (uint8_t)index;
    ui.knob_value = (uint8_t)(clamp01(val[v]) * 255.0f);
    ui.knob_number = v == V_TIME ? (uint16_t)(time_seconds() * 1000.0f) : 0;       /* the echo time reads in milliseconds */
    ui.page = 0;                                    /* a knob turned: the card has done its job */
    knob_until = now + 1200U;
}
static void show_page(uint32_t now)
{
    for (int i = 0; i < 4; ++i) page_names[i] = v_short[page_value[page][i]];
    ui.page = page_names; ui.page_title = page_title[page]; ui.knob = 0;
    page_until = now + 2200U;                       /* long enough to read five lines */
}
static void apply_filter(void)
{
    dub_set(&dubify_dub, DUB_P_DECK_FILTER, big ? big_knob[big_step] : filter);
    ui.filter = (int8_t)((big ? big_knob[big_step] : filter) * 127.0f);
}
static void show_filter(uint32_t now)
{
    float f = big ? big_knob[big_step] : filter;
    ui.knob = f == 0 ? "FILTER OFF" : big ? "HIGH-PASS STEP" : f < 0 ? "LOW-PASS" : "HIGH-PASS";
    ui.knob_kind = UI_KNOB_FILTER; ui.knob_index = 4; ui.page = 0;
    ui.knob_value = (uint8_t)(127.0f + f * 127.0f);
    knob_until = now + 1200U;
}
static void apply_kills(uint32_t keys)
{
    /* an ONLY key held leaves just its band (or bands); otherwise the kill keys rule */
    unsigned only = ((keys >> black[0]) & 1U) | (((keys >> black[1]) & 1U) << 1) | (((keys >> black[2]) & 1U) << 2);
    for (int b = 0; b < 3; ++b) {
        unsigned dead = only ? !((only >> b) & 1U) : (kill_down[b] ? !kill_latched[b] : kill_latched[b]);
        ui.kill[b] = (uint8_t)dead;
        float left = b == 1 ? band_room(room, voicings[voicing].floor_mid) : b == 2 ? band_room(room, voicings[voicing].floor_high) : 1.0f;
        dub_set(&dubify_dub, DUB_P_DECK_LOW + b, dead ? 0.0f : left);       /* the bass never steps back */
    }
}
/* The music makes room. A finished track has no gaps: an echo thrown over it is covered by
 * the track itself, 10 to 20 dB down, and is hardly heard. So while the echo or the spring
 * is loud against the music's own middle and top, those two bands step back, the more the
 * louder the return is against them, and come up again as it dies away. The bass stays:
 * drum and bass, and the echo on top. It is what the engineer's hand does on the faders.
 * It works on the two upper kills, so the sound core is not touched and the sends, which
 * leave before the kills, are not turned down with the music.
 * How far: a return as loud as the music takes it 14 dB down, one 16 dB below the music
 * leaves it alone. ECHO LEVEL and SPRING LEVEL therefore set how much room is made, too.
 * When only the machines ring in the echo (no music has gone into it for a while), the
 * music gives way by 4 dB at most: a siren is on top anyway. */
#ifndef ROOM_K
#define ROOM_MIN   0.15f        /* at most 16 dB down */
#define ROOM_FROM  0.15f        /* a return 16 dB below the music leaves it alone */
#define ROOM_K     6.0f         /* a return as loud as the music: 14 dB down */
#endif
#define ROOM_MACHINES 0.63f     /* 4 dB */
static void make_room(const float *m, uint32_t since, unsigned music_sent, uint32_t now)
{
    float dt = (float)(since > 100U ? 100U : since);                   /* ms; a pause is not time passed */
    /* CLEAN: nothing rings. ECHO CUT held: the echo does not count (the meter may still
     * carry its last peak from before the cut). */
    const float floor_mid = voicings[voicing].floor_mid, floor_high = voicings[voicing].floor_high;
    if (clean) { wet_env = 0.0f; room = room_was = 1.0f; return; }
    float echo = dubify_dub.cut ? 0.0f : m[DUB_MT_ECHO];
    float wet = echo > m[DUB_MT_SPRING] ? echo : m[DUB_MT_SPRING];
    /* what the meters saw was the music after it stepped back, by somewhere between the last
     * two values of room: taken as the larger one, the music is never thought louder than it is */
    float seen = room > room_was ? room : room_was;
    if (seen < ROOM_MIN) seen = ROOM_MIN;
    float top = ui.kill[1] ? 0.0f : m[DUB_MT_MID] / band_room(seen, floor_mid);       /* div: at least ROOM_MIN, or the band's own floor, or 1 */
    float high = ui.kill[2] ? 0.0f : m[DUB_MT_HIGH] / band_room(seen, floor_high);    /* div: the same */
    if (high > top) top = high;
    room_was = room;
    /* the return's level falls about as fast as the repeats do, so the music does not pump with every repeat */
    float tau = 400.0f + 1200.0f * time_seconds();
    float fall = 1.0f - dt / tau;                                      /* div: tau is at least 400 */
    wet_env = wet > wet_env ? wet : wet_env * fall;
    top_env = top > top_env ? top : top_env * (1.0f - dt * (1.0f / 1500.0f));
    if (wet_env < 1e-6f) wet_env = 0.0f;                               /* silence is zero, not ever smaller numbers */
    if (top_env < 1e-6f) top_env = 0.0f;
    /* a voicing in which the music does not step back: the levels are kept all the same (HOLD asks them) */
    if (floor_mid >= 1.0f && floor_high >= 1.0f) { room = 1.0f; return; }
    float over = wet_env / (top_env + 0.003f) - ROOM_FROM;             /* div: at least 0.003 */
    if (over < 0.0f) over = 0.0f;
    float want = 1.0f / (1.0f + ROOM_K * over);                        /* div: at least 1 */
    if (music_sent) sent_at = now | 1U;
    float floor = sent_at && now - sent_at < 8000U ? ROOM_MIN : ROOM_MACHINES;
    if (want < floor) want = floor;
    float step = dt * (want < room ? 1.0f / 80.0f : 1.0f / 300.0f);    /* back quickly, up again slowly */
    room += (want - room) * (step > 1.0f ? 1.0f : step);
    if (room < ROOM_MIN) room = ROOM_MIN;
    if (room > 0.995f && want >= 1.0f) room = 1.0f;                    /* all the way back: the music takes the straight way again */
}
/* ALGORITHM: the studio. It sets the character and leaves the performance alone: the
 * sends, the levels, the DRIVE knob and the phaser switch stay as they are. */
static void choose_studio(unsigned i)
{
    static const uint8_t set[10] = { V_FEEDBACK, V_TONE, V_WOW, V_E2R, V_RDECAY, V_RTONE, V_RLEVEL, V_PHASER, V_GRIT, V_HISS };
    const struct studio *t = &studios[i];
    studio = (uint8_t)i; ui.skin = (uint8_t)i;
    for (unsigned k = 0; k < sizeof set; ++k) { val[set[k]] = (float)t->set[k] * 0.01f; apply(set[k]); }
    division = t->division; synced = 1; sync_time(); apply(V_TIME);
    big = t->big; big_step = 0; apply_filter();
    bank = 0;
    for (unsigned v = V_PITCH; v <= V_DEPTH; ++v) { val[v] = 0.5f; apply(v); }      /* the machines back to their middles */
    ui.machine = t->name;
}
/* SAVE: the next voicing (see the table). What it changes is set again, the room starts whole. */
static void set_voicing(unsigned i)
{
    static const uint8_t again[] = { V_FEEDBACK, V_TONE, V_WOW, V_ELEVEL, V_RLEVEL, V_HISS, V_GRIT };
    voicing = (uint8_t)(i % VOICINGS);
    dub_send_corner(&dubify_dub, voicings[voicing].clear ? CLEAR_HZ : 280.0f);
    for (unsigned k = 0; k < sizeof again; ++k) apply(again[k]);
    wet_env = 0.0f; room = room_was = 1.0f; grabbing = 0;
}
/* GLO: CLEAN. One switch takes every effect away: the music passes dry, kills, hold and
 * filter let go, echo and spring fall silent and run empty, the drive is off. Again: the desk is back as
 * the knobs were left. */
static void set_clean(int on, uint32_t now)
{
    static const uint8_t shut[] = { V_DSEND, V_FEEDBACK, V_DREV, V_ELEVEL, V_RDECAY, V_RLEVEL, V_PHASER, V_MSEND, V_MREV, V_DRIVE };
    dub_t *d = &dubify_dub;
    clean = (uint8_t)(on != 0);
    if (clean) {
        for (int b = 0; b < 3; ++b) kill_latched[b] = kill_down[b] = 0;
        hold_latched = hold_down = 0; ui.hold = 0; grabbing = 0;
        dub_hold(d, 0); dub_throw(d, 0); dub_cut(d, 0); dub_push(d, 0);
        filter = 0.0f; big_step = 0; apply_filter();
        wet_env = 0.0f; room = room_was = 1.0f;     /* nothing rings any more: the music is whole at once */
        apply_kills(0);
    }
    for (unsigned i = 0; i < sizeof shut; ++i) apply(shut[i]);
    ui.clean = clean;
    say(clean ? "CLEAN!" : "DUB!", clean ? UI_WORD_ECHO : UI_WORD_HIT, now);
}
static void sound(unsigned key, int machine, int variant, int on, uint32_t now)
{
    if (on) {
        sound_machine[key] = (uint8_t)machine; sound_variant[key] = (uint8_t)variant;
        held_sound |= 1U << key;
        if (machine == 255) dub_reed(&dubify_dub, variant, 1);
        else {
            int sub = machine == DUB_M_MOTOR && (variant & 1);
            dub_fx(&dubify_dub, machine, variant, 1);
            say(sub ? "BOOM!" : machine == DUB_M_BANK ? bank_word[variant & 15] : hit_word[machine], UI_WORD_HIT, now);
            if (machine == DUB_M_SIREN || (machine == DUB_M_BANK && (variant < 8 || variant == 14)) ||
                (machine == DUB_M_MOTOR && !sub)) ++beams;
        }
    } else if (held_sound & (1U << key)) {
        machine = sound_machine[key]; variant = sound_variant[key];
        held_sound &= ~(1U << key);
        if (machine == 255) dub_reed(&dubify_dub, variant, 0);
        else {
            dub_fx(&dubify_dub, machine, variant, 0);
            if ((machine == DUB_M_SIREN || (machine == DUB_M_BANK && (variant < 8 || variant == 14)) ||
                 (machine == DUB_M_MOTOR && !(variant & 1))) && beams) --beams;
        }
    }
}
static void release_all(uint32_t now)
{
    for (unsigned k = 0; k < 27; ++k) sound(k, 0, 0, 0, now);
    dub_throw(&dubify_dub, 0); dub_cut(&dubify_dub, 0); dub_push(&dubify_dub, 0);
    for (int b = 0; b < 3; ++b) kill_down[b] = 0;
    hold_down = 0; grabbing = 0;
    dub_hold(&dubify_dub, hold_latched);
    apply_kills(0);
    beams = 0;
}
/* The lights. Every light means one thing, and a dark key or button is one that is off,
 * or that does nothing right now.
 *   keys     kills: lit while that band is out. HOLD: lit while the echo is held. PUSH:
 *            flickers while the echo boils. NOTE VALUE: lit while the echo keeps time with
 *            the tempo. TAP TEMPO: a flash on every beat. Any key: lit while pressed
 *            (not THROW, HOLD, CUT, PUSH in CLEAN: they do nothing there).
 *   buttons  the page in use. SEL: the filter is on (press to switch it off). SEQ: filter
 *            in steps. ARP: phaser. GLO: CLEAN. OCT-/OCT+: which eight sounds. PLAY: steady
 *            while music arrives over Bluetooth, on the beat while the sequencer runs. */
static void leds(uint32_t keys, unsigned playing, uint32_t now)
{
    const uint32_t echo_keys = (1U << white[3]) | (1U << white[4]) | (1U << white[5]) | (1U << white[6]);
    uint32_t k = keys & 0x07ffffffU, b;
    uint32_t beat = (uint32_t)(60000.0f / bpm), phase = (now - tap_at) % beat;   /* div: bpm is 40 to 200, beat 300 to 1500 */
    if (clean) k &= ~echo_keys;
    for (int i = 0; i < 3; ++i) if (ui.kill[i]) k |= 1U << white[i];
    if (ui.hold) k |= 1U << white[4];
    if (!clean && ui.feedback > 182 && ((now >> 6) & 1U)) k |= 1U << white[6];
    if (synced) k |= 1U << black[3];
    if (phase < 90U) k |= 1U << black[4];
    b = (1U << page_button[page]) | ((uint32_t)phaser_on << B_ARP) | ((uint32_t)big << B_SEQ) | ((uint32_t)clean << B_GLO) |
        ((uint32_t)(ui.filter != 0) << B_SEL) | (1U << (bank ? B_OCT_UP : B_OCT_DOWN)) |
        ((uint32_t)(playing ? phase < beat / 2U : bt_playing) << B_PLAY);
    /* only what changed is written, and everything once at the start and every two seconds
     * after: a light the panel missed comes right by itself */
    uint32_t all = led_at == 0 || now - led_at >= 2000U ? 0xffffffffU : 0;
    if (all) led_at = now | 1U;
    for (unsigned i = 0; i < 27; ++i) if (((k ^ led_keys) | all) & (1U << i)) fm1_led_set(14U + i, (int)((k >> i) & 1U));
    for (unsigned i = 0; i < 14; ++i) if (((b ^ led_buttons) | all) & (1U << i)) fm1_led_set(i, (int)((b >> i) & 1U));
    led_keys = k; led_buttons = b;
}
static void paint(uint16_t *band, uint32_t now)
{
    uint32_t started = fm1_millis();
    for (unsigned visited = 0; visited < 15; ++visited) {
        if (fm1_screen_pending()) break;
        if (band_next == 0) {                           /* a new picture, twenty a second at most */
            if (now - frame_at < 50U) break;
            frame_at = now;
            if (ui.word && (int32_t)(now - word_until) >= 0) ui.word = 0;
            if (ui.knob && (int32_t)(now - knob_until) >= 0) ui.knob = 0;
            if (ui.page && (int32_t)(now - page_until) >= 0) ui.page = 0;
            ui_prepare(&ui);
        }
        gfx_t g = { band, band_next * 16, band_next * 16 + 16 };
        ui_draw(&g, &ui);
        if (fm1_screen_submit(0, (unsigned)band_next * 16U, 240, 16, band, 240U * 16U)) break;
        if (++band_next >= 15) {
            band_next = 0;
            ++ui.frame;
            if (ui.word) ++ui.word_age;
        }
        if (fm1_millis() - started >= 4U) break;
    }
}

#ifdef FM1_HOST_TEST
float dubify_room(void) { return room; }        /* for the tests on the computer */
unsigned dubify_voicing(void) { return voicing; }
#endif
void dubify_init(void)
{
    static const float start[V_COUNT] = {
        [V_DSEND] = 0.0f, [V_FEEDBACK] = 0.40f, [V_DREV] = 0.0f, [V_TONE] = 0.45f, [V_WOW] = 0.3f, [V_ELEVEL] = 0.85f,
        [V_E2R] = 0.1f, [V_RDECAY] = 0.5f, [V_RTONE] = 0.5f, [V_RLEVEL] = 0.7f, [V_PHASER] = 0.7f,
        [V_MLEVEL] = 0.7f, [V_MSEND] = 0.55f, [V_MREV] = 0.15f, [V_DLEVEL] = 1.0f };
    dubify_ready = 0;
    dub_init(&dubify_dub);
    dub_set(&dubify_dub, DUB_P_MASTER, 1.0f);            /* MASTER on the panel is the volume */
    memset(&ui, 0, sizeof ui);
    memset(hist, 0, sizeof hist);
    memcpy(val, start, sizeof val);
    bpm = 120.0f; division = 0; synced = 1; filter = 0.0f;
    page = bank = big = big_step = phaser_on = 0;
    band_next = 0; beams = 0;
    prev_keys = prev_buttons = held_sound = 0;
    led_keys = led_buttons = 0; led_at = 0;              /* everything is written on the first pass */
    hold_latched = hold_down = 0;
    for (int b = 0; b < 3; ++b) kill_latched[b] = kill_down[b] = 0;
    lvl[0] = lvl[1] = lvl[2] = spring = echo_env = 0.0f;
    room = room_was = 1.0f; wet_env = top_env = 0.0f; grab_until = sent_at = 0; grabbing = 0;
    rate_hz = 100.0f; last_call = frame_at = bt_at = tap_at = tap_first = 0; taps = 0;
    sync_time();
    voicing = DUBIFY_VOICING;
    for (unsigned v = 0; v < V_COUNT; ++v) apply(v);
    choose_studio(STUDIO_HOME);
    set_voicing(DUBIFY_VOICING);
    ui.hist = hist; ui.hist_len = HIST; ui.stripe_shift = 4; ui.bpm = 120; ui.feedback = (uint8_t)(val[V_FEEDBACK] * 255.0f);
    (void)fm1_bluetooth_configure(FM1_BT_AUDIO | FM1_BT_MIDI);    /* the phone is the deck */
#ifndef DUBIFY_BENCH
    dubify_ready = 1;                                             /* on the FM-1 the start in parts sets this (bench.h) */
#endif
}

unsigned dubify_control(const struct fm1_controls *c, uint32_t now, uint16_t *band, unsigned playing, unsigned tempo)
{
    uint32_t keys = c->keys & 0x07ffffffU, buttons = c->buttons & 0x3fffU;
    uint32_t key_on = keys & ~prev_keys, key_off = prev_keys & ~keys, pressed = buttons & ~prev_buttons;
    unsigned result = 0;
    dub_t *d = &dubify_dub;
    const uint32_t both = (1U << B_OCT_DOWN) | (1U << B_OCT_UP);

    if (!greeted) { greeted = 1; say("dubify", UI_WORD_NAME, now); }     /* the name, once, at power-on */
    result = DUBIFY_ACTIVE;

    /* ---- buttons */
    for (unsigned i = 0; i < PAGES; ++i)
        if (pressed & (1U << page_button[i])) { page = (uint8_t)i; show_page(now); }
    if (ui.page && (buttons & (1U << page_button[page]))) page_until = now + 700U;   /* held: the card stays */
    if (pressed & (1U << B_SEL)) { filter = 0.0f; big_step = 0; apply_filter(); show_filter(now); }
    if (pressed & (1U << B_SEQ)) { big = !big; apply_filter(); say(big ? "STEPS!" : "SWEEP!", UI_WORD_ECHO, now); }
    if (pressed & (1U << B_ARP)) { phaser_on = !phaser_on; apply(V_PHASER); say(phaser_on ? "PHASER!" : "PHASER OFF", UI_WORD_ECHO, now); }
    if (pressed & (1U << B_GLO)) set_clean(!clean, now);
    if (pressed & (1U << B_SAVE)) { set_voicing((unsigned)(voicing + 1U) % VOICINGS); say(voicings[voicing].word, UI_WORD_HIT, now); }
    if (pressed & (1U << B_PLAY)) { result |= DUBIFY_TOGGLE_PLAY; say(playing ? "STOP!" : "PLAY!", UI_WORD_HIT, now); }
    if (!((buttons & both) == both)) {
        int step = !!(pressed & (1U << B_OCT_UP)) - !!(pressed & (1U << B_OCT_DOWN));
        if (step) {
            bank = (uint8_t)(step > 0);                             /* OCT+: the second eight, OCT-: the first */
            say(bank ? "BANK 2" : "BANK 1", UI_WORD_ECHO, now);
        }
    }

    /* ---- encoders */
    for (int i = 0; i < 4; ++i) {
        int turn = c->encoders[E_KNOB1 + i];
        unsigned v = page_value[page][i];
        if (!turn || v == V_NONE) continue;
        /* whole hundredths, so the number on the screen moves by one for one click */
        val[v] = clamp01((float)((int)(val[v] * 100.0f + 0.5f) + steps((unsigned)(E_KNOB1 + i), turn, now)) * 0.01f);
        if (v == V_TIME) synced = 0;
        if (v == V_FEEDBACK) {
            if (val[v] * 255.0f > 182.0f && ui.feedback <= 182) say("BOILING!", UI_WORD_BOIL, now);
            ui.feedback = (uint8_t)(val[v] * 255.0f);
        }
        apply(v);
        show_knob(v, i, now);
    }
    if (c->encoders[E_SELECT]) {
        int turn = c->encoders[E_SELECT];
        if (big) {
            int s = (int)big_step + (turn > 0 ? 1 : -1);
            big_step = (uint8_t)(s < 0 ? 0 : s > 9 ? 9 : s);
        } else {
            float before = filter;
            filter += (float)steps(E_SELECT, turn, now) * (1.0f / 64.0f);
            if ((before < 0 && filter > 0) || (before > 0 && filter < 0)) filter = 0.0f;   /* the middle catches */
            filter = filter < -1.0f ? -1.0f : filter > 1.0f ? 1.0f : filter;
        }
        apply_filter(); show_filter(now);
    }
    if (c->encoders[E_PRESETS]) {
        bpm = (float)((int)(bpm + 0.5f) + steps(E_PRESETS, c->encoders[E_PRESETS], now));
        bpm = bpm < 40.0f ? 40.0f : bpm > 200.0f ? 200.0f : bpm;
        synced = 1; sync_time(); apply(V_TIME);
        ui.knob = "TEMPO"; ui.knob_kind = UI_KNOB_PLAIN; ui.knob_index = 4; ui.page = 0;      /* its own banner, in BPM */
        ui.knob_value = (uint8_t)((bpm - 40.0f) * (255.0f / 160.0f)); ui.knob_number = (uint16_t)bpm;
        knob_until = now + 1200U;
    }
    if (c->encoders[E_ALGORITHM]) {
        release_all(now);
        choose_studio((unsigned)((int)studio + STUDIOS + (c->encoders[E_ALGORITHM] > 0 ? 1 : -1)) % STUDIOS);
        say(studios[studio].name, UI_WORD_HIT, now);
    }
    if (playing && tempo >= 40 && tempo <= 200 && (float)tempo != bpm && synced) {   /* follow the sequencer */
        bpm = (float)tempo; sync_time(); apply(V_TIME);
    }

    /* ---- the desk keys */
    for (int b = 0; b < 3; ++b) {
        uint32_t bit = 1U << white[b];
        static const char *const gone[3] = { "NO BASS!", "NO MIDS!", "NO HIGHS!" }, *const back[3] = { "BASS!", "MIDS!", "HIGHS!" };
        if (key_on & bit) {
            kill_down[b] = 1; kill_since[b] = now;
            say(kill_latched[b] ? back[b] : gone[b], kill_latched[b] ? UI_WORD_HIT : UI_WORD_KILL, now);
        }
        if (key_off & bit && kill_down[b]) {
            if (now - kill_since[b] < TAP_MS) kill_latched[b] = !kill_latched[b];    /* a tap stays */
            else say(kill_latched[b] ? gone[b] : back[b], kill_latched[b] ? UI_WORD_KILL : UI_WORD_HIT, now);   /* held: it springs back */
            kill_down[b] = 0;
        }
    }
    float m[DUB_METERS];
    dub_meters(d, m);
    /* music is on its way into the echo or the spring: a send is open, or THROW, PUSH or HOLD has it */
    make_room(m, now - last_call, !clean && (val[V_DSEND] > 0.02f || val[V_DREV] > 0.02f || d->throw_on || ui.hold), now);
    apply_kills(keys);
    if (!clean) {                                                   /* clean: nothing feeds or freezes the echo */
        unsigned throwing = (keys >> white[3]) & 1U, pushing = (keys >> white[6]) & 1U;
        if (key_on & (1U << white[3])) say("THROW!", UI_WORD_ECHO, now);
        if (key_on & (1U << white[4])) { hold_down = 1; hold_since = now; if (!hold_latched) say("HOLD!", UI_WORD_ECHO, now); }
        if (key_off & (1U << white[4]) && hold_down) {
            if (now - hold_since < TAP_MS) hold_latched = !hold_latched;
            hold_down = 0;
        }
        unsigned holding = hold_down ? !hold_latched : hold_latched;
        /* HOLD with no echo ringing takes its piece of the music first: one echo time of the
         * track goes onto the tape, then the loop closes over exactly that. With an echo
         * ringing it holds what is there, as it always did. */
        if (voicings[voicing].take && holding && !ui.hold && m[DUB_MT_ECHO] < 0.25f * top_env) {
            grabbing = 1; grab_until = now + (uint32_t)(time_seconds() * 1000.0f) + 30U;
        }
        if (!holding || (int32_t)(now - grab_until) >= 0) grabbing = 0;
        ui.hold = (uint8_t)holding;
        dub_hold(d, holding && !grabbing);
        if (key_on & (1U << white[5])) {
            dub_cut(d, 1); say("CUT!", UI_WORD_KILL, now);
            wet_env = m[DUB_MT_SPRING];             /* the echo is gone at once, so the music comes back at once: only the spring still counts */
        }
        if (key_off & (1U << white[5])) dub_cut(d, 0);
        if (key_on & (1U << white[6])) say("PUSH!", UI_WORD_BOIL, now);
        dub_push(d, (int)pushing);
        /* The music goes into the echo while THROW is held, while PUSH makes it boil (an empty
         * echo has nothing to boil), and while HOLD takes its piece. */
        dub_throw(d, (int)(throwing | (voicings[voicing].take ? pushing | grabbing : 0U)));
    }
    ui.feedback = !clean && ((keys >> white[6]) & 1U) ? 232 : (uint8_t)(val[V_FEEDBACK] * 255.0f);
    if (key_on & (1U << white[7])) { dub_fx(d, DUB_M_CRASH, 0, 1); say("KRRANG!", UI_WORD_HIT, now); }
    if (key_on & (1U << black[3])) {
        division = (uint8_t)((division + 1U) % 5U); synced = 1; sync_time(); apply(V_TIME);
        say(beat_word[division], UI_WORD_ECHO, now);
    }
    if (key_on & (1U << black[4])) {                                /* tap tempo */
        /* The tempo is taken over all the taps of one run, first to last, so it gets truer
         * with every tap: two give a rough tempo, eight are within a fraction of a BPM. A
         * tap that comes too early or too late for the run starts a new one. */
        uint32_t gap = now - tap_at;
        /* Divisors here are made so that they cannot be zero whatever the conditions around
         * them say: the FM-1 divides first and asks afterwards (see the limiter in dub.c). */
        unsigned spans = taps > 1 ? taps - 1U : 1U;
        float beat_ms = taps > 1 ? (float)(tap_at - tap_first) / (float)spans : (float)gap;   /* div: spans >= 1 */
        if (taps && gap > 250U && gap < 1600U && (float)gap > 0.6f * beat_ms && (float)gap < 1.6f * beat_ms) {
            ++taps;
            uint32_t run = now - tap_first;
            bpm = 60000.0f * (float)(taps - 1) / (float)(run ? run : 1U);                      /* div: at least 1 */
            bpm = bpm < 40.0f ? 40.0f : bpm > 200.0f ? 200.0f : bpm;
            synced = 1; sync_time(); apply(V_TIME);
        } else { taps = 1; tap_first = now; }
        tap_at = now;
        say("TAP!", UI_WORD_ECHO, now);
    }
    /* ---- the sounds */
    for (int i = 0; i < 6; ++i) {
        unsigned key = black[5 + i];
        if (key_on & (1U << key)) sound(key, quick[i].machine, quick[i].variant, 1, now);
        if (key_off & (1U << key)) sound(key, 0, 0, 0, now);
    }
    for (int i = 0; i < 8; ++i) {
        unsigned key = white[8 + i];
        if (key_on & (1U << key)) {
            unsigned k = studios[studio].key[i + 8 * bank];
            if (k >= 0xF0) sound(key, 255, 69 + (int)(k & 15U) - 12 * bank + (int)((val[V_PITCH] - 0.5f) * 24.0f), 1, now);
            else sound(key, (int)(k >> 4), (int)(k & 15U), 1, now);
        }
        if (key_off & (1U << key)) sound(key, 0, 0, 0, now);
    }

    /* ---- what the screen needs to know */
    static const float gain[3] = { 560.0f, 1500.0f, 3000.0f };
    for (int i = 0; i < 3; ++i) {
        float v = m[i] * gain[i];
        lvl[i] = v > lvl[i] ? v : lvl[i] * 0.90f;
        ui.level[i] = (uint8_t)(lvl[i] > 255.0f ? 255.0f : lvl[i]);
    }
    spring = m[DUB_MT_SPRING] * 1500.0f > spring ? m[DUB_MT_SPRING] * 1500.0f : spring * 0.90f;
    echo_env = m[DUB_MT_ECHO] * 900.0f > echo_env ? m[DUB_MT_ECHO] * 900.0f : echo_env * 0.5f;
    ui.spring = (uint8_t)(spring > 255.0f ? 255.0f : spring);
    ui.hist_head = (uint16_t)((ui.hist_head + 1U) % HIST);
    hist[ui.hist_head] = (uint8_t)(echo_env > 255.0f ? 255.0f : echo_env);
    {
        uint32_t since = now - last_call;
        float ms = (float)(since ? since : 1U);
        if (last_call && since) rate_hz += (1000.0f / ms - rate_hz) * 0.02f;                  /* div: ms >= 1 */
    }
    last_call = now;
    {
        float seconds = d->e_delay / (float)DUB_FX_SR, per = rate_hz * seconds / 28.0f * 256.0f;   /* a repeat every 28 px */
        ui.echo_ms = (uint16_t)(seconds * 1000.0f + 0.5f);
        ui.hist_per_px = (uint16_t)(per < 64.0f ? 64.0f : per > 60000.0f ? 60000.0f : per);
    }
    ui.bpm = (uint8_t)(bpm + 0.5f);
    ui.beam = beams > 0;
    if (ui.beam) ui.beam_angle = (uint8_t)(ui.beam_angle + 5);
    if (now - bt_at >= 500U) {
        struct fm1_bluetooth_status bt;
        fm1_bluetooth_get_status(&bt);
        ui.bt = bt.audio_connected || bt.audio_playing;
        bt_playing = bt.audio_playing != 0;
        bt_at = now;
    }
    leds(keys, playing, now);
    paint(band, now);
    prev_keys = keys; prev_buttons = buttons;
    return result;
}
