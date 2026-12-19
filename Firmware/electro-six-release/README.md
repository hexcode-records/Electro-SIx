# Electro Six 0.20.5

Electro Six für den M-VAVE FM-1 verbindet sechs Drum-Voices mit einem 64-Step-Sequencer. Jede Voice hat zwei Oszillatoren mit sechs Wavetable-Bänken, separaten Lautstärke- und Positionshüllkurven, FM, Ring und Sync. Classic- und Ladder-Filter, Drive/Fuzz, Bitcrush und EQ ergänzen die Klangerzeugung. Über USB kommen der Stereo-Mix und die sechs Einzelspuren mit 44,1 kHz in die DAW.

Die neue Factory-Bank enthält **72 Sounds in zwölf Kits und zwölf dazu passende Grooves**. **Relay Grid** und **Relay Break** sind die Startkombination. Die Klänge reichen von trockenen Kicks und kurzen Rim-Akzenten über tiefe FM-Percussion bis zu metallischen Hats und digitalen Zaps. Alle 72 Sounds verwenden mindestens eine aktive Wavetable-Positionshüllkurve.

**GLO** öffnet MIDI / CPU und wechselt beim zweiten Druck zu RANDOM. Auf RANDOM wählt K1 eine Voice oder das ganze Kit. K2 bestimmt mit TIGHT und WIDE die Stärke der Sound- und FX-Variation. OCT+ wendet sie an.

Electro Six startet mit **LADDER ECO**. ECO halbiert die Filterschritte pro Sample. Auf **MIDI / CPU** schaltet K3 rechts alle Ladder-Filter auf **2X** und links zurück auf **ECO**.

- [Installation und Bedienung](INSTALL.md)
- [Sounds und Kits](FACTORY-KITS.md) und [Grooves mit Tempoangaben](FACTORY-PATTERNS.md)
- [Klangdesign und Hörproben](SOUND-DESIGN.md)
- [Pegelabstimmung](CALIBRATION.md), [Prüfungen](PERFORMANCE.md) und [Release-Notizen](RELEASE-NOTES.md)

Die achtstellige FM-1-Kennung lautet `FM-1_35802005`. Firmware und Update-Loader erkennen den Puya P25Q80 und den UCUN UC25HQ80.

Build aus diesem Ordner mit `../build-tools/python-env/bin/python build_firmware.py`. Das Release unter `../Releases/0.20.5` enthält Updatepaket, Quellarchiv, Prüfsummen, Kataloge und Hörproben. Die bearbeitbaren Rezepte stehen in `factory_six.json` und `factory_patterns.json`.
