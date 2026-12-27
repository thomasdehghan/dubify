/* dubify in the official simulator: the listening test. Four voicings of the echo on SAVE
 * (dubify.c, the table "voicings"), each tried on a running track: what the echo is, whether
 * the music steps back, and what HOLD and PUSH do by themselves. */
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
unsigned dubify_voicing(void);
enum { BUTTON, KEY, TURN };
enum { K_KILL_MID = 2, K_THROW = 6, K_HOLD = 7, K_CUT = 9, K_PUSH = 11, K_CRASH = 12, K_SIREN = 13, B_GLO = 7, B_SAVE = 9 };
static int failed;
static void check(const char *what, int ok, double value, const char *unit)
{
    printf("%s %-100s %8.2f %s\n", ok ? "ok  " : "FAIL", what, value, unit);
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
static float low_min, mid_min, high_min, echo_max;
static int threw, held, held_while_throwing;
static void run(int blocks)
{
    const dub_t *d = &dubify_dub;
    while (blocks-- > 0) {
        (void)sim_render();
        if (d->par[DUB_P_DECK_LOW] < low_min) low_min = d->par[DUB_P_DECK_LOW];
        if (d->par[DUB_P_DECK_MID] < mid_min) mid_min = d->par[DUB_P_DECK_MID];
        if (d->par[DUB_P_DECK_HIGH] < high_min) high_min = d->par[DUB_P_DECK_HIGH];
        if (d->meter[DUB_MT_ECHO] > echo_max) echo_max = d->meter[DUB_MT_ECHO];
        threw += d->throw_on; held += d->hold; held_while_throwing += d->hold && d->throw_on;
    }
}
static void fresh(void) { low_min = mid_min = high_min = 1.0f; echo_max = 0.0f; threw = held = held_while_throwing = 0; }
static double seconds(int blocks) { return (double)blocks * FM1_BLOCK_FRAMES / 44100.0; }
static double db(double x) { return 20.0 * log10(x > 1e-9 ? x : 1e-9); }
enum { SECOND = 345 };
static void press(unsigned kind, unsigned index, int blocks) { sim_control(kind, index, 1); run(blocks); sim_control(kind, index, 0); }
/* the echo of one beat thrown, measured for a second after it; the echo is left to die away */
static float throw_a_beat(void)
{
    fresh(); press(KEY, K_THROW, SECOND / 2); run(SECOND);
    float heard = echo_max;
    return heard;
}
static void quiet(void) { run(9 * SECOND); }

int main(void)
{
    const dub_t *d = &dubify_dub;
    const float *par = d->par;
    sim_boot(1); fresh(); run(3 * SECOND);

    /* ---- SOUND 2, as it comes up */
    check("at power-on: SOUND 2", dubify_voicing() == 1, dubify_voicing() + 1, "");
    check("  its echo is bright, clean and does not wobble or hiss, whatever the home studio says",
          par[DUB_P_ECHO_TONE] >= 0.8f && par[DUB_P_ECHO_DRIVE] == 0.0f && par[DUB_P_HISS] == 0.0f && par[DUB_P_ECHO_WOW] <= 0.1f, par[DUB_P_ECHO_TONE], "tone");
    check("  and comes back twice as loud as in SOUND 1", par[DUB_P_ECHO_LEVEL] > 1.25f && par[DUB_P_ECHO_LEVEL] < 1.4f, par[DUB_P_ECHO_LEVEL], "level");
    check("  a track runs, nothing touched: the music is whole", mid_min == 1.0f && high_min == 1.0f && low_min == 1.0f, 0, "");
    float clear = throw_a_beat();
    check("  THROW for a beat: the echo answers", clear > 0.05f, db(clear), "dBFS");
    check("  the track is left alone: nothing steps back", mid_min == 1.0f && high_min == 1.0f && low_min == 1.0f && dubify_room() == 1.0f, db(mid_min), "dB");
    quiet();
    fresh(); press(KEY, K_HOLD, 20); run(SECOND / 5);
    check("  HOLD tapped, no echo ringing: first it takes the music", d->throw_on == 1 && d->hold == 0, d->throw_on, "");
    run(SECOND);
    check("  one echo time later the loop is closed over it", d->hold == 1 && d->throw_on == 0 && held_while_throwing == 0 &&
          seconds(threw) > par[DUB_P_ECHO_TIME] && seconds(threw) < par[DUB_P_ECHO_TIME] + 0.08, seconds(threw), "s of music taken");
    fresh(); run(2 * SECOND);
    check("  the loop goes on", echo_max > 0.05f, db(echo_max), "dBFS");
    press(KEY, K_HOLD, 20); run(20);
    check("  HOLD tapped again: let go", d->hold == 0 && d->throw_on == 0, d->hold, "");
    quiet();
    fresh(); sim_control(KEY, K_PUSH, 1); run(2 * SECOND);
    check("  PUSH held, no echo ringing: the deck goes into the echo and the echo boils", d->throw_on == 1 && d->push == 1 && echo_max > 0.15f, db(echo_max), "dBFS");
    sim_control(KEY, K_PUSH, 0); run(20);
    check("  let go: nothing more goes in", d->throw_on == 0 && d->push == 0, d->throw_on, "");
    quiet();

    /* ---- SOUND 3: the same echo, the middle steps back a little */
    press(BUTTON, B_SAVE, 10); run(SECOND);
    check("SAVE: SOUND 3, the same echo", dubify_voicing() == 2 && par[DUB_P_ECHO_TONE] >= 0.8f && par[DUB_P_ECHO_DRIVE] == 0.0f, dubify_voicing() + 1, "");
    (void)throw_a_beat();
    check("  THROW for a beat: the middle of the music steps back, by 6 dB at most", mid_min < 0.9f && mid_min >= 0.499f, db(mid_min), "dB");
    check("  the top and the bass stay", high_min == 1.0f && low_min == 1.0f, db(high_min), "dB");
    {
        sim_control(KEY, K_KILL_MID, 1); run(10);
        float killed = par[DUB_P_DECK_MID];
        sim_control(KEY, K_KILL_MID, 0); run(10);
        press(KEY, K_KILL_MID, 10); run(10);
        check("  a kill pressed meanwhile still kills, and lets go again", killed == 0.0f && par[DUB_P_DECK_MID] > 0.0f, par[DUB_P_DECK_MID], "");
    }
    int wait = 0;
    while (wait < 9 * SECOND && par[DUB_P_DECK_MID] != 1.0f) { run(10); wait += 10; }
    check("  the echo dies away: the music is back, all of it, exactly", par[DUB_P_DECK_MID] == 1.0f && dubify_room() == 1.0f && seconds(wait) > 0.5, seconds(wait), "s");
    quiet();
    fresh(); press(KEY, K_SIREN, 2 * SECOND); run(SECOND);
    check("  a siren and its echo, no music in the echo: the middle gives way by 4 dB at most", mid_min >= 0.62f && high_min == 1.0f, db(mid_min), "dB");
    quiet();
    (void)throw_a_beat();
    {
        float before = par[DUB_P_DECK_MID];
        press(BUTTON, B_GLO, 10);
        check("  CLEAN while the echo has the room: the music is whole at once", before < 0.9f && par[DUB_P_DECK_MID] == 1.0f, db(before), "dB before");
        run(2 * SECOND);
        check("  and stays whole", par[DUB_P_DECK_MID] == 1.0f && dubify_room() == 1.0f, 0, "");
        press(BUTTON, B_GLO, 10); run(SECOND);
    }
    /* nothing to divide by: the phone stops while an echo rings; every band out */
    press(KEY, K_THROW, SECOND / 2);
    phone_silent = 1; run(6 * SECOND);
    check("  the phone stops while an echo rings: the desk goes on", dubify_room() > 0.0f, db(dubify_room()), "dB");
    phone_silent = 0;
    for (int k = 0; k < 3; ++k) { press(KEY, (unsigned)(2 * k), 10); run(10); }
    press(KEY, K_THROW, SECOND / 2); run(3 * SECOND);
    check("  all three bands out and an echo ringing: the desk goes on", par[DUB_P_DECK_LOW] == 0.0f && par[DUB_P_DECK_MID] == 0.0f && par[DUB_P_DECK_HIGH] == 0.0f, dubify_room(), "");
    for (int k = 0; k < 3; ++k) { press(KEY, (unsigned)(2 * k), 10); run(10); }
    quiet();

    /* ---- SOUND 4: the studio's own echo, twice as loud */
    press(BUTTON, B_SAVE, 10); run(SECOND);
    check("SAVE: SOUND 4, the home studio's own echo (dark, hot, wobbling), twice as loud", dubify_voicing() == 3 && par[DUB_P_ECHO_TONE] < 0.5f &&
          par[DUB_P_ECHO_DRIVE] > 0.3f && par[DUB_P_ECHO_WOW] > 0.5f && par[DUB_P_ECHO_LEVEL] > 1.25f, par[DUB_P_ECHO_TONE], "tone");
    float warm = throw_a_beat();
    check("  THROW for a beat: the echo answers, the track is left alone", warm > 0.05f && mid_min == 1.0f && high_min == 1.0f, db(warm), "dBFS");
    quiet();

    /* ---- SOUND 1: as it was */
    press(BUTTON, B_SAVE, 10); run(SECOND);
    check("SAVE: SOUND 1, the studio's echo at the level it had", dubify_voicing() == 0 && par[DUB_P_ECHO_TONE] < 0.5f && par[DUB_P_ECHO_LEVEL] > 0.64f && par[DUB_P_ECHO_LEVEL] < 0.66f, par[DUB_P_ECHO_LEVEL], "level");
    float old = throw_a_beat();
    check("  THROW for a beat: the echo answers, less than half as loud as in SOUND 4; the track is left alone", old > 0.02f && old < 0.6f * warm && mid_min == 1.0f, db(old), "dBFS");
    quiet();
    fresh(); press(KEY, K_HOLD, 20); run(SECOND);
    check("  HOLD with no echo ringing holds what is there (nothing), as it did: no music goes in", d->hold == 1 && threw == 0, threw, "");
    press(KEY, K_HOLD, 20); run(20);
    fresh(); sim_control(KEY, K_PUSH, 1); run(SECOND);
    check("  PUSH with no echo ringing: no music goes in", d->push == 1 && threw == 0, threw, "");
    sim_control(KEY, K_PUSH, 0); run(20);

    press(BUTTON, B_SAVE, 10); run(SECOND);
    check("SAVE once more: SOUND 2 again", dubify_voicing() == 1 && par[DUB_P_ECHO_TONE] >= 0.8f, dubify_voicing() + 1, "");
    printf(failed ? "%d FAILED\n" : "sounds: ALL OK\n", failed);
    return failed != 0;
}
