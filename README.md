# dubify

**A dub desk for the M-VAVE FM-1.** Free and open.

Play music from your phone over Bluetooth or from a computer over USB, and dub it: kill the bass,
throw the snare into a tape echo, let the echo boil over, kick the spring, fire a siren. One picture
on the screen shows it all. dubify takes the place of the FM-1's groovebox while it is installed.

![the screen](docs/dubify/screen.png)

> **Status: 0.1, beta. It runs on a real FM-1 (picture and sound); not tested through yet.**
> The firmware builds with the official toolchain and passes the SDK's memory checks. Sound, screen
> and panel are tested in M-VAVE's own simulator on a computer, not yet on the device. See
> [docs/dubify/STATUS.md](docs/dubify/STATUS.md) before you install anything.

Deutsch: [LIESMICH.md](LIESMICH.md)

## What it does

- **The music stays the music.** Untouched, a track leaves the FM-1 sample for sample as it came in. Nothing
  colours it until you do; a limiter at the output turns the level down when effects pile up, it does not clip.
- **The deck.** Three kill switches (bass, mids, highs), ONLY keys that leave one band, a sweep filter
  (low-pass to the left, high-pass to the right), a step mode with fixed high-pass steps (SEQ), a phaser.
- **CLEAN.** One switch (GLO) takes every effect away: the music passes dry, kills, hold and filter let
  go, echo and spring fall silent and run empty. Press it again and the desk is back as the knobs were left.
- **The echo.** A tape echo in time with the music (tap the tempo, the more taps the truer; or it follows the
  sequencer). THROW sends the music in while held. What the echo and the spring get is the music without its
  bass, taken before the kills: a whole track comes back as an echo and not as rumble, and with everything
  killed a throw still echoes what you no longer hear. PUSH sends the music into an echo that boils over, HOLD
  takes a piece of the music (one echo time) and keeps it as a loop, or holds the echo that is ringing, CUT mutes
  it for a moment. Turn the time and the pitch bends, like tape.
- **A listening test (this build).** How an echo has to sound on a finished track is being decided by ear.
  SAVE steps through four sounds, the screen says which: 1 the studio's echo under the track, as it was; 2 a
  clear echo, bright, thin, clean and twice as loud, the track left alone (this is what the FM-1 starts with);
  3 the same echo, and the middle of the track steps back a little while it rings; 4 the studio's own echo,
  twice as loud. In 2, 3 and 4 HOLD and PUSH work as described above; in 1 they work on what is in the echo.
- **The spring.** A spring reverb, and a key that kicks it.
- **The machines.** Sirens, drops, lasers, a bank of sixteen effects, a motor siren, a sub boom, a test
  tone and a four-voice reed, always under your fingers.
- **Instead of the groovebox.** dubify is built on M-VAVE's FM1 Open, whose app fills the FM-1's flash
  to within a few hundred bytes. There is no room for the groovebox pages and a dub desk, so dubify
  owns the panel. The sound engine, MIDI and Bluetooth underneath are the official ones.
- **The screen.** A hand-painted speaker. Radius is frequency: bass in the middle (red), mids (gold),
  highs (green). A kill blacks its ring out. The filter closes like an iris. The echo leaves the middle
  as rings, one repeat each, so you see when the tail has gone.

## The lights

Every light means one thing. A dark key or button is off, or does nothing right now.

- Kill keys: lit while that band is out. HOLD: lit while the echo is held. PUSH: flickers while the echo boils.
- NOTE VALUE: lit while the echo keeps time with the tempo. TAP TEMPO: a flash on every beat.
- Page buttons: the page in use. SEL: the filter is on. SEQ: filter in steps. ARP: phaser. GLO: CLEAN.
- OCT- and OCT+: which eight sounds are on the keys.
- PLAY: steady while music arrives over Bluetooth, on the beat while the sequencer runs. PLAY starts and stops
  the sequencer and the MIDI clock. It cannot start the music on the phone: the Bluetooth library of FM1 Open
  has no remote control (AVRCP).

## The sixteen studios

Turn ALGORITHM. Each studio is a way of mixing: its own echo and spring, how hot and how hissy the echo's tape
is, its own machines on the keys and its own paint on the screen. A studio colours the effects and never the
music itself, and it leaves your sends, levels and the phaser switch alone. They are dubify's own takes on schools of dub, from the first desks in Kingston to today;
the names and drawings are dubify's own.

![The sixteen studios](docs/dubify/studios.png)

| Studio | Character |
|---|---|
| BIG KNOB | stepped high-pass, spring crashes, test tones |
| ARK | a worn, hot tape echo and a deep phaser |
| DOORBELL | sound effects thrown over the rhythm |
| MIDNIGHT | sparse and dark |
| FAR EAST | the reed, in a minor key |
| MILITANT | crisp, short echoes, drum synth |
| LAB | clean and wide open, echo explosions, rays |
| DIGITAL | 1985: dry, bright, computerised |
| BRONX | murky, hissing, deep |
| WARRIOR | the sound system: siren and a long, hot echo |
| LOVERS | polished and sweet |
| CRAZY | bright triplet echoes, phasing, effects to the limit |
| NOISE | hard: a distorted echo, a short loud room |
| DEEP | ambient: echoes dissolving in a very long room |
| BERLIN | dub techno: dark echoes, a bed of hiss |
| HALFSTEP | sub weight, space, a dark room |

## The panel

![the panel](docs/dubify/cheatsheet.png)

## Install

There is no release yet, because it has not been tested through on an FM-1: one FM-1 runs it. Every push is built on GitHub; the
results (`dubify.fwsc`, an install page for Chrome or Edge over USB, the build log) are on the
[`ci` branch](../../tree/ci).

Before you install any firmware: back up your work with the firmware you have now. A different firmware
may not read it and may overwrite it. To get back: [The Firmware Hub](https://thefirmwarehub.com/#official)
installs the original V15. If a dubify version does not start or misbehaves, hold REC while switching
the FM-1 on: dubify then stays off, PLAY blinks, and the install page can write another version. (Holding
OCT- at power-on is the rescue mode of the SLOOP and Felucca boot loader, not of dubify.) Coming from SLOOP or Felucca, go back to the original firmware first: they refuse
FM1 Open packages (see [docs/dubify/STATUS.md](docs/dubify/STATUS.md)).

Install page: <https://thomasdehghan.github.io/dubify/dubify-install.html>

## Build and test

Tests on a computer (Linux or macOS, a C compiler, nothing else):

    make -C tests/dubify            # sound core, and the app in the simulator
    make -C tests/dubify film       # the demo film (needs ffmpeg)

The firmware itself builds as FM1 Open does: Windows, JieLi toolchain 2.5.3, `build.bat --package`.
See [docs/FM1-OPEN.md](docs/FM1-OPEN.md). `.github/workflows/firmware.yml` does the same on GitHub.

## Where things are

- `app/dubify/dub.c` the sound core · `ui.c`, `gfx.c` the screen · `dubify.c` the panel
- `app/dubify/desk.c` takes the place of the groovebox pages (`app/screen.c`, kept but not built)
- `app/audio_output.c` where the desk sits in the sound path
- `tests/dubify/` host tests · `tools/dubify/` font and table generators · `docs/dubify/` documents

## Licence and credits

dubify's own code is GPL-3.0-only with the FM1 SDK linking exception, like the app it is built on
([LICENSE.md](LICENSE.md)). The sound engine and radio stack of FM1 Open are M-VAVE's binary SDK with
their own terms ([THIRD_PARTY.md](THIRD_PARTY.md)).

Built on [FM1 Open](https://github.com/m-vave/fm1_open) by M-VAVE. Screen fonts: Bangers and Titan One (SIL Open
Font License 1.1), licence texts in `third_party/dubify-fonts/`.
dubify is not affiliated with M-VAVE. M-VAVE and FM-1 are trademarks of their owners.
