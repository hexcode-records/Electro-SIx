"""Document the revised sound shapes and the old/new solo comparison timeline."""
from pathlib import Path
import json
here=Path(__file__).resolve().parent;s=json.loads((here/'factory_six.json').read_text())
rows=[line.split() for line in (here/'build/snare-tail-metrics.txt').read_text().splitlines()]
text='# ELECTRO SIX 0.15.1 – Space Circuit\n\nÜberarbeitung der Kick-, Snare- und Laser-Sounds aller 20 Kits. Rim/Percussion, Tom und kurze leise Hats bleiben klanglich wie in 0.15.0. Die Audio-Engine ist unverändert.\n\n## Neue Klangformen\n\n- 12 TRI-, 5 SINE- und 3 TRI2-Kicks: OSC1 bei 20–38 Hz, Pitch Env +48 bis +90 Halbtöne. Eine unabhängige Sinus-Sub-Hüllkurve stützt das Fundament.\n- Snare-Körper bei 92–186 Hz mit +24 bis +66 Halbtönen Pitch Env; der unabhängige Noise-Decay liegt bei 280–680 ms. Die Messung unten isoliert den Noise-Anteil.\n- Markantere Laser/FX mit stärkeren FM-/Pitch-Verläufen; zwei aufwärts gerichtete Sweeps ergänzen die fallenden Zaps. FX-Pegelziel 13500 statt 11000, plus höhere Pattern-Velocities.\n- Vier Laser-Antworten je 32-Step-Groove, sechs bis acht je 64-Step-Groove.\n\n| Kit | Kick Wave | Grundfrequenz / Pitch Env | Noise Decay | Noise-Energie nach 100 ms | Noise >80 bis ms |\n|---|---|---|---|---|---|\n'
for k,kit in enumerate(s['kits']):
 kick=kit['voices'][0]['osc1'];snare=kit['voices'][2]['osc2'];row=rows[k]
 text+=f"| {kit['name']} | {kick['wave']} | {kick['hz']} Hz / +{kick['pitch']} st | {snare['decay']} ms | {float(row[1]):.1%} | {float(row[2]):.1f} |\n"
text+='\n## A/B-Hörprobe: sound-design-ab.wav\n\nJedes Paar: 1 Sekunde alter Sound aus 0.15.0, danach 1 Sekunde neuer Sound aus 0.15.1, dann 0,2 Sekunden Pause.\nVelocity 110, echte gespeicherte Pegel und Pan-Werte; die absichtlich stärkeren FX sind daher auch lauter.\nKein Lautheitsabgleich, sondern ein Vergleich der ausgelieferten Einstellungen.\n\n| Start alt | Start neu | Kit | Voice |\n|---|---|---|---|\n'
i=0
for k in [0,2,7,10,13,18]:
 for t in [0,2,5]:
  text+=f"| {i*2.2:.1f} s | {i*2.2+1:.1f} s | {s['kits'][k]['name']} | V{t+1} |\n";i+=1
(here/'SOUND-DESIGN.md').write_text(text)
