# Changelog

## 0.1 (beta)
- The desk: three kills, ONLY keys, sweep filter, Big Knob, phaser.
- The echo: tape echo with tap tempo and note values, THROW, PUSH, HOLD, CUT.
- The spring, and CRASH.
- The machines: siren, drop, zap, bank of sixteen, motor siren, sub boom, tone, reed. Six kits.
- The screen: the speaker.
- Music over Bluetooth and USB, and the engine underneath, run through the desk.
- dubify owns the panel. The official app fills the flash, so the groovebox pages are not built.
- Builds on GitHub with the official toolchain: 448,560 of 453,921 bytes.
- The name is written dubify, in lower case, everywhere, with its own lettering on the screen.
- First run on a real FM-1 (26 Dec 2026): picture, sound and Bluetooth music work.
- Larger type after that first run: nothing on the screen is smaller than 22 pixels any more, knob
  names and values are 32 pixels, a page button shows a full card with what the four knobs do.
- CLEAN on GLO: one switch takes every effect away (sends, returns, feedback, phaser, kills, hold,
  filter); pressed again, the desk is back as the knobs were left. Lit button, CLEAN tag on the screen.
- The tempo in the face of the name (Titan One, gold). Fonts stored with 2 bits a pixel: 7.5 KB of flash back.
- Sixteen studios on ALGORITHM (it chose the kit before): each sets the echo, the spring, drive and tape hiss,
  the machines on the keys and the paint on the screen. Two new sound parameters, drive and hiss; DRIVE is
  knob 4 on the MIX page. The controller is compiled for size.
- Handling, after the first hours on the device: a slow click of a knob is exactly one step and the number
  on the screen moves by one; quick clicks run (up to seven steps each), so half a turn crosses the range.
  Before, a full sweep took three turns. The same for the filter and the tempo. Turning a knob puts the page
  card away at once. The tempo has its own banner in BPM, the echo time reads in milliseconds. A kill or HOLD
  key counts as a tap for 350 ms (was 250). OCT and PLAY say what they did.
- Words: a key shows its own name (THROW, PUSH), a kill says which band (NO BASS, NO MIDS, NO HIGHS), the
  step filter is no longer called like a studio (STEPS, SWEEP), WOW is WOBBLE, DECK LEVEL is MUSIC LEVEL.
- The sound keys: every studio has its own sixteen sounds, eight on the keys and eight more on OCT+ (six
  kits were shared between sixteen studios, and OCT did nothing in four of them). PITCH, RATE and DEPTH now
  reach everything on the keys, the reed's pitch included. Each sound of the bank shouts its own word.
- The lights follow the desk: kills, HOLD, PUSH (flickers while the echo boils), NOTE VALUE (echo in time),
  TAP TEMPO (a flash on every beat), SEL (filter on), OCT-/OCT+ (which eight sounds), PLAY (steady: music over
  Bluetooth; on the beat: the sequencer). Fixed: lights that should be on at power-on (the page) stayed dark
  until something changed. Everything is rewritten every two seconds.
- The sound, after "everything sounds muddy over Bluetooth". Measured with a loud track: at power-on the desk
  added 14 % distortion to untouched music (the drive stage that came with the studios, and a static soft
  clip from -3 dB), and a whole track thrown into the echo came back with 95 % of its energy below 200 Hz.
  - Untouched, a track now leaves sample for sample as it came in. The three bands are in the way only while
    a kill or the DRIVE knob needs them.
  - A look-ahead limiter at the output in place of the soft clip: it turns down, it does not bend.
  - Echo and spring get the music without its bass (280 Hz), taken after the sweep filter and before the
    kills. With everything killed a throw still echoes.
  - The echo loop loses bass and top with every pass, and its filters sit where they were meant to (they
    were an octave low: the first repeat was dull above 600 Hz). The spring's return is brighter.
  - A throw comes back as loud as what was thrown; the studios' feedback is shorter, five or six repeats.
  - Studios colour the effects only. What was a drive on the music is now ECHO DRIVE, how hot the echo's
    tape is recorded. The DRIVE knob (MIX, 4) drives bass and middle each on their own, and is at 0.
  - Tap tempo takes all the taps of a run, first to last.
- PLAY cannot start the phone: the Bluetooth library of FM1 Open carries the music profile only, no remote
  control (AVRCP). PLAY stays the sequencer's start and stop, with MIDI clock.
- The new sound on a real FM-1 (27 Dec 2026). Three builds with it never started: black screen, no USB.
  The cause was one float division. The limiter's gain was written "above the threshold: threshold divided
  by the level, otherwise 1"; the JieLi compiler computes the division first and picks afterwards, and at
  the first sample the level is 0. A computer and the simulator turn that into infinity and drop it, so
  every test passed; the FM-1's floating-point unit stops the device.
  - Every division in the sound code has a divisor that cannot be zero whatever the conditions around it
    say, with a note saying why (`tests/dubify/divisions.py` checks that none is missing), and the tests
    on the computer run with floating-point traps on.
  - dubify starts in parts (audio interrupt, set-up, sound core, panel), by itself, about a second after
    power-on. Before that the FM-1 is up without it and reachable over USB.
  - **REC held while switching on: dubify does not start.** PLAY blinks, the FM-1 waits, and the install
    page can write another version. Tried on the device.
  - The firmware always has the same size and the sound engine always sits at the same place in RAM
    (`LAYOUT`, `RAMLAYOUT`); a build that moves either is not offered for installation.
- The effects in front (27 Dec 2026, after "the effects hardly make a difference, except the kills").
  Measured with a loud track through the whole app: the echo of a short throw sat 10 to 20 dB under the
  running track; HOLD, PUSH and ECHO CUT did nothing to a track by themselves, because the echo was empty;
  the spring sat 15 dB under. The desk was built like one for single tracks, where an echo rings in the gaps.
  - The music makes room. While the echo or the spring is loud against the music's own middle and top, those
    two bands step back, by up to 16 dB, and come up again as it dies away. The bass stays. ECHO LEVEL and
    SPRING LEVEL set how much. A siren's echo alone moves the music by 4 dB at most. CLEAN gives the music
    back at once, ECHO CUT within a second.
  - HOLD with no echo ringing takes one echo time of the music first and loops that; with an echo ringing
    it holds the echo, as before. PUSH sends the music into the echo while it boils.
  - ECHO LEVEL starts at 85 (was 65). Every studio's spring is a quarter louder.
  - A tapped throw now changes what is heard about as much as a kill does (measured as the change of the
    spectrum between 300 Hz and 8 kHz: before 10 dB below the music's own level, now 4; a kill: 3 to 4).
  - All of it is panel code. The sound core in the FM-1's RAM is the one that was running on the device.
- That version on the device: "only a muddier sound". Measured afterwards, band by band: while the echo of a
  throw rang, the track lost 2 to 4 dB of its middle and top and 7 dB above 8 kHz, and what came instead was
  the studio's dark echo. The measure used before ("how much does it change what is heard") had rewarded
  exactly that. And in the version before it, a throw added less than 1 dB in any band.
- A listening test instead of a third guess: SAVE steps through four sounds (see the README). The stepping
  back of the top is gone; in one of the four the middle steps back by 6 dB at most. New: the clear echo
  (the music above 650 Hz, the loop's low-pass at 6 kHz, no drive, no wobble, no hiss, twice the level).
