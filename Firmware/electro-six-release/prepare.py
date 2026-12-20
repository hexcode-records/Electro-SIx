"""Apply Electro Six to the pinned Elixir checkout next to this folder."""
from pathlib import Path
import shutil
import subprocess

here = Path(__file__).resolve().parent
base = here.parent / 'elixir-six-release-upstream'
revision = 'aadf74dbc972f2e2c896eaf7353d957c3fe8c1b4'
version = (here/'VERSION').read_text().strip()
version_define = f'#define ELIXIR_VERSION "v{version}"'
actual = (subprocess.check_output(['git','-C',str(base),'rev-parse','HEAD'],text=True).strip()
          if (base/'.git').exists() else (base/'UPSTREAM_REVISION').read_text().strip())
if actual != revision:
    raise SystemExit('Expected Elixir revision '+revision)

def edit(path, old, new):
    p = base / path
    s = p.read_text()
    if new in s:
        return
    if s.count(old) != 1:
        raise SystemExit('Patch anchor mismatch: '+path+' / '+old[:60])
    p.write_text(s.replace(old,new,1))

for path, old, new in [
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v1.0.1"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v1.0.0"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.20.9"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.20.8"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.20.7"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.20.6"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.20.5"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.20.4"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.20.3"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.20.2"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.20.1"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.20.0"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.19.6-morphkit"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.19.5-wtenvtest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.19.4-wavetabletest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.19.3-wavetabletest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.19.2"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.19.1"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.19.0"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.18.0-leveltest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.18.0-encodertest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.18.0-laddertest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.17.0"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.17.0-test2"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.17.0-test1"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.16.0"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.15.1"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.15.0"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.14.4-monofxtest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.14.3-monotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.14.2-nofxtest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.14.0-sixtracktest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.13.1-electrotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.13.0-electrotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.12.2-electrotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.12.1-electrotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.12.0-electrotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.11.1-electrotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.11.0-electrotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.10.3-electrotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.10.2-electrotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.10.1-electrotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.10.0-electrotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.9.1-electrotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.9.0-electrotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.8.0-electrotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.7.0-electrotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.6.1-electrotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.6.0-electrotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.5.1-electrotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.5.0-electrotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.4.0-electrotest"',version_define),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.3.0-electrotest"',version_define),
    ('firmware/src/midi.c','ed_voice = (ed_voice_t){0};','ed_silence();'),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.2.0-electrotest"',version_define),
    ('firmware/src/ui_draw.c','ed_draw(); return;','ed_draw(ui.force); ui.force=0; return;'),
    ('firmware/src/elixir.c','#define ELIXIR_VERSION "v0.1.0-electrotest"',version_define),
]:
    target=base/path
    text=target.read_text()
    if old in text:
        target.write_text(text.replace(old,new,1))

# Normalize the old one-voice MIDI hook before applying the four-voice hook.
mp=base/'firmware/src/midi.c'
ms=mp.read_text()
start=ms.find('    /* ELECTRO test: fixed pitch, all incoming channels; percussive note-off ignored. */')
if start>=0:
    end=ms.index('    midi_seen = 1;',start)
    ms=ms[:start]+ms[end:]
    mp.write_text(ms)
p=base/'firmware/src/ui.c'
p.write_text(p.read_text().replace('return; /* ELECTRO test: no sequencer LEDs */','ed_leds(); return; /* ELECTRO sequencer LEDs */'))
# Split canvas setup from clearing: opaque Electro backgrounds need no preliminary fill.
edit('firmware/src/gfx.c',
     'static void cv_begin(uint32_t w, uint32_t h, uint16_t bg)\n{\n    uint32_t i, n;\n    uint16_t s = swap16(bg);',
     'static void cv_prepare(uint32_t w, uint32_t h, uint16_t bg)\n{')
edit('firmware/src/gfx.c',
     '    cv_bg = bg;\n    n = w * h;',
     '    cv_bg = bg;\n}\nstatic void cv_begin(uint32_t w, uint32_t h, uint16_t bg)\n{\n    uint32_t i,n;\n    uint16_t s=swap16(bg);\n    cv_prepare(w,h,bg);\n    n = cv_w * cv_h;')
for p in (here/'src').iterdir():
    shutil.copy2(p, base/'firmware'/'src'/p.name)
edit('firmware/src/elixir.c', '#include "midi.c"', '#include "ed_runtime.c"\n#include "midi.c"')
edit('web/emu/elixir_web.c', '#include "../../firmware/src/midi.c"',
     '#include "../../firmware/src/ed_runtime.c"\n#include "../../firmware/src/midi.c"')
for path, prefix in [('firmware/src/elixir.c',''), ('web/emu/elixir_web.c','../../firmware/src/')]:
    edit(path, '#include "'+prefix+'panel.c"',
         '#include "'+prefix+'panel.c"\n#include "'+prefix+'ed_panel.c"')
edit('firmware/src/engine.c','static void engine_init(void)\n{',
     'static void engine_init(void)\n{\n    ed_init();')
edit('firmware/src/engine.c','static void engine_block(int32_t *out)\n{',
     'static void engine_block(int32_t *out)\n{\n    ed_render(out); return; /* ELECTRO test bypass */')
edit('firmware/src/midi.c','    midi_seen = 1;',
     '    ed_midi(st,d1,d2); return; /* ELECTRO four-voice routing */\n    midi_seen = 1;')
edit('firmware/src/ui.c','static void ui_input(void)\n{',
     'static void ui_input(void)\n{\n    ed_input(); return;')
edit('firmware/src/ui.c','static void ui_leds(void)\n{',
     'static void ui_leds(void)\n{\n    ed_leds(); return; /* ELECTRO sequencer LEDs */')
edit('firmware/src/ui_draw.c','static void ui_draw(void)\n{',
     'static void ui_draw(void)\n{\n    ed_draw(ui.force); ui.force=0; return;')
# Keep updater and bootloader entry, but disable instrument-data loading and automatic writes.
for path in ['firmware/src/main.c','web/emu/elixir_web.c']:
    for call in ['session_boot();','settings_poll();','autosave_poll();']:
        edit(path, '    '+call, '    /* ELECTRO test: disabled '+call+' */')
# Preserve upstream's boot/core support: main.c and fm1_cpu1.h require it.
# The Electro DSP submits V3/V4 to core 1 and keeps V1/V2 on core 0.
for path, old, new in [
    ('firmware/src/elixir.c','#define FELUCCA_CPU2 0','#define FELUCCA_CPU2 1'),
    ('firmware/src/elixir.c','#define FM1_CPU1_USED 0','#define FM1_CPU1_USED 1'),
    ('tools/build.py','CPU2 = False','CPU2 = True'),
]:
    edit(path,old,new)
edit('firmware/src/elixir.c', '#define ELIXIR_VERSION "v1.3.1"',
     version_define)
edit('firmware/src/elixir.c', '#define ELIXIR_USB_AUDIO 0', '#define ELIXIR_USB_AUDIO 8')
edit('web/emu/elixir_web.c', '#define FELUCCA_UAC 0',
     '#ifndef FELUCCA_UAC\n#define FELUCCA_UAC 0\n#endif')

# Keep the loader's own strings and recognize the new MIDI name in the bundled installers.
def usb_string(index, name):
    payload = ', '.join(repr(char) + ', 0' for char in name)
    return f'static const uint8_t STR{index}[] = {{{2+2*len(name)}, 3, {payload}}};'

edit('firmware/src/usb.c', usb_string(1, 'Elixir'), usb_string(1, 'dbcl Music'))
edit('firmware/src/usb.c', usb_string(2, 'Elixir') + "   /* Elixir: the product name (Kettle's until 0.13) */",
     usb_string(2, 'Electro Six'))
for path in ['tools/fm1_install.py', 'web/fm1ota.js']:
    edit(path, 'fm-1|felucca|elixir|kettle', 'fm-1|felucca|electro six|elixir|kettle')
print('Prepared Electro Six against Elixir '+revision)

# Bridge Elixir's step events into Electro Six without applying note pitch/locks.
for path,prefix in [('firmware/src/elixir.c',''),('web/emu/elixir_web.c','../../firmware/src/')]:
    edit(path,'#include "'+prefix+'seq.c"',
         'static void ed_seq_trigger(uint32_t track,uint32_t velocity);\n#include "'+prefix+'seq.c"')
edit('firmware/src/seq.c',
     'static void seq_trigger(uint32_t t, const pattern_t *p, uint32_t k, uint32_t vel, uint32_t note)\n{',
     'static void seq_trigger(uint32_t t, const pattern_t *p, uint32_t k, uint32_t vel, uint32_t note)\n{\n    ed_seq_trigger(t,vel); return; /* ELECTRO fixed-pitch drums */')
# A live length edit can put the current step outside the new loop until the next step tick.
edit('firmware/src/seq.c', 'nxt = (cur + 1u) % len;',
     'nxt = cur + 1u >= len ? 0u : cur + 1u;')
edit('firmware/src/seq.c', '} else if (shift_flam(p, t, cur, POS_CUR, lp) & bits) {',
     '} else if (cur < len && (shift_flam(p, t, cur, POS_CUR, lp) & bits)) {')
edit('firmware/src/seq.c', '} else if (has_prv && shift_flam(p, t, prv, POS_PREV, plp) & bits) {',
     '} else if (has_prv && prv < len && (shift_flam(p, t, prv, POS_PREV, plp) & bits)) {')
edit('firmware/src/engine.c','    seq_tempo_changed();\n}',
     '    seq_tempo_changed();\n    ed_sequence_init();\n}')
# Migrate the previous inert LED hook.
p=base/'firmware/src/ui.c'
s=p.read_text().replace('return; /* ELECTRO test: no sequencer LEDs */','ed_leds(); return; /* ELECTRO sequencer LEDs */')
p.write_text(s)

# Kit persistence/UI are after the platform flash hooks, shared by target and emulator.
for path,prefix in [('firmware/src/elixir.c',''),('web/emu/elixir_web.c','../../firmware/src/')]:
    edit(path,'#include "'+prefix+'panel.c"',
         '#include "'+prefix+'ed_store.c"\n#include "'+prefix+'panel.c"')

edit('firmware/src/ui_draw.c','static void draw_splash(void)\n{',
     'static void draw_splash(void)\n{\n    ed_gui_splash(); return; /* ELECTRO logo */')

# Upstream boot initializes its unused voice engine too; avoid signed-negative shifts there.
edit('firmware/src/dsp.c','return (2 * s << 8) / den;','return (2 * s * 256) / den;')
edit('firmware/src/voices.c','v->dks = v->dk << 8;','v->dks = v->dk * 256;')

# Retain the existing splash for 2.5 seconds longer, then open the sequencer.
edit('firmware/src/main.c','ms < 1200u','ms < ED_BOOT_HOLD_MS')
edit('web/emu/elixir_web.c','web_boot_ms = fm1_ms + 1200u;','web_boot_ms = fm1_ms + ED_BOOT_HOLD_MS;')
edit('firmware/src/main.c','    elixir_boot();','    elixir_boot();\n    ed_panel_boot();')
edit('web/emu/elixir_web.c','    engine_init();','    engine_init();\n    ed_panel_boot();')

# Remove the retired temporary chooser hooks from an already prepared 0.12.1 checkout.
# On the pinned clean upstream these replacements are no-ops.
for path in ['firmware/src/elixir.c','web/emu/elixir_web.c']:
    p=base/path
    p.write_text(p.read_text().replace('static void ed_seq_bar(void);\n','').replace('static void ed_seq_cycle(void);\n',''))
p=base/'firmware/src/seq.c'
p.write_text(p.read_text().replace('    ed_seq_bar();\n','').replace(
    '    if (sq.ptick >= pt) {\n        ed_seq_cycle();\n        sq.ptick = 0;\n    }',
    '    if (sq.ptick >= pt)\n        sq.ptick = 0;'))
# Host tests can exercise core-job fallback/recovery with deterministic job stubs.
edit('web/emu/elixir_web.c','#define FELUCCA_CPU2 0',
     '#ifndef FELUCCA_CPU2\n#define FELUCCA_CPU2 0\n#endif')

# Retain note presses between UI polls just as the hardware scanner does.
edit('web/emu/elixir_web.c','static uint32_t fm1_input_note_edges(void) { return 0; }',
     'static uint32_t web_note_pressed;\n'
     'static uint32_t fm1_input_note_edges(void)\n{\n'
     '    uint32_t pressed=web_note_pressed;\n    web_note_pressed=0;\n    return pressed;\n}')
edit('web/emu/elixir_web.c','EXPORT void web_keys(uint32_t mask) { fm1_in.notes = mask & ((1u << 27) - 1u); }',
     'EXPORT void web_keys(uint32_t mask)\n{\n'
     '    mask&=(1u<<27)-1u;\n    web_note_pressed|=mask&~fm1_in.notes;\n    fm1_in.notes=mask;\n}')

# Emulator-only power-loss injection; target flash code is unchanged.
edit('web/emu/elixir_web.c','static uint32_t web_flash_writes;',
     'static uint32_t web_flash_writes;\n#ifdef ED_FLASH_FAULT_TEST\nstatic int web_flash_budget=-1;\n#define WEB_FLASH_FAULT() do {if(web_flash_budget==0)return -8;if(web_flash_budget>0)--web_flash_budget;} while(0)\n#else\n#define WEB_FLASH_FAULT() ((void)0)\n#endif')
edit('web/emu/elixir_web.c','static int st_erase_dev(uint32_t off)\n{',
     'static int st_erase_dev(uint32_t off)\n{\n    WEB_FLASH_FAULT();')
edit('web/emu/elixir_web.c','    const uint8_t *s = src;\n    uint32_t i;',
     '    const uint8_t *s = src;\n    uint32_t i;\n    WEB_FLASH_FAULT();')
