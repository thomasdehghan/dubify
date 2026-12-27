# dubify 0.1: what is tested and what is not

## Tested
- **It builds.** GitHub builds the firmware with the JieLi toolchain 2.5.3 on every push
  (`.github/workflows/firmware.yml`). The SDK's own checks pass: the image is 448,560 bytes of the
  453,921 the layout allows, the heap left at run time is 167 KB (the SDK asks for at least 48 KB),
  the sound code sits in RAM, Bluetooth and USB are linked. The official app alone is 453,640 bytes,
  which is why dubify cannot sit next to the groovebox pages.
- **It installs and starts on a real FM-1** (26 Dec 2026, a newer unit, coming from M-VAVE's original
  V15, with the install page in Chrome). After the update the FM-1 answers over USB as `FM-1_8382101`
  with the build hash of this package. The speaker picture shows, the keys make sound, and
  music from a phone arrives over Bluetooth. Nothing beyond that has been checked on the device yet.
- **The way of the music** (`make -C tests/dubify path`): a loud, flat-topped track comes in as Bluetooth
  audio in the simulator. Untouched it leaves to the last step of the 24-bit output (in a studio with tape
  hiss, but for the hiss, 72 dB down), and the echo of a whole track carries its bass 55 dB below its middle.
- **Sound core** (`app/dubify/dub.c`): 42 measurements on a computer. Kills, filter, echo timing, boiling
  over stays bounded, hold, cut, push, spring decay, phaser, every machine sound. `make -C tests/dubify core`
- **The app in M-VAVE's simulator**: the firmware's own app code on a computer. A script plays keys,
  buttons and knobs, a riddim comes in as Bluetooth audio. Sound and screen are recorded.
  `make -C tests/dubify show`
- **The screen** follows the distance from the centre without a table; the result is identical, pixel
  for pixel, to the table it replaced.

- **Starting, and not starting** (27 Dec 2026, on the device): dubify starts by itself about a second
  after power-on, after an update and after switching off and on. With REC held while switching on it
  stays off, PLAY blinks, and the FM-1 is reachable over USB. Over more than half an hour with music from
  a phone and the desk in use, one audio block of 2.9 ms was dropped.
- **Three builds that never started, and why** (27 Dec 2026): see the changelog. A float division by zero
  stops an FM-1; nothing on a computer shows it unless floating-point traps are switched on, which the
  tests now do.

## Not tested yet on the FM-1
One FM-1 runs it. Open points, most likely first:

1. **The desk itself.** Picture, sound and Bluetooth music are there. USB audio, the kills, the echo,
   the spring, the knob pages and the lights have not been gone through one by one.
2. **The newer flash chip.** FM-1s since autumn 2026 have a different flash chip. The firmware starts
   on such a unit. Whether settings survive power-off there is not known.
3. **Processing time.** The desk runs in the audio interrupt after the engine's own render. Not measured.
4. **Screen speed.** The speaker is redrawn up to twenty times a second. Not measured on the device.
5. **Encoders.** PRESETS and ALGORITHM are taken to be encoder 6 and encoder 1. If they are swapped on
   the device, swap `E_PRESETS` and `E_ALGORITHM` in `app/dubify/dubify.c`.
6. **Bluetooth.** Pairing a phone and playing music works. Reconnecting after power-off and Bluetooth
   MIDI are untested.
7. **What is left of the engine.** The official sound engine, MIDI and projects are still linked.
   Notes arriving by MIDI should play its instruments through the desk, and PLAY should start the
   pattern stored in the device. Neither has been tried. dubify has no page for Bluetooth MIDI pairing.
8. **Installing and leaving.** Work saved by another firmware may not survive.
   - From SLOOP 2.8.5 (first try on a real FM-1, 26 Dec 2026): **refused, safely.** SLOOP and Felucca
     only accept a package whose flash head equals their own; FM1 Open packages have a different head.
     The install page reports "The device stopped requesting data" and SLOOP carries on unharmed.
     The same page's "Restore original V15" is refused by SLOOP too.
   - The Firmware Hub's "Back to official V15" was refused by SLOOP at first as well ("the device
     stopped after 4 requests: nothing was written"). Why: for a package that uses M-VAVE's update
     loader, SLOOP compares the first 16 KB of the package's flash image with what is in the FM-1 and
     refuses if they differ (`firmware/src/ota.c` in SLOOP).
   - **What worked:** back to M-VAVE's original V15 first, then from V15 to dubify with the install
     page (Device update, Enable force flash and reconnect, Force flash). About half a minute.
   - Going back from dubify to V15 or to another firmware has not been tried.
9. **The emulator.** [fm1-emulator](https://github.com/simonjohansson/fm1-emulator) runs `.fwsc` files on
   a computer. dubify has not been tried in it.

## Before a release
Go through the list above on a real FM-1 (both flash chips if possible), and only then tag a release
and submit to The Firmware Hub.
