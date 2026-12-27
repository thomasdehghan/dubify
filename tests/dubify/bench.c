/* dubify on the bench (app/dubify/bench.h), in the official simulator: after power-on
 * nothing of dubify runs, and every part starts when it is asked for over the file
 * protocol, one at a time. This is the build that is put on a real FM-1 to find out
 * which part stops it; here the staging itself is checked. */
#include <stdio.h>
#include <string.h>
#include "fm1.h"
#include "dubify/dubify.h"
#include "dubify/bench.h"

void sim_boot(unsigned clear);
const float *sim_render(void);
const uint8_t *sim_state(void);
uint8_t *sim_file(void);
int sim_midi(unsigned bytes);
void sim_midi_capture(unsigned enable);
unsigned sim_midi_output(void);
static int failed;
static void run(int blocks) { while (blocks-- > 0) (void)sim_render(); }
static void check(const char *what, int ok) { printf("%s %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; }
static int button(unsigned b) { return sim_state()[168 + b]; }
/* Command 40 with one byte (stages >= 0) or none; the sixteen bytes of the answer. */
static int ask(int stages, uint8_t out[16])
{
    static unsigned token = 100;
    uint8_t *m = sim_file();
    unsigned n = 0, sum = 0;
    m[n++] = 0xf0; m[n++] = 0x7d; m[n++] = 'F'; m[n++] = 'M'; m[n++] = 2; m[n++] = 40;
    m[n++] = (uint8_t)(token & 127U); m[n++] = (uint8_t)(token >> 7); ++token;
    if (stages >= 0) { m[n++] = (uint8_t)(stages & 127); m[n++] = (uint8_t)((stages >> 7) & 1); }
    for (unsigned i = 1; i < n; ++i) sum += m[i];
    m[n++] = (uint8_t)((0U - sum) & 127U); m[n++] = 0xf7;
    sim_midi_capture(1);
    if (sim_midi(n)) return -1;
    run(2);
    unsigned got = sim_midi_output() & 255U;
    const uint8_t *r = sim_file();
    if (got < 12 || r[0] != 0xf0 || r[5] != (40 | 64)) return -2;
    uint8_t raw[40]; unsigned bits = 0, value = 0, bytes = 0;
    for (unsigned i = 8; i + 2 < got && bytes < sizeof raw; ++i) {
        value |= (unsigned)r[i] << bits; bits += 7;
        if (bits >= 8) { raw[bytes++] = (uint8_t)value; value >>= 8; bits -= 8; }
    }
    if (bytes < 17 || raw[0] != 0) return -3;
    memcpy(out, raw + 1, 16);
    return 0;
}
int main(void)
{
    uint8_t s[16];
    sim_boot(1); run(700);                              /* two seconds */
    check("after power-on nothing of dubify runs: the sound core is not used", dubify_ready == 0);
    check("the bench answers: nothing asked for, nothing running", ask(-1, s) == 0 && s[0] == 0 && s[1] == 0 && s[12] == 'd' && s[13] == 'u' && s[14] == 'b');
    int lit = 0; for (int i = 0; i < 100; ++i) { run(7); lit += button(12); }
    check("PLAY blinks while it waits, HOME is dark", lit > 20 && lit < 80 && !button(8));
    check("asked for the panel before the set-up: not started", ask(DUBIFY_BENCH_CONTROL, s) == 0 && (run(200), ask(-1, s) == 0) && s[1] == 0 && dubify_ready == 0);
    check("asked for the audio interrupt: taken at once, started a moment later",
          ask(DUBIFY_BENCH_MIX, s) == 0 && s[0] == DUBIFY_BENCH_MIX && s[1] == 0 && (run(200), ask(-1, s) == 0) && s[1] == DUBIFY_BENCH_MIX && s[2] == 2);
    check("asked for the set-up: the core is set up and still not used",
          ask(DUBIFY_BENCH_INIT, s) == 0 && (run(200), ask(-1, s) == 0) && s[1] == (DUBIFY_BENCH_MIX | DUBIFY_BENCH_INIT) && s[2] == 4 && s[3] == 0 && dubify_ready == 0);
    check("asked for the sound core: it processes the audio", ask(DUBIFY_BENCH_AUDIO, s) == 0 && (run(200), ask(-1, s) == 0) && (s[1] & DUBIFY_BENCH_AUDIO) && s[3] == 1 && dubify_ready == 1);
    check("the panel is still dark", !button(8));
    check("asked for the panel: HOME lights, the desk is there",
          ask(DUBIFY_BENCH_CONTROL, s) == 0 && (run(300), ask(-1, s) == 0) && s[1] == 15 && s[2] == 8 && button(8));
    printf(failed ? "%d FAILED\n" : "bench: ALL OK\n", failed);
    return failed != 0;
}
