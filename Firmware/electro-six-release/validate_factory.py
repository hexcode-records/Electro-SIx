"""Validate the authored library, rendered role balance, and original six-track grooves."""
from pathlib import Path
import json
here=Path(__file__).resolve().parent
source=json.loads((here/'factory_six.json').read_text());catalog=json.loads((here/'FACTORY-KITS.json').read_text())
roles=['Bassdrum','Rimshot / Percussion','Snaredrum','Tom','Hihat','Laserzap / FX']
assert len(catalog)==20 and len({k['name'] for k in catalog})==20
baseline=json.loads((here/'tests/reference_0150/FACTORY-KITS.json').read_text())
params=[]
for kit in catalog:
 assert len(kit['voices'])==6
 for t,v in enumerate(kit['voices']):
  assert v['role']==roles[t] and v['voice']==t+1
  p=v['parameters'];assert p['ED_STEREO2']==0 and p['ED_RESERVED34']==9 and p['ED_RESERVED35']==12
  params.append(tuple(p.items()))
assert len(set(params))==120
for k in range(20):
 for t in [1,3,4]:assert catalog[k]['voices'][t]['parameters']==baseline[k]['voices'][t]['parameters'], (k,t)
 for t in [0,2,5]:assert catalog[k]['voices'][t]['parameters']!=baseline[k]['voices'][t]['parameters'], (k,t)
metrics=[]
for line in (here/'build/factory-metrics.txt').read_text().splitlines():
 k,t,peak,vol,energy,early,last=line.split();metrics.append((int(k),int(t),int(peak),int(vol),float(energy),float(early),int(last)))
assert len(metrics)==120
for k in range(20):
 a=metrics[k*6:k*6+6];kick,snare,hat=a[0],a[2],a[4]
 assert 17500<=kick[2]<=21500 and 14000<=snare[2]<=18500 and 2500<=hat[2]<=5050
 assert hat[4]<=.052*kick[4] and hat[4]<=.073*snare[4] and hat[6]<8820
 assert kick[5]/kick[4]>.18 and snare[5]/snare[4]>.08
assert sum(k['voices'][0]['osc1']['wave']=='triangle' for k in source['kits'])>=12
assert sum(k['voices'][0]['osc1']['hz']<=30 and k['voices'][0]['osc1']['pitch']>=66 for k in source['kits'])>=12
assert all(k['voices'][2]['osc2']['wave']=='noise' and k['voices'][2]['osc2']['decay']>=280 and k['voices'][2]['osc1']['pitch']>=24 for k in source['kits'])
patterns=json.loads((here/'factory_patterns.json').read_text())['patterns'];signatures=set()
assert len(patterns)==12
for p in patterns:
 assert p['length'] in (32,64) and [x['voice'] for x in p['tracks']]==list(range(1,7))
 for t,track in enumerate(p['tracks']):
  assert track['hits'] and len(set(s for s,v in track['hits']))==len(track['hits'])
  assert all(1<=s<=p['length'] and 1<=v<=127 for s,v in track['hits'])
  if t==4:assert max(v for s,v in track['hits'])<=80
  if t==5:assert 4<=len(track['hits'])<=p['length']//8 and max(v for s,v in track['hits'])>=88
 sig=json.dumps(p['tracks'],sort_keys=True);assert sig not in signatures;signatures.add(sig)
print('PASS: 20 new six-role kits /120 unique sounds, low-base/high-pitch TRI kicks and long-noise electronic snares, short low-level hats, twelve six-track grooves with quiet hats and prominent laser replies')
