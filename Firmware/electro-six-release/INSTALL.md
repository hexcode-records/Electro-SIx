# Electro Six 0.19.2 für M-VAVE FM-1

**electro-six-fm1-0.19.2.fwsc** ist die Installationsdatei für den FM-1-Updater.
Die `.bin` ist ein Entwicklungsartefakt. Die achtstellige Paketidentität lautet `FM-1_35801902` und das Gerät zeigt `v0.19.2` an.
Firmware und Update-Loader erkennen den Puya P25Q80 (`0x856014`) und den UCUN UC25HQ80 (`0xB36014`).

## USB-Audio

Wähle **Electro Six** als Audio-Eingabegerät bei **44,1 kHz**. Die Firmware liefert
acht Kanäle mit 16 Bit. Für die Einzelaufnahme legst du sechs Monospuren an.

| DAW-Eingang | Signal |
| --- | --- |
| 1–2 | Stereo-Mix L/R |
| 3 | V1 Bassdrum |
| 4 | V2 Rimshot / Percussion |
| 5 | V3 Snaredrum |
| 6 | V4 Tom |
| 7 | V5 Hihat |
| 8 | V6 Laserzap / FX |

Die sechs Monospuren enthalten die jeweiligen Track-Effekte und den Track-Pegel,
vor Panorama und Master-Pegel. Mute und Solo steuern wie am Gerät, welche Tracks
ausgelöst werden. Der physische MASTER-Regler steuert den Analogausgang. USB-MIDI
steht gleichzeitig zur Verfügung.

Sechs Voices laufen bei 44,1 kHz, mit je drei Voices pro Kern. Für die frühere Classic-Engine wurden
am Gerät 89 % Peak und keine Aussetzer gemeldet. Die CPU-Messung mit Ladder steht noch aus.

## Space Circuit: neue Klangabstimmung

Alle 20 Bassdrums, Snares und Laser/FX sind gegenüber 0.15.0 überarbeitet:

- 12 TRI-, 5 SINE- und 3 TRI2-Kicks mit 20–38 Hz Grundfrequenz und +48 bis +90 Halbtönen Pitch Env.
  OSC2 ergänzt einen unabhängig ausklingenden Sinus-Sub.
- Deutlich elektronischere Snare-Körper mit +24 bis +66 Halbtönen Pitch Env und 280–680 ms Noise-Decay.
- Markantere Laser mit stärkeren Pitch-/FM-Verläufen, einschließlich zweier aufwärts gerichteter Sweeps.
- V6 spielt vier Antworten je 32-Step-Groove und sechs bis acht je 64-Step-Groove, mit höheren Velocities.

Rim/Percussion, Tom und kurze leise Hi-Hats bleiben wie in 0.15.0. Die sechs Rollen sind unverändert.
Die Hörprobe `sound-design-ab.wav` spielt je eine Sekunde alt, dann eine Sekunde neu; Details und Zeitmarken:
[SOUND-DESIGN.md](SOUND-DESIGN.md).

## Neue feste Instrumentenbelegung

| Voice | Instrument | Gemeinsamer MIDI-Channel: Notenbereich |
|---|---|---|
| V1 | Bassdrum | C1–B1 / 36–47 |
| V2 | Rimshot / Percussion | C2–B2 / 48–59 |
| V3 | Snaredrum | C3–B3 / 60–71 |
| V4 | Tom, einschließlich Simmons-artiger Sounds | C4–B4 / 72–83 |
| V5 | Kurze, zurückhaltende Hi-Hat | C5–B5 / 84–95 |
| V6 | Laserzap / FX | C6–B6 / 96–107 |

Standard: MIDI-Channel 10 für alle Voices und Tune 0. Voices mit eigenem MIDI-Channel reagieren auf den
gesamten Notenbereich; nur Voices auf einem geteilten Channel verwenden ihre jeweilige Oktave.

Nach dem Start sind **Kit 1 „Ion Punch“ und Pattern 1 „Wireframe Funk“** geladen. Alle neuen Grooves belegen
alle sechs Spuren. Die vorherige Vier-Track-Startbelegung ist ersetzt. Die Hi-Hats sind kurz und im Pegel
deutlich unter Kick und Snare abgestimmt; die FX setzen deutlichere rhythmische Akzente.

## Grundbedienung

- Die ersten sechs schwarzen Keyboard-Tasten wählen V1–V6. OP1–OP4 entsprechen V1–V4; die nächsten zwei schwarzen Tasten V5/V6.
- Während PLAY wählt die Taste die Voice ohne zusätzlichen Sound. Bei STOP wird vorgehört; REC arbeitet wie bisher.
- HOME öffnet den Sequencer und wechselt von dort zum Mixer. HOME führt aus Pattern-/Preset-Browsern zurück zum Sequencer.
- SELECT blättert im Sequencer durch die 16-Step-Abschnitte. Die vier schwarzen Abschnittstasten springen direkt zum jeweiligen Abschnitt.
- ALGO stellt die Länge der ausgewählten Voice in einzelnen Steps von 1 bis zur Patternlänge ein. Oben zeigt `LEN` die aktuelle Tracklänge.
- Die 16 weißen Tasten bearbeiten die Steps der ausgewählten Voice. Dunkelgraue Steps liegen hinter dem Trackende. Ihre Noten bleiben gespeichert und lassen sich nach dem Verlängern wieder spielen und bearbeiten.
- Über dem Step-Gitter steht links P1–P32. Vier Balken markieren die 16-Step-Abschnitte der Patternlänge. Der laufende Abschnitt ist rosa, der betrachtete Abschnitt hell umrandet.
- OCT+ blinkt hell/dunkel, wenn es im Preset- oder Pattern-Browser eine verfügbare OK-Bestätigung auslöst. Bei der Löschabfrage bestätigt OCT-; OCT+ blinkt dort nicht.
- Im Sequencer: K1 BPM, K2 Swing, K3 Pattern-Länge 16/32/48/64 Steps, K4 Master.
- Tracks in voller Länge folgen K3. Kürzere Tracks behalten ihre Länge, solange sie in das Pattern passt. Beim Kürzen des Patterns begrenzt K3 die Tracklängen auf das neue Maximum.
- Auf einer Sound- oder GLO-Seite durchläuft SELECT die zehn Sound-Seiten. Im Mixer wählt SELECT V1–V6.
- Im Mixer regeln K1–K4 V1–V4. Bei ausgewählter V5/V6 regeln K1/K2 diese beiden Voices; K3/K4 sind dann unbelegt.
- OCT- schaltet Mute, OCT+ Solo. Auf dem Mixer hebt der Wechsel zwischen Mute und Solo den vorherigen Modus auf.
  Das Lauflicht bleibt aktiv. Außerhalb der HOME-Sequencer-/Mixer-Seiten gelten diese Mute-/Solo-Funktionen nicht.
- ALGO außerhalb des Sequencers/Pattern-Browsers regelt weiterhin den Pegel der ausgewählten Voice.

## Sound-Seiten

Stetige Klangregler, Mixerpegel, Tempo, Swing und Master ändern sich pro Rastung um vier Einheiten.
Pan, Pitch-Hüllkurve, FM-Hüllkurve und EQ-Gain rasten beim Überqueren ihrer Mitte genau am Neutralwert ein.
Filtertyp, Modell, Flanke, Wellenform, Bit-Tiefe, MIDI-Kanal und Tune gehen die verfügbaren Einstellungen einzeln durch.

| Seite | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| OSC1 / OSC2 | Wave | Frequency | Level | Pitch Envelope |
| ENV1 / ENV2 | Attack | Decay | Curve | Shape |
| MOD | FM 2→1 | ENV 2→FM | Ring Mix | Sync 1→2 |
| FX / Drive | Overdrive/Fuzz | Gain | Drive Mix | Voice Volume |
| FX / Crush | Bit-Tiefe | Hold-Rate | Crush Mix | – |
| FX / EQ + Pan | EQ Frequency | EQ Gain | – | Pan |
| SCL / Filter | Type | Cutoff | Resonance | Source |
| SCL / Model | Classic/Ladder | 12/24 dB | Filter Drive | – |
| GLO | MIDI-Channel | Tune −12…+12 | CPU | Audio Late / Cores |

EDIT wechselt OSC1/OSC2, ENV wechselt ENV1/ENV2. FX durchläuft Drive, Crush und EQ/Pan.
OSC2-Stereo bleibt aus der Firmware entfernt; der Stereo-Ausgang verteilt die Mono-Voices über Pan.

Wähle die Stimme mit einer der ersten sechs schwarzen Tasten. Drücke **SCL** für Filtertyp,
Cutoff, Resonanz und Quelle, dann nochmals **SCL** für das Modell. Bei **Ladder** wählt K2
zwischen 12 und 24 dB/Oktave und K3 regelt die Sättigung im Filter. Lowpass, Bandpass und
Highpass verwenden das gewählte Modell; Bypass gibt das Signal direkt weiter. Die Filterquelle
kann OSC1, OSC2 oder beide umfassen. Filter Drive und der Overdrive auf der FX-Seite sind getrennt.
Bei Ladder passt die Firmware den Ausgangspegel automatisch an Filtertyp und Flanke an.

## Pattern-Browser

SEQ öffnet den Pattern-Browser mit zwölf Factory-Patterns. SELECT bewegt Auswahl und Lauflicht-Vorschau.
Jede Voice wiederholt sich nach ihrer eigenen Länge, auch über das Ende der Patternlänge hinweg. OCT+ bestätigt die Auswahl. Während PLAY erfolgt der Wechsel am Ende der eingestellten Patternlänge. Im neuen Pattern starten alle Voices gemeinsam auf Step 1.
Bei mehr als 16 Patterns schaltet erneutes SEQ zwischen den beiden Seiten (1–16 / 17–32).
HOME führt immer zurück zum Sequencer; bei höchstens 16 Patterns auch SEQ. SELECT kann über die Seitengrenze hinweg zur nächsten Box und zur `+`-Box wechseln.

Die `+`-Box erzeugt per OCT+ ein neues Pattern. ALGO wählt die weiß eingerahmte Kopierquelle;
steht die Quelle auf `+`, wird ein leeres Pattern angelegt. Bei bestehendem SELECT-Target kopiert eine gewählte
Quelle dorthin; eine Sicherheitsabfrage schützt das Überschreiben (OCT+ bestätigt, OCT- bricht ab).
OCT- fragt das Löschen ab; ein weiteres OCT- bestätigt. Bis zu 32 Patterns pro Kit bleiben möglich.

Ein Factory-Sound-Kit verändert den Klang und erhält die aktuelle Pattern-Sammlung. SAVE speichert die aktuelle
Kombination aus Sounds und Patterns in einem der 16 User-Slots. Ein User-Kit lädt seine gespeicherten Patterns.

## Kits und Speichern

PRESET öffnet den Kit-Browser: 20 neue Factory-Kits, danach 16 User-Slots. SELECT/PRESET bewegt die Auswahl,
OCT+ lädt, OCT- bricht ab, HOME geht zum Sequencer. Bei STOP öffnet SAVE den Speicherbrowser;
OCT+ bestätigt, bestehende Slots benötigen eine Überschreibbestätigung. Während PLAY wird nicht gespeichert.

Die Factory-Bank ist vollständig neu. Eigene User-Slots werden durch das Update nicht automatisch gelöscht
oder umsortiert; ältere User-Kits behalten ihre eigene Spurzuordnung. Für die neue Belegung ein neues Factory-Kit
und die beim Neustart geladenen neuen Patterns verwenden. Format 9 speichert die sechs Tracklängen pro Pattern. Jeder der 16 User-Slots bietet Platz für 32 Patterns. Kits aus Formaten vor Version 9 laden mit voller Patternlänge auf allen Voices.
Vorhandene Sechs-Track-Kits (Format 7) werden zunächst nur gelesen. Beim ersten SAVE werden alle belegten Slots
verlustfrei in kompakte Einzeldatensätze übernommen, bevor die alte Bank wiederverwendet werden darf.
Dieser erste SAVE dauert länger. Weitere Saves schreiben nur das gewählte Kit in einen freien Datensatz.
Die neue Kopie wird erst nach Payload und CRC-Prüfung gültig; bis dahin bleibt die vorherige Kopie erhalten.
Nach der Umstellung können ältere Firmwareversionen die neuen User-Kits nicht mehr zuverlässig laden.
Vorhandene Kits starten mit Classic. Speichere Ladder-Edits für den Test in einem freien User-Slot.
Elektro-Six-Versionen bis 0.17.0 können neu gespeicherte Filtereinstellungen nicht lesen.
Fremde Projektdaten werden nicht automatisch überschrieben; bei blockierter Speicherregion wird ein Save abgewiesen.

Katalog und Klangcharakter: [FACTORY-KITS.md](FACTORY-KITS.md). Grooves und Velocity-Gitter:
[FACTORY-PATTERNS.md](FACTORY-PATTERNS.md). Pegelmessungen: [CALIBRATION.md](CALIBRATION.md).
