# dubify 0.1: what is tested and what is not

## Tested
- **It builds.** GitHub builds the firmware with the JieLi toolchain 2.5.3 on every push
  (`.github/workflows/firmware.yml`). The SDK's own checks pass: the image is 448,560 bytes of the
  453,921 the layout allows, the heap left at run time is 167 KB (the SDK asks for at least 48 KB),
  the sound code sits in RAM, Bluetooth and USB are linked. The official app alone is 453,640 bytes,
  which is why dubify cannot sit next to the groovebox pages.
- **Sound core** (`app/dubify/dub.c`): 31 measurements on a computer. Kills, filter, echo timing, boiling
  over stays bounded, hold, cut, push, spring decay, phaser, every machine sound. `make -C tests/dubify core`
- **The app in M-VAVE's simulator**: the firmware's own app code on a computer. A script plays keys,
  buttons and knobs, a riddim comes in as Bluetooth audio. Sound and screen are recorded.
  `make -C tests/dubify show`
- **The screen** follows the distance from the centre without a table; the result is identical, pixel
  for pixel, to the table it replaced.

## Not tested: everything on the FM-1 itself
Nobody has run this on an FM-1 yet. Open points, most likely first:

1. **Does it start.** A firmware that builds can still hang at power-on. Recovery: hold OCT- while
   switching on, then install another firmware.
2. **The newer flash chip.** FM-1s since autumn 2026 have a different flash chip. Whether the FM1 Open
   SDK this is built on writes to it is not known here. If it does not, settings are lost at power-off
   and later updates can fail until the firmware is replaced through download mode.
3. **Processing time.** The desk runs in the audio interrupt after the engine's own render. Not measured.
4. **Screen speed.** The speaker is redrawn up to twenty times a second. Not measured on the device.
5. **Encoders.** PRESETS and ALGORITHM are taken to be encoder 6 and encoder 1. If they are swapped on
   the device, swap `E_PRESETS` and `E_ALGORITHM` in `app/dubify/dubify.c`.
6. **Bluetooth.** The desk asks the SDK for Bluetooth audio at start. Pairing and playback are untested.
7. **What is left of the engine.** The official sound engine, MIDI and projects are still linked.
   Notes arriving by MIDI should play its instruments through the desk, and PLAY should start the
   pattern stored in the device. Neither has been tried. dubify has no page for Bluetooth MIDI pairing.
8. **Installing and leaving.** Work saved by another firmware may not survive.
   - From SLOOP 2.8.5 (first try on a real FM-1, 26 Dec 2026): **refused, safely.** SLOOP and Felucca
     only accept a package whose flash head equals their own; FM1 Open packages have a different head.
     The install page reports "The device stopped requesting data" and SLOOP carries on unharmed.
     The same page's "Restore original V15" is refused by SLOOP too.
   - The Firmware Hub's "Back to official V15" was refused by the same FM-1 as well ("the device stopped
     after 4 requests: nothing was written").
   - Why: for a package that uses M-VAVE's update loader, SLOOP compares the first 16 KB of the package's
     flash image (boot loader and configuration) with what is in the FM-1 and refuses if they differ
     (`firmware/src/ota.c` in SLOOP). This FM-1 is a newer unit; its head matches neither the V15 file
     nor FM1 Open's. SLOOP's own way back is M-VAVE's M-UPGRADE with the official V16.
   - **Open question, and it matters:** an FM1 Open package writes its own head. Whether that head
     starts a newer FM-1 (UC25HQ80 flash chip) is not known. Until it is, do not force dubify onto a
     newer unit by any other route.
9. **The emulator.** [fm1-emulator](https://github.com/simonjohansson/fm1-emulator) runs `.fwsc` files on
   a computer. dubify has not been tried in it.

## Before a release
Install it on a real FM-1 (both flash chips if possible), go through the list above, and only then tag
a release and submit to The Firmware Hub.
