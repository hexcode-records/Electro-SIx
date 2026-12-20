"""Write the Factory calibration report from the measured ECO host renders."""
import json
import math
from pathlib import Path

here = Path(__file__).resolve().parent
kits = json.loads((here / 'FACTORY-KITS.json').read_text())
metrics = [line.split() for line in (here / 'build/factory-metrics.txt').read_text().splitlines()]
assert len(metrics) == 6 * len(kits)

text = '# Electro Six – Pegelabstimmung\n\n'
text += 'Einzelhits mit Velocity 127 bei 44,1 kHz im Ladder-ECO-Modus. Der letzte Wert vergleicht den Anschlagspegel von Snare und Kick über das jeweils lauteste 20-ms-RMS-Fenster nach Panorama.\n\n'
text += '| Kit | Kick Peak | Rim Peak | Snare Peak | Perc Peak | Hat Peak | Hat/FX Peak | Snare relativ zur Kick |\n'
text += '|---|---:|---:|---:|---:|---:|---:|---:|\n'
for k, kit in enumerate(kits):
    rows = metrics[k*6:k*6+6]
    peaks = ' | '.join(row[2] for row in rows)
    delta = 20 * math.log10(float(rows[2][-1]) / float(rows[0][-1]))
    text += f"| {kit['name']} | {peaks} | {delta:+.2f} dB |\n".replace('.', ',')
text += '\n## Random Kick und Snare\n\n'
text += 'Die Snare-Kalibrierung verwendet in beiden Bereichen ein um 0,5 dB niedrigeres RMS-Ziel als in 1.0.0. Die Messwerte bei neutralen Mixereinstellungen stehen in `random-levels.txt`.\n'
(here / 'CALIBRATION.md').write_text(text)
