"""Compile authored six-track velocity grids into flash-resident factory patterns."""
from pathlib import Path
import json,hashlib
here=Path(__file__).resolve().parent
source=json.loads((here/'factory_patterns.json').read_text());patterns=source['patterns']
assert len(patterns)==12
rows=[];signatures=set()
for p in patterns:
 assert p['length'] in (32,64) and 0<=p['swing']<=127 and len(p['tracks'])==6
 grid=[[0]*64 for _ in range(6)]
 for t,track in enumerate(p['tracks']):
  assert track['voice']==t+1 and track['hits']
  for step,velocity in track['hits']:
   assert 1<=step<=p['length'] and 1<=velocity<=127 and not grid[t][step-1]
   grid[t][step-1]=velocity
 sig=bytes(sum(grid,[]));assert sig not in signatures;signatures.add(sig)
 rows.append((p,grid))
out=['/* Original six-track electro grooves, dbcl Music. GPL-3.0-only. */',
 '#define ED_FACTORY_PATTERN_COUNT 12u',
 'typedef struct {const char *name;uint8_t length,swing,velocity[ED_NVOICE][64];} ed_factory_groove_t;',
 'static const ed_factory_groove_t ed_factory_grooves[ED_FACTORY_PATTERN_COUNT]={']
for p,grid in rows:
 out.append('{'+json.dumps(p['name'])+','+str(p['length'])+','+str(p['swing'])+',{'+','.join('{'+','.join(map(str,row))+'}' for row in grid)+'}},')
out.append('};\n');(here/'src/ed_factory_patterns.h').write_text('\n'.join(out))
text='# ELECTRO SIX 0.16.0 – Factory-Patterns\n\nZwölf eigenständige Electro-Grooves. Keine Transkription eines bestehenden Tracks.\nV1 Bassdrum / V2 Rim-Percussion / V3 Snare / V4 Tom / V5 kurze leise Hihat / V6 Laser-FX.\nAlle Patterns nutzen alle sechs Spuren. Akzente und Ghost-Notes sind als individuelle Velocities gespeichert.\n\n| # | Name | Steps | Swing (0–127) | Charakter |\n|---|---|---|---|---|\n'
for i,(p,grid) in enumerate(rows):text+=f"| {i+1} | {p['name']} | {p['length']} | {p['swing']} | {p['character']} |\n"
text+='\nDie Vorschau spielt je 8 Sekunden pro Pattern bei 120 BPM (insgesamt 96 Sekunden). Sound-Kits: 1, 2, 9, 18, 13, 6, 12, 20, 4, 11, 16, 19.\n\nBeim Start werden diese zwölf Patterns geladen; bis zu 32 Patterns pro User-Kit bleiben möglich. Factory-Sound-Kits wechseln weiterhin nur den Klang. User-Kits laden ihre gespeicherten Patterns.\n\n## Velocity-Gitter\n\nEin Punkt bedeutet Pause; Zahlen sind Anschlagstärken. Jede Zeile enthält 16 Steps.\n'
for p,grid in rows:
 text+='\n### '+p['name']+'\n\n```text\n'
 for bar in range(p['length']//16):
  text+='Bar '+str(bar+1)+'\n'
  for t in range(6):text+='V'+str(t+1)+' '+ ' '.join(f'{v:3}' if v else '  .' for v in grid[t][bar*16:bar*16+16])+'\n'
 text+='```\n'
(here/'FACTORY-PATTERNS.md').write_text(text)
(here/'FACTORY-PATTERNS.json').write_text(json.dumps(source,indent=2)+'\n')
print('Generated 12 six-track factory patterns / 32 and 64 steps')
