/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* dubify: the sound core of a dub desk for the M-VAVE FM-1.
 *
 * One external stereo deck (music from Bluetooth or USB) with a three-band
 * kill isolator and a sweep filter, a set of dub "machines" (sirens, drops,
 * zaps, a reed, a bank of sixteen effects, a motor siren, a spring crash and
 * a test tone), a tape echo that can boil over, and a spring reverb.
 *
 * Written from scratch. No libm, no allocation, single precision only.
 * Block size and rate match the FM-1 (44.1 kHz, 128 frames). The echo and the
 * spring run at half rate: both are dark by nature, and it halves their RAM.
 */
#ifndef DUB_H
#define DUB_H
#include <stdint.h>

#define DUB_SR        44100
#define DUB_FX_SR     22050
#define DUB_ECHO_MAX  26464      /* 1.2 s at the FX rate, plus guard: 52 KB of the FM-1's RAM */
#define DUB_VOICES    4          /* effect voices */
#define DUB_REEDS     4          /* reed (melodica-like) voices */
#define DUB_AP_STAGES 40         /* dispersion stages per spring */
#define DUB_SPRING_MAX 960        /* the longer spring is 904 */
#define DUB_LOOKAHEAD  48         /* the limiter sees 1.1 ms ahead */
#define DUB_RESERVE    20

enum dub_param {
    DUB_P_DECK_LEVEL,   /* 0..1 */
    DUB_P_DECK_LOW,     /* 0 kill .. 1 unity */
    DUB_P_DECK_MID,
    DUB_P_DECK_HIGH,
    DUB_P_DECK_FILTER,  /* -1 low-pass .. 0 off .. +1 high-pass */
    DUB_P_DECK_ECHO,    /* send: taken after the sweep filter and before the kills, without the bass */
    DUB_P_DECK_REV,     /* send, the same tap */
    DUB_P_MACH_LEVEL,
    DUB_P_MACH_ECHO,
    DUB_P_MACH_REV,
    DUB_P_ECHO_TIME,    /* seconds, 0.03..1.19 */
    DUB_P_ECHO_FEEDBACK,/* 0..1.4; 1 is where it stops dying away, above it boils over */
    DUB_P_ECHO_TONE,    /* 0 dark .. 1 bright */
    DUB_P_ECHO_WOW,     /* 0..1 */
    DUB_P_ECHO_LEVEL,
    DUB_P_ECHO_TO_REV,  /* echo into the spring */
    DUB_P_REV_DECAY,    /* 0..1 */
    DUB_P_REV_TONE,     /* 0..1 */
    DUB_P_REV_LEVEL,
    DUB_P_MASTER,
    DUB_P_PHASER,       /* 0 off .. 1 deep: a four-stage phaser on the deck */
    DUB_P_DRIVE,        /* 0 clean .. 1 hard: the music pushed, bass and middle each on their own, at even loudness */
    DUB_P_HISS,         /* 0..1: tape noise in the echo and the spring */
    DUB_P_ECHO_DRIVE,   /* 0 clean .. 1 hard: how hot the echo's tape is recorded; the music itself stays clean */
    DUB_P_COUNT
};

enum dub_machine {
    DUB_M_SIREN,   /* held; variants 0..3: hi-lo, wail, whoop, fall */
    DUB_M_DROP,    /* one-shot drum-synth drop; variants 0..3 */
    DUB_M_ZAP,     /* one-shot laser; variants 0..3 */
    DUB_M_BANK,    /* sixteen effects, variant 0..15 */
    DUB_M_MOTOR,   /* 0: motor siren, rises while held, falls after; 1: sub boom */
    DUB_M_CRASH,   /* a kick to the spring */
    DUB_M_TONE,    /* test tone, variant = semitones above 1 kHz */
    DUB_M_COUNT
};
enum { DUB_K_PITCH, DUB_K_RATE, DUB_K_DEPTH, DUB_KNOBS };

enum { DUB_MT_LOW, DUB_MT_MID, DUB_MT_HIGH, DUB_MT_ECHO, DUB_MT_SPRING, DUB_MT_MACHINES, DUB_METERS };

typedef struct { float b0, b1, b2, a1, a2; } dub_bq;
typedef struct { float z1, z2; } dub_bqs;
typedef struct { float cur, step, target; } dub_ramp;

typedef struct {
    uint8_t on, gate, wave, lfo_shape, oneshot, motor, machine, variant;
    float ph, inc, inc_step;
    float lfo_ph, lfo_inc, lfo_depth, sh;
    float p, p_end, p_low, p_coef, p_coef_rel;
    float env, env_step, atk, rel, dec;
    float noise, nz, nz_c, lp, lp_c, gain;
} dub_voice;

typedef struct {
    uint8_t on, gate, note;
    float ph, inc, inc_eff, env, env_step, vib, age, breath, lp, lp2;
} dub_reed_voice;

typedef struct {
    float v[DUB_AP_STAGES][4];      /* stretched all-pass states */
    float line[DUB_SPRING_MAX];
    float damp, fb, out1, out2;
    int w, len, k, ap;
} dub_spring;

typedef struct dub {
    /* parameters */
    float par[DUB_P_COUNT];
    float knob[DUB_M_COUNT][DUB_KNOBS];
    uint8_t hold, throw_on, cut, push;
    /* triggers posted by the control task, taken by the audio side at the next block */
    struct { uint8_t kind, a, b, on; } queue[32];
    volatile uint8_t q_write, q_read;
    /* smoothed gains */
    dub_ramp g_deck, g_low, g_mid, g_high, g_dsend, g_drev;
    dub_ramp g_mach, g_msend, g_mrev, g_echo, g_rev, g_master, g_e2r, g_phaser, g_iso;
    float ph_z[2][4], ph_fb[2], ph_a[2], ph_lfo;
    float drv;                      /* drive, smoothed */
    /* the sends: what the echo and the spring get from the music */
    dub_bq send_hp;
    dub_bqs s_send;
    float send_lp;
    /* the limiter at the output */
    float lim_l[DUB_LOOKAHEAD], lim_r[DUB_LOOKAHEAD], lim_env, lim_g;
    unsigned lim_pos, lim_hold;
    /* deck */
    dub_bq lp1, hp1, lp2, hp2, ap2;
    dub_bqs s_lp1[2][2], s_hp1[2][2], s_lp2[2][2], s_hp2[2][2], s_ap2[2];
    float f_cur, f_mix, f_a1, f_a2, f_a3, f_k, f_ic1[2], f_ic2[2];
    uint8_t f_hp;
    /* machines */
    dub_voice voice[DUB_VOICES];
    dub_reed_voice reed[DUB_REEDS];
    unsigned next_voice, tick, rng;
    float crash, crash_gain, crash_lp;
    /* half-rate FX bus */
    float eb[8], rb[8];
    unsigned bpos;
    float ret_e[2], ret_l[2], ret_r[2];
    /* echo */
    int16_t tape[DUB_ECHO_MAX];
    int ew;
    float e_delay, e_fb, e_hp, e_hp2, e_lp1, e_lp2, e_wow, e_flut;
    int hold_d;
    uint8_t holding;
    /* spring */
    dub_spring spring[2];
    float r_hp, r_olp[2], r_olp2[2];
    /* meters: peaks since the last dub_meters() */
    float meter[DUB_METERS];
    /* Not used. It keeps this structure, and with it the FM-1's memory behind it, the size
     * it has in the firmware that is confirmed on a real FM-1 (see RAMLAYOUT). When
     * fields are added above, take the same number of bytes away here. */
    uint8_t reserve[DUB_RESERVE];
} dub_t;

void dub_init(dub_t *d);
void dub_send_corner(dub_t *d, float hz);          /* where the sends begin: 280 Hz at the start */
void dub_set(dub_t *d, int param, float value);
void dub_knob(dub_t *d, int machine, int knob, float value);       /* 0..1 */
/* dub_fx and dub_reed may be called from another task or core than dub_process:
 * they only post; the sound starts at the next block. */
void dub_fx(dub_t *d, int machine, int variant, int on);
void dub_reed(dub_t *d, int midi_note, int on);
void dub_hold(dub_t *d, int on);    /* the echo keeps what it has */
void dub_cut(dub_t *d, int on);     /* the echo's return muted while held; the loop keeps running */
void dub_push(dub_t *d, int on);    /* the feedback pushed over the edge while held */
void dub_throw(dub_t *d, int on);   /* the deck thrown into the echo while held */
/* in may be NULL (no external music). in and out are interleaved L/R, -1..1.
 * frames must be even. in and out may be the same buffer. */
void dub_process(dub_t *d, const float *in, float *out, int frames);
/* Peak levels since the last call (for the screen): three deck bands after the
 * kills, echo return, spring return, machines. Clears them. */
void dub_meters(dub_t *d, float out[DUB_METERS]);
#endif
