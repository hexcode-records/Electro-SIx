#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"

static void advance(unsigned ms)
{
    while(ms--)web_render(45);
}

static void button(unsigned b)
{
    web_buttons(1u<<b);advance(30);web_buttons(0);advance(30);
}

static void capture(uint8_t dst[ED_NVOICE][ED_NPARAM])
{
    for(unsigned t=0;t<ED_NVOICE;++t)
        memcpy(dst[t],(const void *)ed_control[t],ED_NPARAM);
}

int main(void)
{
    web_nor_erase();web_boot();advance(ED_BOOT_HOLD_MS+100);
    uint32_t writes=web_flash_writes;
    for(unsigned t=0;t<ED_NVOICE;++t) {
        ed_control[t][ED_VOLUME]=(uint8_t)(99+t);
        ed_control[t][ED_PAN]=(uint8_t)(41+t);
        ed_control[t][ED_TUNE]=(uint8_t)(9+t);
        ed_control[t][ED_MIDI_CHANNEL]=(uint8_t)t;
    }
    uint8_t before[ED_NVOICE][ED_NPARAM],after[ED_NVOICE][ED_NPARAM];
    capture(before);
    ed_patterns_t grid;ed_patterns_capture(&grid);
    button(B_LFO);assert(ed_page==ED_MODPAGE);
    button(B_LFO);assert(ed_page==ED_MODPAGE);
    button(B_GLO);assert(ed_page==ED_LEVELPAGE);
    button(B_GLO);assert(ed_page==ED_RANDOMPAGE && ed_ok_available());
    ed_selected=2;
    button(B_OCTUP);assert(ed_random_result==1 && !ed_load_pending);
    capture(after);
    for(unsigned t=0;t<ED_NVOICE;++t)
        assert((memcmp(before[t],after[t],ED_NPARAM)!=0)==(t==2));

    web_enc(EN_K1,1);web_enc(EN_K2,1);advance(30);
    assert(ed_random_all && ed_random_wide);
    button(B_PLAY);assert(sq.running);unsigned pattern=sq.active;
    button(B_OCTUP);assert(ed_random_result==1 && !ed_load_pending && sq.running && sq.active==pattern);
    capture(after);
    assert(!strcmp(ed_current_kit_name,"Random Electro"));
    assert(after[1][ED_WAVE]==ED_WT_RIM && after[3][ED_WAVE]==ED_WT_TOM);
    for(unsigned t=0;t<ED_NVOICE;++t) {
        assert(memcmp(before[t],after[t],ED_NPARAM));
        assert(before[t][ED_PAN]==after[t][ED_PAN] && before[t][ED_VOLUME]==after[t][ED_VOLUME]);
        assert(before[t][ED_TUNE]==after[t][ED_TUNE] && before[t][ED_MIDI_CHANNEL]==after[t][ED_MIDI_CHANNEL]);
    }
    ed_patterns_t unchanged;ed_patterns_capture(&unchanged);
    assert(!memcmp(&grid,&unchanged,sizeof grid) && web_flash_writes==writes);
    button(B_GLO);assert(ed_page==ED_LEVELPAGE);
    button(B_PLAY);assert(!sq.running);
    assert(!ed_kit_save(0));assert(!ed_kit_load(ED_FACTORY_COUNT));advance(30);
    uint8_t restored[ED_NVOICE][ED_NPARAM];capture(restored);
    assert(!memcmp(after,restored,sizeof after));

    unsigned hashes[ED_NVOICE][2]={{0}};
    unsigned effects[2]={0};
    for(unsigned t=0;t<ED_NVOICE;++t)for(unsigned mode=0;mode<2;++mode) {
        uint32_t first=0;
        for(unsigned n=0;n<32;++n) {
            uint8_t p[ED_NPARAM];memcpy(p,ed_factory[0].voice[t],sizeof p);
            ed_random_voice(p,t,mode);
            int morph=(p[ED_WAVE]>=ED_WAVETABLE && p[ED_WT_DEPTH]!=64) ||
                      (p[ED_WAVE2]>=ED_WAVETABLE && p[ED_WT_DEPTH2]!=64);
            assert((t==ED_RANDOM_SNARE_TRACK || morph) && p[ED_MIX] && p[ED_DRIVE]);
            effects[mode]|=1u<<p[ED_DRIVE_TYPE];
            if(p[ED_CRUSH_MIX])effects[mode]|=4u;
            if(p[ED_EQ_GAIN]!=40)effects[mode]|=8u;
            for(unsigned k=0;k<ED_NPARAM;++k)assert(p[k]<=ed_param_max(k));
            ed_voice_t voice={0};
            ed_configure(&voice,p);ed_trigger(&voice,127);
            int64_t energy=0;
            uint32_t hash=2166136261u;
            for(unsigned i=0;i<8192;++i) {
                int32_t value=ed_next(&voice,p);
                assert(value>=-32767 && value<=32767);
                energy+=(int64_t)value*value;
                hash=(hash^(uint32_t)value)*16777619u;
            }
            assert(energy>10000000);
            if(!n)first=hash;
            hashes[t][mode]+=first!=hash;
        }
        assert(hashes[t][mode]>=30);
    }
    assert(effects[0]==15 && effects[1]==15);
    for(unsigned mode=0;mode<2;++mode) {
        unsigned lowest=127,highest=0;
        for(unsigned n=0;n<ED_RANDOM_VARIANTS;++n) {
            uint8_t p[ED_NPARAM];
            ed_random_patch(p,ED_RANDOM_SNARE_TRACK,mode,n);
            assert(p[ED_WAVE]==ED_WT_TOM && p[ED_WAVE2]==ED_NOISE);
            assert(p[ED_FILTER_TYPE]==ED_HIGHPASS && p[ED_FILTER_SOURCE]==ED_FILTER_OSC2);
            assert(p[ED_FILTER_MODEL]==ED_CLASSIC && p[ED_DRIVE_TYPE]==ED_OVERDRIVE);
            assert(p[ED_PITCH]>=82-2*mode && p[ED_PITCH]<=86+2*mode && p[ED_PITCH2]==104);
            assert(p[ED_DRIVE]>=90 && p[ED_MIX]>=92 && !p[ED_CRUSH_MIX]);
            if(p[ED_FREQ]<lowest)lowest=p[ED_FREQ];
            if(p[ED_FREQ]>highest)highest=p[ED_FREQ];
        }
        assert(lowest==34-4*mode && highest==42+4*mode);
    }
    puts("PASS: 384 RANDOM renders with WT, randomized Drive/Fuzz, Crush and EQ; voice/kit rolls, mixer and MIDI preservation, and FX/trim save-reload");
    puts("PASS: all 192 Random Snares use the WT TOM reference topology and span the intended TIGHT and WIDE tuning ranges");
}
