/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* The techno machine's sixteen rooms (included by app/presets.c when DUBIFY_TECHNO is set).
 *
 * A room is a complete groove for the FM-1's own engine: a kick, a bass, hats, percussion,
 * a lead, a drone, a tick and air, each on its own track so that each can be brought in
 * and taken out by itself. The rooms are this firmware's own takes on schools of hypnotic
 * techno; the names are its own and no room copies a record. A room is a small recipe that
 * expands into the engine's normal project format, the way the official demo songs do.
 *
 * Every room uses the same engines on the same tracks, so changing rooms never has to
 * allocate anything: 808 kit (kick), 303 (bass), 808 kit (hats), 808 kit (percussion),
 * FM (lead), FM (drone), plucked string (tick), PSG noise (air).
 *
 * A line is one voice's rhythm: sixteen bits (bit 0 is the first sixteenth) read round a
 * cycle of 1 to 16 steps. A cycle of 3, 5, 6 or 7 against the bar is what makes these
 * grooves turn: the figure comes back to the same place only after many bars. A track
 * whose cycles all fit into three bars loops over three bars, against the four of the
 * others. Melodic lines step through a short row of pitches once per note played. */
enum { T_KICK, T_BASS, T_HATS, T_PERC, T_LEAD, T_DRONE, T_TICK, T_AIR };
enum { LN_KICK, LN_BASS, LN_CH, LN_OH, LN_CY, LN_P1, LN_P2, LN_P3, LN_P4, LN_LEAD, LN_DRONE, LN_TICK, LN_AIR, LN_LOW, LINES };
enum { BD = D8_BD, LT = D8_LT, MT = D8_MT, HT = D8_HT, RS = D8_RS, CP = D8_CP, CB = D8_CB, CY = D8_CY, OH = D8_OH, CH = D8_CH };
/* mask, cycle length, loudness 0..7, chance (0 always, 1..7 eighths), pad or pitch row, bars (0 all, 1 second and fourth, 2 last, 3 all but the last) */
#define L(mask, len, vel, prob, sel, bars) ((uint32_t)(mask) | (uint32_t)((len) - 1) << 16 | (uint32_t)(vel) << 20 | \
                                            (uint32_t)(prob) << 23 | (uint32_t)(sel) << 26 | (uint32_t)(bars) << 30)
#define NONE 0U
enum { V_TOK, V_BLEEP, V_BELL, V_STAB, V_DRONE, V_HOLLOW, V_METAL, V_ACID, V_SUB, V_GLASS, V_HORN, V_NOISE, V_PING, V_ORGAN, V_WASP, V_AIR, FM_VOICES };

struct tk_scene {
    char name[10];
    uint8_t bpm, root, swing, mute;
    uint8_t kick[6];        /* tone, decay, tune, attack, drive, distortion type */
    uint8_t bass[8];        /* cutoff, resonance, envelope, decay, accent, wave, drive, drive type */
    uint8_t hats[5];        /* closed tune, closed decay, open decay, cymbal decay, cymbal tune */
    uint8_t perc[6];        /* drum tune, drum decay, rim tune, rim decay, sounds (1 congas, 2 clave, 4 maracas), reverb */
    uint8_t lead[3];        /* FM voice, semitones above the root, gate (low half) and chord (high half) */
    uint8_t drone[3];       /* FM voice, semitones above the root, gate */
    uint8_t tick[4];        /* decay, brightness, semitones above the root, gate */
    uint8_t air[2];         /* noise colour, release */
    uint8_t level[8], send[8];      /* per track: volume; reverb in the low half, delay in the high half */
    uint8_t fx[4];          /* reverb decay, delay in sixteenths (2, 3 or 4), delay feedback, return level */
    uint8_t desk[8];        /* the desk's echo: note value, feedback, tone, wobble, to spring, spring decay, spring level, tape drive */
    uint32_t line[LINES];
};
/* pitch rows, in semitones above the root; -128 ends a row */
static const int8_t rows[16][8] = {
    { 0, -128 },                            /*  0 one note */
    { 0, 0, 12, -128 },                     /*  1 the octave */
    { 0, 3, 0, 7, -128 },                   /*  2 minor */
    { 0, 1, 0, 5, -128 },                   /*  3 a semitone: dark */
    { 0, 7, 5, 7, 10, -128 },               /*  4 five */
    { 0, 12, 7, 3, 10, 7, 15, -128 },       /*  5 seven */
    { 0, 0, 3, 0, 0, 5, -128 },             /*  6 six */
    { 0, 10, 12, -128 },                    /*  7 three */
    { 0, 5, -128 },                         /*  8 a fourth */
    { 0, 3, 7, 10, 14, 10, 7, 3 },          /*  9 up and down */
    { 0, 6, -128 },                         /* 10 the tritone */
    { 0, 1, -128 },                         /* 11 a semitone */
    { 0, 7, 12, 19, 12, 7, -128 },          /* 12 fifths */
    { 12, 0, 0, 10, 0, 0, 7, 0 },           /* 13 accents */
    { 0, 2, 3, 7, 3, 2, -128 },             /* 14 a turn */
    { 0, -2, 0, 3, -128 },                  /* 15 below */
};
static const struct tk_scene scenes[GROOVE_FACTORY_PROJECTS] = {
    /* JUNGLE: stripped back and tribal. Congas in threes and fives against the bar, a rolling bass, a wooden lead. */
    { "JUNGLE", 134, 38, 0, 0xC0,
      { 46, 62, 60, 52, 34, 2 }, { 30, 28, 36, 40, 60, 0, 40, 1 }, { 70, 34, 52, 60, 64 }, { 58, 50, 78, 34, 3, 26 },
      { V_TOK, 24, 3 }, { V_HOLLOW, 12, 15 }, { 62, 70, 36, 5 }, { 6, 18 },
      { 116, 28, 51, 64, 107, 34, 127, 38 }, { 0x00, 0x00, 0x00, 0x00, 0x23, 0x06, 0x33, 0x01 },
      { 62, 3, 46, 70 }, { 0, 44, 48, 12, 22, 52, 60, 20 },
      { L(0x1111, 16, 7, 0, BD, 0), L(0xEEEE, 16, 4, 0, 0, 0),
        L(0xFFFF, 16, 2, 0, CH, 0), L(0x4444, 16, 4, 0, OH, 0), NONE,
        L(0x0003, 3, 5, 0, LT, 0), L(0x2090, 16, 4, 0, MT, 0), L(0x0002, 5, 4, 6, HT, 0), L(0x0240, 16, 4, 0, RS, 1),
        L(0x4A49, 16, 5, 0, 3, 0), L(0x0001, 16, 3, 0, 0, 0), L(0x0004, 5, 4, 0, 8, 0), L(0xAAAA, 16, 1, 0, 0, 0), NONE } },
    /* LISBOA: fast and funky. A shuffled hat, clipped stabs that never land twice in the same place. */
    { "LISBOA", 138, 41, 14, 0x80,
      { 52, 56, 64, 60, 28, 1 }, { 38, 22, 30, 34, 50, 1, 30, 1 }, { 76, 30, 44, 50, 70 }, { 66, 40, 84, 30, 2, 18 },
      { V_STAB, 24, 2 }, { V_METAL, 24, 15 }, { 50, 84, 36, 3 }, { 4, 12 },
      { 98, 42, 48, 35, 97, 46, 127, 38 }, { 0x00, 0x00, 0x00, 0x00, 0x12, 0x05, 0x22, 0x01 },
      { 50, 3, 40, 66 }, { 3, 38, 62, 6, 14, 42, 55, 12 },
      { L(0x1111, 16, 7, 0, BD, 0), L(0x4444, 16, 5, 0, 0, 0),
        L(0xBBBB, 16, 3, 0, CH, 0), L(0x4444, 16, 5, 0, OH, 0), L(0x1111, 16, 2, 0, CY, 1),
        L(0x0009, 6, 4, 0, HT, 0), L(0x8208, 16, 5, 0, RS, 0), L(0x1010, 16, 5, 0, CP, 0), L(0x0012, 7, 3, 5, CB, 0),
        L(0x0025, 7, 5, 0, 2, 0), L(0x0001, 16, 2, 0, 0, 0), L(0x0005, 6, 4, 0, 1, 0), L(0x5555, 16, 1, 0, 0, 0), NONE } },
    /* TIDE: slow, deep and wet. Few notes, long tails, a bubbling figure that drifts across the bar. */
    { "TIDE", 126, 33, 0, 0x80,
      { 36, 74, 56, 30, 16, 2 }, { 24, 20, 26, 52, 40, 0, 16, 1 }, { 60, 40, 60, 70, 58 }, { 48, 62, 70, 44, 1, 44 },
      { V_BLEEP, 36, 4 }, { V_DRONE, 12, 15 }, { 84, 52, 24, 8 }, { 12, 30 },
      { 127, 26, 58, 63, 118, 27, 127, 38 }, { 0x00, 0x00, 0x02, 0x00, 0x46, 0x08, 0x55, 0x03 },
      { 84, 3, 58, 84 }, { 2, 52, 36, 26, 40, 78, 72, 14 },
      { L(0x1111, 16, 6, 0, BD, 0), L(0xCCCC, 16, 4, 0, 0, 0),
        L(0x5555, 16, 2, 0, CH, 0), L(0x4444, 16, 3, 0, OH, 0), NONE,
        L(0x0001, 6, 4, 0, LT, 0), L(0x0010, 12, 3, 0, MT, 0), L(0x0400, 16, 3, 4, RS, 0), NONE,
        L(0x0015, 6, 4, 0, 5, 0), L(0x0001, 16, 4, 0, 0, 0), L(0x0001, 3, 3, 5, 12, 0), L(0x1111, 16, 1, 0, 0, 0), NONE } },
    /* COLD: dark and heavy. A hard kick, a low drone a semitone apart, metal on the off-beats. */
    { "COLD", 136, 40, 0, 0xC0,
      { 40, 68, 54, 58, 52, 1 }, { 26, 34, 30, 44, 66, 1, 60, 2 }, { 66, 28, 58, 76, 52 }, { 40, 56, 60, 40, 0, 30 },
      { V_METAL, 24, 5 }, { V_HORN, 0, 15 }, { 40, 60, 36, 4 }, { 9, 22 },
      { 78, 36, 37, 38, 127, 33, 127, 38 }, { 0x00, 0x00, 0x01, 0x00, 0x34, 0x07, 0x24, 0x02 },
      { 74, 3, 52, 74 }, { 0, 46, 30, 8, 30, 66, 68, 44 },
      { L(0x1111, 16, 7, 0, BD, 0), L(0xAAAA, 16, 4, 0, 11, 0),
        L(0xFFFF, 16, 2, 0, CH, 0), L(0x4444, 16, 5, 0, OH, 0), L(0x4444, 16, 2, 0, CY, 2),
        L(0x0001, 12, 5, 0, LT, 0), L(0x0020, 16, 4, 0, CB, 1), L(0x1010, 16, 4, 0, CP, 0), NONE,
        L(0x0041, 12, 4, 0, 11, 0), L(0x0001, 16, 4, 0, 11, 0), L(0x0002, 7, 3, 0, 10, 0), L(0xFFFF, 16, 1, 5, 0, 0), L(0x8080, 16, 4, 0, LT, 0) } },
    /* SPIRAL: one tone that turns and turns. A buzzing voice swept slowly in pitch, very little else. */
    { "SPIRAL", 132, 31, 0, 0xC8,
      { 44, 66, 58, 44, 24, 2 }, { 28, 16, 20, 60, 30, 0, 20, 1 }, { 72, 26, 40, 60, 64 }, { 52, 44, 72, 36, 0, 20 },
      { V_WASP, 24, 9 }, { V_WASP, 12, 15 }, { 70, 40, 31, 6 }, { 8, 26 },
      { 119, 29, 70, 39, 86, 52, 127, 38 }, { 0x00, 0x00, 0x00, 0x00, 0x24, 0x05, 0x33, 0x02 },
      { 66, 4, 50, 72 }, { 2, 50, 40, 44, 26, 60, 60, 30 },
      { L(0x1111, 16, 7, 0, BD, 0), L(0x4444, 16, 4, 0, 0, 0),
        L(0xAAAA, 16, 2, 0, CH, 0), L(0x4444, 16, 4, 0, OH, 0), NONE,
        L(0x0004, 5, 4, 0, HT, 0), L(0x0001, 7, 3, 0, RS, 0), NONE, NONE,
        L(0x00DB, 8, 4, 0, 11, 0), L(0x0001, 16, 3, 0, 0, 0), L(0x0001, 5, 3, 0, 7, 0), L(0x4444, 16, 1, 0, 0, 0), NONE } },
    /* EAR: tones that beat against each other. Two pure voices almost in tune, a click, wide silence. */
    { "EAR", 130, 37, 0, 0x88,
      { 38, 70, 52, 36, 12, 2 }, { 22, 14, 18, 56, 30, 0, 10, 1 }, { 80, 22, 36, 50, 76 }, { 60, 36, 88, 26, 2, 34 },
      { V_PING, 24, 8 }, { V_DRONE, 24, 15 }, { 90, 30, 43, 10 }, { 3, 10 },
      { 127, 50, 58, 67, 127, 27, 127, 38 }, { 0x00, 0x00, 0x00, 0x00, 0x36, 0x07, 0x46, 0x02 },
      { 88, 4, 54, 80 }, { 2, 54, 46, 10, 44, 72, 66, 6 },
      { L(0x1111, 16, 6, 0, BD, 0), L(0x8888, 16, 4, 0, 0, 0),
        L(0x4444, 16, 3, 0, CH, 0), NONE, NONE,
        L(0x0001, 5, 4, 0, RS, 0), L(0x0001, 7, 3, 0, HT, 0), NONE, NONE,
        L(0x0001, 6, 4, 0, 11, 0), L(0x0001, 16, 4, 0, 11, 0), L(0x0001, 9, 4, 0, 8, 0), L(0x0101, 16, 1, 0, 0, 0), NONE } },
    /* ENDLESS: the arpeggio that never arrives. Seven pitches over sixteen steps, bright, with a long echo. */
    { "ENDLESS", 132, 33, 0, 0x80,
      { 42, 64, 60, 46, 20, 2 }, { 32, 24, 34, 44, 44, 0, 20, 1 }, { 72, 30, 50, 60, 66 }, { 58, 44, 76, 32, 0, 22 },
      { V_GLASS, 24, 4 }, { V_AIR, 12, 15 }, { 66, 76, 36, 4 }, { 7, 20 },
      { 118, 46, 51, 41, 127, 37, 127, 38 }, { 0x00, 0x00, 0x00, 0x00, 0x62, 0x06, 0x42, 0x02 },
      { 70, 3, 60, 80 }, { 0, 52, 60, 14, 26, 60, 60, 10 },
      { L(0x1111, 16, 7, 0, BD, 0), L(0xEEEE, 16, 3, 0, 0, 0),
        L(0xFFFF, 16, 2, 0, CH, 0), L(0x4444, 16, 4, 0, OH, 0), NONE,
        L(0x0001, 3, 3, 0, HT, 0), L(0x1010, 16, 4, 0, CP, 0), NONE, NONE,
        L(0xFFFF, 16, 4, 0, 5, 0), L(0x0001, 16, 3, 0, 0, 0), L(0x0009, 6, 3, 0, 12, 0), L(0xAAAA, 16, 1, 0, 0, 0), NONE } },
    /* ROLLER: a tool for the mix. A tight kick, a rumble under it, one stab, everything in its place. */
    { "ROLLER", 136, 30, 0, 0xC0,
      { 48, 58, 62, 56, 30, 2 }, { 34, 20, 28, 36, 54, 1, 36, 1 }, { 74, 28, 46, 56, 68 }, { 56, 42, 80, 30, 0, 20 },
      { V_STAB, 24, 3 }, { V_HOLLOW, 12, 15 }, { 56, 70, 36, 4 }, { 5, 14 },
      { 94, 38, 46, 36, 115, 40, 127, 38 }, { 0x00, 0x00, 0x00, 0x00, 0x23, 0x05, 0x23, 0x01 },
      { 56, 3, 44, 70 }, { 0, 42, 52, 8, 18, 48, 58, 22 },
      { L(0x1111, 16, 7, 0, BD, 0), L(0xEEEE, 16, 4, 0, 0, 0),
        L(0xFFFF, 16, 2, 0, CH, 0), L(0x4444, 16, 5, 0, OH, 0), L(0x1111, 16, 2, 0, CY, 1),
        L(0x0022, 16, 4, 0, RS, 0), L(0x1010, 16, 5, 0, CP, 0), L(0x0005, 6, 3, 0, HT, 0), NONE,
        L(0x0489, 16, 5, 0, 15, 0), L(0x0001, 16, 3, 0, 0, 0), L(0x0002, 3, 3, 4, 0, 0), L(0xAAAA, 16, 1, 0, 0, 0), L(0x4444, 16, 3, 0, LT, 0) } },
    /* MINIMAL: almost nothing, and all of it needed. Two notes of an organ, a dry kit, no echo to hide in. */
    { "MINIMAL", 133, 36, 6, 0xE0,
      { 54, 52, 66, 62, 18, 1 }, { 40, 18, 30, 30, 46, 1, 14, 1 }, { 78, 26, 40, 46, 72 }, { 64, 36, 86, 26, 2, 8 },
      { V_ORGAN, 24, 0xA3 }, { V_HOLLOW, 12, 15 }, { 44, 80, 36, 3 }, { 4, 10 },
      { 85, 37, 46, 48, 101, 38, 127, 38 }, { 0x00, 0x00, 0x00, 0x00, 0x01, 0x02, 0x11, 0x00 },
      { 36, 2, 24, 50 }, { 3, 30, 64, 4, 8, 34, 44, 10 },
      { L(0x1111, 16, 7, 0, BD, 0), L(0x4444, 16, 5, 0, 0, 0),
        L(0xFFFF, 16, 3, 0, CH, 0), L(0x4444, 16, 5, 0, OH, 0), NONE,
        L(0x1010, 16, 5, 0, CP, 0), L(0x4924, 16, 4, 0, RS, 0), NONE, NONE,
        L(0x2492, 16, 5, 0, 8, 0), L(0x0001, 16, 2, 0, 0, 0), L(0x0001, 3, 3, 0, 0, 0), L(0x5555, 16, 1, 0, 0, 0), NONE } },
    /* ORBIT: fast, bright, urgent. A ride on every eighth, a bell loop in fives, the kit pushed forward. */
    { "ORBIT", 140, 39, 0, 0xC0,
      { 56, 50, 68, 64, 22, 1 }, { 36, 20, 26, 32, 50, 0, 22, 1 }, { 80, 24, 42, 66, 74 }, { 68, 36, 82, 28, 0, 14 },
      { V_BELL, 24, 3 }, { V_METAL, 24, 15 }, { 50, 84, 43, 3 }, { 3, 12 },
      { 90, 27, 37, 38, 100, 45, 127, 39 }, { 0x00, 0x00, 0x01, 0x00, 0x33, 0x04, 0x32, 0x01 },
      { 52, 3, 42, 70 }, { 0, 40, 66, 6, 16, 44, 56, 12 },
      { L(0x1111, 16, 7, 0, BD, 0), L(0x4444, 16, 5, 0, 0, 0),
        L(0xFFFF, 16, 3, 0, CH, 0), L(0x4444, 16, 5, 0, OH, 0), L(0x5555, 16, 3, 0, CY, 0),
        L(0x0001, 3, 4, 0, HT, 0), L(0x1010, 16, 5, 0, CP, 0), L(0x8080, 16, 3, 0, RS, 0), NONE,
        L(0x000B, 5, 5, 0, 4, 0), L(0x0001, 16, 2, 0, 0, 0), L(0x0001, 3, 3, 0, 1, 0), L(0xFFFF, 16, 1, 0, 0, 0), NONE } },
    /* PRECISE: a ping in a clean room. Every sound short and exact, one resonant note answering itself. */
    { "PRECISE", 135, 35, 0, 0xC0,
      { 50, 56, 62, 60, 20, 2 }, { 30, 26, 32, 34, 50, 0, 18, 1 }, { 82, 22, 40, 50, 76 }, { 62, 34, 90, 24, 2, 24 },
      { V_PING, 36, 5 }, { V_AIR, 24, 15 }, { 46, 90, 48, 3 }, { 2, 8 },
      { 110, 25, 51, 44, 127, 40, 127, 38 }, { 0x00, 0x00, 0x00, 0x00, 0x54, 0x05, 0x33, 0x01 },
      { 60, 3, 54, 76 }, { 0, 48, 70, 4, 20, 50, 58, 4 },
      { L(0x1111, 16, 7, 0, BD, 0), L(0xCCCC, 16, 4, 0, 0, 0),
        L(0xFFFF, 16, 2, 0, CH, 0), L(0x4444, 16, 4, 0, OH, 0), NONE,
        L(0x0001, 3, 4, 0, RS, 0), L(0x1010, 16, 4, 0, CP, 0), L(0x0010, 7, 3, 0, HT, 0), NONE,
        L(0x0009, 7, 5, 0, 1, 0), L(0x0001, 16, 2, 0, 0, 0), L(0x0001, 5, 3, 0, 0, 0), L(0x4444, 16, 1, 0, 0, 0), NONE } },
    /* SPIN: dizzy. A sour arpeggio that runs in sevens, fast hats, the floor tilting. */
    { "SPIN", 138, 32, 0, 0xC0,
      { 48, 58, 62, 54, 30, 1 }, { 30, 30, 34, 36, 54, 1, 34, 1 }, { 78, 24, 44, 54, 70 }, { 60, 40, 80, 30, 0, 18 },
      { V_ACID, 24, 3 }, { V_WASP, 12, 15 }, { 52, 76, 37, 3 }, { 5, 14 },
      { 101, 78, 46, 46, 92, 32, 127, 38 }, { 0x00, 0x00, 0x00, 0x00, 0x43, 0x05, 0x33, 0x01 },
      { 58, 3, 56, 74 }, { 4, 50, 58, 20, 20, 50, 58, 36 },
      { L(0x1111, 16, 7, 0, BD, 0), L(0xAAAA, 16, 4, 0, 0, 0),
        L(0xFFFF, 16, 3, 0, CH, 0), L(0x4444, 16, 5, 0, OH, 0), NONE,
        L(0x0001, 7, 4, 0, HT, 0), L(0x0002, 5, 4, 0, MT, 0), L(0x1010, 16, 4, 0, CP, 0), NONE,
        L(0x005B, 7, 5, 0, 3, 0), L(0x0001, 16, 3, 0, 10, 0), L(0x0001, 6, 3, 0, 10, 0), L(0xAAAA, 16, 1, 0, 0, 0), NONE } },
    /* ABYSS: under water. A soft kick, pads that open and close, drops falling a long way down. */
    { "ABYSS", 126, 38, 0, 0x80,
      { 34, 76, 54, 28, 10, 2 }, { 22, 18, 22, 60, 30, 0, 8, 1 }, { 62, 36, 62, 74, 56 }, { 46, 66, 66, 48, 1, 52 },
      { V_BLEEP, 31, 6 }, { V_AIR, 12, 15 }, { 96, 44, 36, 10 }, { 14, 34 },
      { 127, 32, 58, 46, 110, 32, 127, 38 }, { 0x00, 0x00, 0x03, 0x00, 0x57, 0x09, 0x66, 0x04 },
      { 92, 4, 60, 90 }, { 2, 54, 30, 30, 48, 84, 76, 10 },
      { L(0x1111, 16, 6, 0, BD, 0), L(0x4444, 16, 4, 0, 0, 0),
        L(0x4444, 16, 2, 0, CH, 0), L(0x4040, 16, 3, 0, OH, 0), NONE,
        L(0x0001, 12, 4, 0, LT, 0), L(0x0008, 6, 3, 5, MT, 0), L(0x0100, 16, 3, 0, RS, 1), NONE,
        L(0x0001, 5, 4, 0, 9, 0), L(0x0001, 16, 4, 0, 2, 0), L(0x0001, 7, 3, 0, 12, 0), L(0x0101, 16, 1, 0, 0, 0), NONE } },
    /* CONCRETE: big, dark and dubbed. A chord struck into a long echo, a heavy bass, a hall of stone. */
    { "CONCRETE", 132, 34, 0, 0xC0,
      { 40, 70, 56, 46, 36, 2 }, { 26, 22, 28, 50, 56, 1, 44, 1 }, { 66, 30, 56, 70, 58 }, { 46, 54, 70, 40, 0, 40 },
      { V_STAB, 12, 0x24 }, { V_HORN, 12, 15 }, { 70, 50, 36, 6 }, { 10, 26 },
      { 79, 39, 54, 35, 42, 31, 127, 38 }, { 0x00, 0x00, 0x02, 0x00, 0x75, 0x07, 0x44, 0x03 },
      { 80, 3, 62, 86 }, { 0, 56, 34, 22, 40, 76, 72, 40 },
      { L(0x1111, 16, 7, 0, BD, 0), L(0xEEEE, 16, 4, 0, 0, 0),
        L(0xAAAA, 16, 2, 0, CH, 0), L(0x4444, 16, 5, 0, OH, 0), L(0x0001, 16, 3, 0, CY, 2),
        L(0x1010, 16, 5, 0, CP, 0), L(0x0001, 6, 3, 0, HT, 0), L(0x0080, 16, 4, 0, LT, 1), NONE,
        L(0x0081, 16, 5, 0, 2, 0), L(0x0001, 16, 4, 0, 0, 0), L(0x0001, 5, 3, 4, 8, 0), L(0xAAAA, 16, 1, 0, 0, 0), L(0x8888, 16, 3, 0, LT, 0) } },
    /* ORGANIC: wood, skin and breath. Clave, maracas and congas in odd groups, nothing square. */
    { "ORGANIC", 136, 40, 10, 0x80,
      { 44, 64, 60, 44, 16, 2 }, { 30, 20, 28, 44, 44, 0, 16, 1 }, { 68, 32, 50, 60, 62 }, { 60, 52, 84, 32, 7, 30 },
      { V_TOK, 12, 3 }, { V_AIR, 12, 15 }, { 76, 60, 31, 6 }, { 9, 22 },
      { 127, 29, 58, 40, 115, 39, 127, 38 }, { 0x00, 0x00, 0x01, 0x00, 0x33, 0x06, 0x44, 0x02 },
      { 68, 3, 48, 74 }, { 2, 46, 44, 18, 30, 62, 62, 14 },
      { L(0x1111, 16, 6, 0, BD, 0), L(0x4848, 16, 4, 0, 0, 0),
        L(0xFFFF, 16, 2, 5, CH, 0), L(0x4444, 16, 3, 0, OH, 0), NONE,
        L(0x0005, 5, 5, 0, LT, 0), L(0x0012, 7, 4, 0, MT, 0), L(0x0249, 16, 4, 0, RS, 0), L(0x0002, 3, 3, 0, CP, 0),
        L(0x0029, 9, 5, 0, 14, 0), L(0x0001, 16, 3, 0, 0, 0), L(0x0015, 7, 4, 0, 2, 0), L(0xFFFF, 16, 1, 6, 0, 0), NONE } },
    /* BLEEP: machines talking. High tones in short bursts, a dry kit, the grid showing through. */
    { "BLEEP", 135, 36, 0, 0xC0,
      { 52, 54, 64, 60, 22, 1 }, { 34, 24, 30, 32, 50, 1, 20, 1 }, { 84, 20, 38, 46, 78 }, { 66, 32, 90, 22, 2, 12 },
      { V_BLEEP, 36, 2 }, { V_METAL, 24, 15 }, { 40, 96, 48, 2 }, { 1, 8 },
      { 90, 38, 51, 44, 113, 45, 127, 38 }, { 0x00, 0x00, 0x00, 0x00, 0x32, 0x03, 0x22, 0x01 },
      { 48, 3, 46, 68 }, { 3, 40, 72, 2, 12, 40, 50, 6 },
      { L(0x1111, 16, 7, 0, BD, 0), L(0x4444, 16, 5, 0, 0, 0),
        L(0xFFFF, 16, 2, 0, CH, 0), L(0x4444, 16, 4, 0, OH, 0), NONE,
        L(0x0001, 5, 4, 0, RS, 0), L(0x1010, 16, 4, 0, CP, 0), L(0x0003, 12, 3, 0, HT, 0), NONE,
        L(0x0A2B, 16, 5, 0, 13, 0), L(0x0001, 16, 2, 0, 0, 0), L(0x0003, 7, 3, 0, 1, 0), L(0x4444, 16, 1, 0, 0, 0), NONE } },
};

/* Sixteen FM voices made for this: three carrier and modulator pairs side by side.
 * attack, decay, sustain and release shape the loudness; the modulators have their own
 * decay and sustain, which is the brightness dying away. */
struct tk_pair { uint8_t level, coarse, mod, ratio, fine, detune; };
struct tk_voice {
    uint8_t attack, decay, sustain, release, mdecay, msustain, feedback, lfo;   /* lfo: speed in the high half, pitch depth in the low */
    struct tk_pair pair[3];
    uint8_t algorithm, touch, bright, sway;      /* DX7 algorithm; velocity to loudness and to brightness; pitch sensitivity to the LFO */
};
_Static_assert(sizeof(struct tk_voice) == 30, "the voices take the place, byte for byte, of the demo songs' voices in RAM");
/* The engine reads voices from RAM while it writes flash. These two tables are exactly as
 * large as the demo songs' two, and the two short ones stand in for two of theirs, so the
 * closed engine behind them stays where it is in the firmware confirmed on a real FM-1
 * (file RAMLAYOUT). */
static FM1_DSP_DATA const char fm_names[FM1_FM_FACTORY_PROGRAMS][11] = {
    "TOK       ", "BLEEP     ", "BELL      ", "STAB      ", "DRONE     ", "HOLLOW    ", "METAL     ", "ACID      ",
    "SUB       ", "GLASS     ", "HORN      ", "NOISE     ", "PING      ", "ORGAN     ", "WASP      ", "AIR       "
};
static FM1_DSP_DATA const uint8_t stand_in_a[6] __attribute__((used)) = { 0 }, stand_in_b[6] __attribute__((used)) = { 0 };
#define VOICE 4, 1, 3, 3
static FM1_DSP_DATA const struct tk_voice voices[FM_VOICES] = {
    /* TOK    */ { 99, 61, 0, 61, 70, 0, 3, 0x00, { { 99, 1, 86, 1, 41, 7 }, { 99, 2, 74, 3, 0, 7 }, { 94, 1, 0, 1, 0, 7 } }, VOICE },
    /* BLEEP  */ { 99, 56, 0, 56, 60, 30, 0, 0x00, { { 99, 1, 68, 2, 0, 7 }, { 99, 2, 50, 1, 0, 8 }, { 90, 1, 0, 1, 0, 6 } }, VOICE },
    /* BELL   */ { 99, 44, 0, 44, 50, 20, 0, 0x00, { { 99, 1, 80, 3, 51, 7 }, { 92, 2, 64, 7, 9, 6 }, { 80, 3, 48, 11, 0, 8 } }, VOICE },
    /* STAB   */ { 99, 52, 0, 53, 54, 50, 6, 0x00, { { 99, 1, 90, 1, 0, 5 }, { 96, 1, 86, 1, 0, 9 }, { 90, 2, 80, 1, 0, 7 } }, VOICE },
    /* DRONE  */ { 46, 30, 96, 40, 30, 80, 0, 0x00, { { 99, 1, 58, 1, 0, 5 }, { 97, 1, 50, 2, 0, 9 }, { 90, 0, 36, 1, 0, 7 } }, VOICE },
    /* HOLLOW */ { 52, 34, 92, 44, 36, 70, 0, 0x00, { { 99, 1, 66, 2, 0, 6 }, { 96, 1, 58, 2, 0, 8 }, { 88, 1, 40, 3, 0, 7 } }, VOICE },
    /* METAL  */ { 60, 40, 96, 46, 40, 60, 2, 0x21, { { 99, 2, 56, 7, 11, 7 }, { 94, 3, 50, 5, 41, 6 }, { 86, 1, 44, 9, 23, 8 } }, VOICE },
    /* ACID   */ { 99, 54, 0, 54, 56, 50, 7, 0x00, { { 99, 1, 92, 1, 0, 7 }, { 90, 1, 82, 1, 0, 9 }, { 96, 1, 90, 1, 0, 7 } }, VOICE },
    /* SUB    */ { 99, 55, 0, 55, 64, 0, 0, 0x00, { { 99, 1, 40, 1, 0, 7 }, { 99, 1, 0, 1, 0, 7 }, { 0, 1, 0, 1, 0, 7 } }, VOICE },
    /* GLASS  */ { 99, 55, 0, 55, 62, 20, 0, 0x00, { { 99, 1, 72, 5, 0, 7 }, { 92, 2, 58, 3, 0, 8 }, { 80, 3, 36, 1, 0, 7 } }, VOICE },
    /* HORN   */ { 40, 28, 96, 38, 26, 86, 4, 0x00, { { 99, 1, 70, 1, 0, 4 }, { 97, 1, 66, 1, 0, 10 }, { 88, 0, 50, 1, 0, 7 } }, VOICE },
    /* NOISE  */ { 99, 61, 0, 61, 60, 70, 7, 0x00, { { 0, 1, 0, 1, 0, 7 }, { 0, 1, 0, 1, 0, 7 }, { 99, 3, 99, 13, 37, 7 } }, VOICE },
    /* PING   */ { 99, 43, 0, 43, 58, 0, 0, 0x00, { { 99, 1, 56, 1, 0, 7 }, { 90, 2, 30, 1, 0, 9 }, { 80, 1, 0, 1, 0, 5 } }, VOICE },
    /* ORGAN  */ { 99, 53, 0, 53, 80, 0, 0, 0x00, { { 99, 1, 50, 4, 0, 7 }, { 92, 2, 0, 1, 0, 7 }, { 80, 3, 0, 1, 0, 7 } }, VOICE },
    /* WASP   */ { 70, 36, 90, 50, 40, 84, 7, 0x16, { { 99, 1, 80, 1, 0, 6 }, { 90, 1, 60, 1, 0, 9 }, { 94, 1, 76, 2, 0, 8 } }, VOICE },
    /* AIR    */ { 38, 26, 94, 36, 24, 76, 0, 0x11, { { 99, 1, 40, 1, 0, 5 }, { 95, 1, 34, 3, 0, 9 }, { 88, 2, 30, 1, 0, 7 } }, VOICE },
};
#undef VOICE
static void tk_voice(uint8_t p[156], unsigned tone)
{
    const struct tk_voice *sound = &voices[tone];
    memset(p, 0, 156);
    memcpy(p + 145, fm_names[tone], 10);
    for (unsigned op = 0; op < 6; ++op) {
        uint8_t *v = p + 21 * op;
        const struct tk_pair *pair = &sound->pair[op / 2];
        unsigned carrier = op & 1U;
        v[0] = carrier ? sound->attack : 99;
        v[1] = v[2] = carrier ? sound->decay : sound->mdecay;
        v[3] = sound->release;
        v[4] = 99; v[5] = v[6] = carrier ? sound->sustain : sound->msustain;
        v[8] = 50; v[10] = carrier ? 8 : 18; v[13] = 1;
        v[15] = carrier ? sound->touch : sound->bright;
        v[16] = carrier ? pair->level : pair->mod;
        v[18] = carrier ? pair->coarse : pair->ratio;
        v[19] = carrier ? 0 : pair->fine; v[20] = pair->detune;
    }
    for (unsigned i = 126; i < 130; ++i) p[i] = 99;
    for (unsigned i = 130; i < 134; ++i) p[i] = 50;
    p[134] = sound->algorithm; p[135] = sound->feedback;
    p[136] = 1; p[137] = (uint8_t)((sound->lfo >> 4) * 6U); p[139] = (uint8_t)((sound->lfo & 15U) * 6U);
    p[141] = 1; p[142] = 4; p[143] = sound->lfo ? sound->sway : 0;
    p[144] = 24; p[155] = 63;
}
/* An 808 kit for one of the three drum tracks: only that track's drums sound. */
static void tk_kit(struct groove_preset *p, const struct tk_scene *s, unsigned track)
{
    unsigned at = D8_NUM, sounds = s->perc[4];
    p->data[LT] = p->data[MT] = p->data[HT] = (uint8_t)(track == T_PERC && (sounds & 1U));
    p->data[RS] = (uint8_t)((sounds >> 1) & 1U); p->data[CP] = (uint8_t)((sounds >> 2) & 1U);
    for (unsigned variant = 0; variant < 2; ++variant)
        for (unsigned part = 0; part <= D8_NUM; ++part)
            for (int i = 0; i < drum808_nparams((int)part); ++i) {
                const fm1_param_t *d = drum808_param((int)part, i);
                char c = d->name[0], c2 = d->name[1];
                unsigned value = d->def, mine;
                if (part == D8_NUM) { p->data[at++] = (uint8_t)value; continue; }
                mine = track == T_KICK ? part == BD || part == LT : track == T_HATS ? part >= CY : part >= LT && part <= CB;
                if (c == 'S' && c2 == 'o') value = variant;                                 /* Sound */
                else if (c == 'L') {                                                         /* Level */
                    static const uint8_t levels[D8_NUM] = { 127, 0, 120, 110, 105, 110, 110, 90, 96, 118, 127 };
                    value = mine ? levels[part] : 0;
                } else if (c == 'P') {                                                       /* Pan */
                    static const uint8_t pans[D8_NUM] = { 64, 64, 54, 64, 74, 50, 68, 80, 48, 74, 58 };
                    value = pans[part];
                } else if (c == 'R') value = track == T_PERC ? s->perc[5] : part == OH || part == CY ? 12 : 0;    /* Rev */
                else if (c == 'D' && c2 == 'l') value = part == RS || part == HT ? 30 : 0;   /* Dly */
                else if (part == BD) {
                    static const char order[6] = { 'T', 'D', 'T', 'A', 'D', 'D' };       /* Tone Decay Tune Attack Drive Dist */
                    for (unsigned k = 0; k < 6; ++k)
                        if (c == order[k] && (k == 2 ? c2 == 'u' : k == 0 ? c2 == 'o' : k == 4 ? c2 == 'r' : k == 5 ? c2 == 'i' : 1)) value = s->kick[k];
                } else if (track == T_KICK && part == LT) {                                  /* the low drum under the kick */
                    if (c == 'T') value = 22; else if (c == 'D' && c2 == 'e') value = 78; else if (c == 'D' && c2 == 'r') value = 30;
                } else if (part == CH) { if (c == 'T') value = s->hats[0]; else if (c == 'D' && c2 == 'e') value = s->hats[1]; }
                else if (part == OH) { if (c == 'D' && c2 == 'e') value = s->hats[2]; else if (c == 'T') value = s->hats[0]; }
                else if (part == CY) { if (c == 'D' && c2 == 'e') value = s->hats[3]; else if (c == 'T') value = s->hats[4]; }
                else if (part >= LT && part <= HT) {
                    if (c == 'T') value = (unsigned)s->perc[0] + 14U * (part - LT) - 14U;
                    else if (c == 'D' && c2 == 'e') value = s->perc[1];
                } else if (part == RS) { if (c == 'T') value = s->perc[2]; else if (c == 'D' && c2 == 'e') value = s->perc[3]; }
                p->data[at++] = (uint8_t)(value > d->max ? d->max : value);
            }
}
static void tk_preset(struct groove_preset *p, const struct tk_scene *s, unsigned track)
{
    static const uint8_t type[GROOVE_TRACKS] = { GROOVE_808, GROOVE_303, GROOVE_808, GROOVE_808, GROOVE_DX7, GROOVE_DX7, GROOVE_PLUCK, GROOVE_PSG };
    p->type = type[track]; p->volume = s->level[track]; p->modified = 1;
    p->controls.envelope[2] = 100;
    if (track == T_LEAD || track == T_DRONE) {
        unsigned tone = track == T_LEAD ? s->lead[0] : s->drone[0];
        tk_voice(p->data, tone); p->program = (uint8_t)tone; p->modified = 0;
    } else if (track == T_BASS) {
        static const uint8_t order[8] = { BASS303_CUTOFF, BASS303_RESO, BASS303_ENVMOD, BASS303_DECAY, BASS303_ACCENT, BASS303_WAVE, BASS303_DRIVE, BASS303_DRVTYPE };
        p->data[BASS303_TUNE] = 64; p->data[BASS303_VOLUME] = 96; p->data[BASS303_SLIDE] = 14; p->data[BASS303_ACCDEC] = 8;
        for (unsigned i = 0; i < 8; ++i) p->data[order[i]] = s->bass[i];
        p->program = p->data[BASS303_WAVE]; p->controls.mono = 1;
    } else if (track == T_TICK) {
        p->data[0] = s->tick[0]; p->data[1] = s->tick[1]; p->data[2] = 24; p->data[3] = 30;
    } else if (track == T_AIR) {
        p->program = p->data[0] = 2;                                 /* noise */
        p->data[1] = s->air[0]; p->data[2] = 24; p->data[3] = s->air[1];
    } else tk_kit(p, s, track);
    p->data[209] = s->send[track];
}
/* One line into one track's cells. */
static void tk_line(struct groove_step *cells, unsigned steps, uint32_t line, const struct tk_scene *s, unsigned track)
{
    unsigned mask = line & 0xffffU, len = ((line >> 16) & 15U) + 1U, vel = (line >> 20) & 7U, prob = (line >> 23) & 7U,
             sel = (line >> 26) & 15U, bars = line >> 30, at = 0, last = (steps >> 4) - 1U;
    const int8_t *row = rows[sel];
    for (unsigned i = 0; i < steps; ++i) {
        unsigned bar = i >> 4, in = i & 15U, loud = track <= T_PERC ? 46U + 11U * vel : 68U + 8U * vel;
        struct groove_step *n = &cells[i];
        if (!((mask >> (i % len)) & 1U)) continue;           /* len is 1 to 16 */
        if ((bars == 1 && !(bar & 1U)) || (bars == 2 && bar != last) || (bars == 3 && bar == last)) continue;
        if (track == T_KICK || track == T_HATS || track == T_PERC) {
            if (track != T_KICK) loud += (in & 3U) == 2U ? 8U : (in & 1U) ? 0U : 4U;
            if (n->drums && n->velocity > loud) loud = n->velocity;      /* the louder voice of a shared step wins */
            n->drums |= (uint16_t)(1U << sel);
            n->velocity = (uint8_t)loud;
            if (prob) n->note = (uint8_t)(prob << 4);
        } else {
            unsigned up = 36, gate = 4, tie = 0, chord = 0;
            if (track == T_AIR) loud = 127;
            if (track == T_BASS) { up = 0; gate = 5; loud += (in & 3U) == 2U ? 14U : 0U; }
            else if (track == T_LEAD) { up = s->lead[1]; gate = s->lead[2] & 15U; chord = s->lead[2] >> 4; loud += in == 0 ? 8U : 0U; }
            else if (track == T_DRONE) { up = s->drone[1]; gate = s->drone[2]; tie = 1; }
            else if (track == T_TICK) { up = s->tick[2]; gate = s->tick[3]; }
            n->note = (uint8_t)((int)s->root + (int)up + row[at]);
            n->velocity = (uint8_t)loud;
            n->drums = (uint16_t)(chord | (gate << 5) | (prob << 9) | (tie << 12));
            at = at == 7U || row[at + 1U] == -128 ? 0U : at + 1U;
        }
    }
}
const char *groove_factory_name(unsigned index)
{
    return index < GROOVE_FACTORY_PROJECTS ? scenes[index].name : NULL;
}
/* What the desk's own echo and spring are set to in a room (see dubify/techno.inc). */
const uint8_t *groove_factory_desk(unsigned index)
{
    return scenes[index < GROOVE_FACTORY_PROJECTS ? index : 0].desk;
}
int groove_factory_build(unsigned index, struct groove_project *p)
{
    static const uint8_t first[GROOVE_TRACKS + 1] = { LN_KICK, LN_BASS, LN_CH, LN_P1, LN_LEAD, LN_DRONE, LN_TICK, LN_AIR, LN_LOW };
    if (!p || index >= GROOVE_FACTORY_PROJECTS) return GROOVE_PROJECT_INVALID;
    const struct tk_scene *s = &scenes[index];
    memset(p, 0, sizeof *p);
    memset(p->name, ' ', sizeof p->name); memcpy(p->name, s->name, strlen(s->name));
    p->tempo = s->bpm; p->mute = s->mute;
    p->effects[0] = s->fx[0];
    p->effects[1] = (uint8_t)(132U + s->fx[1]);              /* 2, 3, 4 sixteenths: an eighth, a dotted eighth, a quarter */
    p->effects[2] = s->fx[2]; p->effects[3] = s->fx[3];
    groove_sequence_defaults(&p->sequence); p->sequence.swing = s->swing;
    groove_project_arp_defaults(p);
    for (unsigned t = 0; t < GROOVE_TRACKS; ++t) {
        unsigned fits = 1, turning = 0, steps;
        tk_preset(&p->preset[t], s, t);
        /* three bars if every cycle of the track fits into them and one of them is not a power of two */
        for (unsigned pass = 0; pass < 2; ++pass) {
            steps = fits && turning ? 48 : 64;
            for (unsigned k = first[t]; k < (t == T_KICK ? (unsigned)LINES : first[t + 1]); k += t == T_KICK && k == LN_KICK ? LN_LOW - LN_KICK : 1U) {
                unsigned len = ((s->line[k] >> 16) & 15U) + 1U;
                if (!(s->line[k] & 0xffffU)) continue;
                if (pass) tk_line(p->step[t], steps, s->line[k], s, t);
                else {
                    if (48U % len) fits = 0;                 /* len is 1 to 16 */
                    if (len & (len - 1U)) turning = 1;
                }
            }
        }
        p->preset[t].sequence_pages = (uint8_t)(steps == 48 ? 3 : 0);
    }
    return groove_project_valid(p) ? 0 : GROOVE_PROJECT_INVALID;
}
