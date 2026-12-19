"""Compile authored six-track velocity grids into flash-resident factory patterns."""
from pathlib import Path
import json
here=Path(__file__).resolve().parent
source=json.loads((here/'factory_patterns.json').read_text());patterns=source['patterns']
kits=json.loads((here/'FACTORY-KITS.json').read_text())
rows=[];signatures=set()
for p in patterns:
 assert p['length'] in (32,64) and 0<=p['swing']<=127 and len(p['tracks'])==6
 assert 1<=p['kit']<=len(kits) and 20<=p['suggested_bpm']<=240
 grid=[[0]*64 for _ in range(6)]
 for t,track in enumerate(p['tracks']):
  assert track['voice']==t+1 and track['hits']
  for step,velocity in track['hits']:
   assert 1<=step<=p['length'] and 1<=velocity<=127 and not grid[t][step-1]
   grid[t][step-1]=velocity
 sig=bytes(sum(grid,[]));assert sig not in signatures;signatures.add(sig)
 rows.append((p,grid))
out=['/* Original six-track electro grooves, dbcl Music. GPL-3.0-only. */',
 f'#define ED_FACTORY_PATTERN_COUNT {len(rows)}u',
 'typedef struct {const char *name;uint8_t length,swing,kit,bpm,velocity[ED_NVOICE][64];} ed_factory_groove_t;',
 'static const ed_factory_groove_t ed_factory_grooves[ED_FACTORY_PATTERN_COUNT]={']
for p,grid in rows:
 out.append('{'+json.dumps(p['name'])+f",{p['length']},{p['swing']},{p['kit']-1},{p['suggested_bpm']},"+'{'+','.join('{'+','.join(map(str,row))+'}' for row in grid)+'}},')
out.append('};\n');(here/'src/ed_factory_patterns.h').write_text('\n'.join(out))
text='# Electro Six – Factory-Grooves\n\nAkzente und Ghost-Notes haben eigene Anschlagstärken. Die Hörprobe spielt jeden Groove acht Sekunden mit dem zugeordneten Kit und dem empfohlenen Tempo.\n\n| # | Groove | Kit | Steps | BPM | Swing | Charakter |\n|---|---|---|---|---|---|---|\n'
for i,(p,grid) in enumerate(rows):text+=f"| {i+1} | {p['name']} | {kits[p['kit']-1]['name']} | {p['length']} | {p['suggested_bpm']} | {p['swing']} | {p['character']} |\n"
text+='\nDie Auswahl im Pattern-Browser behält das aktuelle Kit und Tempo bei. Für die Kombination aus der Hörprobe wähle das passende Kit und stelle das empfohlene Tempo ein.\n\n## Velocity-Gitter\n\nEin Punkt bedeutet Pause; Zahlen sind Anschlagstärken. Jede Zeile enthält 16 Steps.\n'
for p,grid in rows:
 text+='\n### '+p['name']+'\n\n```text\n'
 for bar in range(p['length']//16):
  text+='Bar '+str(bar+1)+'\n'
  for t in range(6):text+='V'+str(t+1)+' '+ ' '.join(f'{v:3}' if v else '  .' for v in grid[t][bar*16:bar*16+16])+'\n'
 text+='```\n'
(here/'FACTORY-PATTERNS.md').write_text(text)
(here/'FACTORY-PATTERNS.json').write_text(json.dumps(source,indent=2)+'\n')
print(f'Generated {len(rows)} six-track Electro grooves / 32 and 64 steps')
