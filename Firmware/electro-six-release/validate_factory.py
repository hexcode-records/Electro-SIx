"""Check the packed Electro library against the rendered audio and groove recipes."""
import json
from pathlib import Path

here = Path(__file__).resolve().parent
kits = json.loads((here / 'FACTORY-KITS.json').read_text())
patterns = json.loads((here / 'FACTORY-PATTERNS.json').read_text())['patterns']
assert len(kits) == len(patterns) == 12
assert len({kit['name'] for kit in kits}) == len(kits)
metrics = [line.split() for line in (here / 'build/factory-metrics.txt').read_text().splitlines()]
assert len(metrics) == 6 * len(kits)
patches, banks, rolls = set(), set(), set()
for k,kit in enumerate(kits):
    assert kit['kit'] == k + 1 and len(kit['voices']) == 6
    for t,voice in enumerate(kit['voices']):
        assert voice['voice'] == t + 1
        patch = voice['parameters']
        signature = tuple(patch.values())
        assert signature not in patches
        patches.add(signature)
        roll = (t,voice['random']['mode'],voice['random']['variant'])
        assert roll not in rolls
        rolls.add(roll)
        active = {patch['ED_WAVE'+s] for s in ('','2')
                  if patch['ED_WAVE'+s] >= 9 and patch['ED_WT_DEPTH'+s] != 64}
        if t==2:
            assert patch['ED_WAVE']==14 and patch['ED_WAVE2']==4
            assert patch['ED_FILTER_TYPE']==3 and patch['ED_FILTER_SOURCE']==1
            assert not active and not patch['ED_CRUSH_MIX']
        else:
            assert active, (kit['name'],voice['name'])
        if t in (1,3):
            assert patch['ED_WAVE']=={1:13,3:14}[t], (kit['name'],voice['name'])
        banks.update(active)
        index,track,peak,_,energy,_,last,difference,rms = metrics[6*k+t]
        assert (int(index),int(track)) == (k,t)
        assert 800 <= int(peak) <= 27000 and float(energy) > 1e7, (kit['name'],voice['name'],peak)
        if t==2:
            kick_rms = float(metrics[6*k][-1])
            assert .79*kick_rms <= float(rms) <= .99*kick_rms, (kit['name'],kick_rms,rms)
        else:
            assert float(difference) >= .055, (kit['name'],voice['name'],difference)
        if t==4:
            assert int(peak) <= 8800 and int(last) < 9500, (kit['name'],voice['name'],last)
assert banks == {9,11,12,13,14}
signatures = set()
for k,pattern in enumerate(patterns):
    assert pattern['kit'] == k+1 and pattern['length'] in (32,64)
    assert 105 <= pattern['suggested_bpm'] <= 140
    assert [track['voice'] for track in pattern['tracks']] == list(range(1,7))
    for track in pattern['tracks']:
        hits = track['hits']
        assert len(hits) >= 3 and len(hits) == len({step for step,_ in hits})
        assert all(1 <= step <= pattern['length'] and 1 <= velocity <= 127 for step,velocity in hits)
    signature = tuple(tuple(tuple(hit) for hit in track['hits']) for track in pattern['tracks'])
    assert signature not in signatures
    signatures.add(signature)
print(f'PASS: {len(kits)} kits, {len(patches)} unique curated RANDOM rolls, WT modulation, Kick/Snare balance and {len(patterns)} paired grooves')
