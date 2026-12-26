/* Checks, in the official simulator, that OCT- and OCT+ together hand the panel from
 * the desk to the groovebox and back, and that the groovebox still draws its own page. */
#include "fm1.h"
#include <stdio.h>
#include <string.h>
void sim_boot(unsigned clear);
const float *sim_render(void);
void sim_control(unsigned kind, unsigned index, int value);
const uint16_t *sim_pixels(void);
static uint16_t desk[240 * 240], groove[240 * 240], again[240 * 240];
static void run(int blocks) { while (blocks--) (void)sim_render(); }
static void both(void)
{
    sim_control(0, 0, 1); sim_control(0, 1, 1); run(40);
    sim_control(0, 0, 0); sim_control(0, 1, 0); run(400);
}
static long differ(const uint16_t *a, const uint16_t *b)
{
    long n = 0;
    for (int i = 0; i < 240 * 240; ++i) n += a[i] != b[i];
    return n;
}
int main(void)
{
    sim_boot(1);
    run(400); memcpy(desk, sim_pixels(), sizeof desk);
    both(); memcpy(groove, sim_pixels(), sizeof groove);
    both(); run(400); memcpy(again, sim_pixels(), sizeof again);
    long a = differ(desk, groove), b = differ(desk, again), c = differ(groove, again);
    printf("desk vs groovebox: %ld pixels differ; desk vs desk again: %ld; groovebox vs desk again: %ld\n", a, b, c);
    FILE *f = fopen("build/dubify/groovebox.ppm", "wb");
    if (f) {
        fprintf(f, "P6\n240 240\n255\n");
        for (int i = 0; i < 240 * 240; ++i) { unsigned p = groove[i]; fputc((int)((p >> 11) << 3), f); fputc((int)(((p >> 5) & 63) << 2), f); fputc((int)((p & 31) << 3), f); }
        fclose(f);
    }
    int ok = a > 20000 && c > 20000 && b < a / 2;   /* the desk is never quite still, so "again" is close, not equal */
    printf("%s\n", ok ? "ok: the panel changes hands both ways" : "FAIL");
    return !ok;
}
