"""Generate Elixir host-test assets (Pillow required). Fonts may use basic layout.
The hardware release must use upstream's build.sh with libraqm, not this fallback.
"""
from pathlib import Path
import runpy
import sys
from PIL import features, ImageFont, ImageDraw

if not features.check('raqm'):
    print('HOST ONLY: generating fonts with basic layout (no libraqm).')
    def no_features(method):
        def call(*args, **kwargs):
            kwargs.pop('features', None)
            return method(*args, **kwargs)
        return call
    ImageFont.FreeTypeFont.getlength = no_features(ImageFont.FreeTypeFont.getlength)
    ImageDraw.ImageDraw.text = no_features(ImageDraw.ImageDraw.text)

p = Path(__file__).resolve().parent.parent / 'elixir-six-release-upstream'
g = p / 'build/gen'
g.mkdir(parents=True, exist_ok=True)
jobs = [
    ('gen_aa_font.py', [str(g/'ui_fonts.h'),'--preset','inter-tight']),
    ('gen_aa_keycaps.py',[str(g/'ui_keycaps.h')]),
    ('gen_ui_palettes.py',[str(g/'ui_palettes.h')]),
    ('gen_tables.py',[str(g/'elixir_tables.h')]),
    ('gen_factory_kits.py',[str(g/'factory_kits.h'),'--empty']),
]
for name,args in jobs:
    sys.argv = [name]+args
    runpy.run_path(str(p/'tools'/name),run_name='__main__')
