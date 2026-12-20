# Electro Six 1.0

Electro Six für den M-VAVE FM-1 verbindet sechs Drum-Voices mit einem 64-Step-Sequencer. Jede Voice hat zwei Oszillatoren mit sechs Wavetable-Bänken, separaten Lautstärke- und Positionshüllkurven, FM, Ring und Sync. Classic- und Ladder-Filter, Drive/Fuzz, Bitcrush und EQ ergänzen die Klangerzeugung. Über USB kommen der Stereo-Mix und die sechs Einzelspuren mit 44,1 kHz in die DAW.

Die Factory-Bank enthält **72 ausgewählte RANDOM-Sounds in zwölf Kits und zwölf dazu passende Grooves**. **Relay Grid** und **Relay Break** sind die Startkombination. Die Klänge reichen von trockenen Kicks und kurzen Rim-Akzenten über tiefe FM-Percussion bis zu metallischen Hats und digitalen Zaps.

**GLO** öffnet MIDI / CPU und wechselt beim zweiten Druck zu RANDOM. Auf RANDOM wählt K1 eine Voice oder das ganze Kit. K2 bestimmt mit TIGHT und WIDE die Stärke der Sound- und FX-Variation. OCT+ wendet sie an. Die Random-Snare basiert auf einer WT-TOM-Referenz mit hochpassgefiltertem Rauschen und kräftigem Overdrive. TIGHT und WIDE variieren unter anderem Stimmung, Wavetable-Position und Decay.

Electro Six startet mit **LADDER ECO**. ECO halbiert die Filterschritte pro Sample. Auf **MIDI / CPU** schaltet K3 rechts alle Ladder-Filter auf **2X** und links zurück auf **ECO**.

- [Installation und Bedienung](INSTALL.md)
- [Sounds und Kits](FACTORY-KITS.md) und [Grooves mit Tempoangaben](FACTORY-PATTERNS.md)
- [Klangdesign und Hörproben](SOUND-DESIGN.md)
- [Pegelabstimmung](CALIBRATION.md), [Prüfungen](PERFORMANCE.md) und [Release-Notizen](RELEASE-NOTES.md)

Die achtstellige FM-1-Kennung lautet `FM-1_35810000`. Firmware und Update-Loader erkennen den Puya P25Q80 und den UCUN UC25HQ80.

Build aus diesem Ordner mit `../build-tools/python-env/bin/python build_firmware.py`. Das Release unter `../Releases/1.0` enthält Updatepaket, Quellarchiv, Prüfsummen, Kataloge und Hörproben. `factory_random_variants.json` enthält die ausgewählten Würfe und Mixerpegel. `factory_six.json` enthält die Ausgangsrezepte für RANDOM und `factory_patterns.json` die Groove-Rezepte.
