# Electro Six 0.19.2

- Der mitgelieferte Update-Loader akzeptiert den Puya P25Q80 (`0x856014`) und den UCUN UC25HQ80 (`0xB36014`) über dieselbe Prüfung wie die Firmware.
- Die Firmware liest die JEDEC-ID beim Start einmal und verwendet das Ergebnis für ihre Flash-Freigabe.

## Seit 0.19.1 enthalten

- Achtstellige USB-Kennung für den Firmware Hub, in dieser Version `FM-1_35801902`.

## Seit 0.19.0 enthalten

- Erste GitHub-Version mit eigener USB-Kennung `FM-1_358001900`. Der Build enthält die Electro-Six-Factory-Bank mit 20 Kits und zwölf Patterns.
- Die Firmware wurde im Host und als Flash-Paket geprüft. Der vollständige Installations- und Rückwechseltest mit genau dieser Datei auf dem FM-1 steht noch aus.

- Pegelabgleich zwischen Classic und Ladder nach der Sättigung. Lowpass und Highpass erhalten je nach Flanke eine Anhebung. Bandpass wird wegen des bereits höheren Pegels etwas abgesenkt.
- Die Lowpass-Anhebung gleicht bei steigender Resonanz einen Teil des Pegelverlusts im Bass aus.

## Seit 0.18.0-encodertest enthalten

- Vier statt zwei Einheiten pro Encoderrastung für stetige Parameter. Cutoff, Resonanz und Filter Drive durchlaufen ihren Bereich in 32 statt 64 Rastungen. Mixerpegel, Tempo, Swing und Master verwenden dieselbe Schrittweite.
- Modell, Filtertyp, Flanke und andere diskrete Einstellungen lassen sich einzeln anwählen. Bipolare Regler rasten beim Überqueren in der Mitte ein.

## Seit 0.18.0-laddertest enthalten

- Pro Voice ein Classic- oder DaisySP-Ladder-Filter. Auf der zweiten SCL-Seite stehen bei Ladder 12 und 24 dB/Oktave sowie Filter Drive zur Wahl.
- Lowpass, Bandpass, Highpass, Bypass und die Wahl der gefilterten Oszillatoren bleiben auf der ersten SCL-Seite.
- Der FM-1-Port arbeitet mit Festkomma und zweifacher Überabtastung. Classic bleibt für vorhandene Kits und die Factory-Bank voreingestellt.
- Vor dem Test User-Kits sichern und neue Ladder-Kits in freien Slots speichern. 0.17.0 kann Kits mit gespeicherten Ladder-Einstellungen nicht zuverlässig lesen.

## Seit 0.17.0 enthalten

- SELECT blättert im HOME-Sequencer durch die Step-Seiten. ALGO ändert die Länge der ausgewählten Voice in Einzelschritten von 1 bis zur Patternlänge. `LEN` zeigt die Länge oben im Display.
- Die Voices wiederholen sich unabhängig. Ein bestätigter Patternwechsel erfolgt am Ende der Patternlänge und startet alle Voices gemeinsam auf Step 1.
- Steps hinter dem Trackende sind dunkelgrau und für Wiedergabe und Bearbeitung gesperrt. Bereits gesetzte Noten stehen nach dem Verlängern wieder zur Verfügung.
- Format 9 speichert Tracklängen pro Pattern und Kit. Bestehende gespeicherte Patterns laden mit voller Patternlänge auf allen Voices.

## USB-Multitrack

- Electro-Six-Logo beim Start und neuer USB-Gerätename.
- USB-Aufnahme mit acht Eingängen bei 44,1 kHz / 16 Bit. Stereo-Mix auf 1–2,
  sechs Mono-Tracks auf 3–8. USB-MIDI arbeitet parallel.
- Im Host-Test laufen alle sechs Einzelspuren durch den USB-Ring bis zur Paketbildung.
  Ein Mitschnitt am FM-1 steht noch aus.

## Seit 0.16.0 enthalten

- OCT+ blinkt bei verfügbaren OK-Aktionen im Preset-Browser, beim Speichern/Überschreiben und in der Pattern-Auswahl/Kopierabfrage. Beim Löschen bestätigt weiterhin OCT-.
- Sequencer-Kopf: Pattern-Nummer links; vier bündig zum Step-Gitter ausgerichtete Balken für jeweils 16 Steps. Verfügbare Abschnitte grau, laufender Abschnitt rosa, betrachteter Abschnitt hell umrandet.
- 32 Patterns pro Kit, weiterhin 16 User-Kits. Zweimal 4×4 Boxen: Bei mehr als 16 Patterns wechselt SEQ zwischen den Seiten; HOME führt zum Sequencer. SELECT erreicht auch die `+`-Box auf der Folgeseite bei genau 16 Patterns.
- SELECT bewegt die Voransicht im Pattern-Menü. OCT+ bestätigt den Patternwechsel zum Ende des laufenden Patterns.
- Zwölf Factory-Grooves: Die bisherigen acht bleiben erhalten; neu sind **Transit 82**, **Ion Grid**, **Orbital Break** und **Neon Dispatch**. Alle sechs Voices inklusive Laser/FX werden verwendet.

## Speicherung

Das mit Format 8 eingeführte Journal speichert jedes Kit einzeln mit seinen 32 Pattern-Gittern. 18 Plätze für vier Sektoren bieten 16 aktuelle Kits plus zwei freie Schreibplätze. Beim Speichern bleibt das aktuelle Kit unangetastet, bis die neue Kopie vollständig geschrieben und geprüft ist.

Format 7 wird ohne Schreibzugriff erkannt. Beim ersten SAVE werden zuerst alle belegten alten Slots als kompakte Datensätze mit ihren jeweils 16 Patterns gesichert. Die Quellbank bleibt bis zum letzten gültigen Migrationsdatensatz erhalten. Danach werden Kits bei Bedarf auf das große Format erweitert. Klangparameter, MIDI, Tune, Pattern-Längen, Swing und alle Step-Velocities bleiben erhalten. Der erste SAVE dauert länger. Ein Downgrade nach dem Speichern kann die neuen User-Daten nicht zuverlässig lesen.

Die 20 Space-Circuit-Sound-Kits und die DSP-Engine bleiben unverändert. Sechs Voices, 44,1 kHz, 3+3 Kerne; Drive/Fuzz, Bitcrush, Filter, EQ/Pan aktiv; OSC2 mono.

`factory-patterns-preview.wav` enthält alle zwölf Grooves, je acht Sekunden. Emulator-Prüfungen und Paketprüfung liegen in `validation.txt`; der Live-Test dieser Version am Gerät steht noch aus.
