/* How a release of dubify starts (app/dubify/bench.h), in the official simulator: by
 * itself, in parts, about a second after power-on; and not at all while REC is held when
 * the FM-1 is switched on, so that a version which misbehaves can always be replaced. */
#include <stdio.h>
#include <string.h>
#include "fm1.h"
#include "dubify/dubify.h"
#include "dubify/bench.h"

void sim_boot(unsigned clear);
const float *sim_render(void);
const uint8_t *sim_state(void);
void sim_control(unsigned kind, unsigned index, int value);
uint8_t *sim_file(void);
int sim_midi(unsigned bytes);
void sim_midi_capture(unsigned enable);
unsigned sim_midi_output(void);
enum { BUTTON, KEY, TURN };
enum { P_HOME = 8, P_PLAY = 12, P_REC = 13 };
static int failed;
static void run(int blocks) { while (blocks-- > 0) (void)sim_render(); }
static void check(const char *what, int ok) { printf("%s %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; }
static int button(unsigned b) { return sim_state()[168 + b]; }
static int ask(int stages, uint8_t out[16])
{
    static unsigned token = 300;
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
static int blinks(unsigned b) { int lit = 0; for (int i = 0; i < 100; ++i) { run(7); lit += button(b); } return lit > 20 && lit < 80; }
int main(void)
{
    uint8_t s[16];
    /* an ordinary start */
    sim_boot(1); run(100);                              /* 0.3 s */
    check("0.3 s after power-on nothing of dubify runs yet", dubify_ready == 0 && !button(P_HOME));
    run(420);                                           /* 1.5 s after power-on */
    check("1.5 s after power-on the desk is there: the sound core runs, HOME is lit", dubify_ready == 1 && button(P_HOME));
    check("it says how it started: by itself, all four parts", ask(-1, s) == 0 && s[1] == 15 && (s[15] >> 4) == 1 && (s[15] & 15) == 2);
    check("PLAY does not blink", !blinks(P_PLAY));
    check("a division by zero cannot be asked for in a release", ask(DUBIFY_BENCH_DIVIDE, s) == 0 && (run(200), ask(-1, s) == 0) && s[1] == 15 && s[2] == 8);
    /* REC held while switching on */
    sim_boot(1); sim_control(BUTTON, P_REC, 1); run(700);
    check("REC held at power-on: two seconds later nothing of dubify runs", dubify_ready == 0 && !button(P_HOME) && ask(-1, s) == 0 && s[1] == 0 && (s[15] >> 4) == 2);
    check("PLAY blinks: the FM-1 is waiting", blinks(P_PLAY));
    sim_control(BUTTON, P_REC, 0); run(700);
    check("REC let go: it keeps waiting", dubify_ready == 0 && !button(P_HOME));
    check("told to start from outside: the desk is there", ask(15, s) == 0 && (run(520), ask(-1, s) == 0) && s[1] == 15 && dubify_ready == 1 && button(P_HOME));
    /* REC pressed later does nothing of the kind */
    sim_boot(1); run(350); sim_control(BUTTON, P_REC, 1); run(400); sim_control(BUTTON, P_REC, 0); run(100);
    check("REC pressed a second after power-on: the desk starts as usual", dubify_ready == 1 && button(P_HOME));
    printf(failed ? "%d FAILED\n" : "start: ALL OK\n", failed);
    return failed != 0;
}
