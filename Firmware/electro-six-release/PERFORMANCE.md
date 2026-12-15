# Electro Six – Nachweise und Live-Vergleich

## Ladder-Testbuild 0.18.0

Die Host-Prüfungen decken beide Flankensteilheiten, die drei Filtertypen, Resonanz,
Quellenwahl, Bypass, maximale Sättigung und das Ausklingen ab. Der Emulator prüft
sechs gleichzeitig klingende Ladder-Voices mit Effekten sowie Speichern und Laden der
Filtereinstellungen pro Voice. Die frühere CPU-Messung gilt für den Classic-Stand.

Für die Messung am FM-1 dasselbe Kit und Pattern zuerst mit Classic und dann mit
Ladder spielen. Ladder auch auf allen sechs Voices mit 24 dB und langen Decays prüfen.
Im Mixer die Spitzenlast und **AUDIO LATE** vergleichen. Den Test bei laufender
USB-Mehrspuraufnahme wiederholen.

## Messstand 0.16.0

Die Audio-Engine stammt unverändert aus 0.14.4. Am Gerät wurden dafür **89 % Peak und keine Aussetzer** gemeldet.
Die SHA256-Prüfung im Builder verhindert unbeabsichtigte DSP-Änderungen in diesem Release.

## Space Circuit – Content-Revision 2

- 20 Kits mit 120 unterschiedlichen Parametersätzen; alle Kick-/Snare-/Laser-Voices überarbeitet.
- Tief angesetzte TRI-/SINE-/TRI2-Kicks mit hohen Pitch-Sweeps, längere elektronische Snare-Noise-Fahnen, kurze reduzierte Hats und deutlichere Laser-Antworten.
- Einzelhit-Pegel und Energierelationen werden mit dem echten Integer-DSP gerendert und geprüft: [CALIBRATION.md](CALIBRATION.md).
- Zwölf 32-/64-Step-Patterns belegen alle sechs Spuren; Akzente/Ghosts liegen in den Velocity-Gittern.
- 80 Sekunden Kit-Vorschau (4 Sekunden pro Kit, gleicher erster Groove), 96 Sekunden Pattern-Vorschau
  (8 Sekunden pro Groove mit passenden Kits) und 16 Sekunden dry/Drive/Crush/kombinierte FX.

## Funktionsprüfungen

- Start mit neuem Kit 1 und neuem Pattern 1 statt alter Vier-Voice-Initialisierung.
- Alle Factory-Pattern-Step-/Velocity-/Längen-/Swing-Daten stimmen mit den autorisierten Quellgittern überein.
  Alle sechs Rollen werden getriggert, Kit-Wechsel erhalten Patterns, 64-Step-Wechsel erfolgen nahtlos.
- 19.183.500 Stereo-Ausgabesamples gegen die eingefrorene 0.14.0-Referenz bei originalen FX und OSC2 mono:
  neue 120 Sounds und 25 Tune-/Stressfälle, einschließlich Live-Edits und Retriggern.
- Alle 120 Sounds sind gültig, hörbar, begrenzt und klingen aus. Kick/Snare-Transienten und Hat-Pegel/-Energie/-Länge
  erfüllen die festgelegten Grenzen; alle 120 Parametersätze und alle zwölf Grooves sind verschieden.
- Bestehende Filter-/EQ-/Drive-/Fuzz-/Quantizer-/Hold-/Pan-Referenzen, UI, MIDI, Mixer, Pattern-Browser,
  Save/CRC/Unterbrechungen, Core-Recovery und Ausgangs-Fades bleiben geprüft.

## Gerätetest der neuen Sounds

Nach der Installation neu starten, auf GLO **2 CORES** prüfen und die zwölf Grooves mit unterschiedlichen
Factory-Kits spielen. Auch Mixer/Fader, Voice-Auswahl und Pattern-Wechsel ausprobieren; AVG, PEAK und AUDIO LATE notieren.
Für einzelne Peak-Vergleiche jeweils denselben Neustart-/Ladeablauf verwenden.

Die Engine hat sich am Gerät bewährt. Neue Patterns und Soundeinstellungen verändern aber die konkrete Last;
die 89 % sind die frühere Messung, keine zugesagte Obergrenze für jedes neue Kit oder jede Reglerstellung.

## Zusätzliche Prüfungen für Space Circuit

- Alle 20 isolierten Snare-Noise-Spuren besitzen Energie nach 100 ms und bleiben länger als 150 ms über der Messschwelle.
- Kick- und Snare-Transienten haben an die bewusst längeren Körper/Fahnen angepasste Energiefenster; Pegelgrenzen bleiben erhalten.
- V6 ist in jedem Groove viermal pro 32 Steps beziehungsweise sechs- bis achtmal pro 64 Steps enthalten, mit kräftigen Akzenten.
- Die Parameter der V2-/V4-/V5-Sounds stimmen exakt mit 0.15.0 überein; jede V1-/V3-/V6-Voice unterscheidet sich.
- Die zusätzliche A/B-Hörprobe vergleicht die eingefrorene 0.15.0-Bank mit der Revision, beide durch denselben DSP.

Längere Snare-Fahnen und andere Wellenformen verändern die konkrete Last. Der neue Content muss wie bisher am Gerät gespielt werden;
die DSP-Implementierung ist unverändert.

## Neue Prüfungen in 0.16.0

- Alle 16 User-Kits mit 32 vollständig belegten Patterns, sechs Voices, 64 Steps und unterschiedlichen Velocities sowie MIDI/Tune gespeichert und erneut geladen.
- Bestehende Format-7-Banken mit 16 belegten Kits: Lesen ohne Schreiben; Übernahme aller Kits und Abbruch an jeder Erase-/Program-Grenze während Migration und normalem Save, anschließend erneutes Lesen und Wiederaufnahme.
- Abgebrochene Commit-Header, CRC-Fallback, volle Bank, wiederholte Journal-Rotation und Schutz fremder Daten.
- OCT+-LED in beiden Blinkphasen: gültige/leere Preset-Slots, Speichern/Overwrite, Pattern-Auswahl, Kopieren und Löschen.
- Zwei Pattern-Seiten einschließlich P32, SELECT-Vorschau, bestätigter Taktwechsel, Kopieren/Löschen und Kapazitätsgrenze; Abschnittsbalken bei 16/32/48/64 Steps sowie abweichender Spiel-/Ansichtsposition.
- Teil- und Voll-Redraw ergeben dieselben Frames; Screenshots der neuen Anzeigen liegen in `pattern-navigation-preview.png`.

Diese Prüfungen ersetzen keine neue CPU-Messung am Gerät. Es gibt keine zusätzliche Audio-Bearbeitung im Sample-Pfad.
