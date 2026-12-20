# Electro Six 1.0 für M-VAVE FM-1

**electro-six-fm1-1.0.fwsc** ist die Installationsdatei für den FM-1-Updater.
Die `.bin` ist ein Entwicklungsartefakt. Die achtstellige Paketidentität lautet `FM-1_35810000`.
Firmware und Update-Loader erkennen den Puya P25Q80 (`0x856014`) und den UCUN UC25HQ80 (`0xB36014`).

## Factory-Kits und Grooves

Beim Start sind Kit 1 **Relay Grid** und Groove P1 **Relay Break** geladen. **PLAY** startet den Groove. Bei STOP spielst du die sechs Sounds einzeln auf den ersten sechs schwarzen Tasten. Über **PRESET** wählst du eines der zwölf Kits. Über **SEQ** wählst du einen der zwölf Grooves. Bestätige jeweils mit **OCT+**.

Die Kits enthalten ausgewählte TIGHT- und WIDE-Würfe. Kit und Groove sind nach Nummer aufeinander abgestimmt. Für die Kombinationen aus der Hörprobe wähle beide und stelle das empfohlene Tempo auf HOME mit K1 ein. [Kit-Katalog](FACTORY-KITS.md) · [Grooves und Tempi](FACTORY-PATTERNS.md)

## Random

**GLO** öffnet **MIDI / CPU**. Drücke **GLO** erneut für **RANDOM**. Unter **Target** wählst du mit K1 die ausgewählte Voice oder **WHOLE KIT**. Beim Einzelmodus wählst du die Spur mit den ersten sechs schwarzen Tasten. Unter **Range** stellt K2 **TIGHT** oder **WIDE** ein. Beide Bereiche variieren Stimmung, Wavetable und Hüllkurven sowie Drive/Fuzz, Bitcrush und EQ. WIDE verwendet größere Klang- und Effektbereiche.

**OCT+** erzeugt die Variante. Kalibrierte Oszillatorpegel gleichen Lautstärkeunterschiede durch den Wurf aus. Pattern, Tempo, Mixerpegel, Panorama, MIDI-Kanal und Tune bleiben erhalten. Bei laufendem Pattern übernimmt die Firmware die Klänge mit einem kurzen Audio-Fade. **SAVE** bei STOP speichert das Ergebnis in einem User-Slot.

V3 verwendet in **TIGHT** und **WIDE** WT TOM, hochpassgefiltertes Rauschen auf OSC 2 und Overdrive. Die Grundfrequenz von OSC 1 variiert in TIGHT zwischen etwa 69 und 92 Hz und in WIDE zwischen etwa 59 und 106 Hz. Die Hörprobe `random-snare-preview.wav` spielt zuerst die nachgebaute Vorlage, dann einen TIGHT-Wurf und zwei WIDE-Würfe von tief nach hoch, jeweils mit derselben Kick und einer Snare-Volume von 0,65.

## Wavetable ausprobieren

1. Wähle eine Voice. **EDIT** öffnet OSC 1 und wechselt beim nächsten Druck zu OSC 2.
2. Wähle mit **K1 / WAVE** hinter VOWEL die Bank **WT BODY**, **WT SNAP**, **WT METAL**, **WT LASER**, **WT RIM** oder **WT TOM**. Die neun statischen Wellenformen stehen davor zur Auswahl.
3. Drehe **ALGO**. Es regelt die Grundposition von 0 bis 100 % für den angezeigten Oszillator. Vorne siehst du die aktuelle Form, auch bei laufender Positionshüllkurve. Die vier verblassenden Kurven zeigen Formen in der Umgebung dieser Position. Statische Wellenformen zeichnen ihre Kurve auf allen fünf Ebenen.
4. Stelle OSC 1 und OSC 2 unabhängig ein. Mit **K3** regelst du den Pegel des Oszillators. Der Pegel der gesamten Voice liegt weiterhin im Mixer und auf der Drive-Seite.

| Bank | Klang und Einsatz |
|---|---|
| **BODY** | Sinus bis obertonreicher Körper. Für Kick, Tom und Sub. Enthält die Formen aus dem ersten Testbuild mit halber Phasenauflösung. |
| **SNAP** | Von kurzem, rundem Klick bis zu helleren Attack-Spektren für Snare, Clap-Layer und Rim. |
| **METAL** | Weit auseinanderliegende, zunehmend höhere Teiltöne für Hats, Cymbals und metallische Percussion. |
| **LASER** | Hohle und gefaltete Formen für Pitch-Sweeps, FM und FX-Hits. |
| **RIM** | Hohle Stick-Klänge bis zu härteren Attack-Formen für Rimshots und Clap-Layer. V2 nutzt die Bank in allen Factory-Kits. |
| **TOM** | Runde bis obertonreiche Formen für Toms und tonale FM-Percussion. V4 nutzt die Bank in allen Factory-Kits. |

Alle sechs Bänke haben je acht Formen mit 128 Punkten. RIM und TOM kommen mit fünf Bandbegrenzungsstufen aus, weil ihre Formen bis zum 16. Teilton reichen. BODY, SNAP, METAL und LASER nutzen sieben Stufen. Beide Oszillatoren wählen Bank und Position unabhängig.

## Wavetable-Hüllkurve

Drücke **ENV**, um zur Lautstärke-Hüllkurve des angezeigten Oszillators zu wechseln. Im ENV-Bereich schaltet **SELECT** zwischen OSC 1 und OSC 2 um. **ENV** wechselt für den gewählten Oszillator zwischen **AMP ENV** und **WT ENV**.

Auf **WT ENV** steuert K1 den Attack, K2 den Decay, K3 die Abklingkurve und K4 die bipolare Modulationstiefe. **0 % DEPTH** lässt die Grundposition stehen. Positive Tiefe verschiebt die Position beim Anschlag nach rechts, negative nach links. Beim Ausklingen kehrt sie zur mit ALGO gewählten Grundposition zurück.

Für eine Kick mit hellem Attack und sinusförmigem Ausklang wähle bei OSC 1 **WT BODY** und **ALGO 0 %**. Stelle **WT ENV** auf **Attack 0 ms**, **Decay etwa 150 ms**, **Curve 4** und **Depth +100 %**. Ein längerer AMP-Decay macht den Sinus am Ende hörbar.

User-Kits mit Wavetable-Hüllkurven werden im Kit-Format 11 gespeichert, das auch 0.20.9 verwendet.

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

Sechs Voices laufen bei 44,1 kHz, mit je drei Voices pro Kern. Auf **GLO** zeigt die CPU-Karte
die mittlere und maximale Last. **AUDIO LATE** zählt verpasste Audio-Deadlines.

## Instrumentenbelegung

| Voice | Instrument | Gemeinsamer MIDI-Channel: Notenbereich |
|---|---|---|
| V1 | Bassdrum | C1–B1 / 36–47 |
| V2 | Rim / Clap | C2–B2 / 48–59 |
| V3 | Snaredrum | C3–B3 / 60–71 |
| V4 | Tom / FM-Percussion | C4–B4 / 72–83 |
| V5 | Closed Hat | C5–B5 / 84–95 |
| V6 | Open Hat / Zap | C6–B6 / 96–107 |

Standard: MIDI-Channel 10 für alle Voices und Tune 0. Voices mit eigenem MIDI-Channel reagieren auf den
gesamten Notenbereich; nur Voices auf einem geteilten Channel verwenden ihre jeweilige Oktave.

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
- SELECT blättert durch die acht Sound-Seiten. Im ENV-Bereich wechselt SELECT den Oszillator. Im Mixer wählt SELECT V1–V6.
- Im Mixer regeln K1–K4 V1–V4. Bei ausgewählter V5/V6 regeln K1/K2 diese beiden Voices; K3/K4 sind dann unbelegt.
- OCT- schaltet Mute, OCT+ Solo. Auf dem Mixer hebt der Wechsel zwischen Mute und Solo den vorherigen Modus auf.
  Das Lauflicht bleibt aktiv. Außerhalb der HOME-Sequencer-/Mixer-Seiten gelten diese Mute-/Solo-Funktionen nicht.
- ALGO regelt auf OSC-Seiten mit einer WT-Bank die Wavetable-Position. Auf den übrigen Sound-Seiten regelt er den Pegel der ausgewählten Voice.

## Sound-Seiten

Stetige Klangregler, Mixerpegel, Tempo, Swing und Master ändern sich pro Rastung um vier Einheiten.
Pan, Pitch-Hüllkurve, FM-Hüllkurve und EQ-Gain rasten beim Überqueren ihrer Mitte genau am Neutralwert ein.
Filtertyp, Modell, Flanke, Wellenform, Bit-Tiefe, MIDI-Kanal und Tune gehen die verfügbaren Einstellungen einzeln durch.

| Seite | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| OSC1 / OSC2 | Wave | Frequency | Level | Pitch Envelope |
| AMP ENV OSC1 / OSC2 | Attack | Decay | Curve | Shape |
| WT ENV OSC1 / OSC2 | Attack | Decay | Curve | Depth |
| MOD | FM 2→1 | ENV 2→FM | Ring Mix | Sync 1→2 |
| RANDOM | Target | Range | – | – |
| FX / Drive | Overdrive/Fuzz | Gain | Drive Mix | Voice Volume |
| FX / Crush | Bit-Tiefe | Hold-Rate | Crush Mix | – |
| FX / EQ + Pan | EQ Frequency | EQ Gain | – | Pan |
| SCL / Filter | Type | Cutoff | Resonance | Source |
| SCL / Model | Classic/Ladder | 12/24 dB | Filter Drive | – |
| GLO | MIDI-Channel | Tune −12…+12 | Ladder ECO / 2X | Audio Late / Cores |

EDIT wechselt OSC1/OSC2. Im ENV-Bereich wechselt ENV zwischen AMP und WT, SELECT zwischen OSC1 und OSC2. FX durchläuft Drive, Crush und EQ/Pan.
OSC2-Stereo bleibt aus der Firmware entfernt; der Stereo-Ausgang verteilt die Mono-Voices über Pan.

Wähle die Stimme mit einer der ersten sechs schwarzen Tasten. Drücke **SCL** für Filtertyp,
Cutoff, Resonanz und Quelle, dann nochmals **SCL** für das Modell. Bei **Ladder** wählt K2
zwischen 12 und 24 dB/Oktave und K3 regelt die Sättigung im Filter. Lowpass, Bandpass und
Highpass verwenden das gewählte Modell; Bypass gibt das Signal direkt weiter. Die Filterquelle
kann OSC1, OSC2 oder beide umfassen. Filter Drive und der Overdrive auf der FX-Seite sind getrennt.
Bei Ladder passt die Firmware den Ausgangspegel automatisch an Filtertyp und Flanke an.

Electro Six startet mit **LADDER ECO**. ECO rechnet mit einem Filterschritt pro Sample und
begrenzt den Ladder-Cutoff auf 12 kHz. Bei hohen Cutoffs, starker Resonanz und Filter Drive
kann sich die Klangfarbe ändern. Auf **GLO** wählt **K3 rechts** für alle Ladder-Filter
**LADDER 2X** und **K3 links** wieder **LADDER ECO**. Der Wechsel greift beim nächsten Anschlag
jeder Voice, gilt bis zum Neustart und setzt **CPU PEAK** zurück.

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

PRESET öffnet den Kit-Browser mit zwölf Factory-Kits und 16 User-Slots. SELECT/PRESET bewegt die Auswahl,
OCT+ lädt, OCT- bricht ab, HOME geht zum Sequencer. Bei STOP öffnet SAVE den Speicherbrowser;
OCT+ bestätigt, bestehende Slots benötigen eine Überschreibbestätigung. Während PLAY wird nicht gespeichert.

Die Factory-Bank ist vollständig neu. Eigene User-Slots werden durch das Update nicht automatisch gelöscht
oder umsortiert; ältere User-Kits behalten ihre eigene Spurzuordnung. Für die neue Belegung ein neues Factory-Kit
und die beim Neustart geladenen neuen Patterns verwenden. Format 11 speichert die beiden Wavetable-Hüllkurven zusätzlich zu den Grundpositionen und Tracklängen. Jeder der 16 User-Slots bietet Platz für 32 Patterns. Kits aus Formaten vor Version 9 laden mit voller Patternlänge auf allen Voices.
Vorhandene Sechs-Track-Kits (Format 7) werden zunächst nur gelesen. Beim ersten SAVE werden alle belegten Slots
verlustfrei in kompakte Einzeldatensätze übernommen, bevor die alte Bank wiederverwendet werden darf.
Dieser erste SAVE dauert länger. Weitere Saves schreiben nur das gewählte Kit in einen freien Datensatz.
Die neue Kopie wird erst nach Payload und CRC-Prüfung gültig; bis dahin bleibt die vorherige Kopie erhalten.
Nach der Umstellung können ältere Firmwareversionen die neuen User-Kits nicht mehr zuverlässig laden.
Elektro-Six-Versionen bis 0.17.0 können neu gespeicherte Filtereinstellungen nicht lesen.
Wenn fremde Projektdaten in der Kit-Region liegen, sucht SAVE nach einem passenden Bereich in freien oder für Electro Six ausgewiesenen Sektoren. Ein Kit braucht vier zusammenhängende Sektoren an einem 16-KiB-Speicherplatz. **NO FREE KIT STORE** erscheint, wenn kein passender Bereich verfügbar ist. **FLASH LOCKED** zeigt eine aktive Schreibsperre.

Katalog und Klangcharakter: [FACTORY-KITS.md](FACTORY-KITS.md). Grooves und Velocity-Gitter:
[FACTORY-PATTERNS.md](FACTORY-PATTERNS.md). Pegelmessungen: [CALIBRATION.md](CALIBRATION.md).
