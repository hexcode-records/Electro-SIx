"""Generate the authored two-source FM-1 library from bundled physical-value recipes."""
from pathlib import Path
import json,math,re,sys
here=Path(__file__).resolve().parent
params=re.search(r'enum \{ (ED_WAVE,.*?)ED_NPARAM',(here/'src/ed_voice.h').read_text(),re.S)[1]
order=re.findall(r'ED_[A-Z0-9_]+',params)
WAVES={'sine':0,'triangle':1,'saw':2,'pulse':3,'noise':4,'sh':5,'pulse25':6,'triangle2':7,'vowel':8,
       'wt_body':9,'wt_snap':10,'wt_metal':11,'wt_laser':12,'wt_rim':13,'wt_tom':14}
def q(v,hi=127):return max(0,min(hi,round(v)))
def freq(hz):return q(127*math.log(max(20,min(2000,hz))/20,100))
def duration(ms,attack=False):return q(127*math.sqrt(max(0,min(1,ms/500 if attack else (ms-5)/1995))))
def cutoff(hz):return q(127*math.log(max(30,min(18000,hz))/30,600))
def patch(v):
 p=dict.fromkeys(order,0)
 p['ED_RESERVED34']=9
 p['ED_RESERVED35']=12
 p.update(ED_WT_DECAY=34,ED_WT_CURVE=3,ED_WT_DEPTH=64,ED_WT_DECAY2=34,ED_WT_CURVE2=3,ED_WT_DEPTH2=64)
 for j in [1,2]:
  a=v['osc'+str(j)];suffix='' if j==1 else '2'
  for key,value in {'WAVE':WAVES[a['wave']],'FREQ':freq(a['hz']),'LEVEL':q(a['level']*127),
       'PITCH':q(64+a.get('pitch',0)/1.5),'ATTACK':duration(a.get('attack',0),True),
       'DECAY':duration(a['decay']),'CURVE':q(a.get('curve',4)-1,7),'SHAPE':int(a.get('linear',False))}.items():p['ED_'+key+suffix]=value
  if a['wave'].startswith('wt_'):
   p['ED_WT_POSITION'+suffix]=q(a['wt_position']*127/100)
   env=a['wt_env']
   p['ED_WT_ATTACK'+suffix]=duration(env.get('attack',0),True)
   p['ED_WT_DECAY'+suffix]=duration(env['decay'])
   p['ED_WT_CURVE'+suffix]=q(env.get('curve',4)-1,7)
   p['ED_WT_DEPTH'+suffix]=q(64+env['depth']*64/100,128)
 p.update(ED_RESERVED36=int(v.get('ladder',False)),ED_RESERVED37=int(v.get('ladder',False) and v.get('slope',24)==24),
   ED_RESERVED38=q(v.get('filter_drive',0)*127),
   ED_FM=q(v.get('fm',0)*127/12),ED_FMENV=q(64+v.get('fm_env',0)*64/12),ED_RING=q(v.get('ring',0)*127),
   ED_SYNC=q(v.get('sync',0)*127),ED_DRIVE_TYPE=int(v.get('fuzz',False)),ED_DRIVE=q(v.get('drive',0)*127),
   ED_MIX=q(v.get('drive_mix',0)*127),ED_VOLUME=q(v.get('volume',127)),ED_STEREO2=0,ED_FILTER_TYPE=v.get('filter',0),
   ED_CUTOFF=cutoff(v.get('cutoff',18000)),ED_RESONANCE=q(v.get('resonance',0)*127),ED_FILTER_SOURCE=v.get('source',2),
   ED_CRUSH_BITS=q(v.get('bits',16)-1,15),ED_CRUSH_RATE=q(127*math.log(max(.1,min(44.1,v.get('khz',44.1)))/.1,441)),
   ED_CRUSH_MIX=q(v.get('crush_mix',0)*127),
   ED_EQ_FREQ=q(128*math.log(max(20,min(20000,v.get('eq_hz',632)))/20,1000),128),
   ED_EQ_GAIN=q(40+v.get('eq_db',0),80),ED_PAN=q(64+64*v.get('pan',0),128))
 return [p[k] for k in order]
source=json.loads((here/'factory_six.json').read_text())
kits=source['kits']
levels_path=here/'factory_six_volumes.json'
levels=json.loads(levels_path.read_text()) if levels_path.exists() and '--raw' not in sys.argv else {}
rows=[];catalog=[];names=set()
for k,kit in enumerate(kits):
 assert len(kit['voices'])==6 and len(kit['name'])<24 and kit['name'] not in names
 names.add(kit['name']);voices=[];items=[]
 for t,sound in enumerate(kit['voices']):
  p=patch(sound)
  if str(k*6+t) in levels:p[order.index('ED_VOLUME')]=levels[str(k*6+t)]
  voices.append(p);items.append({'voice':t+1,'name':sound['name'],'role':sound['role'],'parameters':dict(zip(order,p))})
 rows.append((kit['name'],voices));catalog.append({'kit':k+1,'name':kit['name'],'character':kit['character'],'voices':items})
out=['/* Electro Six factory kits. GPL-3.0-only, dbcl Music. */',
 f'#define ED_FACTORY_COUNT {len(rows)}u',
 'static const ed_kit_t ed_factory[ED_FACTORY_COUNT]={']
for name,voices in rows:out.append('{'+json.dumps(name)+',{'+','.join('{'+','.join(map(str,p))+'}' for p in voices)+'},127},')
out.append('};\n');(here/'src/ed_factory.h').write_text('\n'.join(out))
(here/'FACTORY-KITS.json').write_text(json.dumps(catalog,indent=2)+'\n')
text='# Electro Six 0.20.0 – Factory-Kits\n\n'
text+=f'{len(catalog)} Kits mit {len(catalog)*6} Sounds. Die gleich nummerierten Factory-Grooves sind auf die Kits abgestimmt.\n\n'
text+='| Kit | Name | Klangcharakter |\n|---|---|---|\n'
text+=''.join(f"| {kit['kit']} | {kit['name']} | {kit['character']} |\n" for kit in catalog)
for kit in catalog:
 text+=f"\n## {kit['name']}\n\n"
 text+=''.join(f"- V{v['voice']} **{v['name']}** ({v['role']})\n" for v in kit['voices'])
(here/'FACTORY-KITS.md').write_text(text)
print(f'Generated {len(catalog)} Electro Six kits / {len(catalog)*6} sounds')
