# Electro Six 0.20.5 – Prüfungen

Im ECO- und im 2X-Modus stimmen jeweils 6.684.672 Stereoframes bitgenau mit 0.20.4 überein. Der Vergleich umfasst 72 Factory-Sounds, 1.152 kalibrierte Random-Sounds und 96 Kombinationen aus Filtertyp, Filtermodell, Flanke und aktiven Effekten mit Regleränderungen und Retrigger. Für ECO werden alle 128 Cutoff-Werte mit beiden Flanken, drei Filtertypen und niedriger sowie maximaler Resonanz unter Last geprüft.

Der Host rendert alle 72 Factory-Sounds einzeln und misst Spitzenpegel, Ausklingen und den Unterschied bei neutraler und aktiver Wavetable-Hüllkurve. Die sechs Stimmen des Startkits werden im direkten A/B-Vergleich gerendert. Die zwölf neuen Grooves werden mit ihrem vorgesehenen Kit und Tempo abgespielt.

Die Integrationstests prüfen RANDOM in beiden Modi, 384 erzeugte Sounds, das Umschalten während der Wiedergabe und die Erhaltung von Pattern, Pegel, Panorama und MIDI-Zuordnung. Beim Build werden zusätzlich 1.152 Random-Varianten nach den Effekten gerendert und auf Spitzenaussteuerung und 20-ms-RMS pro Spur geprüft. Das Ergebnis steht in `random-levels.txt`. Getrennte Tests prüfen Speichern, Wavetable-Anzeige, Ladder, USB-Stems sowie den Betrieb auf beiden Kernen und den Ein-Kern-Fallback.

`build.log` dokumentiert App- und RAM-Größen. Die Wavetable-Kopie im RAM belegt 78.432 Bytes und wird von beiden Audiokernen gelesen. Der Build prüft zusätzlich, dass die Sample-Schleife und die häufig aufgerufenen Oszillator- und Filterroutinen im dafür vorgesehenen Codebereich im RAM liegen. `validation.txt` enthält die Host-Prüfungen.

Am FM-1 lag der gemeldete Peak mit 0.20.4 und aktivem Ladder ECO knapp über 100 %. Zum Vergleich mit 0.20.5 dasselbe Kit, denselben Groove und dieselbe USB-Aufnahmeeinstellung verwenden. Auf **GLO** stehen **CPU PEAK** und **AUDIO LATE**. Das Einschalten und jeder Wechsel zwischen Ladder ECO und 2X beginnen einen neuen Peak-Messzeitraum. Der Zuwachs bei **AUDIO LATE** zeigt verpasste Audio-Deadlines. Die Messung für 0.20.5 am FM-1 steht aus.
