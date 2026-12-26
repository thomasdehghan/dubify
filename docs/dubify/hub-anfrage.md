# Anfrage an The Firmware Hub (Entwurf)

An: fw@thefirmwarehub.com
Betreff: FM1-Open-Pakete auf neueren FM-1 (UC25HQ80): Kopf des Flash-Abbilds

Hallo Sven,

ich baue dubify, ein freies Dub-Pult für das FM-1 auf Basis von M-VAVEs FM1 Open (wegen Bluetooth-Audio):
https://github.com/thomasdehghan/dubify. Es baut mit der offiziellen Toolchain, ist aber noch auf keinem
Gerät gelaufen.

Beim ersten Installationsversuch auf meinem neueren FM-1 (läuft mit SLOOP 2.8.5) wurde alles abgelehnt,
ohne dass etwas geschrieben wurde: das dubify-Paket, das V15 aus der FM1-Open-Workbench und auch
"Back to official V15" im Hub ("the device stopped after 4 requests"). Nach SLOOPs Quelltext liegt das
am Vergleich der ersten 16 KB des Flash-Abbilds: mein Gerät hat offenbar einen anderen Kopf als V15 und
als FM1 Open.

Zwei Fragen:
1. Startet ein FM1-Open-Paket (eigener Kopf, Loader von M-VAVE) auf einem neueren FM-1 mit UC25HQ80,
   oder ist FM1 Open nur für die älteren Geräte gebaut?
2. Welcher Weg führt auf so einem Gerät von SLOOP zu einer FM1-Open-Firmware: erst M-UPGRADE mit V16?

Und die alte Frage: Kann der Hub eine Firmware auf Basis von FM1 Open zur Ein-Klick-Installation
aufnehmen, oder nur als Karte mit Verweis auf die eigene Installationsseite?

Danke und viele Grüße
Thomas
