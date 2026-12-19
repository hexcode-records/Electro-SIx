"""Measure factory hits and trim against role-specific peak and energy targets."""
import json
import math
from pathlib import Path
import subprocess
import sys

here = Path(__file__).resolve().parent
out = here / 'build'
out.mkdir(exist_ok=True)
kits = json.loads((here / 'factory_six.json').read_text())['kits']

def run(*args):
    subprocess.run(args, cwd=here, check=True)

def measure():
    rows = []
    for line in subprocess.check_output([out / 'factory_metrics'], text=True).splitlines():
        _, _, peak, volume, energy, _, last, difference = line.split()
        rows.append((int(peak), int(volume), float(energy), int(last), float(difference)))
    assert len(rows) == len(kits) * 6
    return rows

run(sys.executable, here / 'generate_factory.py', '--raw')
run('clang', '-O2', '-Isrc', 'tests/factory_metrics.c', '-o', out / 'factory_metrics')
raw = measure()
levels = {}
targets = [23000, 11500, 19500, 14500, 8000, 11500]
for k in range(len(kits)):
    voices = raw[k*6:k*6+6]
    gains = [min(1.22, targets[t] / row[0]) for t,row in enumerate(voices)]
    kick = voices[0][2] * gains[0]**2
    snare = voices[2][2] * gains[2]**2
    gains[4] = min(gains[4], math.sqrt(.12*kick / voices[4][2]), math.sqrt(.17*snare / voices[4][2]))
    for t, gain in enumerate(gains):
        levels[str(k*6+t)] = max(1,min(127,math.floor(voices[t][1]*gain)))
(here / 'factory_six_volumes.json').write_text(json.dumps(levels,indent=2)+'\n')

run(sys.executable, here / 'generate_factory.py')
run('clang', '-O2', '-Isrc', 'tests/factory_metrics.c', '-o', out / 'factory_metrics')
calibrated = measure()
text = '# Electro Six – Pegelabstimmung\n\n'
text += 'Einzelhits mit Velocity 127 bei 44,1 kHz. Die Werte stammen vom Stereo-Ausgang nach Panorama.\n\n'
text += '| Kit | Kick Peak | Rim Peak | Snare Peak | Perc Peak | Hat Peak | Hat/FX Peak |\n|---|---:|---:|---:|---:|---:|---:|\n'
for k, kit in enumerate(kits):
    peaks = ' | '.join(str(row[0]) for row in calibrated[k*6:k*6+6])
    text += f"| {kit['name']} | {peaks} |\n"
(here / 'CALIBRATION.md').write_text(text)
print(f'Calibrated {len(calibrated)} factory sounds')
