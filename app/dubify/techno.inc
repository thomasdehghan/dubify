/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* The techno machine: what the panel does besides being the desk (included by dubify.c
 * when DUBIFY_TECHNO is set).
 *
 * The FM-1's own engine plays one of sixteen rooms (app/dubify/techno_presets.inc): eight
 * tracks, each a part of the groove. Everything it plays runs through the desk, so the
 * kills, the echo, the spring, the sweep filter and CLEAN work on it as they do on music
 * from a phone. All of this is the control task: it talks to the engine the way the
 * official pages do (its own edit calls), and the sound core in RAM is not touched.
 *
 *   white keys 9..16   the eight tracks: KICK BASS HATS PERC LEAD DRONE TICK AIR.
 *                      Tapped, a track goes out or comes in and stays; held longer, it
 *                      comes back with the key. A lit key is a track that plays.
 *   black keys right   BREAK (kick and bass out while held), SHIFT (the lead one step
 *                      later), MUTATE (one note of the lead changed), RESET (the lead as
 *                      the room wrote it), RISE and BOOM (from the desk's machines).
 *   ALGORITHM          the room.   PRESETS  the tempo.   OCT-/OCT+  the lead an octave down or up.
 *   SEQ                AUTO: the machine arranges by itself, a change every eight bars.
 *   knobs              PERFORM: lead tone, bass tone, echo send, spring send.
 *                      MOVE: drift (tone moving by itself), density, swing, hats level.
 *                      MIX: kick, bass and lead level, drive.
 *
 * It calls nothing of the engine that the desk's firmware does not already carry in RAM,
 * so the engine stays where it is in the firmware confirmed on a real FM-1 (RAMLAYOUT). */
#include "../instrument.h"
const uint8_t *groove_factory_desk(unsigned index);
static void choose_studio(unsigned i);

enum { T_KICK, T_BASS, T_HATS, T_PERC, T_LEAD, T_DRONE, T_TICK, T_AIR, TRACKS };
enum { K_BREAK, K_SHIFT, K_MUTATE, K_RESET, K_RISE, K_BOOM };
static const char track_word[TRACKS][6] = { "KICK", "BASS", "HATS", "PERC", "LEAD", "DRONE", "TICK", "AIR" };
/* AUTO: which tracks play in each stage of eight bars (bit 0 the kick .. bit 7 the air).
 * In with the drone, built up part by part, two breaks without the kick, out as it came. */
static const uint8_t stages[16] = { 0x21, 0x25, 0x27, 0x0f, 0x1f, 0x5f, 0xdf, 0xf0, 0xff, 0x3f, 0x67, 0x9b, 0x64, 0xff, 0x0f, 0x25 };

static char track_say[10];
static uint32_t load_at, drift_at, rng;
static uint16_t bar_count, track_since[TRACKS];
static uint8_t room, room_want, room_pending, room_loaded, was_playing, muted, track_down, track_was, auto_on, stage, last_bar, break_on, density;
static int8_t lead_oct, tone_now, bass_now, level_now[4];

static unsigned rnd(void) { rng = rng * 1664525U + 1013904223U; return rng >> 16; }
static void mutes_read(void)
{
    struct groove_view v;
    muted = 0;
    for (unsigned t = 0; t < TRACKS; ++t) { groove_get_view(t, 0, &v); muted |= (uint8_t)((v.muted != 0) << t); }
}
static void track_set(unsigned t, unsigned plays)
{
    if ((((unsigned)muted >> t) & 1U) != plays) return;
    groove_mix_toggle(t, 0);
    muted ^= (uint8_t)(1U << t);
}
static void tracks_set(unsigned mask) { for (unsigned t = 0; t < TRACKS; ++t) track_set(t, (mask >> t) & 1U); }
/* The tone knobs move what the room set, so each remembers how far it has moved it. */
static void lead_tone(int target)
{
    static const uint8_t mod[3] = { 16, 58, 100 };              /* the output levels of the three modulators */
    int d = target - tone_now;
    if (!d) return;
    for (unsigned i = 0; i < 3; ++i) groove_fm_edit(T_LEAD, mod[i], d);
    tone_now = (int8_t)target;
}
static void bass_tone(int target)
{
    if (target != bass_now) { groove_control_edit(T_BASS, 0, 0, target - bass_now); bass_now = (int8_t)target; }
}
static void track_level(unsigned which, int target)
{
    static const uint8_t track[4] = { T_KICK, T_BASS, T_LEAD, T_HATS };
    if (target != level_now[which]) { groove_control_edit(track[which], 0, target - level_now[which], 0); level_now[which] = (int8_t)target; }
}
/* DENSITY: hats, percussion and tick thinned out by chance, eighth by eighth. The room's own
 * pattern is taken afresh each time, so nothing is lost by turning it down and up again. */
static void set_density(unsigned level)
{
    static const uint8_t thin[3] = { T_HATS, T_PERC, T_TICK };
    struct groove_project *p = groove_project_scratch();
    density = (uint8_t)level;
    if (!p || groove_factory_build(room, p)) return;
    for (unsigned k = 0; k < 3; ++k) {
        struct groove_step *c = p->step[thin[k]];
        for (unsigned i = 0; i < GROOVE_STEPS; ++i) {
            if (!c[i].velocity || level >= 8) continue;
            if (thin[k] == T_TICK) {
                unsigned own = (c[i].drums >> 9) & 7U;
                c[i].drums = (uint16_t)((c[i].drums & ~(7U << 9)) | ((own && own < level ? own : level) << 9));
            } else {
                unsigned own = c[i].note >> 4;
                c[i].note = (uint8_t)((own && own < level ? own : level) << 4);
            }
        }
        groove_sequence_replace(thin[k], 0, c, GROOVE_STEPS);
    }
}
/* what the black keys do to the lead: 0 one step later, 1 one note changed, 2 as written, 3 and 4 an octave down and up */
static void lead_edit(unsigned what)
{
    unsigned len = groove_sequence_length(T_LEAD);
    struct groove_project *p = groove_project_scratch();          /* the engine's own work space, free between its calls */
    struct groove_step *cells;
    if (!p) return;
    cells = p->step[T_LEAD];
    if (len < 16 || len > GROOVE_STEPS) len = GROOVE_STEPS;
    if (what == 2) {
        if (groove_factory_build(room, p)) return;
        groove_sequence_replace(T_LEAD, 0, p->step[T_LEAD], GROOVE_STEPS);
        lead_oct = 0;
        return;
    }
    groove_sequence_read(T_LEAD, 0, cells, GROOVE_STEPS);
    if (what == 0) {
        struct groove_step end = cells[len - 1];
        for (unsigned i = len - 1; i > 0; --i) cells[i] = cells[i - 1];
        cells[0] = end;
    } else if (what == 1) {
        static const int8_t move[8] = { 12, -12, 7, -5, 3, -2, 5, -7 };
        for (unsigned tries = 0; tries < 16; ++tries) {
            unsigned i = rnd() % len;                              /* len is 16 to 64 */
            if (!cells[i].velocity) continue;
            if (rnd() & 1U) {
                int note = (int)cells[i].note + move[rnd() & 7U];
                if (note >= 24 && note <= 100) cells[i].note = (uint8_t)note;
            } else {
                unsigned to = (i + 1U + (rnd() & 1U) * (len - 2U)) % len;      /* one step later or earlier; len is 16 to 64 */
                if (!cells[to].velocity) { cells[to] = cells[i]; memset(&cells[i], 0, sizeof cells[i]); }
            }
            break;
        }
    } else {
        int up = what == 4 ? 12 : -12;
        if ((up > 0 && lead_oct >= 1) || (up < 0 && lead_oct <= -1)) return;
        for (unsigned i = 0; i < GROOVE_STEPS; ++i) {
            int note = (int)cells[i].note + up;
            if (cells[i].velocity && note >= 12 && note <= 115) cells[i].note = (uint8_t)note;
        }
        lead_oct = (int8_t)(lead_oct + (up > 0 ? 1 : -1));
    }
    groove_sequence_replace(T_LEAD, 0, cells, GROOVE_STEPS);
}
/* A room: the engine gets its project, the desk its echo and spring. */
static void load_room(unsigned i, uint32_t now)
{
    static const uint8_t set[7] = { V_FEEDBACK, V_TONE, V_WOW, V_E2R, V_RDECAY, V_RLEVEL, V_GRIT };
    static const uint8_t middle[6] = { V_LTONE, V_BTONE, V_LHATS, V_LKICK, V_LBASS, V_LLEAD };
    const uint8_t *desk = groove_factory_desk(i);
    room = (uint8_t)i; ui.skin = (uint8_t)i;
    if (groove_factory_load(i)) return;
    if (was_playing) { const uint8_t go = 0xfb; (void)groove_midi_local(&go, 1); }     /* a new project stops the sequencer: on again */
    room_loaded = 1; room_want = (uint8_t)i;
    for (unsigned k = 0; k < sizeof set; ++k) { val[set[k]] = (float)desk[k + 1U] * 0.01f; apply(set[k]); }
    division = desk[0]; synced = 1;
    for (unsigned k = 0; k < sizeof middle; ++k) val[middle[k]] = 0.5f;
    tone_now = bass_now = lead_oct = 0;
    level_now[0] = level_now[1] = level_now[2] = level_now[3] = 0;
    val[V_DENSITY] = 1.0f; density = 8;
    val[V_SWING] = (float)groove_sequence_setting(0) * 0.02f;
    mutes_read();
    if (auto_on) tracks_set(stages[stage]);
    ui.machine = groove_factory_name(i);
    rng ^= now * 2654435761U;
}
/* Every pass: the bars go by; AUTO arranges; DRIFT moves the tones. */
static void techno_run(unsigned playing, uint32_t now)
{
    struct groove_view v;
    groove_get_view(T_KICK, 0, &v);
    unsigned bar = v.play_step >> 4;
    was_playing = (uint8_t)(playing != 0);
    if (!playing) { bar_count = 0; last_bar = (uint8_t)bar; return; }
    if (bar != last_bar) {
        last_bar = (uint8_t)bar; ++bar_count;
        if (room_pending) {                                         /* a room asked for while playing comes in on the bar line */
            room_pending = 0;
            choose_studio(room_want);
            last_bar = 0;
            return;
        }
        if (auto_on && !(bar_count & 7U)) {
            stage = (uint8_t)(stage >= 15 ? 2 : stage + 1);       /* round again from the first full groove */
            tracks_set(stages[stage]);
            if (stage > 4 && (rnd() & 3U) == 0) lead_edit(rnd() & 1U);     /* now and then the lead moves on */
        }
    }
    if (val[V_DRIFT] > 0.0f && now - drift_at >= 240U) {
        /* two slow triangles, sixteen and twelve bars long, so they never line up for long */
        unsigned at = (unsigned)bar_count * 16U + (v.play_step & 15U), a = at % 256U, b = at % 192U;
        float lead = (float)(a < 128U ? a : 256U - a) * (1.0f / 64.0f) - 1.0f;
        float bass = (float)(b < 96U ? b : 192U - b) * (1.0f / 48.0f) - 1.0f;
        drift_at = now;
        lead_tone((int)((val[V_LTONE] - 0.5f) * 40.0f + lead * val[V_DRIFT] * 12.0f));
        bass_tone((int)((val[V_BTONE] - 0.5f) * 70.0f + bass * val[V_DRIFT] * 16.0f));
    }
}
/* the tracks along the top of the screen: a block is a track that plays, a frame one that is out */
static void tracks_draw(gfx_t *g)
{
    if (g->y0 >= 16) return;
    for (unsigned t = 0; t < TRACKS; ++t) {
        int x = 67 + 16 * (int)t;
        unsigned out = ((unsigned)muted >> t) & 1U;
        gfx_rect(g, x, 3, 14, 9, RGB(14, 11, 11));
        gfx_rect(g, x + 1, 4, 12, 7, out ? RGB(52, 46, 42) : t == T_KICK ? RGB(232, 60, 40) : RGB(246, 232, 196));
        if (out) gfx_rect(g, x + 3, 6, 8, 3, RGB(14, 11, 11));
    }
}
static void techno_keys(uint32_t key_on, uint32_t key_off, uint32_t now)
{
    dub_t *d = &dubify_dub;
    for (unsigned t = 0; t < TRACKS; ++t) {
        uint32_t bit = 1U << white[8 + t];
        if (key_on & bit) {
            unsigned plays = !(((unsigned)muted >> t) & 1U);
            track_down |= (uint8_t)(1U << t); track_since[t] = (uint16_t)now;
            track_was = (uint8_t)((track_was & ~(1U << t)) | (plays << t));
            track_set(t, !plays);
            if (plays) { memcpy(track_say, "NO ", 3); memcpy(track_say + 3, track_word[t], 6); track_say[9] = 0; }
            else { memcpy(track_say, track_word[t], 6); track_say[6] = 0; }
            say(track_say, plays ? UI_WORD_KILL : UI_WORD_HIT, now);
        }
        if ((key_off & bit) && (track_down & (1U << t))) {
            track_down &= (uint8_t)~(1U << t);
            if ((uint16_t)((uint16_t)now - track_since[t]) >= TAP_MS) track_set(t, ((unsigned)track_was >> t) & 1U);   /* held: back as it was */
        }
    }
    for (unsigned i = 0; i < 6; ++i) {
        uint32_t bit = 1U << black[5 + i];
        if (key_on & bit) {
            if (i == K_BREAK) {
                break_on = (uint8_t)(~muted & 3U);                 /* what it takes out, to bring exactly that back */
                track_set(T_KICK, 0); track_set(T_BASS, 0);
                say("BREAK!", UI_WORD_KILL, now);
            } else if (i == K_SHIFT) { lead_edit(0); say("SHIFT!", UI_WORD_ECHO, now); }
            else if (i == K_MUTATE) { lead_edit(1); say("MUTATE!", UI_WORD_ECHO, now); }
            else if (i == K_RESET) { lead_edit(2); say("RESET!", UI_WORD_ECHO, now); }
            else if (i == K_RISE) { dub_fx(d, DUB_M_BANK, 10, 1); say("RISE!", UI_WORD_BOIL, now); }
            else { dub_fx(d, DUB_M_MOTOR, 1, 1); say("BOOM!", UI_WORD_HIT, now); }
        }
        if (key_off & bit) {
            if (i == K_BREAK) {
                if (break_on & 1U) track_set(T_KICK, 1);
                if (break_on & 2U) track_set(T_BASS, 1);
                break_on = 0;
                say("DROP!", UI_WORD_HIT, now);
            } else if (i == K_RISE) dub_fx(d, DUB_M_BANK, 10, 0);
            else if (i == K_BOOM) dub_fx(d, DUB_M_MOTOR, 1, 0);
        }
    }
}
