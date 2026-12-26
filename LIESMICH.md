# dubify

**Ein Dub-Pult für das M-VAVE FM-1.** Frei und offen.

Alles, was das FM-1 spielt, läuft durch das Pult: seine eigenen acht Spuren, Musik vom Handy per
Bluetooth, Ton vom Rechner per USB. Bass raus, die Snare ins Bandecho werfen, das Echo überkochen
lassen, auf die Hallfeder schlagen, Sirene. Ein einziges Bild auf dem Bildschirm zeigt alles.

![der Bildschirm](docs/dubify/screen.png)

> **Stand: 0.1, Beta, noch nicht auf einem echten FM-1 getestet.**
> Klang, Bildschirm und Bedienung laufen und sind geprüft im Simulator von M-VAVE auf dem Rechner.
> Ob es in Speicher und Rechenzeit des FM-1 passt, hat noch niemand gemessen. Lies
> [docs/dubify/STATUS.md](docs/dubify/STATUS.md), bevor du etwas aufspielst.

English: [README.md](README.md)

## Was es kann

- **Das Deck.** Drei Kill-Schalter (Bass, Mitten, Höhen), ONLY-Tasten, die nur ein Band stehen lassen,
  ein Sweep-Filter (links Tiefpass, rechts Hochpass), ein Big-Knob-Modus mit festen Hochpass-Stufen,
  ein Phaser.
- **Das Echo.** Ein Bandecho im Takt der Musik (Tempo tippen, oder es folgt dem Sequencer). THROW schickt
  die Musik hinein, solange die Taste gedrückt ist. PUSH lässt es überkochen, HOLD hält die Schleife,
  CUT schaltet es kurz stumm. Dreht man an der Zeit, biegt sich die Tonhöhe wie beim Band.
- **Die Feder.** Ein Federhall und eine Taste, die auf die Feder schlägt.
- **Die Maschinen.** Sirenen, Drops, Laser, eine Bank mit sechzehn Effekten, Motorsirene, Sub-Boom,
  Testton und eine vierstimmige Melodica, immer unter den Fingern.
- **Die Groovebox darunter.** dubify baut auf M-VAVEs FM1 Open auf. Dessen Groovebox mit acht Spuren ist
  weiter da (OCT- und OCT+ zusammen schalten um), spielt weiter und läuft durch das Pult. Riddim auf dem
  FM-1 bauen, auf dem FM-1 dubben.
- **Der Bildschirm.** Ein handbemalter Lautsprecher. Der Radius ist die Frequenz: Bass in der Mitte (rot),
  Mitten (gold), Höhen (grün). Ein Kill schwärzt den Ring. Der Filter schließt wie eine Blende. Das Echo
  verlässt die Mitte als Ringe, pro Wiederholung einer. Man sieht, wann die Fahne ausgeklungen ist.

## Die Bedienung

![die Bedienung](docs/dubify/cheatsheet.png)

Weiße Tasten von links: KILL LOW, KILL MID, KILL HIGH, THROW, HOLD, ECHO CUT, PUSH, CRASH, dann die acht
Klänge des gewählten Kits. Ein Kill oder HOLD kurz getippt bleibt stehen, länger gehalten lässt er mit der
Taste los. Schwarze Tasten von links: ONLY LOW, ONLY MID, ONLY HIGH, Notenwert des Echos, Tempo tippen,
dann SIREN, DROP, ZAP, MOTOR, BOOM, TONE.

Regler 1 bis 4 folgen der Seite: HOME (Echo-Send, Echo-Zeit, Feedback, Feder-Send), FX (Echo), ENV (Feder
und Phaser), LFO (Maschine), EDIT (Mischung). SELECT ist der Filter, SEL stellt ihn aus, SEQ schaltet den
Big Knob. PRESETS ist das Tempo, ALGORITHM wählt das Kit, ARP den Phaser, PLAY startet den Sequencer.

## Aufspielen

Es gibt noch keine Veröffentlichung. Wenn es eine gibt, ist es eine einzelne `.fwsc`-Datei und eine
Installationsseite, die in Chrome oder Edge über USB läuft. Zurück zur Originalfirmware geht es mit der
Workbench von M-VAVE: <https://open.m-vave.com/fm1-workbench>.

## Bauen und prüfen

Prüfungen auf dem Rechner (Linux oder macOS, ein C-Compiler, sonst nichts):

    make -C tests/dubify            # Klangkern, Simulator, Pult <-> Groovebox
    make -C tests/dubify film       # der Vorführfilm (braucht ffmpeg)

Die Firmware selbst baut wie FM1 Open: Windows, JieLi-Toolchain 2.5.3, `build.bat --package`.
Siehe [docs/FM1-OPEN.md](docs/FM1-OPEN.md). `.github/workflows/firmware.yml` versucht dasselbe bei GitHub.

## Lizenz und Dank

Der eigene Code von dubify steht unter GPL-3.0-only mit der Linking-Ausnahme des FM1-SDK, wie die App,
auf der er aufbaut ([LICENSE.md](LICENSE.md)). Klangerzeugung und Funk von FM1 Open sind M-VAVEs binäres
SDK mit eigenen Bedingungen ([THIRD_PARTY.md](THIRD_PARTY.md)).

Gebaut auf [FM1 Open](https://github.com/m-vave/fm1_open) von M-VAVE. Schriften: Bangers und Titan One (SIL Open Font
License 1.1) und Permanent Marker (Apache License 2.0). dubify ist nicht mit M-VAVE verbunden.
