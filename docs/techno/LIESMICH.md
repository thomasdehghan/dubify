# hypnotify (Arbeitstitel): Hypnotic-Techno-Maschine für das M-VAVE FM-1

Zweig `lab/hyp1`. Ein Ableger von dubify: dasselbe Pult (Kills, Echo, Federhall, Filter, CLEAN), davor spielt die
Klangerzeugung des FM-1 selbst. Sechzehn Räume, jeder ein kompletter Groove aus acht Spuren.

**Stand: läuft im Simulator, ist noch nie auf einem FM-1 gelaufen.** Der Name ist ein Arbeitstitel.

![Die sechzehn Räume](rooms.png)

## Bedienung

| Was | Wo |
| --- | --- |
| Raum wählen | ALGORITHM (läuft die Musik, kommt der Raum auf dem nächsten Taktanfang) |
| Start, Stopp | PLAY |
| Tempo | PRESETS (oder TAP TEMPO, schwarze Taste 5) |
| Spuren ein und aus | weiße Tasten 9 bis 16: KICK, BASS, HATS, PERC, LEAD, DRONE, TICK, AIR. Tippen bleibt, Halten federt zurück. Leuchtet = spielt. |
| BREAK | schwarze Taste 6: Kick und Bass weg, solange gehalten |
| SHIFT, MUTATE, RESET | schwarze Tasten 7, 8, 9: Lead einen Schritt später, eine Note verändert, wieder wie im Raum |
| RISE, BOOM | schwarze Tasten 10, 11 |
| Lead eine Oktave tiefer, höher | OCT-, OCT+ |
| AUTO | SEQ: die Maschine arrangiert selbst, alle acht Takte eine Änderung |
| Pult | weiße Tasten 1 bis 8 wie bei dubify: KILL LOW, MID, HIGH, THROW, HOLD, ECHO CUT, PUSH, CRASH |
| Filter | SELECT (SEL: aus) |
| Alles trocken | GLO (CLEAN) |
| Phaser | ARP |
| Sicherer Start | REC beim Einschalten halten: nichts startet, das FM-1 wartet auf ein Update |

Regler 1 bis 4 je Seite:

| Seite | 1 | 2 | 3 | 4 |
| --- | --- | --- | --- | --- |
| HOME (PERFORM) | Lead-Klang | Bass-Klang | Echo Send | Federhall Send |
| FX (ECHO) | Feedback | Echo-Klang | Echo-Pegel | Echo in den Hall |
| ENV (SPRING) | Hall-Länge | Hall-Klang | Hall-Pegel | Phaser-Tiefe |
| LFO (MOVE) | Drift (Klang wandert von selbst) | Dichte | Swing | Hats-Pegel |
| EDIT (MIX) | Kick-Pegel | Bass-Pegel | Lead-Pegel | Drive |

## Die Räume

Eigene Namen, eigene Muster. Jeder Raum ist ein eigener Entwurf zu einer Spielart von Hypnotic Techno, kein Raum kopiert eine Platte.

| Raum | BPM | Was ihn ausmacht |
| --- | --- | --- |
| JUNGLE | 134 | reduziert, Trommeln in Dreier- und Fünfergruppen gegen den Takt, rollender Bass |
| LISBOA | 138 | schnell, funky, kurze Stabs, die nie zweimal an derselben Stelle landen |
| TIDE | 126 | langsam, tief, nass, lange Fahnen |
| COLD | 136 | dunkel, schwer, Metall auf den Off-Beats |
| SPIRAL | 132 | ein Ton, der sich dreht und dreht |
| EAR | 130 | zwei reine Töne, fast gleich gestimmt, viel Stille |
| ENDLESS | 132 | das Arpeggio, das nie ankommt |
| ROLLER | 136 | das Werkzeug für den Mix: enger Kick, Rumpeln darunter, ein Stab |
| MINIMAL | 133 | fast nichts, alles nötig, trocken |
| ORBIT | 140 | schnell, hell, Ride auf jeder Achtel, Glocken in Fünfergruppen |
| PRECISE | 135 | ein Ping im sauberen Raum |
| SPIN | 138 | schiefes Arpeggio in Siebenergruppen |
| ABYSS | 126 | unter Wasser |
| CONCRETE | 132 | groß, dunkel, gedubbt: ein Akkord in ein langes Echo |
| ORGANIC | 136 | Holz, Fell und Atem in ungeraden Gruppen |
| BLEEP | 135 | Maschinen, die reden |

## Prüfen

    make -C tests/dubify techno        # Räume, Spuren, Lead, AUTO, Regler
    make -C tests/dubify techno-start  # Start in Teilen, REC beim Einschalten
    make -C tests/dubify rooms         # alle Räume als Ton und Bild

## Was offen ist

- Wie es klingt, kann nur am Ohr entschieden werden. Die Pegel der Spuren sind gemessen und ausgeglichen, die Klangfarben sind nach Kennwerten gebaut.
- Rechenlast auf dem Gerät: drei Schlagzeug-Kits, zwei FM-Spuren, Bass, Saite und Rauschen plus das Pult. Im Simulator unkritisch, am Gerät nicht gemessen.
- Die Regler für Klang, Pegel und Dichte nutzen die Bearbeitungsfunktionen der Engine. Ob das am Gerät ohne hörbare Lücken geht, ist nicht geprüft.
