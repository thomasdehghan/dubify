/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "audio_output.h"
#include "fm1_engine_control.h"
#include "fm1_audio_io.h"
#include "dubify/dubify.h"

static unsigned output_gain;
static int32_t usb_pcm[FM1_BLOCK_WORDS] __attribute__((aligned(32)));
static int16_t bluetooth_pcm[FM1_BLOCK_WORDS] __attribute__((aligned(32)));

void fm1_output_reset(void) { output_gain = 0; }
/* dubify: everything the FM-1 plays goes through the desk. The instrument's own
 * tracks, USB audio from a host and Bluetooth music are summed into the deck; the
 * desk's output is what the DAC and the USB recording get. */
static float deck[FM1_BLOCK_WORDS] __attribute__((aligned(32)));
FM1_AUDIO_CODE void fm1_output_mix(int32_t *output)
{
    if (!output) return;
    unsigned target = fm1_engine_output_level();
    if (target > 127U) target = 127U;
    int delta = (int)target - (int)output_gain;
    output_gain = (unsigned)((int)output_gain + (delta > 8 ? 8 : delta < -8 ? -8 : delta));

    uint16_t usb_gain[2] = {0, 0};
    int usb_frames = fm1_usb_audio_read(usb_pcm, FM1_BLOCK_FRAMES, usb_gain);
    int bluetooth = fm1_bluetooth_audio_read(bluetooth_pcm, FM1_BLOCK_FRAMES) == FM1_BLOCK_FRAMES;
    const float q23 = 1.0f / 8388608.0f;
    float left = (float)usb_gain[0] * (q23 / 128.0f), right = (float)usb_gain[1] * (q23 / 128.0f);
    for (unsigned i = 0; i < FM1_BLOCK_WORDS; ++i) {
        float value = (float)output[i] * q23;
        if (usb_frames == FM1_BLOCK_FRAMES) value += (float)usb_pcm[i] * ((i & 1U) ? right : left);
        if (bluetooth) value += (float)bluetooth_pcm[i] * (1.0f / 32768.0f);
        deck[i] = usb_frames == -2 ? 0.0f : value;       /* discard the block if the USB stream resets */
    }
    if (dubify_ready) dub_process(&dubify_dub, deck, deck, FM1_BLOCK_FRAMES);
    const float scale = (float)output_gain * (8388607.0f / 127.0f);
    for (unsigned i = 0; i < FM1_BLOCK_WORDS; ++i) {
        float value = deck[i] * scale;
        output[i] = value > 8388607.0f ? 8388607 : value < -8388608.0f ? -8388608 : (int32_t)value;
    }
    (void)fm1_usb_audio_write(output, FM1_BLOCK_FRAMES);
}
