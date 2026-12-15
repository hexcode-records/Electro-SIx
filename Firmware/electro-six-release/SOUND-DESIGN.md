# ELECTRO SIX 0.15.1 – Space Circuit

Überarbeitung der Kick-, Snare- und Laser-Sounds aller 20 Kits. Rim/Percussion, Tom und kurze leise Hats bleiben klanglich wie in 0.15.0. Die Audio-Engine ist unverändert.

## Neue Klangformen

- 12 TRI-, 5 SINE- und 3 TRI2-Kicks: OSC1 bei 20–38 Hz, Pitch Env +48 bis +90 Halbtöne. Eine unabhängige Sinus-Sub-Hüllkurve stützt das Fundament.
- Snare-Körper bei 92–186 Hz mit +24 bis +66 Halbtönen Pitch Env; der unabhängige Noise-Decay liegt bei 280–680 ms. Die Messung unten isoliert den Noise-Anteil.
- Markantere Laser/FX mit stärkeren FM-/Pitch-Verläufen; zwei aufwärts gerichtete Sweeps ergänzen die fallenden Zaps. FX-Pegelziel 13500 statt 11000, plus höhere Pattern-Velocities.
- Vier Laser-Antworten je 32-Step-Groove, sechs bis acht je 64-Step-Groove.

| Kit | Kick Wave | Grundfrequenz / Pitch Env | Noise Decay | Noise-Energie nach 100 ms | Noise >80 bis ms |
|---|---|---|---|---|---|
| Ion Punch | triangle | 24 Hz / +84 st | 420 ms | 28.7% | 409.9 |
| Neon Transit | triangle | 29 Hz / +66 st | 330 ms | 19.6% | 318.1 |
| Sub Assembly | sine | 20 Hz / +90 st | 560 ms | 41.1% | 546.8 |
| Chrome Grid | triangle2 | 27 Hz / +78 st | 390 ms | 26.9% | 383.7 |
| Red Vector | triangle | 34 Hz / +60 st | 300 ms | 16.4% | 293.9 |
| Motor Pulse | triangle | 25 Hz / +72 st | 440 ms | 30.8% | 425.0 |
| Orbit Control | sine | 22 Hz / +84 st | 610 ms | 43.7% | 592.6 |
| Magnetic Tape | triangle2 | 30 Hz / +54 st | 520 ms | 47.4% | 519.0 |
| Synapse Wire | triangle | 23 Hz / +90 st | 360 ms | 23.7% | 357.0 |
| Concrete Code | triangle | 21 Hz / +84 st | 460 ms | 32.9% | 452.2 |
| Glass Circuit | triangle | 36 Hz / +48 st | 280 ms | 14.3% | 271.2 |
| Night Relay | sine | 20 Hz / +90 st | 640 ms | 46.8% | 630.9 |
| Servo Room | triangle | 28 Hz / +72 st | 400 ms | 27.4% | 395.0 |
| Bass Reactor | sine | 20 Hz / +90 st | 540 ms | 39.3% | 531.2 |
| Dust Logic | triangle | 32 Hz / +60 st | 350 ms | 23.0% | 344.0 |
| Steel Habitat | triangle2 | 26 Hz / +78 st | 500 ms | 35.9% | 483.5 |
| Photon Relay | triangle | 38 Hz / +48 st | 290 ms | 15.1% | 281.7 |
| Transit 82 | triangle | 25 Hz / +72 st | 450 ms | 32.2% | 438.7 |
| Lunar Voltage | sine | 21 Hz / +90 st | 680 ms | 47.8% | 661.0 |
| Terminal Six | triangle | 28 Hz / +78 st | 410 ms | 28.6% | 395.6 |

## A/B-Hörprobe: sound-design-ab.wav

Jedes Paar: 1 Sekunde alter Sound aus 0.15.0, danach 1 Sekunde neuer Sound aus 0.15.1, dann 0,2 Sekunden Pause.
Velocity 110, echte gespeicherte Pegel und Pan-Werte; die absichtlich stärkeren FX sind daher auch lauter.
Kein Lautheitsabgleich, sondern ein Vergleich der ausgelieferten Einstellungen.

| Start alt | Start neu | Kit | Voice |
|---|---|---|---|
| 0.0 s | 1.0 s | Ion Punch | V1 |
| 2.2 s | 3.2 s | Ion Punch | V3 |
| 4.4 s | 5.4 s | Ion Punch | V6 |
| 6.6 s | 7.6 s | Sub Assembly | V1 |
| 8.8 s | 9.8 s | Sub Assembly | V3 |
| 11.0 s | 12.0 s | Sub Assembly | V6 |
| 13.2 s | 14.2 s | Magnetic Tape | V1 |
| 15.4 s | 16.4 s | Magnetic Tape | V3 |
| 17.6 s | 18.6 s | Magnetic Tape | V6 |
| 19.8 s | 20.8 s | Glass Circuit | V1 |
| 22.0 s | 23.0 s | Glass Circuit | V3 |
| 24.2 s | 25.2 s | Glass Circuit | V6 |
| 26.4 s | 27.4 s | Bass Reactor | V1 |
| 28.6 s | 29.6 s | Bass Reactor | V3 |
| 30.8 s | 31.8 s | Bass Reactor | V6 |
| 33.0 s | 34.0 s | Lunar Voltage | V1 |
| 35.2 s | 36.2 s | Lunar Voltage | V3 |
| 37.4 s | 38.4 s | Lunar Voltage | V6 |
