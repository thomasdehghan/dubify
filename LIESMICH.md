# dubify

**Ein Dub-Pult für das M-VAVE FM-1.** Frei und offen.

Musik vom Handy per Bluetooth oder vom Rechner per USB abspielen und dubben: Bass raus, die Snare ins
Bandecho werfen, das Echo überkochen lassen, auf die Hallfeder schlagen, Sirene. Ein einziges Bild auf
dem Bildschirm zeigt alles. Solange dubify aufgespielt ist, ersetzt es die Groovebox des FM-1.

![der Bildschirm](docs/dubify/screen.png)

> **Stand: 0.1, Beta. Läuft auf einem echten FM-1 (Bild, Klang, Musik über Bluetooth), dort noch nicht
> durchgetestet.** Die Firmware baut mit der offiziellen Toolchain und besteht die Speicherprüfungen des SDK.
> Sie läuft auf einem FM-1. Was dort im Einzelnen geprüft ist und was nur im Simulator von M-VAVE: Lies
> [docs/dubify/STATUS.md](docs/dubify/STATUS.md), bevor du etwas aufspielst.

English: [README.md](README.md)

## Was es kann

- **Das Deck.** Drei Kill-Schalter (Bass, Mitten, Höhen), ONLY-Tasten, die nur ein Band stehen lassen,
  ein Sweep-Filter (links Tiefpass, rechts Hochpass), ein Big-Knob-Modus mit festen Hochpass-Stufen,
  ein Phaser.
- **Das Echo.** Ein Bandecho im Takt der Musik (Tempo tippen, oder es folgt dem Sequencer). THROW schickt
  die Musik hinein, solange die Taste gedrückt ist. PUSH schickt die Musik in ein Echo, das überkocht. HOLD
  greift sich ein Stück Musik (eine Echozeit lang) und hält es als Schleife; klingt schon ein Echo, hält es
  dieses. CUT schaltet das Echo kurz stumm. Dreht man an der Zeit, biegt sich die Tonhöhe wie beim Band.
- **Hörtest (dieser Bau).** Wie ein Echo auf einem fertigen Track klingen muss, wird mit den Ohren entschieden.
  SAVE schaltet vier Klänge durch, der Bildschirm zeigt die Nummer: 1 das Echo des Studios unter dem Track, wie
  es war; 2 ein klares Echo, hell, dünn, sauber und doppelt so laut, der Track bleibt unangetastet (damit startet
  das FM-1); 3 dasselbe Echo, und die Mitten des Tracks treten etwas zurück, solange es klingt; 4 das Echo des
  Studios selbst, doppelt so laut. In 2, 3 und 4 arbeiten HOLD und PUSH wie oben beschrieben, in 1 nur mit dem,
  was im Echo liegt.
- **Die Feder.** Ein Federhall und eine Taste, die auf die Feder schlägt.
- **Die Maschinen.** Sirenen, Drops, Laser, eine Bank mit sechzehn Effekten, Motorsirene, Sub-Boom,
  Testton und eine vierstimmige Melodica, immer unter den Fingern.
- **Statt der Groovebox.** dubify baut auf M-VAVEs FM1 Open auf. Dessen App füllt den Speicher des FM-1
  bis auf wenige hundert Bytes. Für die Groovebox-Seiten und ein Dub-Pult ist kein Platz, deshalb gehört
  die Bedienung ganz dubify. Klangerzeugung, MIDI und Bluetooth darunter sind die offiziellen.
- **Der Bildschirm.** Ein handbemalter Lautsprecher. Der Radius ist die Frequenz: Bass in der Mitte (rot),
  Mitten (gold), Höhen (grün). Ein Kill schwärzt den Ring. Der Filter schließt wie eine Blende. Das Echo
  verlässt die Mitte als Ringe, pro Wiederholung einer. Man sieht, wann die Fahne ausgeklungen ist.

## Einen Track dubben

Die Musik kommt vom Handy über Bluetooth (oder per USB). Unberührt verlässt sie das FM-1 genau so, wie sie
hereinkam: Das Pult färbt nichts, solange du nichts tust.

1. Lautstärke am Handy ganz auf, laut und leise am FM-1 stellen.
2. Tempo mitklopfen (TAP TEMPO, vier bis acht Schläge, je mehr, desto genauer). Dann sitzen die Echos im Takt.
3. THROW antippen, wenn ein Wort, ein Schlag oder ein Akkord ins Echo soll. Loslassen, und nur das fliegt weiter.
4. Mit den Kills Platz machen: Bass weg, Mitten weg, Höhen weg, oder mit ONLY nur ein Band stehen lassen.
   Das Echo bekommt die Musik vor den Kills. Du kannst also alles wegnehmen und trotzdem ins Echo werfen.
5. PUSH wirft die Musik in ein Echo, das überkocht. HOLD greift sich ein Stück und hält es als Schleife. CUT nimmt
   das Echo kurz weg, GLO macht alles wieder sauber.

Echo und Federhall bekommen die Musik ohne ihren Bass. So kommt ein ganzer Track als Echo zurück und nicht
als Dröhnen.

## Die Bedienung

![die Bedienung](docs/dubify/cheatsheet.png)

Weiße Tasten von links: KILL LOW, KILL MID, KILL HIGH, THROW, HOLD, ECHO CUT, PUSH, CRASH, dann die acht
Klänge des gewählten Kits. Ein Kill oder HOLD kurz getippt bleibt stehen, länger gehalten lässt er mit der
Taste los. Schwarze Tasten von links: ONLY LOW, ONLY MID, ONLY HIGH, Notenwert des Echos, Tempo tippen,
dann SIREN, DROP, ZAP, MOTOR, BOOM, TONE.

Regler 1 bis 4 folgen der Seite: HOME (Echo-Send, Echo-Zeit, Feedback, Feder-Send), FX (Echo), ENV (Feder
und Phaser), LFO (Maschine), EDIT (Mischung). SELECT ist der Filter, SEL stellt ihn aus, SEQ schaltet den
Filter auf feste Stufen. PRESETS ist das Tempo, ALGORITHM wählt das Studio, ARP den Phaser, PLAY startet den Sequencer.

**GLO ist CLEAN:** ein Druck nimmt alle Effekte weg. Die Musik läuft trocken durch, Kills, Hold und Filter
lassen los, Echo und Hall verstummen und laufen leer, die Taste leuchtet, oben steht CLEAN. Noch ein Druck,
und das Pult ist wieder da, wie die Regler stehen. Die Maschinen (Sirene und Co.) spielen weiter, nur trocken.

## Die Lichter

Jedes Licht bedeutet genau eine Sache. Eine dunkle Taste ist aus oder tut gerade nichts.

- Kill-Tasten: leuchten, solange das Band weg ist. HOLD: leuchtet, solange das Echo gehalten wird. PUSH: flackert,
  solange das Echo überkocht.
- NOTE VALUE: leuchtet, solange das Echo im Takt zum Tempo läuft. TAP TEMPO: ein Blitz auf jeden Schlag.
- Seitenknöpfe: die gewählte Seite. SEL: Filter ist an. SEQ: Filter in Stufen. ARP: Phaser. GLO: CLEAN.
- OCT- und OCT+: welche acht Klänge auf den Tasten liegen.
- PLAY: leuchtet durchgehend, solange Musik über Bluetooth kommt, und blinkt im Takt, solange der Sequencer läuft.
  PLAY startet und stoppt den Sequencer und die MIDI-Clock. Die Musik am Handy kann PLAY nicht starten: Die
  Bluetooth-Bibliothek von FM1 Open hat keine Fernsteuerung (AVRCP).

## Die sechzehn Studios

ALGORITHM drehen. Jedes Studio ist eine Art zu mischen: eigenes Echo, eigener Federhall, wie heiß und wie
rauschig das Band des Echos läuft, eigene Maschinen auf den Tasten und eigene Farben am Bildschirm. Ein Studio
färbt die Effekte und nie die Musik selbst, und es lässt Sends, Pegel und den Phaser-Schalter in Ruhe. Es sind dubifys eigene Fassungen von Schulen
des Dub, von den ersten Pulten in Kingston bis heute; Namen und Zeichnungen sind eigene.

![Die sechzehn Studios](docs/dubify/studios.png)

| Studio | Charakter |
|---|---|
| BIG KNOB | Hochpass in Stufen, Federhall-Schläge, Testtöne |
| ARK | ausgeleiertes, heißes Bandecho und tiefer Phaser |
| DOORBELL | Geräusche über den Rhythmus geworfen |
| MIDNIGHT | karg und dunkel |
| FAR EAST | die Melodika, in Moll |
| MILITANT | knackig, kurze Echos, Drum-Synth |
| LAB | sauber und weit, Echo-Explosionen, Strahlen |
| DIGITAL | 1985: trocken, hell, computerisiert |
| BRONX | trüb, rauschend, tief |
| WARRIOR | das Soundsystem: Sirene und langes, heißes Echo |
| LOVERS | poliert und süß |
| CRAZY | helle Triolen-Echos, Phasing, Effekte bis zum Anschlag |
| NOISE | hart: verzerrtes Echo, kurzer lauter Raum |
| DEEP | Ambient: Echos lösen sich in einem sehr langen Raum auf |
| BERLIN | Dub Techno: dunkle Echos, ein Bett aus Rauschen |
| HALFSTEP | Subbass, Raum, dunkler Hall |


## Aufspielen

Es gibt noch keine Veröffentlichung, weil es auf einem FM-1 noch nicht durchgetestet ist. GitHub baut jede
Änderung; die Ergebnisse (`dubify.fwsc`, eine Installationsseite für Chrome oder Edge über USB, das
Bauprotokoll) liegen im [Zweig `ci`](../../tree/ci).

Vor jedem Firmware-Wechsel: die eigene Arbeit mit der jetzigen Firmware sichern. Eine andere Firmware
kann sie womöglich nicht lesen und überschreibt sie vielleicht. Zurück geht es so:
[The Firmware Hub](https://thefirmwarehub.com/#official) spielt die Originalfirmware V15 auf. Startet das
FM-1 mit einer dubify-Version nicht richtig, beim Einschalten REC gedrückt halten: dubify bleibt dann aus,
PLAY blinkt, und die Installationsseite kann eine andere Version aufspielen. (OCT- beim Einschalten ist der
Rettungsmodus des Startladers von SLOOP und Felucca, nicht von dubify.) Wer von SLOOP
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
