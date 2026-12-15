"""Generate the authored two-source FM-1 library from bundled physical-value recipes."""
from pathlib import Path
import json,math,re,sys
here=Path(__file__).resolve().parent
params=re.search(r'enum \{ (ED_WAVE,.*?)ED_NPARAM',(here/'src/ed_voice.h').read_text(),re.S)[1]
order=re.findall(r'ED_[A-Z0-9_]+',params)
WAVES={'sine':0,'triangle':1,'saw':2,'pulse':3,'noise':4,'sh':5,'pulse25':6,'triangle2':7,'vowel':8}
def q(v,hi=127):return max(0,min(hi,round(v)))
def freq(hz):return q(127*math.log(max(20,min(2000,hz))/20,100))
def duration(ms,attack=False):return q(127*math.sqrt(max(0,min(1,ms/500 if attack else (ms-5)/1995))))
def cutoff(hz):return q(127*math.log(max(30,min(18000,hz))/30,600))
def patch(v):
 p=dict.fromkeys(order,0)
 p['ED_RESERVED34']=9
 p['ED_RESERVED35']=12
 for j in [1,2]:
  a=v['osc'+str(j)];suffix='' if j==1 else '2'
  for key,value in {'WAVE':WAVES[a['wave']],'FREQ':freq(a['hz']),'LEVEL':q(a['level']*127),
       'PITCH':q(64+a.get('pitch',0)/1.5),'ATTACK':duration(a.get('attack',0),True),
       'DECAY':duration(a['decay']),'CURVE':q(a.get('curve',4)-1,7),'SHAPE':int(a.get('linear',False))}.items():p['ED_'+key+suffix]=value
 p.update(ED_FM=q(v.get('fm',0)*127/12),ED_FMENV=q(64+v.get('fm_env',0)*64/12),ED_RING=q(v.get('ring',0)*127),
   ED_SYNC=q(v.get('sync',0)*127),ED_DRIVE_TYPE=int(v.get('fuzz',False)),ED_DRIVE=q(v.get('drive',0)*127),
   ED_MIX=q(v.get('drive_mix',0)*127),ED_VOLUME=q(v.get('volume',127)),ED_STEREO2=0,ED_FILTER_TYPE=v.get('filter',0),
   ED_CUTOFF=cutoff(v.get('cutoff',18000)),ED_RESONANCE=q(v.get('resonance',0)*127),ED_FILTER_SOURCE=v.get('source',2),
   ED_CRUSH_BITS=q(v.get('bits',16)-1,15),ED_CRUSH_RATE=q(127*math.log(max(.1,min(44.1,v.get('khz',44.1)))/.1,441)),
   ED_CRUSH_MIX=q(v.get('crush_mix',0)*127),
   ED_EQ_FREQ=q(128*math.log(max(20,min(20000,v.get('eq_hz',632)))/20,1000),128),
   ED_EQ_GAIN=q(40+v.get('eq_db',0),80),ED_PAN=q(64+64*v.get('pan',0),128))
 return [p[k] for k in order]
source=json.loads((here/'factory_six.json').read_text())
levels_path=here/'factory_six_volumes.json'
levels=json.loads(levels_path.read_text()) if levels_path.exists() and '--raw' not in sys.argv else {}
roles=['Bassdrum','Rimshot / Percussion','Snaredrum','Tom','Hihat','Laserzap / FX']
rows=[];catalog=[];names=set()
assert len(source['kits'])==20
for k,kit in enumerate(source['kits']):
 assert len(kit['voices'])==6 and len(kit['name'])<24 and kit['name'] not in names
 names.add(kit['name']);voices=[];items=[]
 for t,sound in enumerate(kit['voices']):
  assert sound['role']==roles[t]
  p=patch(sound)
  if str(k*6+t) in levels:p[order.index('ED_VOLUME')]=levels[str(k*6+t)]
  voices.append(p);items.append({'voice':t+1,'name':sound['name'],'role':roles[t],'parameters':dict(zip(order,p))})
 rows.append((kit['name'],voices));catalog.append({'kit':k+1,'name':kit['name'],'character':kit['character'],'voices':items})
out=['/* ELECTRO SIX 0.15.1: 20 six-voice Space Circuit kits. GPL-3.0-only, dbcl Music. */',
 '#define ED_FACTORY_COUNT 20u','static const ed_kit_t ed_factory[ED_FACTORY_COUNT]={']
for name,voices in rows:out.append('{'+json.dumps(name)+',{'+','.join('{'+','.join(map(str,p))+'}' for p in voices)+'},127},')
out.append('};\n');(here/'src/ed_factory.h').write_text('\n'.join(out))
(here/'FACTORY-KITS.json').write_text(json.dumps(catalog,indent=2)+'\n')
(here/'FACTORY-KITS.md').write_text('# ELECTRO SIX 0.15.1 – Factory-Kits\n\n20 Kits mit 120 Sounds. In Space Circuit wurden Bassdrums, Snares und Laser/FX grundlegend überarbeitet. V1 Bassdrum, V2 Rimshot/Percussion, V3 Snaredrum, V4 Tom, V5 kurze leise Hihat, V6 Laserzap/FX.\nTRI-/SINE-/TRI2-Kicks mit tiefen Grundfrequenzen und kräftigen Pitch-Sweeps, elektronische Snares mit längeren Noise-Fahnen und markantere Laser. Hats bleiben kurz und leise. OSC2 ist mono, Pan bleibt aktiv. Standard: MIDI-Channel 10, Tune 0.\n\n| Kit | Name | Klangcharakter |\n|---|---|---|\n'+''.join('| '+str(i+1)+' | '+kit['name']+' | '+kit['character']+' |\n' for i,kit in enumerate(source['kits'])))
print('Generated 20 Space Circuit kits / 120 sounds')
