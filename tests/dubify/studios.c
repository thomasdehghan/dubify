/* dubify in the official simulator: the sixteen studios (ALGORITHM). Each turn moves one
 * studio on, sets its character and leaves the performance alone; sixteen turns come
 * back to the start; every studio plays without a bad sample. */
#include <stdio.h>
#include <string.h>
#include "fm1.h"
#include "dubify/dubify.h"

void sim_boot(unsigned clear);
const float *sim_render(void);
void sim_control(unsigned kind, unsigned index, int value);
enum { BUTTON, KEY, TURN };
enum { ALGORITHM = 1, KNOB1 = 2, K_SOUND = 14, K_THROW = 6 };
static int failed;
static long bad; static float peak;
static void run(int blocks)
{
    while (blocks-- > 0) {
        const float *o = sim_render();
        for (int i = 0; i < 2 * FM1_BLOCK_FRAMES; ++i) { float v = o[i]; if (!(v == v) || v > 1.0f || v < -1.0f) ++bad; if (v > peak) peak = v; if (-v > peak) peak = -v; }
    }
}
static void check(const char *what, int ok) { printf("%s %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; }

int main(void)
{
    float first[DUB_P_COUNT], *par = dubify_dub.par, seen[16][3];
    int distinct = 1, touched = 0;
    sim_boot(1); run(40);
    sim_control(TURN, KNOB1, 16); run(20);                         /* the echo send up: a performance setting */
    memcpy(first, par, sizeof first);
    check("at power-on: the home studio, a hot tape echo with wow; the music itself not driven, the phaser off",
          first[DUB_P_ECHO_WOW] > 0.5f && first[DUB_P_ECHO_DRIVE] > 0.3f && first[DUB_P_DRIVE] == 0.0f && first[DUB_P_PHASER] == 0.0f);
    for (int k = 0; k < 16; ++k) {
        sim_control(TURN, ALGORITHM, 1); run(30);
        seen[k][0] = par[DUB_P_ECHO_TONE]; seen[k][1] = par[DUB_P_REV_DECAY]; seen[k][2] = par[DUB_P_ECHO_DRIVE] + par[DUB_P_HISS];
        if (par[DUB_P_DRIVE] != 0.0f || par[DUB_P_DECK_ECHO] != first[DUB_P_DECK_ECHO] || par[DUB_P_DECK_LOW] != 1.0f) touched = 1;
        for (int j = 0; j < k; ++j)
            if (seen[j][0] == seen[k][0] && seen[j][1] == seen[k][1] && seen[j][2] == seen[k][2]) distinct = 0;
        sim_control(KEY, K_SOUND, 1); sim_control(KEY, K_THROW, 1); run(120);       /* a sound, thrown into the echo */
        sim_control(KEY, K_SOUND, 0); sim_control(KEY, K_THROW, 0); run(400);
        if (k == 14) check("fifteen turns on: the echo send is where the knob left it", par[DUB_P_DECK_ECHO] == first[DUB_P_DECK_ECHO]);
    }
    check("sixteen studios, no two with the same character", distinct);
    check("no studio drives the music, moves a send or a kill: it colours the effects only", !touched);
    {
        /* the middle and the top of the music may still be stepping back for the last echo
         * (dubify.c, make_room): that is the desk at work, not the studio */
        float now[DUB_P_COUNT];
        memcpy(now, par, sizeof now);
        now[DUB_P_DECK_MID] = first[DUB_P_DECK_MID]; now[DUB_P_DECK_HIGH] = first[DUB_P_DECK_HIGH];
        check("sixteen turns: back in the home studio", memcmp(first, now, sizeof first) == 0);
    }
    printf("     peak %.3f, bad samples %ld\n", peak, bad);
    check("every studio plays clean: no sample out of range", bad == 0 && peak > 0.05f);
    printf(failed ? "%d FAILED\n" : "studios: ALL OK\n", failed);
    return failed != 0;
}
