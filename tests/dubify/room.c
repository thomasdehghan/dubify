/* dubify in the official simulator: the music makes room for the echo and the spring, and
 * what HOLD and PUSH do to a running track by themselves (dubify.c, make_room).
 * A finished track comes in as Bluetooth audio the whole time. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "fm1.h"
#include "fm1_block.h"
#include "dubify/dubify.h"

void sim_boot(unsigned clear);
const float *sim_render(void);
void sim_control(unsigned kind, unsigned index, int value);
float dubify_room(void);
enum { BUTTON, KEY, TURN };
enum { K_KILL_MID = 2, K_THROW = 6, K_HOLD = 7, K_CUT = 9, K_PUSH = 11, K_CRASH = 12, K_SIREN = 13, B_GLO = 7 };
static int failed;
static void check(const char *what, int ok, double value, const char *unit)
{
    printf("%s %-92s %8.2f %s\n", ok ? "ok  " : "FAIL", what, value, unit);
    failed += !ok;
}
/* the phone: bass, middle and top with a beat in them, loud */
static long phone_pos;
static int phone_silent;
static int16_t track(long n, int side)
{
    double t = (double)n / 44100.0, beat = fmod(t, 0.5);
    double hit = exp(-beat / 0.12);
    double x = 0.6 * sin(2 * M_PI * 55.0 * t) + (0.25 + 0.3 * hit) * sin(2 * M_PI * 440.3 * t + 0.4 * side)
             + (0.1 + 0.25 * hit) * sin(2 * M_PI * 3301.0 * t) + 0.1 * sin(2 * M_PI * 9007.0 * t + 1.1 * side);
    x = x > 0.97 ? 0.97 : x < -0.97 ? -0.97 : x;
    return (int16_t)lrint(x * 32767.0);
}
void fm1_bluetooth_get_status(struct fm1_bluetooth_status *status)
{
    if (!status) return;
    memset(status, 0, sizeof *status);
    status->features = FM1_BT_AUDIO | FM1_BT_MIDI; status->ready = status->audio_connected = status->audio_playing = 1;
}
int fm1_bluetooth_audio_read(int16_t *pcm, unsigned frames)
{
    if (!pcm || frames != FM1_BLOCK_FRAMES) return -1;
    for (unsigned i = 0; i < frames; ++i) {
        pcm[2 * i] = phone_silent ? 0 : track(phone_pos, 0); pcm[2 * i + 1] = phone_silent ? 0 : track(phone_pos, 1); ++phone_pos;
    }
    return (int)frames;
}
static float low_min, room_min, echo_max;
static int threw, held, pushed, held_while_throwing;
static void run(int blocks)
{
    const dub_t *d = &dubify_dub;
    while (blocks-- > 0) {
        (void)sim_render();
        if (d->par[DUB_P_DECK_LOW] < low_min) low_min = d->par[DUB_P_DECK_LOW];
        if (dubify_room() < room_min) room_min = dubify_room();
        if (d->meter[DUB_MT_ECHO] > echo_max) echo_max = d->meter[DUB_MT_ECHO];
        threw += d->throw_on; held += d->hold; pushed += d->push; held_while_throwing += d->hold && d->throw_on;
    }
}
static void fresh(void) { low_min = room_min = 1.0f; echo_max = 0.0f; threw = held = pushed = held_while_throwing = 0; }
static double seconds(int blocks) { return (double)blocks * FM1_BLOCK_FRAMES / 44100.0; }
static double db(double x) { return 20.0 * log10(x > 1e-9 ? x : 1e-9); }
enum { SECOND = 345 };

int main(void)
{
    const dub_t *d = &dubify_dub;
    const float *par = d->par;
    sim_boot(1); fresh(); run(3 * SECOND);
    check("a track runs, nothing touched: the music keeps all of its middle and top", room_min == 1.0f && par[DUB_P_DECK_MID] == 1.0f && par[DUB_P_DECK_HIGH] == 1.0f, db(room_min), "dB");

    /* a throw of one beat */
    fresh(); sim_control(KEY, K_THROW, 1); run(SECOND / 2); sim_control(KEY, K_THROW, 0); run(SECOND);
    check("THROW for a beat: while the echo answers, middle and top step back by at least 6 dB", room_min < 0.5f && par[DUB_P_DECK_MID] < 1.0f && par[DUB_P_DECK_MID] == par[DUB_P_DECK_HIGH], db(room_min), "dB");
    check("  the bass does not step back", low_min == 1.0f, low_min, "");
    check("  not below 16 dB", room_min >= 0.149f, db(room_min), "dB");
    {
        sim_control(KEY, K_KILL_MID, 1); run(10);
        float killed = par[DUB_P_DECK_MID], high = par[DUB_P_DECK_HIGH];
        sim_control(KEY, K_KILL_MID, 0); run(10);        /* held longer than a tap? no: 60 ms, it stays */
        sim_control(KEY, K_KILL_MID, 1); run(10); sim_control(KEY, K_KILL_MID, 0); run(10);
        check("  a kill pressed meanwhile still kills, the other band keeps stepping back", killed == 0.0f && high > 0.0f && high < 1.0f, high, "");
        check("  the kill let go: the band is back where the room is", par[DUB_P_DECK_MID] == par[DUB_P_DECK_HIGH], par[DUB_P_DECK_MID], "");
    }
    int wait = 0;
    while (wait < 8 * SECOND && !(par[DUB_P_DECK_MID] == 1.0f && par[DUB_P_DECK_HIGH] == 1.0f)) { run(10); wait += 10; }
    check("  the echo dies away: the music is back, all of it, exactly (the straight way)", par[DUB_P_DECK_MID] == 1.0f && par[DUB_P_DECK_HIGH] == 1.0f && dubify_room() == 1.0f, seconds(wait), "s");
    check("  and it took its time: more than a second, less than six", seconds(wait) > 1.0 && seconds(wait) < 6.0, seconds(wait), "s");

    /* a machine alone: a siren with its echo. No music has gone into the echo for a while. */
    run(8 * SECOND);
    fresh(); sim_control(KEY, K_SIREN, 1); run(2 * SECOND); sim_control(KEY, K_SIREN, 0); run(SECOND);
    check("a siren and its echo, no music in the echo: the music gives way a little, 4 dB at most", room_min < 0.95f && room_min >= 0.62f, db(room_min), "dB");
    fresh(); sim_control(KEY, K_CRASH, 1); run(10); sim_control(KEY, K_CRASH, 0); run(SECOND);
    check("a crash on the spring: the same", room_min < 0.99f && room_min >= 0.62f, db(room_min), "dB");
    run(6 * SECOND);

    /* HOLD with nothing in the echo */
    fresh(); sim_control(KEY, K_HOLD, 1); run(20); sim_control(KEY, K_HOLD, 0);      /* a tap: it stays */
    run(SECOND / 5);
    check("HOLD tapped, no echo ringing: first it takes the music (the deck goes into the echo)", d->throw_on == 1 && d->hold == 0, d->throw_on, "");
    run(SECOND);
    check("  one echo time later the loop is closed over it", d->hold == 1 && d->throw_on == 0 && held_while_throwing == 0, seconds(threw), "s of music taken");
    check("  what it took is one echo time, a little more", seconds(threw) > par[DUB_P_ECHO_TIME] && seconds(threw) < par[DUB_P_ECHO_TIME] + 0.08, seconds(threw) - par[DUB_P_ECHO_TIME], "s more");
    fresh(); run(3 * SECOND);
    check("  the loop is heard and goes on, the music gives way to it", echo_max > 0.05f && room_min < 0.75f, db(echo_max), "dBFS");
    sim_control(KEY, K_HOLD, 1); run(20); sim_control(KEY, K_HOLD, 0); run(20);
    check("  HOLD tapped again: let go", d->hold == 0 && d->throw_on == 0, d->hold, "");
    /* HOLD with an echo ringing: as a tape echo does */
    fresh(); sim_control(KEY, K_THROW, 1); run(SECOND / 2); sim_control(KEY, K_THROW, 0); run(SECOND / 4);
    fresh(); sim_control(KEY, K_HOLD, 1); run(20); sim_control(KEY, K_HOLD, 0); run(SECOND / 2);
    check("HOLD while an echo rings: it holds what is there at once, no more music goes in", d->hold == 1 && threw == 0, threw, "");
    sim_control(KEY, K_HOLD, 1); run(20); sim_control(KEY, K_HOLD, 0);
    run(8 * SECOND);

    /* PUSH with nothing in the echo */
    fresh(); sim_control(KEY, K_PUSH, 1); run(2 * SECOND);
    check("PUSH held, no echo ringing: the deck goes into the echo and the echo boils", d->throw_on == 1 && d->push == 1 && echo_max > 0.15f, db(echo_max), "dBFS");
    check("  the music gives way to it by more than 6 dB", room_min < 0.5f, db(room_min), "dB");
    sim_control(KEY, K_PUSH, 0); run(20);
    check("  let go: nothing more goes in, the echo dies away as the feedback knob says", d->throw_on == 0 && d->push == 0, d->throw_on, "");

    /* ECHO CUT: the echo is gone at once, the music is back soon */
    run(SECOND);
    fresh(); sim_control(KEY, K_THROW, 1); run(SECOND / 2); sim_control(KEY, K_THROW, 0); run(SECOND / 3);
    {
        float before = dubify_room();
        sim_control(KEY, K_CUT, 1);
        wait = 0;
        while (wait < 6 * SECOND && par[DUB_P_DECK_MID] < 0.9f) { run(5); wait += 5; }
        check("ECHO CUT while the echo has the room: the music is on its way back at once, and back within two seconds (the spring still rings)", before < 0.5f && seconds(wait) < 2.0, seconds(wait), "s");
        sim_control(KEY, K_CUT, 0); run(SECOND / 2);
    }
    /* CLEAN takes the room back with everything else */
    sim_control(KEY, K_THROW, 1); run(SECOND / 2); sim_control(KEY, K_THROW, 0); run(SECOND / 3);
    {
        float before = dubify_room();
        sim_control(BUTTON, B_GLO, 1); run(10); sim_control(BUTTON, B_GLO, 0);
        check("CLEAN while the echo has the room: the music is whole at once", before < 0.5f && par[DUB_P_DECK_MID] == 1.0f && par[DUB_P_DECK_HIGH] == 1.0f, db(before), "dB before");
        run(2 * SECOND);
        check("  and stays whole", par[DUB_P_DECK_MID] == 1.0f && dubify_room() == 1.0f, db(dubify_room()), "dB");
    }
    sim_control(BUTTON, B_GLO, 1); run(10); sim_control(BUTTON, B_GLO, 0); run(SECOND);

    /* the phone stops while an echo rings, and with every band out: nothing to divide by */
    sim_control(KEY, K_THROW, 1); run(SECOND / 2); sim_control(KEY, K_THROW, 0);
    phone_silent = 1; run(6 * SECOND);
    check("the phone stops while an echo rings: the desk goes on (no division by nothing)", dubify_room() > 0.0f, db(dubify_room()), "dB");
    phone_silent = 0;
    for (int k = 0; k < 3; ++k) { sim_control(KEY, (unsigned)(2 * k), 1); run(10); sim_control(KEY, (unsigned)(2 * k), 0); run(10); }
    sim_control(KEY, K_THROW, 1); run(SECOND / 2); sim_control(KEY, K_THROW, 0); run(3 * SECOND);
    check("all three bands out and an echo ringing: the desk goes on", par[DUB_P_DECK_LOW] == 0.0f && par[DUB_P_DECK_MID] == 0.0f && par[DUB_P_DECK_HIGH] == 0.0f, dubify_room(), "");
    printf(failed ? "%d FAILED\n" : "room: ALL OK\n", failed);
    return failed != 0;
}
