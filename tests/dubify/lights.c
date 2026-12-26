/* dubify in the official simulator: the lights. Every light means one thing and follows
 * the state of the desk. */
#include <stdio.h>
#include "fm1.h"

void sim_boot(unsigned clear);
const float *sim_render(void);
void sim_control(unsigned kind, unsigned index, int value);
const uint8_t *sim_state(void);
enum { BUTTON, KEY, TURN };
enum { P_OCT_DOWN, P_OCT_UP, P_FX, P_SEL, P_ENV, P_LFO, P_EDIT, P_GLO, P_HOME, P_SAVE, P_ARP, P_SEQ, P_PLAY, P_REC };
enum { SELECT = 0, K_KILL_LOW = 0, K_THROW = 6, K_NOTE = 8, K_TAP = 10 };
static int failed;
static void run(int blocks) { while (blocks-- > 0) (void)sim_render(); }
static int button(unsigned b) { return sim_state()[168 + b]; }
static int key(unsigned k) { return sim_state()[168 + 14 + k]; }
static void press(unsigned b) { sim_control(BUTTON, b, 1); run(12); sim_control(BUTTON, b, 0); run(12); }
static void tap(unsigned k) { sim_control(KEY, k, 1); run(8); sim_control(KEY, k, 0); run(12); }
static void check(const char *what, int ok) { printf("%s %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; }
/* how often a light is on over about two seconds */
static int share(int is_key, unsigned index)
{
    int on = 0;
    for (int i = 0; i < 100; ++i) { run(7); on += is_key ? key(index) : button(index); }
    return on;
}

int main(void)
{
    sim_boot(1); run(60);
    check("at power-on: HOME and OCT- lit; SEL, GLO, ARP, SEQ, OCT+, SAVE, REC dark",
          button(P_HOME) && button(P_OCT_DOWN) && !button(P_SEL) && !button(P_GLO) && !button(P_ARP) && !button(P_SEQ) &&
          !button(P_OCT_UP) && !button(P_SAVE) && !button(P_REC));
    check("NOTE VALUE lit: the echo keeps time", key(K_NOTE));
    int t = share(1, K_TAP);
    check("TAP TEMPO flashes on the beat: mostly dark, never still", t > 5 && t < 50);
    check("PLAY dark: no music over Bluetooth, the sequencer stopped", share(0, P_PLAY) == 0);
    tap(K_KILL_LOW); run(20);
    check("a kill tapped: its key stays lit", key(K_KILL_LOW));
    sim_control(TURN, SELECT, 3); run(20);
    check("the filter turned: SEL lights", button(P_SEL));
    press(P_SEL); run(20);
    check("SEL pressed: the filter is off, SEL dark", !button(P_SEL));
    press(P_OCT_UP); run(10);
    check("OCT+: the second eight sounds, OCT+ lit and OCT- dark", button(P_OCT_UP) && !button(P_OCT_DOWN));
    press(P_GLO); run(20);
    sim_control(KEY, K_THROW, 1); run(20);
    check("CLEAN: GLO lit, the kill let go and dark, THROW held but dark (it does nothing now)",
          button(P_GLO) && !key(K_KILL_LOW) && !key(K_THROW));
    sim_control(KEY, K_THROW, 0); press(P_GLO); run(20);
    sim_control(KEY, K_THROW, 1); run(20);
    check("CLEAN off: THROW lights while held", !button(P_GLO) && key(K_THROW));
    sim_control(KEY, K_THROW, 0);
    press(P_PLAY); run(40);
    t = share(0, P_PLAY);
    check("PLAY pressed: the sequencer runs, PLAY blinks on the beat", t > 25 && t < 75);
    printf(failed ? "%d FAILED\n" : "lights: ALL OK\n", failed);
    return failed != 0;
}
