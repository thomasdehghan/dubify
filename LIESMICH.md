# dubify

**Ein Dub-Pult für das M-VAVE FM-1.** Frei und offen.

Musik vom Handy per Bluetooth oder vom Rechner per USB abspielen und dubben: Bass raus, die Snare ins
Bandecho werfen, das Echo überkochen lassen, auf die Hallfeder schlagen, Sirene. Ein einziges Bild auf
dem Bildschirm zeigt alles. Solange dubify aufgespielt ist, ersetzt es die Groovebox des FM-1.

![der Bildschirm](docs/dubify/screen.png)

> **Stand: 0.1, Beta. Läuft auf einem echten FM-1 (Bild und Klang), dort noch nicht durchgetestet.**
> Die Firmware baut mit der offiziellen Toolchain und besteht die Speicherprüfungen des SDK. Sie lässt
> sich auf einem echten FM-1 installieren und startet dort. Klang, Bildschirm und Bedienung sind bisher
> nur im Simulator von M-VAVE auf dem Rechner geprüft. Lies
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
- **Statt der Groovebox.** dubify baut auf M-VAVEs FM1 Open auf. Dessen App füllt den Speicher des FM-1
  bis auf wenige hundert Bytes. Für die Groovebox-Seiten und ein Dub-Pult ist kein Platz, deshalb gehört
  die Bedienung ganz dubify. Klangerzeugung, MIDI und Bluetooth darunter sind die offiziellen.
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

**GLO ist CLEAN:** ein Druck nimmt alle Effekte weg. Die Musik läuft trocken durch, Kills, Hold und Filter
lassen los, Echo und Hall verstummen und laufen leer, die Taste leuchtet, oben steht CLEAN. Noch ein Druck,
und das Pult ist wieder da, wie die Regler stehen. Die Maschinen (Sirene und Co.) spielen weiter, nur trocken.

## Aufspielen

Es gibt noch keine Veröffentlichung, weil es auf einem FM-1 noch nicht durchgetestet ist. GitHub baut jede
Änderung; die Ergebnisse (`dubify.fwsc`, eine Installationsseite für Chrome oder Edge über USB, das
Bauprotokoll) liegen im [Zweig `ci`](../../tree/ci).

Vor jedem Firmware-Wechsel: die eigene Arbeit mit der jetzigen Firmware sichern. Eine andere Firmware
kann sie womöglich nicht lesen und überschreibt sie vielleicht. Zurück geht es so:
[The Firmware Hub](https://thefirmwarehub.com/#official) spielt die Originalfirmware V15 auf. Startet das
FM-1 nicht mehr, beim Einschalten OCT- gedrückt halten, dann wartet es auf ein Update. Wer von SLOOP
oder Felucca kommt, muss erst zurück zur Originalfirmware: beide lehnen Pakete auf Basis von FM1 Open ab
(siehe [docs/dubify/STATUS.md](docs/dubify/STATUS.md)).

Installationsseite: <https://thomasdehghan.github.io/dubify/dubify-install.html>

## Bauen und prüfen

Prüfungen auf dem Rechner (Linux oder macOS, ein C-Compiler, sonst nichts):

    make -C tests/dubify            # Klangkern und die App im Simulator
    make -C tests/dubify film       # der Vorführfilm (braucht ffmpeg)

Die Firmware selbst baut wie FM1 Open: Windows, JieLi-Toolchain 2.5.3, `build.bat --package`.
Siehe [docs/FM1-OPEN.md](docs/FM1-OPEN.md). `.github/workflows/firmware.yml` macht dasselbe bei GitHub.

## Lizenz und Dank

Der eigene Code von dubify steht unter GPL-3.0-only mit der Linking-Ausnahme des FM1-SDK, wie die App,
auf der er aufbaut ([LICENSE.md](LICENSE.md)). Klangerzeugung und Funk von FM1 Open sind M-VAVEs binäres
SDK mit eigenen Bedingungen ([THIRD_PARTY.md](THIRD_PARTY.md)).

Gebaut auf [FM1 Open](https://github.com/m-vave/fm1_open) von M-VAVE. Schriften: Bangers und Titan One (SIL Open Font
License 1.1). dubify ist nicht mit M-VAVE verbunden.
