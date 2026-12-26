/* dubify in the official FM1 Open simulator: the firmware's own app code runs, the
 * panel is played by a script (keys, buttons, knobs), a riddim comes in as if from a
 * phone over Bluetooth. Writes the sound and the screen, 20 pictures a second.
 * usage: sim frames.rgb sound.wav */
#include "demo_script.h"
#include "fm1.h"

void sim_boot(unsigned clear);
const float *sim_render(void);
void sim_control(unsigned kind, unsigned index, int value);
const uint16_t *sim_pixels(void);

void fm1_bluetooth_get_status(struct fm1_bluetooth_status *status)    /* the phone is connected and playing */
{
    if (!status) return;
    memset(status, 0, sizeof *status);
    status->features = FM1_BT_AUDIO | FM1_BT_MIDI; status->ready = status->audio_connected = status->audio_playing = 1;
}
static long bt_pos;
int fm1_bluetooth_audio_read(int16_t *pcm, unsigned frames)      /* the phone */
{
    if (!pcm || frames != FM1_BLOCK_FRAMES) return -1;
    for (unsigned i = 0; i < frames; ++i) {
        float l, r;
        riddim(&l, &r, bt_pos++);
        pcm[2 * i] = (int16_t)lrintf(l * 32767.0f); pcm[2 * i + 1] = (int16_t)lrintf(r * 32767.0f);
    }
    return (int)frames;
}

enum { BUTTON, KEY, TURN };
enum { P_OCT_DOWN, P_OCT_UP, P_FX, P_SEL, P_ENV, P_LFO, P_EDIT, P_GLO, P_HOME, P_SAVE, P_ARP, P_SEQ, P_PLAY, P_REC };
enum { SELECT = 0, ALGORITHM = 1, KNOB1 = 2, KNOB2 = 3, KNOB3 = 4, KNOB4 = 5, PRESETS = 6 };
/* keys, by what they do */
enum { K_KILL_LOW = 0, K_KILL_MID = 2, K_KILL_HIGH = 4, K_THROW = 6, K_HOLD = 7, K_CUT = 9, K_PUSH = 11, K_CRASH = 12,
       K_S1 = 14, K_S2 = 16, K_S3 = 18, K_S4 = 19, K_S5 = 21, K_S6 = 23, K_S7 = 24, K_S8 = 26,
       K_ONLY_HIGH = 5, K_NOTE = 8, K_TAP = 10, K_SIREN = 13, K_DROP = 15, K_ZAP = 17, K_MOTOR = 20, K_BOOM = 22, K_TONE = 25 };
struct act { double t; int kind, index, value; };
#define HOLDKEY(t, len, k) { t, KEY, k, 1 }, { (t) + (len), KEY, k, 0 }
#define TAPKEY(t, k) HOLDKEY(t, 0.10, k)
#define PRESS(t, b) { t, BUTTON, b, 1 }, { (t) + 0.10, BUTTON, b, 0 }
#define TURNED(t, e, v) { t, TURN, e, v }
#define B(beat) ((beat) * BEAT)

static struct act show[] = {
    TAPKEY(0.20, K_TAP), TAPKEY(0.20 + BEAT, K_TAP),                 /* tap the tempo: 72 */
    PRESS(3.4, P_FX), PRESS(5.0, P_HOME),
    HOLDKEY(B(11), 0.25, K_THROW), HOLDKEY(B(13), 0.25, K_THROW), HOLDKEY(B(15), 0.25, K_THROW),
    TAPKEY(B(16), K_KILL_LOW),                                       /* bass out, and it stays out */
    HOLDKEY(B(16.5), 1.65, K_SIREN), HOLDKEY(B(20), 0.83, K_S1), HOLDKEY(B(23), 0.25, K_THROW),
    TAPKEY(B(24), K_KILL_LOW),                                       /* bass back */
    TAPKEY(B(26), K_DROP), TAPKEY(B(30), K_DROP),
    PRESS(B(31.3), P_FX), TURNED(B(31.5), KNOB1, 10), PRESS(B(31.7), P_HOME),            /* a brighter echo */
    HOLDKEY(B(32), 4.8, K_ONLY_HIGH), TURNED(B(32) + 0.1, KNOB1, 17), TURNED(B(32) + 0.2, KNOB3, 4),
    TURNED(B(38), KNOB1, -17), TURNED(B(38) + 0.1, KNOB3, -4),
    PRESS(B(38.3), P_FX), TURNED(B(38.5), KNOB1, -10), PRESS(B(38.7), P_HOME),
    TAPKEY(B(39), K_CRASH),
    TAPKEY(B(41.5), K_ZAP), TAPKEY(B(43.5), K_ZAP), TURNED(B(43.7), ALGORITHM, 1), TURNED(B(43.75), ALGORITHM, 1), TURNED(B(43.8), ALGORITHM, 1),      /* three studios on: the reed */
    HOLDKEY(B(44), 0.75, K_S1), HOLDKEY(B(45), 0.36, K_S3), HOLDKEY(B(45.5), 0.9, K_S5),
    HOLDKEY(B(47), 0.36, K_S4), HOLDKEY(B(47.5), 0.36, K_S3),
    HOLDKEY(B(48), 1.5, K_HOLD),
    HOLDKEY(B(50), 0.75, K_S5), HOLDKEY(B(51), 0.36, K_S7), HOLDKEY(B(51.5), 1.1, K_S8),
    HOLDKEY(B(53), 0.6, K_CUT),
    HOLDKEY(B(54), 1.2, K_S3), HOLDKEY(B(54), 1.2, K_S5),
    HOLDKEY(B(55), 0.83, K_THROW),
    TAPKEY(B(56), K_KILL_LOW), TAPKEY(B(56), K_KILL_MID), TAPKEY(B(56), K_KILL_HIGH),      /* the music out */
    HOLDKEY(B(56.5), 4.9, K_PUSH), TURNED(B(59), KNOB2, -3), TURNED(B(60.5), KNOB2, 5),
    HOLDKEY(B(60), 2.2, K_MOTOR),
    TAPKEY(B(63), K_TAP), TAPKEY(B(64), K_TAP),                      /* back in time */
    TAPKEY(B(64) + 0.05, K_KILL_LOW), TAPKEY(B(64) + 0.05, K_KILL_MID), TAPKEY(B(64) + 0.05, K_KILL_HIGH),
    TAPKEY(B(64) + 0.1, K_BOOM), TURNED(B(64) + 0.15, SELECT, 12),
    TURNED(B(65), SELECT, -2), TURNED(B(65.5), SELECT, -2), TURNED(B(66), SELECT, -2), TURNED(B(66.5), SELECT, -2),
    TURNED(B(67), SELECT, -2), TURNED(B(67.5), SELECT, -2), TURNED(B(68), SELECT, -2), TURNED(B(68.5), SELECT, -2),
    TURNED(B(69), SELECT, -2), TURNED(B(69.5), SELECT, -2), TURNED(B(70), SELECT, -2), TURNED(B(70.5), SELECT, -2),
    PRESS(B(71), P_SEL),
    TURNED(B(65.3), ALGORITHM, -1), TURNED(B(65.4), ALGORITHM, -1),  /* two studios back: the bank */
    HOLDKEY(B(66), 1.2, K_S5), PRESS(B(70.2), P_OCT_UP), TAPKEY(B(70.5), K_S3),
    PRESS(B(72), P_ARP),                                               /* the phaser */
    TAPKEY(B(72.5), K_TONE), TAPKEY(B(74.5), K_TONE), HOLDKEY(B(75), 0.25, K_THROW), TAPKEY(B(76.5), K_TONE),
    PRESS(B(75.6), P_SEQ), TURNED(B(76), SELECT, 1), TURNED(B(76.5), SELECT, 1), TURNED(B(77), SELECT, 1),   /* Big Knob */
    PRESS(B(77.5), P_SEQ),
    TURNED(B(77.7), SELECT, -4), TURNED(B(78.4), SELECT, -3), TURNED(B(79.2), SELECT, -3),
    TAPKEY(B(79), K_CRASH), HOLDKEY(B(79) + 0.05, 0.8, K_THROW),
    PRESS(B(79.4), P_EDIT), TURNED(B(80), KNOB3, -22),
};
static int by_time(const void *a, const void *b)
{
    double x = ((const struct act *)a)->t, y = ((const struct act *)b)->t;
    return x < y ? -1 : x > y;
}

int main(int argc, char **argv)
{
    static short pcm[2 * N];
    static unsigned char rgb[240 * 240 * 3];
    if (argc < 3) { fprintf(stderr, "usage: sim frames.rgb sound.wav\n"); return 2; }
    long blocks = (long)((BEATS * BEAT + TAIL) * DUB_SR / N), next_frame = 0, shown = 0;
    FILE *fv = fopen(argv[1], "wb"), *fa = fopen(argv[2], "wb");
    if (!fv || !fa) return 1;
    wav_header(fa, blocks * N);
    unsigned count = sizeof show / sizeof *show, next = 0;
    qsort(show, count, sizeof *show, by_time);
    sim_boot(1);
    double peak = 0; long bad = 0;
    for (long b = 0; b < blocks; ++b) {
        double t = (double)(b * N) / DUB_SR;
        while (next < count && show[next].t <= t) { sim_control((unsigned)show[next].kind, (unsigned)show[next].index, show[next].value); ++next; }
        const float *out = sim_render();
        for (int i = 0; i < 2 * N; ++i) {
            float v = out[i];
            if (!(v == v)) { ++bad; v = 0; }
            if (fabsf(v) > peak) peak = fabsf(v);
            pcm[i] = (short)lrintf(fmaxf(-1.0f, fminf(1.0f, v)) * 32767.0f);
        }
        fwrite(pcm, 2, 2 * N, fa);
        if (b * N >= next_frame) {
            next_frame += DUB_SR / 20;
            const uint16_t *px = sim_pixels();
            for (int i = 0; i < 240 * 240; ++i) {
                unsigned c = px[i], r = c >> 11, g = (c >> 5) & 63, bl = c & 31;
                rgb[3 * i] = (unsigned char)(r << 3 | r >> 2); rgb[3 * i + 1] = (unsigned char)(g << 2 | g >> 4); rgb[3 * i + 2] = (unsigned char)(bl << 3 | bl >> 2);
            }
            fwrite(rgb, 1, sizeof rgb, fv);
            ++shown;
        }
    }
    fclose(fv); fclose(fa);
    fprintf(stderr, "%ld pictures, peak %.3f, bad samples %ld\n", shown, peak, bad);
    return bad ? 1 : 0;
}
