# dubify

**A dub desk for the M-VAVE FM-1.** Free and open.

Everything the FM-1 plays runs through the desk: its own eight tracks, music from your phone over
Bluetooth, audio from a computer over USB. Kill the bass, throw the snare into a tape echo, let the
echo boil over, kick the spring, fire a siren. One picture on the screen shows it all.

![the screen](docs/dubify/screen.png)

> **Status: 0.1, beta, not yet tested on a real FM-1.**
> Sound, screen and panel run and are tested in M-VAVE's own simulator on a computer.
> Nobody has measured yet whether it fits the FM-1's memory and processing time. See
> [docs/dubify/STATUS.md](docs/dubify/STATUS.md) before you install anything.

Deutsch: [LIESMICH.md](LIESMICH.md)

## What it does

- **The deck.** Three kill switches (bass, mids, highs), ONLY keys that leave one band, a sweep filter
  (low-pass to the left, high-pass to the right), a Big Knob mode with fixed high-pass steps, a phaser.
- **The echo.** A tape echo in time with the music (tap the tempo, or it follows the sequencer). THROW sends
  the music in while held. PUSH makes it boil over, HOLD keeps the loop, CUT mutes it for a moment.
  Turn the time and the pitch bends, like tape.
- **The spring.** A spring reverb, and a key that kicks it.
- **The machines.** Sirens, drops, lasers, a bank of sixteen effects, a motor siren, a sub boom, a test
  tone and a four-voice reed, always under your fingers.
- **The groovebox underneath.** dubify is built on M-VAVE's FM1 Open. Its eight-track groovebox is still
  there (OCT- and OCT+ together switch), keeps playing, and runs through the desk. Make a riddim on the
  FM-1 and dub it on the FM-1.
- **The screen.** A hand-painted speaker. Radius is frequency: bass in the middle (red), mids (gold),
  highs (green). A kill blacks its ring out. The filter closes like an iris. The echo leaves the middle
  as rings, one repeat each, so you see when the tail has gone.

## The panel

![the panel](docs/dubify/cheatsheet.png)

## Install

There is no release yet. When there is one it will be a single `.fwsc` file and an install page that
works in Chrome or Edge over USB. M-VAVE's Workbench puts the original firmware back:
<https://open.m-vave.com/fm1-workbench>.

## Build and test

Tests on a computer (Linux or macOS, a C compiler, nothing else):

    make -C tests/dubify            # sound core, simulator, desk <-> groovebox
    make -C tests/dubify film       # the demo film (needs ffmpeg)

The firmware itself builds as FM1 Open does: Windows, JieLi toolchain 2.5.3, `build.bat --package`.
See [docs/FM1-OPEN.md](docs/FM1-OPEN.md). `.github/workflows/firmware.yml` tries the same on GitHub.

## Where things are

- `app/dubify/dub.c` the sound core · `ui.c`, `gfx.c` the screen · `dubify.c` the panel
- `app/audio_output.c`, `app/screen.c` the two places where dubify hooks into FM1 Open
- `tests/dubify/` host tests · `tools/dubify/` font and table generators · `docs/dubify/` documents

## Licence and credits

dubify's own code is GPL-3.0-only with the FM1 SDK linking exception, like the app it is built on
([LICENSE.md](LICENSE.md)). The sound engine and radio stack of FM1 Open are M-VAVE's binary SDK with
their own terms ([THIRD_PARTY.md](THIRD_PARTY.md)).

Built on [FM1 Open](https://github.com/m-vave/fm1_open) by M-VAVE. Screen fonts: Bangers and Titan One (SIL Open
Font License 1.1) and Permanent Marker (Apache License 2.0), licence texts in `third_party/dubify-fonts/`.
dubify is not affiliated with M-VAVE. M-VAVE and FM-1 are trademarks of their owners.
