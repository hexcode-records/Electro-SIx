"""Build the target and assemble a local firmware release without hardware access."""
from pathlib import Path
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tarfile

here=Path(__file__).resolve().parent
firmware=here.parent
base=firmware/'elixir-six-release-upstream'
version=(here/'VERSION').read_text().strip()
release=firmware/'Releases'/version
release.mkdir(parents=True,exist_ok=True)
env=os.environ.copy()
env.setdefault('JIELI_TOOLCHAIN',str(firmware/'build-tools/jieli-linux-toolchains-20260730.1'))
env.setdefault('AC79_SDK',str(firmware/'build-tools/ac79-sdk'))
env.setdefault('DOCKER_CONTEXT','colima-electrodrum')
env.setdefault('DYLD_FALLBACK_LIBRARY_PATH','/opt/homebrew/lib')
env['PATH']='/opt/homebrew/bin:'+env.get('PATH','')
env['PYTHON']=sys.executable
env['ELIXIR_USB_AUDIO']='8'

for program,*args in [
    ('generate_tables.py',),('generate_factory.py','--seeds'),('generate_random_levels.py',),
    ('generate_factory.py',),('generate_patterns.py',),('generate_ui.py',),('prepare.py',),
]:
    subprocess.run([sys.executable,str(here/program),*args],check=True,env=env)
with (release/'build.log').open('w') as log:
    proc=subprocess.Popen(['sh','build.sh','--release',version],cwd=base,env=env,
                          stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
    for line in proc.stdout:
        print(line,end='',flush=True);log.write(line);log.flush()
    if proc.wait():
        raise SystemExit('Firmware build failed; see '+str(release/'build.log'))
validation=subprocess.run([sys.executable,str(here/'check.py'),'--integration'],check=False,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
print(validation.stdout,end='')
(release/'validation.txt').write_text(validation.stdout)
if validation.returncode:raise SystemExit('Firmware validation failed; see '+str(release/'validation.txt'))
name='electro-six-fm1-'+version
pkg=base/'build'/('elixir-'+version+'.fwsc')
app=base/'build/elixir.bin'
disassembly=(base/'build/elixir.dis').read_text()
for symbol in ['ed_tanh','ed_drive_norm','ed_crush_hz','ed_ladder_calibration','ed_ladder_eco_calibration','ed_ladder_saturation','ed_wavetable','ed_random_levels']:
    assert ('\n'+symbol+':') in disassembly, 'DSP table missing: '+symbol
ram_hot=disassembly.partition('Disassembly of section .ram_hot:')[2].partition('Disassembly of section ')[0]
for symbol in ['ed_render_group','ed_oscillator','ed_ladder_step','ed_filter','ed_eq_process','ed_drive','ed_crush']:
    assert ('\n'+symbol+':') in ram_hot, 'Audio routine missing from RAM: '+symbol
print('PASS: sample rendering, oscillators, wavetable interpolation and Ladder linked to RAM')
assert 'rng_right' not in (here/'src/ed_voice.h').read_text()
assert 'v->width' not in (here/'src/ed_voice.h').read_text()
print('PASS: Drive/Fuzz/Crusher, Ladder and shared wavetable present, OSC2 stereo state/path absent')
from verify_package import verify
identity=verify(pkg,app,version)
shutil.copy2(pkg,release/(name+'.fwsc'))
shutil.copy2(app,release/(name+'-app.bin'))
for doc in ['INSTALL.md','FACTORY-KITS.md','FACTORY-KITS.json','FACTORY-PATTERNS.md','FACTORY-PATTERNS.json','CALIBRATION.md','RELEASE-NOTES.md','SOUND-DESIGN.md','PERFORMANCE.md']:
    shutil.copy2(here/doc,release/doc)
for artifact in ['factory-kits-preview.wav','factory-metrics.txt','effects-test.wav','factory-patterns-preview.wav','wavetable-compare.wav','random-levels.txt','random-snare-preview.wav']:
    shutil.copy2(here/'build'/artifact,release/artifact)
for doc in ['LICENSE','NOTICE.md']:
    shutil.copy2(base/doc,release/doc)
shutil.copytree(base/'LICENSES',release/'LICENSES',dirs_exist_ok=True)
from package_gui import package_gui
package_gui(here,release)
archive=release/(name+'-source.tar.gz')
(base/'UPSTREAM_REVISION').write_text('aadf74dbc972f2e2c896eaf7353d957c3fe8c1b4\n')
def source_only(info):
    parts=Path(info.name).parts
    if any(p in {'.git','build','__pycache__','.DS_Store'} for p in parts):
        return None
    if parts[:4]==('Firmware',base.name,'assets','kits') and len(parts)>4 and parts[4] in {'factory','hrtl-dlc','hrtl-untz'}:
        return None
    return info
with tarfile.open(archive,'w:gz') as tar:
    for folder in [base,here]:
        tar.add(folder,arcname='Firmware/'+folder.name,filter=source_only)
def digest(path): return hashlib.sha256(path.read_bytes()).hexdigest()
metadata={
    'version':version,'upstream_commit':(base/'UPSTREAM_REVISION').read_text().strip(),
    'sdk_commit':subprocess.check_output(['git','-C',env['AC79_SDK'],'rev-parse','HEAD'],text=True).strip(),
    'toolchain_archive_sha256':digest(firmware/'build-tools/downloads/jieli-toolchain.tar.xz'),
    'usb_audio':{'channels':8,'sample_rate_hz':44100,'bits_per_sample':16,'mix_channels':[1,2],'track_channels':[3,4,5,6,7,8]},
    'tracks':6,'core_distribution':'3+3','kit_format':11,'dsp_base':'0.20.2','content_revision':f'Electro Six {version}', 'user_kits':16, 'patterns_per_kit':32,'factory_kits':len(json.loads((here/'FACTORY-KITS.json').read_text())),'factory_patterns':len(json.loads((here/'FACTORY-PATTERNS.json').read_text())['patterns']),'voice_roles':['Kick','Rim/Clap','Snare','Tom/FM Percussion','Closed Hat','Open Hat/Zap'],'audio_engine_sha256':digest(here/'src/ed_voice.h'),'enabled_effects':['Drive/Fuzz','Bitcrush','Classic filter','Ladder filter','EQ/Pan'],'disabled_effects':['OSC2 stereo'],'pan_retained':True,'hardware_tested':False,'package_identity':identity,
    'ladder_sha256':digest(here/'src/ed_ladder.h'),'ladder_tables_sha256':digest(here/'src/ed_ladder_tables.h'),
}
(release/'build-info.json').write_text(json.dumps(metadata,indent=2)+'\n')
(release/'SHA256SUMS').write_text(''.join(digest(p)+'  '+p.name+'\n' for p in sorted(release.iterdir())
                                       if p.is_file() and p.name!='SHA256SUMS'))
print('Firmware release: '+str(release))
