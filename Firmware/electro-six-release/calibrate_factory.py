"""Measure rendered single hits and set conservative role-specific output gains."""
from pathlib import Path
import subprocess,json,sys,math
here=Path(__file__).resolve().parent;out=here/'build';out.mkdir(exist_ok=True)
def run(args):subprocess.run(list(map(str,args)),cwd=here,check=True)
def measure():
 run(['clang','-O2','-Isrc','tests/factory_metrics.c','-o',out/'factory_metrics'])
 rows=[]
 for line in subprocess.check_output([str(out/'factory_metrics')],text=True).splitlines():
  k,t,peak,volume,energy,early,last=line.split();rows.append(dict(k=int(k),t=int(t),peak=int(peak),energy=float(energy),early=float(early),last=int(last)))
 return rows
run([sys.executable,here/'generate_factory.py','--raw']);raw=measure();levels={}
targets=[21000,10500,18000,14000,5000,13500]
for k in range(20):
 rows=raw[k*6:k*6+6];gains=[min(1,targets[t]/max(1,r['peak'])) for t,r in enumerate(rows)]
 kick=rows[0]['energy']*gains[0]**2
 gains[2]=min(gains[2],math.sqrt(2.5*kick/rows[2]['energy']))
 snare=rows[2]['energy']*gains[2]**2
 gains[4]=min(gains[4],math.sqrt(.05*kick/rows[4]['energy']),math.sqrt(.07*snare/rows[4]['energy']))
 for t,g in enumerate(gains):levels[str(k*6+t)]=max(1,min(127,math.floor(127*g)))
(here/'factory_six_volumes.json').write_text(json.dumps(levels,indent=2)+'\n')
run([sys.executable,here/'generate_factory.py']);rows=measure()
source=json.loads((here/'factory_six.json').read_text())
text='# ELECTRO SIX 0.15.1 – Pegelabstimmung\n\nEinzelhits mit Velocity 127, 44,1 kHz, 3 Sekunden je Sound; Stereo-Ausgang nach Pan.\nDie Gain-Werte werden als Voice Volume in den Factory-Kits gespeichert. Audio-Engine unveraendert.\nHat-Ziel: Peak maximal 5000/32767, Einzelhit-Energie maximal 5 % der Kick und 7 % der Snare.\nPeak-Ziele: Kick 21000, Rim 10500, Snare 18000, Tom 14000, Hat 5000, FX 13500. Kein kuenstliches Anheben schwacher Quellen.\n\n| Kit | Kick Peak | Snare Peak | Hat Peak | Hat/Kick Energie | Hat/Snare Energie | Hat >80 bis ms |\n|---|---|---|---|---|---|---|\n'
for k in range(20):
 a=rows[k*6:k*6+6];hat=a[4];kick=a[0];snare=a[2]
 assert hat['peak']<=5050 and hat['energy']<=.052*kick['energy'] and hat['energy']<=.073*snare['energy']
 assert hat['last']<8820
 text+=f"| {source['kits'][k]['name']} | {kick['peak']} | {snare['peak']} | {hat['peak']} | {hat['energy']/kick['energy']:.3%} | {hat['energy']/snare['energy']:.3%} | {hat['last']*1000/44100:.1f} |\n"
(here/'CALIBRATION.md').write_text(text)
print('Calibrated 120 sounds; all hats below role peak/energy/tail limits')
