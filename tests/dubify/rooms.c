/* The techno machine's sixteen rooms as sound, played on the panel in the official
 * simulator: each room four bars as it starts, then eight bars with every track in.
 * Also one picture of the screen per room. usage: rooms sound.wav pictures.rgb */
#include "demo_script.h"
#include "fm1.h"
#include "instrument.h"

void sim_boot(unsigned clear);
const float *sim_render(void);
void sim_control(unsigned kind, unsigned index, int value);
const uint16_t *sim_pixels(void);
static FILE *fa, *fv;
static long frames, bad;
static double peak;
static void run(long blocks)
{
    static short pcm[2 * N];
    while (blocks-- > 0) {
        const float *out = sim_render();
        for (int i = 0; i < 2 * N; ++i) {
            float v = out[i];
            if (!(v == v)) { ++bad; v = 0; }
            if (fabsf(v) > peak) peak = fabsf(v);
            pcm[i] = (short)lrintf(fmaxf(-1.0f, fminf(1.0f, v)) * 32767.0f);
        }
        fwrite(pcm, 2, 2 * N, fa); frames += N;
    }
}
static void picture(void)
{
    static unsigned char rgb[240 * 240 * 3];
    const uint16_t *px = sim_pixels();
    for (int i = 0; i < 240 * 240; ++i) {
        unsigned c = px[i], r = c >> 11, g = (c >> 5) & 63, b = c & 31;
        rgb[3 * i] = (unsigned char)(r << 3 | r >> 2); rgb[3 * i + 1] = (unsigned char)(g << 2 | g >> 4); rgb[3 * i + 2] = (unsigned char)(b << 3 | b >> 2);
    }
    fwrite(rgb, 1, sizeof rgb, fv);
}
static long bars(unsigned n, unsigned bpm) { return (long)((double)n * 240.0 / bpm * DUB_SR / N); }   /* bpm is 126 to 140 */

int main(int argc, char **argv)
{
    static const unsigned track_key[8] = { 14, 16, 18, 19, 21, 23, 24, 26 };
    if (argc < 3) { fprintf(stderr, "usage: rooms sound.wav pictures.rgb\n"); return 2; }
    fa = fopen(argv[1], "wb"); fv = fopen(argv[2], "wb");
    if (!fa || !fv) return 1;
    wav_header(fa, 0);
    sim_boot(1);
    for (int i = 0; i < 700; ++i) (void)sim_render();
    sim_control(0, 12, 1); (void)sim_render(); sim_control(0, 12, 0);       /* PLAY */
    for (unsigned r = 0; r < GROOVE_FACTORY_PROJECTS; ++r) {
        struct groove_view v;
        groove_get_view(0, 0, &v);
        unsigned bpm = v.tempo >= 100 && v.tempo <= 160 ? v.tempo : 134;
        run(bars(4, bpm));
        for (unsigned t = 0; t < 8; ++t) {
            groove_get_view(t, 0, &v);
            if (v.muted) { sim_control(1, track_key[t], 1); run(6); sim_control(1, track_key[t], 0); run(2); }
        }
        run(bars(4, bpm));
        picture();
        run(bars(4, bpm) - 40);
        sim_control(2, 1, 1); run(8);                                         /* ALGORITHM: the next room */
    }
    long bytes = frames * 4;
    fseek(fa, 0, SEEK_SET); wav_header(fa, frames);
    fclose(fa); fclose(fv);
    fprintf(stderr, "%ld seconds, peak %.3f, bad samples %ld\n", frames / DUB_SR, peak, bad);
    (void)bytes;
    return bad ? 1 : 0;
}
