# dubify 0.1: what is tested and what is not

## Tested, on a computer
- **Sound core** (`app/dubify/dub.c`): 31 measurements. Kills, filter, echo timing, boiling over stays
  bounded, hold, cut, push, spring decay, phaser, every machine sound. `make -C tests/dubify core`
- **The whole app in M-VAVE's simulator**: the firmware's own app code with dubify hooked in. A script
  plays keys, buttons and knobs, a riddim comes in as Bluetooth audio. Sound and screen are recorded.
  `make -C tests/dubify show`
- **Desk and groovebox**: OCT- and OCT+ together hand the panel over and back, the groovebox still draws
  its own page. `make -C tests/dubify switch`
- **The screen** draws the same picture in 16-row bands as in one piece.
- **Compiles** with the web build's strict flags, and for a generic 32-bit target with the device's options.

## Not tested: everything on the FM-1 itself
Nobody has built this with the JieLi toolchain or run it on an FM-1 yet. Open points, most likely first:

1. **RAM.** dubify adds about 100 KB (the echo's tape is 52 KB of it, the sound core's code runs from RAM
   as the SDK asks, about 16 KB). Whether FM1 Open has that much free is unknown. If the link fails:
   lower `DUB_ECHO_MAX` in `app/dubify/dub.h` first.
2. **Flash.** About 95 KB more (fonts 25 KB, polar tables 43 KB). If it does not fit: the polar tables
   can be halved by symmetry.
3. **Processing time.** The desk runs in the audio interrupt after the instrument's own render. With all
   eight tracks busy it may overrun; FM1 Open then shows AUDIO OVERLOAD. Not measured.
4. **Screen speed.** The speaker is redrawn up to twenty times a second. Not measured on the device.
5. **Encoders.** PRESETS and ALGORITHM are taken to be encoder 6 and encoder 1. If they are swapped on
   the device, swap `E_PRESETS` and `E_ALGORITHM` in `app/dubify/dubify.c`.
6. **Bluetooth.** The desk asks the SDK for Bluetooth audio at start. Pairing and playback are untested.
7. **Installing and leaving.** From the original V15, from another firmware, and back again.
8. **The GitHub build** (`.github/workflows/firmware.yml`) has never run. The silent install of the
   JieLi toolchain is a guess.

## Before a release
Build it, install it on a real FM-1 (both flash chips if possible), go through the list above, and only
then tag a release and submit to The Firmware Hub.
