/* dubify in the official simulator: the CLEAN switch (GLO). One press shuts every
 * send, return and the feedback, lets kills, hold and filter go, and lights the tag;
 * a second press brings the desk back exactly as the knobs were left. */
#include <stdio.h>
#include <string.h>
#include "fm1.h"
#include "dubify/dubify.h"

void sim_boot(unsigned clear);
const float *sim_render(void);
void sim_control(unsigned kind, unsigned index, int value);
const uint16_t *sim_pixels(void);
enum { BUTTON, KEY, TURN };
enum { P_GLO = 7, P_ARP = 10, KNOB1 = 2, KNOB3 = 4, K_KILL_LOW = 0, K_HOLD = 7, K_PUSH = 11 };
static int failed;
static void run(int blocks) { while (blocks-- > 0) (void)sim_render(); }
static void press(unsigned b) { sim_control(BUTTON, b, 1); run(12); sim_control(BUTTON, b, 0); run(12); }
static void tap(unsigned k) { sim_control(KEY, k, 1); run(8); sim_control(KEY, k, 0); run(12); }
static void check(const char *what, int ok) { printf("%s %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; }
static unsigned paper_at(int x, int y) { unsigned c = sim_pixels()[y * 240 + x]; return (c >> 11) > 26 && ((c >> 5) & 63) > 50; }

int main(void)
{
    static const int shut[] = { DUB_P_DECK_ECHO, DUB_P_ECHO_FEEDBACK, DUB_P_DECK_REV, DUB_P_ECHO_LEVEL, DUB_P_REV_DECAY,
                                DUB_P_REV_LEVEL, DUB_P_PHASER, DUB_P_MACH_ECHO, DUB_P_MACH_REV };
    float before[DUB_P_COUNT], *par = dubify_dub.par;
    sim_boot(1); run(40);
    sim_control(TURN, KNOB1, 4); sim_control(TURN, KNOB3, 2); run(20);      /* echo send and feedback up */
    press(P_ARP);                                                           /* the phaser on */
    tap(K_KILL_LOW); tap(K_HOLD);                                           /* a latched kill, a latched hold */
    run(700);                                                               /* past the words, about two seconds */
    memcpy(before, par, sizeof before);
    check("before: the echo send is up, the bass is killed, the phaser is in",
          before[DUB_P_DECK_ECHO] > 0.2f && before[DUB_P_DECK_LOW] == 0.0f && before[DUB_P_PHASER] > 0.0f);

    press(P_GLO); run(700);
    int dry = 1;
    for (unsigned i = 0; i < sizeof shut / sizeof *shut; ++i) dry &= par[shut[i]] == 0.0f;
    check("CLEAN: every send, return, the feedback and the phaser are shut", dry);
    check("CLEAN: the kill has let go and the filter is off", par[DUB_P_DECK_LOW] == 1.0f && par[DUB_P_DECK_FILTER] == 0.0f);
    check("CLEAN: the deck level is untouched", par[DUB_P_DECK_LEVEL] == before[DUB_P_DECK_LEVEL]);
    check("CLEAN: the tag is on the screen", paper_at(120, 8) || paper_at(70, 20) || paper_at(170, 20));
    tap(K_PUSH); sim_control(TURN, KNOB1, 5); run(20);
    check("CLEAN: PUSH and the send knob do not open the echo", par[DUB_P_DECK_ECHO] == 0.0f && par[DUB_P_ECHO_FEEDBACK] == 0.0f);

    press(P_GLO); run(700);
    check("again: the sends and the feedback are back, with the knob turn made meanwhile",
          par[DUB_P_DECK_ECHO] > before[DUB_P_DECK_ECHO] && par[DUB_P_ECHO_FEEDBACK] == before[DUB_P_ECHO_FEEDBACK] &&
          par[DUB_P_ECHO_LEVEL] == before[DUB_P_ECHO_LEVEL] && par[DUB_P_REV_LEVEL] == before[DUB_P_REV_LEVEL] &&
          par[DUB_P_PHASER] == before[DUB_P_PHASER]);
    check("again: the kill stays let go", par[DUB_P_DECK_LOW] == 1.0f);
    check("again: the tag is gone", !(paper_at(120, 8) && paper_at(70, 20) && paper_at(170, 20)));
    printf(failed ? "%d FAILED\n" : "CLEAN switch: ALL OK\n", failed);
    return failed != 0;
}
