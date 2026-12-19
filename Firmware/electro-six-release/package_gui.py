"""Package screenshots rendered by the six-track integration test."""
from PIL import Image
import shutil
def package_gui(here,release):
    Image.open(here/'build/boot.ppm').save(release/'boot-preview.png')
    gallery=Image.new('RGB',(720,480),'#080a0c')
    for i,name in enumerate(['six-sequencer','six-mixer','six-mixer-active','six-glo','six-patterns','screen-0']):
        gallery.paste(Image.open(here/'build'/(name+'.ppm')).convert('RGB'),(i%3*240,i//3*240))
    gallery.save(release/'six-track-preview.png')
    pages=Image.new('RGB',(960,1200),'#080a0c')
    for i in range(17):pages.paste(Image.open(here/'build'/('screen-'+str(i)+'.ppm')).convert('RGB'),(i%4*240,i//4*240))
    pages.save(release/'all-pages.png')
    Image.open(here/'build/screen-16.ppm').save(release/'random-preview.png')
    wavetable=Image.new('RGB',(720,240),'#080a0c')
    for i,name in enumerate(['wavetable-static','wavetable-osc1','wavetable-osc2']):
        wavetable.paste(Image.open(here/'build'/(name+'.ppm')).convert('RGB'),(i*240,0))
    wavetable.save(release/'wavetable-preview.png')
    envelopes=Image.new('RGB',(480,240),'#080a0c')
    for i,name in enumerate(['wavetable-env1','wavetable-env2']):
        envelopes.paste(Image.open(here/'build'/(name+'.ppm')).convert('RGB'),(i*240,0))
    envelopes.save(release/'wavetable-envelope-preview.png')
    navigation=Image.new('RGB',(720,240),'#080a0c')
    for i,name in enumerate(['sequencer-sections','patterns-page-1','patterns-page-2']):
        navigation.paste(Image.open(here/'build'/(name+'.ppm')).convert('RGB'),(i*240,0))
    navigation.save(release/'pattern-navigation-preview.png')
    (release/'LICENSES').mkdir(exist_ok=True)
    shutil.copy2(here/'assets/OFL.txt',release/'LICENSES/Montserrat-OFL.txt')
    shutil.copy2(here/'assets/DaisySP-Ladder-LICENSE.txt',release/'LICENSES/DaisySP-Ladder-LICENSE.txt')
    p=release/'NOTICE.md'
    p.write_text(p.read_text()+'\nELECTRO SIX uses Montserrat under SIL OFL 1.1, LICENSES/Montserrat-OFL.txt. Original ELECTRO SIX logo: Copyright dbcl Music.\n\nThe fixed-point ladder adapts ElectroDrum’s DaisySP ladder. See LICENSES/DaisySP-Ladder-LICENSE.txt.\n')
