# Electro Six 1.0 – Prüfungen

Im ECO- und im 2X-Modus stimmen jeweils 5.898.240 Stereoframes bitgenau mit 0.20.7 überein. Der Vergleich umfasst 72 Ausgangspatches für RANDOM, 960 Random-Sounds auf V1, V2, V4, V5 und V6 sowie 96 Kombinationen aus Filtertyp, Filtermodell, Flanke und aktiven Effekten mit Regleränderungen und Retrigger. Für ECO werden alle 128 Cutoff-Werte mit beiden Flanken, drei Filtertypen und niedriger sowie maximaler Resonanz unter Last geprüft.

Der Host rendert alle 72 neuen Factory-Sounds einzeln und misst die Spitzen- und Anschlagspegel, das Ausklingen und die Wavetable-Modulation. Fünf Stimmen des Startkits werden mit neutraler und aktiver Wavetable-Hüllkurve gerendert. Die zwölf Grooves werden mit den neuen Kits beim vorgesehenen Tempo abgespielt.

Die Integrationstests prüfen RANDOM in beiden Modi, 384 erzeugte Sounds, das Umschalten während der Wiedergabe und die Erhaltung von Pattern, Pegel, Panorama und MIDI-Zuordnung. Beim Build werden zusätzlich 1.152 Random-Varianten nach den Effekten gerendert und auf Spitzenaussteuerung und 20-ms-RMS pro Spur geprüft. Ein Test prüft die 192 Random-Snares auf die vorgegebene Klangarchitektur und die Stimmungs- und Pitch-Env-Bereiche. Das Ergebnis der Pegelmessung steht in `random-levels.txt`. Getrennte Tests prüfen Speichern, Wavetable-Anzeige, Ladder, USB-Stems sowie den Betrieb auf beiden Kernen und den Ein-Kern-Fallback.

Der Speichertest legt fremde Daten neben dem Kit-Speicher an und prüft SAVE/OCT+, Überschreiben, Wiederholen nach Schreibabbruch und das Laden der Kits. Kurze Tastenanschläge auf P2 prüfen Step 32 und Step 64 von V5 im Pattern-Browser. Auf HOME prüft derselbe Test das Sperren und Freigeben der Steps über die Spurlänge.

`build.log` dokumentiert App- und RAM-Größen. Beide Audiokerne teilen sich die Wavetable-Kopie im RAM. Die RAM-Kopien für Overdrive, Hüllkurven und Tonhöhenverhältnisse belegen zusammen 20.502 Bytes. Der Build prüft zusätzlich, dass die Sample-Schleife und die häufig aufgerufenen Oszillator- und Filterroutinen im dafür vorgesehenen Codebereich im RAM liegen. `validation.txt` enthält die Host-Prüfungen.

Am FM-1 wurden das Timing mit 0.20.6, die Korrekturen für SAVE und Step 64 mit 0.20.7 sowie die Random-Snares mit 0.20.9 bestätigt. Das 1.0-Updatepaket ist im Host geprüft. Für diesen Build liegt noch kein Test am FM-1 vor. Auf **GLO** zeigen **CPU PEAK** und **AUDIO LATE** die Auslastung und verpasste Audio-Deadlines. Das Einschalten und jeder Wechsel zwischen Ladder ECO und 2X beginnen einen neuen Peak-Messzeitraum.
