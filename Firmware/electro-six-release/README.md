# Electro Six 0.19.2

Electro Six 0.19.2 verwendet die achtstellige FM‑1-Kennung `FM-1_35801902`.
Firmware und Update-Loader erkennen den Puya P25Q80 und den UCUN UC25HQ80.

Der Ladder-Ausgang ist für Lowpass, Bandpass und Highpass an den Pegel von Classic angenähert.
Die Korrektur setzt hinter der Sättigungsstufe an. Beim Lowpass hebt sie den Bass bei hoher Resonanz an.

Stetige Regler ändern vier statt zwei Parameterwerte je Encoderrastung. Cutoff
durchläuft den gesamten Bereich mit 32 statt 64 Rastungen.

Der DaisySP-Ladder aus ElectroDrum 0.34.0 steht pro Voice zur Auswahl. SCL
öffnet das Filter, erneutes SCL die Modellseite mit Ladder, 12/24 dB und Filter Drive.
Der FM-1 rechnet die Ladder-Stufen mit Festkomma und zweifacher Überabtastung.
Bestehende Kits laden mit Classic. [Bedienung](INSTALL.md#sound-seiten)

Im HOME-Sequencer blättert SELECT durch die 16-Step-Abschnitte. ALGO stellt die
Länge der ausgewählten Voice von 1 Step bis zur Patternlänge ein. Jede Voice
wiederholt sich unabhängig. Bei einem Wechsel über den Pattern-Browser starten
alle Voices gemeinsam auf Step 1. Dunkelgraue Steps bleiben für die
Wiedergabe und Bearbeitung gesperrt, bis die Tracklänge sie wieder einschließt.

Neues Startlogo und neuer USB-Gerätename. Der FM-1 stellt über USB-MIDI und
USB Audio Class 1 acht Audio-Eingänge bereit. [Kanalbelegung und Aufnahme](INSTALL.md#usb-audio).

Sechs Voices bei 44,1 kHz mit 3+3-Kernverteilung, Drive/Fuzz, Bitcrush und EQ/Pan.
Die frühere Hardware-Messung der Classic-Engine betrug 89 % Peak ohne Aussetzer.
Die CPU-Last mit sechs Ladder-Voices steht am FM-1 noch zur Prüfung aus.

OCT+ blinkt bei verfügbaren OK-Aktionen in Preset- und Pattern-Verwaltung. Vier Balken
über dem Sequencer zeigen die 16-Step-Abschnitte: verfügbar grau, laufend rosa,
betrachteter Abschnitt hell umrandet.

32 Patterns pro Kit bei weiterhin 16 User-Kits. Der Browser zeigt zwei Seiten mit je
16 Boxen; bei mehr als 16 Patterns wechselt SEQ die Seite, HOME führt zum Sequencer.
SELECT bewegt nur die Vorschau, OCT+ bestätigt den nahtlosen Pattern-Wechsel.
Zwölf Factory-Grooves: acht Space-Circuit-Grooves plus Transit 82, Ion Grid,
Orbital Break und Neon Dispatch. Die 20 Sound-Kits bleiben unverändert.

Format 9 speichert die sechs Tracklängen pro Pattern. Kits aus früheren Speicherformaten
laden mit voller Patternlänge auf allen Voices. Ältere Firmware kann neu gespeicherte
Kits nicht zuverlässig lesen. Einzelheiten stehen in INSTALL.md.

Aktive Content-Quellen: `factory_six.json`, `factory_six_volumes.json`, `factory_patterns.json`.
Die Generatoren kompilieren die Tabellen und Kataloge. Ältere Vier-Voice-Rezepte und
nicht in `check.py` aufgerufene Vier-Track-Tests sind historische Quellen.

[Bedienung](INSTALL.md), [Änderungen](RELEASE-NOTES.md), [Kits](FACTORY-KITS.md),
[Grooves](FACTORY-PATTERNS.md), [Pegel](CALIBRATION.md), [Prüfungen](PERFORMANCE.md).

Build von diesem Ordner: `../build-tools/python-env/bin/python build_firmware.py`.
Das Release unter `../Releases/0.19.2` enthält FWSC, Quellarchiv, Lizenzen,
Kataloge, Screenshots und WAV-Vorschauen. Die Paketierung prüft Speicher, UI und Audio
sowie die FWSC-Struktur einschließlich des entschlüsselten App-Abbilds.
