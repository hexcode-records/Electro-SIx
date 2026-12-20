"""Run from anywhere. Optional: --integration after generate_host_assets.py."""
from pathlib import Path
import subprocess
import sys
import wave
import hashlib
import json

here=Path(__file__).resolve().parent
base=here.parent/'elixir-six-release-upstream'
out=here/'build'
out.mkdir(exist_ok=True)
kit_count=len(json.loads((here/'FACTORY-KITS.json').read_text()))
pattern_count=len(json.loads((here/'FACTORY-PATTERNS.json').read_text())['patterns'])
def run(args):
    subprocess.run(list(map(str,args)),cwd=here,check=True)
run(['clang','-std=c99','-Wall','-Wextra','-Werror','-fsanitize=undefined,address',
     '-Isrc','tests/voice_test.c','-o',out/'voice_test'])
run([out/'voice_test'])
run(['clang','-std=c99','-Wall','-Wextra','-Werror','-fsanitize=undefined,address',
     '-Isrc','tests/filter_stereo_drive_test.c','-o',out/'filter_stereo_drive_test'])
run([out/'filter_stereo_drive_test'])
run(['clang','-std=c99','-Wall','-Wextra','-Werror','-fsanitize=undefined,address',
     '-Isrc','tests/eq_pan_test.c','-o',out/'eq_pan_test'])
run([out/'eq_pan_test'])
run(['clang','-O1','-std=c99','-Wall','-Wextra','-Werror','-Wno-unused-function','-fsanitize=undefined,address',
     '-fno-sanitize-recover=all','-Isrc','tests/fx_performance_test.c','-o',out/'fx_performance_test'])
run([out/'fx_performance_test'])
run(['clang','-O1','-std=c99','-Wall','-Wextra','-Werror','-fsanitize=undefined,address','-fno-sanitize-recover=all',
     '-Isrc','tests/expansion_test.c','-o',out/'expansion_test'])
run([out/'expansion_test'])
assert hashlib.sha256((here/'tests/reference_0140/ed_voice.h').read_bytes()).hexdigest()==(here/'tests/reference_0140/VOICE_SHA256').read_text().strip()
assert hashlib.sha256((here/'src/ed_tables.h').read_bytes()).hexdigest()==(here/'tests/reference_0130/TABLES_SHA256').read_text().strip()
run(['clang','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all','-Isrc',
     'tests/monofx_test.c','tests/reference_0140/reference_voice.c','-o',out/'monofx_test'])
run([out/'monofx_test'])
assert hashlib.sha256((here/'tests/reference_0150/ed_factory.h').read_bytes()).hexdigest()==(here/'tests/reference_0150/FACTORY_SHA256').read_text().strip()

run(['clang','-O1','-std=c99','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-fno-sanitize-recover=all','-Isrc','tests/tune_test.c','-lm','-o',out/'tune_test'])
run([out/'tune_test'])
run(['clang','-O2','-Isrc','tests/render.c','-o',out/'render'])
pcm=subprocess.check_output([str(out/'render')])
with wave.open(str(out/'two-osc-demo.wav'),'wb') as f:
    f.setnchannels(1); f.setsampwidth(2); f.setframerate(44100); f.writeframes(pcm)
run(['clang','-O2','-Isrc','tests/random_snare_render.c','-o',out/'random_snare_render'])
pcm=subprocess.check_output([str(out/'random_snare_render')])
assert len(pcm)==44100*8*4
with wave.open(str(out/'random-snare-preview.wav'),'wb') as f:
    f.setnchannels(2); f.setsampwidth(2); f.setframerate(44100); f.writeframes(pcm)
if '--integration' in sys.argv:
    for name in ['six_tracks_test','six_store_test','six_cores_test','usb_audio_test','factory_content_test','pattern_ui_test','random_test']:
        run(['clang','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all','-Wno-int-to-pointer-cast','-I'+str(base/'build/gen'),
             '-I'+str(base/'firmware/src'),'tests/'+name+'.c','-o',out/name])
        run([out/name])
    run(['clang','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all','-Wno-int-to-pointer-cast','-Isrc','-I'+str(base/'build/gen'),
         '-I'+str(base/'firmware/src'),'tests/runtime_optimization_test.c','-o',out/'runtime_optimization_test'])
    run([out/'runtime_optimization_test'])
    run(['clang','-O2','-Wno-int-to-pointer-cast','-I'+str(base/'build/gen'),
         '-I'+str(base/'firmware/src'),'tests/expansion_render.c','-o',out/'expansion_render'])
    clips=[subprocess.check_output([str(out/'expansion_render'),str(mode)]) for mode in range(5)]
    assert all(len(pcm)==44100*4*4 for pcm in clips)
    assert clips[0]!=clips[1] and clips[0]!=clips[2] and clips[0]!=clips[3], 'Restored FX have no audio effect'
    assert clips[3]==clips[4], 'Ignored OSC2 stereo bit changes active-FX audio'
    pcm=b''.join(clips[:4])
    with wave.open(str(out/'effects-test.wav'),'wb') as f:
        f.setnchannels(2);f.setsampwidth(2);f.setframerate(44100);f.writeframes(pcm)
    print('PASS: six active voices; separate Drive/Fuzz and Crusher audible, combined FX independent of OSC2 stereo bit',flush=True)
    run(['clang','-O2','-Isrc','tests/factory_metrics.c','-lm','-o',out/'factory_metrics'])
    metrics=subprocess.check_output([str(out/'factory_metrics')],text=True)
    assert len(metrics.splitlines())==kit_count*6
    (out/'factory-metrics.txt').write_text(metrics)
    run([sys.executable,here/'validate_factory.py'])
    run([sys.executable,here/'calibrate_factory.py'])
    run(['clang','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all','-Wno-int-to-pointer-cast',
         '-I'+str(base/'build/gen'),'-I'+str(base/'firmware/src'),
         'tests/wavetable_compare.c','-o',out/'wavetable_compare'])
    pcm=subprocess.check_output([str(out/'wavetable_compare')])
    assert len(pcm)==44100*(10+8)*4, 'Wavetable comparison length'
    with wave.open(str(out/'wavetable-compare.wav'),'wb') as f:
        f.setnchannels(2);f.setsampwidth(2);f.setframerate(44100);f.writeframes(pcm)
    print('PASS: Relay Grid loads through the preset browser; WT A/B for five voices, sustained sine on the kick and P1 playback',flush=True)
    run(['clang','-O2','-Wno-int-to-pointer-cast','-I'+str(base/'build/gen'),
         '-I'+str(base/'firmware/src'),'tests/factory_preview.c','-o',out/'factory_preview'])
    pcm=subprocess.check_output([str(out/'factory_preview')])
    assert len(pcm)==44100*4*kit_count*4, 'Factory preview length'
    with wave.open(str(out/'factory-kits-preview.wav'),'wb') as f:
        f.setnchannels(2);f.setsampwidth(2);f.setframerate(44100);f.writeframes(pcm)

    run(['clang','-O2','-Wno-int-to-pointer-cast','-I'+str(base/'build/gen'),
         '-I'+str(base/'firmware/src'),'tests/factory_patterns_render.c','-o',out/'factory_patterns_render'])
    pcm=subprocess.check_output([str(out/'factory_patterns_render')])
    assert len(pcm)==44100*8*pattern_count*4
    with wave.open(str(out/'factory-patterns-preview.wav'),'wb') as f:
        f.setnchannels(2);f.setsampwidth(2);f.setframerate(44100);f.writeframes(pcm)
    print(f'PASS: {pattern_count} paired factory grooves rendered through firmware / {8*pattern_count} seconds stereo',flush=True)

    run(['clang','-O2','-Wno-int-to-pointer-cast','-I'+str(base/'build/gen'),
         '-I'+str(base/'firmware/src'),'tests/groove_render.c','-o',out/'groove_render'])
    pcm=subprocess.check_output([str(out/'groove_render')])
    with wave.open(str(out/'four-voice-groove.wav'),'wb') as f:
        f.setnchannels(1);f.setsampwidth(2);f.setframerate(44100);f.writeframes(pcm)

run(['clang','-O2','-Wno-unused-function','-Isrc','tests/effects_render.c','-o',out/'effects_render'])
pcm=subprocess.check_output([str(out/'effects_render')])
with wave.open(str(out/'filter-stereo-drive-demo.wav'),'wb') as f:
    f.setnchannels(2);f.setsampwidth(2);f.setframerate(44100);f.writeframes(pcm)
