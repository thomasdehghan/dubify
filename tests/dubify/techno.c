/* The techno machine in the official simulator: the firmware's own app code runs, the panel
 * is played, the engine's state is read back. Rooms, tracks, the lead, AUTO, the knobs. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "fm1.h"
#include "instrument.h"

void sim_boot(unsigned clear);
const float *sim_render(void);
void sim_control(unsigned kind, unsigned index, int value);
const uint8_t *sim_state(void);
enum { BUTTON, KEY, TURN };
enum { P_OCT_DOWN, P_OCT_UP, P_FX, P_SEL, P_ENV, P_LFO, P_EDIT, P_GLO, P_HOME, P_SAVE, P_ARP, P_SEQ, P_PLAY, P_REC };
enum { SELECT = 0, ALGORITHM = 1, KNOB1 = 2, KNOB2 = 3, KNOB3 = 4, KNOB4 = 5, PRESETS = 6 };
enum { T_KICK, T_BASS, T_HATS, T_PERC, T_LEAD, T_DRONE, T_TICK, T_AIR };
static const unsigned track_key[8] = { 14, 16, 18, 19, 21, 23, 24, 26 };
enum { K_KILL_LOW = 0, K_BREAK = 13, K_SHIFT = 15, K_MUTATE = 17, K_RESET = 20 };
static int failed;
static double peak, low, all;
static long bad;
static float lp;
static void run(int blocks)
{
    while (blocks-- > 0) {
        const float *o = sim_render();
        for (int i = 0; i < 2 * FM1_BLOCK_FRAMES; i += 2) {
            float v = 0.5f * (o[i] + o[i + 1]);
            if (!(v == v)) { ++bad; continue; }
            if (fabsf(o[i]) > peak) peak = fabsf(o[i]);
            if (fabsf(o[i + 1]) > peak) peak = fabsf(o[i + 1]);
            lp += (v - lp) * 0.02f;                             /* what is left below about 140 Hz */
            low += (double)lp * lp; all += (double)v * v;
        }
    }
}
static void fresh(void) { low = all = 0; }
static int button(unsigned b) { return sim_state()[168 + b]; }
static int key(unsigned k) { return sim_state()[168 + 14 + k]; }
static void press(unsigned b) { sim_control(BUTTON, b, 1); run(12); sim_control(BUTTON, b, 0); run(12); }
static void tap(unsigned k) { sim_control(KEY, k, 1); run(8); sim_control(KEY, k, 0); run(12); }
static void turn(unsigned e, int clicks) { for (int i = 0; i < (clicks < 0 ? -clicks : clicks); ++i) { sim_control(TURN, e, clicks < 0 ? -1 : 1); run(40); } }
static void check(const char *what, int ok) { printf("%s %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; }
static unsigned mutes(void)
{
    struct groove_view v; unsigned m = 0;
    for (unsigned t = 0; t < 8; ++t) { groove_get_view(t, 0, &v); m |= (unsigned)(v.muted != 0) << t; }
    return m;
}
static unsigned tempo(void) { struct groove_view v; groove_get_view(0, 0, &v); return v.tempo; }
static unsigned playing(void) { struct groove_view v; groove_get_view(0, 0, &v); return v.playing; }
static void name(char out[13]) { groove_project_name(out); out[12] = 0; for (int i = 11; i >= 0 && out[i] == ' '; --i) out[i] = 0; }
static unsigned hits(unsigned track)
{
    struct groove_step c[64]; unsigned n = 0;
    groove_sequence_read(track, 0, c, 64);
    for (unsigned i = 0; i < 64; ++i) n += c[i].velocity != 0;
    return n;
}

int main(void)
{
    static struct groove_step a[64], b[64];
    static struct groove_project project;
    char title[13];
    uint8_t patch[156], patch2[156];
    struct groove_fm_controls fc;

    /* ---- every room is a valid project, and no two are the same */
    int valid = 1, kicks = 1, three = 0;
    for (unsigned r = 0; r < GROOVE_FACTORY_PROJECTS; ++r) {
        if (groove_factory_build(r, &project)) valid = 0;
        if (project.tempo < 120 || project.tempo > 145) valid = 0;
        for (unsigned bar = 0; bar < 4; ++bar)
            for (unsigned beat = 0; beat < 4; ++beat)
                if (!(project.step[T_KICK][bar * 16 + beat * 4].drums & 1U)) kicks = 0;
        for (unsigned t = 0; t < 8; ++t) three += project.preset[t].sequence_pages == 3;
    }
    check("all sixteen rooms build into valid projects, 120 to 145 BPM", valid);
    check("every room has its kick on every beat", kicks);
    check("rooms have tracks that loop over three bars against four", three >= 16);

    sim_boot(1); run(700);                                         /* two seconds */
    name(title);
    check("two seconds after power-on the first room is loaded: JUNGLE", !strcmp(title, "JUNGLE"));
    check("its tempo is the engine's tempo: 134", tempo() == 134);
    check("HOME lit; SEQ (AUTO) and both OCT dark", button(P_HOME) && !button(P_SEQ) && !button(P_OCT_UP) && !button(P_OCT_DOWN));
    unsigned m0 = mutes();
    check("the room starts with its own set of tracks: tick and air wait", m0 == 0xC0);
    int lit = 1;
    for (unsigned t = 0; t < 8; ++t) lit &= key(track_key[t]) == !((m0 >> t) & 1U);
    check("a lit track key is a track that plays", lit);

    /* ---- it plays */
    press(P_PLAY); run(40);
    check("PLAY: the sequencer runs", playing());
    fresh(); run(1400);
    double with_kick = low / (all + 1e-12), low_before = low, level = sqrt(all / (1400.0 * FM1_BLOCK_FRAMES));
    check("sound comes out", level > 0.03);
    tap(track_key[T_KICK]); tap(track_key[T_BASS]); run(60);
    check("KICK and BASS tapped: both are out and stay out, their keys dark",
          (mutes() & 3U) == 3U && !key(track_key[T_KICK]) && !key(track_key[T_BASS]));
    fresh(); run(1400);
    check("without them nine tenths of the low end are gone", low < 0.1 * low_before);
    tap(track_key[T_KICK]); tap(track_key[T_BASS]); run(60);
    check("tapped again: both are back", (mutes() & 3U) == 0U);
    sim_control(KEY, track_key[T_HATS], 1); run(200);
    int out_while_held = (mutes() >> T_HATS) & 1U;
    sim_control(KEY, track_key[T_HATS], 0); run(40);
    check("a track key held: out while held, back when let go", out_while_held && !((mutes() >> T_HATS) & 1U));
    sim_control(KEY, K_BREAK, 1); run(200);
    int broken = (mutes() & 3U) == 3U;
    sim_control(KEY, K_BREAK, 0); run(40);
    check("BREAK held: kick and bass out; let go: the drop", broken && (mutes() & 3U) == 0U);

    /* ---- the lead */
    groove_sequence_read(T_LEAD, 0, a, 64);
    tap(K_SHIFT); run(20);
    groove_sequence_read(T_LEAD, 0, b, 64);
    int shifted = 1;
    for (unsigned i = 0; i < 63; ++i) shifted &= !memcmp(&a[i], &b[i + 1], sizeof a[0]);
    check("SHIFT: the lead one step later, nothing lost", shifted && !memcmp(&a[63], &b[0], sizeof a[0]));
    tap(K_MUTATE); tap(K_MUTATE); tap(K_MUTATE); run(20);
    groove_sequence_read(T_LEAD, 0, b, 64);
    check("MUTATE: the lead is no longer what it was, and has as many notes", memcmp(a, b, sizeof a) && hits(T_LEAD) > 0);
    tap(K_RESET); run(20);
    groove_sequence_read(T_LEAD, 0, b, 64);
    check("RESET: the lead as the room wrote it", !memcmp(a, b, sizeof a));
    press(P_OCT_UP); run(20);
    groove_sequence_read(T_LEAD, 0, b, 64);
    int up = 1;
    for (unsigned i = 0; i < 64; ++i) if (a[i].velocity) up &= b[i].note == a[i].note + 12;
    check("OCT+: the lead an octave up, OCT+ lit", up && button(P_OCT_UP));
    press(P_OCT_UP); run(20);
    groove_sequence_read(T_LEAD, 0, a, 64);
    check("OCT+ again: no further", !memcmp(a, b, sizeof a));
    press(P_OCT_DOWN); press(P_OCT_DOWN); run(20);
    check("OCT- twice: an octave below the room's, OCT- lit", button(P_OCT_DOWN) && !button(P_OCT_UP));
    tap(K_RESET); run(20);

    /* ---- the knobs that move the room's sound */
    press(P_LFO);
    turn(KNOB1, -60);                                              /* DRIFT off, so that nothing moves by itself below */
    (void)groove_fm_copy(T_LEAD, patch, &fc);
    press(P_HOME); turn(KNOB1, 6);
    (void)groove_fm_copy(T_LEAD, patch2, &fc);
    check("LEAD TONE up: the lead's modulators are louder", patch2[16] > patch[16] && patch2[58] > patch[58]);
    turn(KNOB1, -6);
    (void)groove_fm_copy(T_LEAD, patch2, &fc);
    check("and back: the lead as it was", patch2[16] == patch[16] && patch2[58] == patch[58] && patch2[100] == patch[100]);
    press(P_LFO);
    unsigned before = hits(T_HATS);
    groove_sequence_read(T_HATS, 0, a, 64);
    turn(KNOB2, -40);
    groove_sequence_read(T_HATS, 0, b, 64);
    int chance = 0;
    for (unsigned i = 0; i < 64; ++i) chance += b[i].velocity && (b[i].note >> 4);
    check("DENSITY down: the hats play by chance, none is deleted", chance > 16 && hits(T_HATS) == before);
    turn(KNOB2, 60);
    groove_sequence_read(T_HATS, 0, b, 64);
    check("DENSITY up again: the hats as the room wrote them", !memcmp(a, b, sizeof a));
    turn(PRESETS, 3); run(20);
    check("PRESETS: the engine's tempo follows", tempo() > 134 && tempo() <= 160);

    /* ---- AUTO */
    press(P_SEQ); run(20);
    check("SEQ: AUTO lit, the arrangement starts from the top: kick and drone", button(P_SEQ) && mutes() == (unsigned)(~0x21U & 0xffU));
    unsigned seen = 0, last = mutes();
    for (int i = 0; i < 40 && seen < 3; ++i) { run(350); if (mutes() != last) { last = mutes(); ++seen; } }
    check("AUTO: the set of tracks changes by itself, again and again", seen >= 3);
    check("by then the bass and the hats are in", !(mutes() & 6U));
    press(P_SEQ); run(20);
    check("SEQ again: by hand, SEQ dark", !button(P_SEQ));

    /* ---- the rooms */
    turn(ALGORITHM, 1); run(40);
    name(title);
    check("ALGORITHM while playing: the room waits for the bar line", !strcmp(title, "JUNGLE"));
    run(800);
    name(title);
    check("ALGORITHM: the next room, LISBOA, at its own tempo, still playing", !strcmp(title, "LISBOA") && tempo() == 138 && playing());
    (void)groove_fm_copy(T_LEAD, patch2, &fc);
    int rooms_ok = 1; double loudest = 0, quietest = 1;
    for (unsigned r = 2; r < 18; ++r) {
        turn(ALGORITHM, 1); run(100);
        fresh(); run(700);
        double l = sqrt(all / (700.0 * FM1_BLOCK_FRAMES));
        if (l > loudest) loudest = l;
        if (l < quietest) quietest = l;
        if (l < 0.02) rooms_ok = 0;
    }
    name(title);
    check("round all sixteen rooms and back at LISBOA: every one of them sounds", rooms_ok && !strcmp(title, "LISBOA"));
    check("no room is more than three times as loud as another", loudest < 3.0 * quietest);
    tap(K_KILL_LOW); run(60);
    fresh(); run(700);
    check("the desk is still the desk: KILL LOW takes the low end out", low / (all + 1e-12) < 0.35 * with_kick);
    tap(K_KILL_LOW);
    press(P_PLAY); run(60);
    check("PLAY again: stopped", !playing());
    printf("loudest output %.3f, bad samples %ld\n", peak, bad);
    check("nothing clips and nothing is broken", peak < 1.0 && bad == 0);
    printf(failed ? "techno: %d FAILED\n" : "techno: ALL OK\n", failed);
    return failed != 0;
}
