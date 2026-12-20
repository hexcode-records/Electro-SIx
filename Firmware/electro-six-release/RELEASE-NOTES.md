# Electro Six 1.0

Electro Six 1.0 ist die erste Hauptversion für den M-VAVE FM-1. Die Factory-Bank verbindet klassische Electro-Drums mit Wavetable-Morphs, FM-Percussion und digitalen Akzenten.

- Sechs Drum-Voices mit je zwei Oszillatoren, statischen Wellenformen und sechs Wavetable-Bänken. Jeder Oszillator hat eigene Lautstärke- und Positionshüllkurven. Die OSC-Seiten zeigen die Wellenform während des Morphens.
- Zwölf neu abgestimmte Factory-Kits mit 72 ausgewählten RANDOM-Sounds, zwölf passende Grooves und 16 User-Kit-Slots. Bis zu 64 Steps pro Pattern und eigene Schleifenlängen pro Voice.
- RANDOM für einzelne Voices und ganze Kits. TIGHT und WIDE variieren Klang und Effekte. Die Random-Snare verwendet WT TOM, hochpassgefiltertes Rauschen und Overdrive. Ihr Zielpegel liegt in beiden Bereichen 0,5 dB unter dem vorherigen Teststand. In den Factory-Kits liegt der Anschlagspegel der Snare rund 1 dB unter der Kick.
- Classic- und Ladder-Filter, Drive/Fuzz, Bitcrush und EQ. Ladder startet in ECO. Die sechs Stimmen verteilen sich zu gleichen Teilen auf beide Rechenkerne.
- Acht USB-Audiokanäle bei 44,1 kHz mit Stereomix und sechs Einzelspuren sowie USB-MIDI.

## Änderungen in 0.20.9

- RANDOM auf V3 basiert auf WT TOM um 80 Hz, Noise mit Hochpass um 750 Hz und Overdrive mit Gain und Mix um 0,80. Die Varianten streuen Stimmung, Pitch-Hüllkurve, Wavetable-Position, Decay, Filter und Drive um diese Vorlage.
- Die Pegelkalibrierung stimmt die Snare auf die Kick ab. Die gewählten Mixerpegel werden beim Würfeln übernommen.

## Änderungen in 0.20.8

- RANDOM auf V3 erzeugt in TIGHT und WIDE drei Snare-Charaktere mit unterschiedlich abgestimmtem Wavetable-Körper, Rauschen, Overdrive und Bitcrush. Die Pitch-Hüllkurve bleibt dezent.
- Der Anschlagspegel der Snare ist auf die Kick abgestimmt. Im Startkit Relay Grid liegt der gemessene Median beider Stimmen bei gleicher Velocity jetzt praktisch gleichauf.

## Seit 0.20.7 enthalten

- SAVE kann freie Speicherplätze nutzen, wenn außerhalb davon fremde Projektdaten in der Kit-Region stehen. Bei der Migration prüft Electro Six vor dem ersten Schreibzugriff den Platzbedarf. Fremde Sektoren bleiben geschützt.
- Der Sequencer nutzt die vom Tastenscanner erfassten Anschläge. Damit wird ein Step auch gesetzt, wenn die Taste vor der nächsten Abfrage durch die Oberfläche bereits losgelassen wurde.

## Seit 0.20.6 enthalten

- Drive, Bitcrush und Pegelberechnung verwenden Festkomma-Multiplikation für konstante Teiler. EQ und Classic-Filter sparen Arbeit mit 32‑Bit-Zwischenergebnissen. Der Audiopfad überspringt deaktivierten Bitcrush und neutralen EQ.
- Die Audiokerne teilen sich RAM-Kopien der Overdrive-, Hüllkurven- und Tonhöhentabellen. Statische Oszillatoren berechnen bei konstanter Bandbreite ihre Bandbegrenzungsstufe und Überblendung nur einmal.
- Die Host-Renders für Ladder ECO und 2X stimmen bitgenau mit 0.20.5 überein.

## Seit 0.20.5 enthalten

- Drive/Fuzz berechnet Sättigungsgrenzen beim Einstellen des Gains und nutzt den vorberechneten Pegel für bereits gesättigte Samples.
- Bitcrush verwendet kürzere Rechenwege bei voller Abtastrate, 16 Bit und vollem Effektmix. Peak-EQ und Classic-Filter ersetzen mehrere Divisionen durch Schiebeoperationen mit gleicher Rundung.
- Der Audiopfad bestimmt die bandbegrenzte Wavetable-Stufe direkt. Die sechs Tabellenbänke und häufig ausgeführte Audio-Routinen liegen im RAM. Die beiden Audiokerne teilen sich eine Kopie der Tabellen.
- Der Vergleich mit 0.20.4 liefert bitgleiche Stereo-Frames für ECO und 2X.

## Seit 0.20.4 enthalten

- Ladder startet im ECO-Modus. Auf GLO schaltet K3 rechts für die laufende Sitzung auf 2X und links zurück auf ECO.

## Seit 0.20.3 enthalten

- Kürzere Rechenwege für Drive/Fuzz, Peak-EQ und den Filter-Bypass. Beim Laden eines Kits entfällt eine doppelte Voice-Konfiguration.
- ECO verwendet einen Filterschritt pro Sample mit eigener Kalibrierung und 12 kHz maximalem Cutoff.
- Der 2X-Render stimmt im Host-Test mit dem von 0.20.2 überein. Das Speicherformat bleibt Format 11.

## Seit 0.20.2 enthalten

- RANDOM variiert zusätzlich Drive/Fuzz, Bitcrush und den Peak-EQ. TIGHT nutzt kleinere Effektbereiche als WIDE.
- 96 kalibrierte Varianten je Stimme und Bereich. Die Firmware übernimmt die auf dem Host nach den Effekten berechneten Oszillatorpegel. Die Mixerfader und das Panorama bleiben bei der Einstellung des jeweiligen Tracks.
- Der Test prüft Anschlags-RMS und Spitzenpegel neutral eingestellter Variationen. Das Speicherformat bleibt Format 11.

## Seit 0.20.1 enthalten

- Zweimal GLO öffnet RANDOM. Die Karten heißen Target und Range mit größerer Schrift. Die Aktion OCT+ Generate erscheint mit heller Fläche und dunkler Schrift.
- WT RIM und WT TOM ergänzen die Wavetable-Auswahl. Die neuen Bänke haben je acht Formen mit 128 Punkten. RIM wird auf V2, TOM auf V4 der Factory-Kits und für die entsprechenden Random-Sounds eingesetzt.
- Factory-Pegel von Rim / Clap und Tom / Percussion neu abgestimmt. Das Kit-Speicherformat bleibt Format 11. Die IDs der bisherigen Bänke sind identisch.

## Seit 0.20.0 enthalten

- Komplett neue Factory-Bank mit 72 Sounds in zwölf Kits. Jede Voice nutzt mindestens eine aktive Wavetable-Positionshüllkurve.
- Zwölf eigenständige 32- und 64-Step-Grooves für die neue Bank. Kit und Groove sind nach Nummer gepaart und lassen sich frei kombinieren.
- RANDOM erzeugt eine einzelne Voice oder ein ganzes Kit aus rollenspezifischen Ausgangssounds. TIGHT und WIDE variieren Stimmung, Position und die Hüllkurven. Noten, Transport sowie Mixer- und MIDI-Einstellungen bleiben erhalten.
- Vier Wavetable-Bänke, unabhängige WT-Hüllkurven je Oszillator, räumliche Anzeige, sechs Voices und acht USB-Audiokanäle.
- Neu beim Start sind **Relay Grid** und **Relay Break**. User-Slots werden nur über SAVE beschrieben.
- Im Emulator und als Updatepaket geprüft. Die Hardwaremessung für 0.20.0 steht aus.

## Seit 0.19.6 enthalten

- **WT Morph Lab** ergänzt die Factory-Kits als Preset 21. Sechs Voices zeigen zum Sinus abklingende BODY-Kick, kurze und längere SNAP-Snares, negativen LASER-Clap-Morph und zwei METAL-Hats.
- Die WAV-Hörprobe vergleicht pro Voice einen Hit bei 0 % Wavetable-Tiefe und einen mit aktiver Hüllkurve. Anschließend spielt P1 „Wireframe Funk“ mit dem neuen Kit.

## Seit 0.19.5 enthalten

- Eigene Wavetable-Hüllkurve pro Oszillator mit Attack, Decay, Curve und bipolarer Tiefe. Im ENV-Bereich wechselt SELECT den Oszillator und ENV das Ziel zwischen AMP ENV und WT ENV.
- Die helle Kurve zeigt beim Spielen die modulierte Wavetable-Position. Vier verblassende Kurven zeigen die benachbarten Positionen.
- Format 11 speichert die neuen Einstellungen. Bänke und Grundpositionen aus Format 10 werden übernommen, und die neuen Tiefe-Regler starten bei 0 %.

## Seit 0.19.4 enthalten

- Vier gemeinsam gespeicherte Bänke mit je acht Wellenformen, 128 Punkten und sieben Bandbegrenzungsstufen. BODY für Kick und Tom, SNAP für perkussive Attacks, METAL für Hats und Cymbals, LASER für Pitch-Sweeps und FM.
- K1 wählt auf jeder OSC-Seite Wellenform oder Bank. ALGO regelt bei einer Bank die Position. Die aktuelle Kurve liegt vor vier verblassenden Hintergrundkurven, auch bei statischen Wellenformen.
- Das frühere TABLE lädt als WT BODY. Format 10 bleibt lesbar. Für den Rückwechsel auf 0.19.3 Kits mit SNAP, METAL oder LASER in einem freien Slot speichern.

## Seit 0.19.3 enthalten

- **TABLE** ergänzt die neun bisherigen Wellenformen. Beide Oszillatoren einer Voice greifen auf dieselbe Bank mit acht bandbegrenzten Wellenformen zu. **ALGO** stellt die Position auf der jeweiligen OSC-Seite ein.
- Beide OSC-Seiten zeichnen die gewählte Wellenform und zeigen bei TABLE die Position in Prozent.
- Format 10 speichert beide Positionen pro Voice. Der Build liest ältere Kits einschließlich Format 9. Für den Rückwechsel auf 0.19.2 Test-Kits separat in einem freien Slot speichern.
- Test am Gerät offen. Für den Lastvergleich auf GLO **CPU PEAK** und **AUDIO LATE** prüfen, mit sechs gleichzeitig klingenden Voices, beiden Oszillatoren in TABLE und laufender USB-Aufnahme.

## Seit 0.19.2 enthalten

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
