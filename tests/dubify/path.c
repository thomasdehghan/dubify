/* dubify in the official simulator: the way of the music from the phone to the output.
 * A loud, flat-topped track comes in as Bluetooth audio, nothing on the panel is touched.
 * What leaves must be what came: in a studio without tape hiss to the last step of the
 * 24-bit output, in the home studio but for its tape hiss. Then a throw: the echo of a
 * whole track must not be bass. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "fm1.h"
#include "fm1_block.h"
#include "dubify/dubify.h"

void sim_boot(unsigned clear);
const float *sim_render(void);
void sim_control(unsigned kind, unsigned index, int value);
enum { BUTTON, KEY, TURN };
enum { ALGORITHM = 1, K_THROW = 6 };
static int failed;
static void check(const char *what, int ok, double value, const char *unit)
{
    printf("%s %-78s %9.2f %s\n", ok ? "ok  " : "FAIL", what, value, unit);
    failed += !ok;
}
/* the phone: bass, middle and top, flat-topped the way a loud master is; the sides differ */
static int16_t track(long n, int side)
{
    double t = (double)n / 44100.0;
    double x = 0.7 * sin(2 * M_PI * 55.0 * t) + 0.5 * sin(2 * M_PI * 440.3 * t + 0.4 * side) + 0.3 * sin(2 * M_PI * 3301.0 * t)
             + 0.2 * sin(2 * M_PI * 9007.0 * t + 1.1 * side);
    x = x > 0.97 ? 0.97 : x < -0.97 ? -0.97 : x;
    return (int16_t)lrint(x * 32767.0);
}
static long phone_pos;
static int phone_silent;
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
static long out_pos;                         /* frames rendered so far */
static void run(int blocks) { while (blocks-- > 0) { (void)sim_render(); out_pos += FM1_BLOCK_FRAMES; } }
/* render `blocks` and compare with the phone, `delay` frames earlier: rms of the difference
 * (full scale = 1), and the largest difference in steps of the 24-bit output */
static double compare(int blocks, long delay, double *steps)
{
    double sum = 0, worst = 0; long n = 0;
    for (int b = 0; b < blocks; ++b) {
        const float *o = sim_render();
        for (unsigned i = 0; i < FM1_BLOCK_FRAMES; ++i) {
            long at = out_pos + (long)i - delay;
            for (int c = 0; c < 2; ++c) {
                double want = (double)track(at, c) * 256.0, got = (double)o[2 * i + c] * 8388608.0, d = got - want;
                sum += d * d; ++n;
                if (fabs(d) > worst) worst = fabs(d);
            }
        }
        out_pos += FM1_BLOCK_FRAMES;
    }
    if (steps) *steps = worst;
    return sqrt(sum / (double)n) / 8388608.0;
}
static double db(double x) { return 20.0 * log10(x > 1e-12 ? x : 1e-12); }

int main(void)
{
    const float *par = dubify_dub.par;
    double steps = 0, best = 1e30; long delay = 0;
    sim_boot(1); run(600);                                       /* the panel starts, the levels arrive */
    for (long d = 100; d < 400; ++d) {                           /* how late is the output: one block of the simulator, the limiter's look-ahead */
        long keep = out_pos; double e = 0;
        const float *o = sim_render();
        for (unsigned i = 0; i < FM1_BLOCK_FRAMES; ++i) { double q = (double)o[2 * i] * 8388608.0 - (double)track(keep + (long)i - d, 0) * 256.0; e += q * q; }
        out_pos += FM1_BLOCK_FRAMES;
        if (e < best) { best = e; delay = d; }
    }
    check("the output follows the phone by (frames)", delay == FM1_BLOCK_FRAMES + DUB_LOOKAHEAD, (double)delay, "frames");
    double home = compare(700, delay, &steps);
    check("home studio, nothing touched: what the desk adds to the music (its tape hiss)", db(home) < -66.0, db(home), "dBFS");
    check("home studio: the music itself is not driven", par[DUB_P_DRIVE] == 0.0f, par[DUB_P_DRIVE], "");
    for (int k = 0; k < 6; ++k) { sim_control(TURN, ALGORITHM, 1); run(30); }      /* six on: a studio without hiss */
    run(700);
    double clean = compare(700, delay, &steps);
    check("a studio without hiss, nothing touched: largest difference to the phone, in 24-bit steps", par[DUB_P_HISS] == 0.0f && steps <= 1.0, steps, "steps");
    (void)clean;
    /* a throw of the whole track, then the phone falls silent: what rings on is the echo
     * alone. How much of the track's bass is in it? */
    sim_control(KEY, K_THROW, 1); run(170); sim_control(KEY, K_THROW, 0);
    phone_silent = 1; run(12);
    {
        double a55 = 0, b55 = 0, a440 = 0, b440 = 0; long n = 0;
        for (int b = 0; b < 300; ++b) {
            const float *o = sim_render();
            for (unsigned i = 0; i < FM1_BLOCK_FRAMES; ++i) {
                double wet = (double)o[2 * i], t = (double)(out_pos + (long)i) / 44100.0;
                a55 += wet * sin(2 * M_PI * 55.0 * t); b55 += wet * cos(2 * M_PI * 55.0 * t);
                a440 += wet * sin(2 * M_PI * 440.3 * t); b440 += wet * cos(2 * M_PI * 440.3 * t); ++n;
            }
            out_pos += FM1_BLOCK_FRAMES;
        }
        double lo = 2.0 * sqrt(a55 * a55 + b55 * b55) / (double)n, mid = 2.0 * sqrt(a440 * a440 + b440 * b440) / (double)n;
        check("a throw, then silence: the echo carries the middle of the track (440 Hz)", mid > 0.02, db(mid), "dBFS");
        check("a throw, then silence: the bass of the track (55 Hz) in the echo, against the middle", db(lo / mid) < -25.0, db(lo / mid), "dB");
    }
    printf(failed ? "%d FAILED\n" : "the way of the music: ALL OK\n", failed);
    return failed != 0;
}
