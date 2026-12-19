"""Bake source-level compensation for the two RANDOM ranges using the firmware DSP."""
from pathlib import Path
import subprocess

root = Path(__file__).resolve().parent
build = root / 'build'
build.mkdir(exist_ok=True)
renderer = build / 'random_level_render'
subprocess.run(['clang', '-O2', '-Isrc', 'tests/random_level_render.c', '-lm', '-o', renderer],
               cwd=root, check=True)
result = subprocess.run([renderer], cwd=root, stdout=subprocess.PIPE,
                        stderr=subprocess.PIPE, text=True)
print(result.stderr, end='')
result.check_returncode()
(root / 'src/ed_random_levels.h').write_text(result.stdout)
(build / 'random-levels.txt').write_text(result.stderr)
