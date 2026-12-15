#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"
static int32_t old_mix(int32_t sum,uint32_t master)
{
    int32_t sample=sum/2,mag=sample<0 ? -sample : sample;
    if(mag>24576) {int32_t excess=mag-24576;mag=24576+excess*8191/(8191+excess);sample=sample<0 ? -mag : mag;}
    return sample*(int32_t)master/127;
}
static void compare_group(unsigned group,int meter)
{
    ed_sample_t expected[BLOCK]={{0,0}};ed_voice_t states[ED_GROUP_VOICES];unsigned i,t;uint16_t peaks[ED_GROUP_VOICES];
    for(t=0;t<ED_GROUP_VOICES;++t) {
        unsigned voice=group*ED_GROUP_VOICES+t,peak=0;ed_voice_t reference=ed_voices[voice];
        for(i=0;i<BLOCK;++i) {
            ed_sample_t rendered=ed_next_stereo(&reference,ed_snapshot[voice]);int32_t sample[2]={rendered.left,rendered.right};unsigned l,r;
            expected[i].left+=sample[0];expected[i].right+=sample[1];
            l=(unsigned)abs(sample[0]);r=(unsigned)abs(sample[1]);if(l>peak)peak=l;if(r>peak)peak=r;
        }
        states[t]=reference;
        peaks[t]=meter ? (uint16_t)(peak>ed_voice_peak[voice] ? peak : ed_voice_peak[voice]-ed_voice_peak[voice]/64u-(ed_voice_peak[voice]!=0)) : 0;
    }
    memset(ed_mix[group],0x5a,sizeof ed_mix[group]);ed_meter_block=(uint8_t)meter;ed_render_group(group);
    assert(!memcmp(expected,ed_mix[group],sizeof expected));
    for(t=0;t<ED_GROUP_VOICES;++t) {assert(!memcmp(&states[t],&ed_voices[group*ED_GROUP_VOICES+t],sizeof(ed_voice_t)));assert(ed_voice_peak[group*ED_GROUP_VOICES+t]==peaks[t]);}
}
int main(void)
{
    unsigned i,t,g,scenario;int32_t out[2*BLOCK];
    const int gains[]={0,16,1024,4095,4096},hardware[]={0,1,2048,4096};
    const unsigned master[]={0,1,64,127};
    web_nor_erase();web_boot();for(i=0;i<ED_BOOT_HOLD_MS+100;++i)web_render(45);
    for(scenario=0;scenario<64;++scenario) {
        for(t=0;t<ED_NVOICE;++t) {
            uint8_t p[ED_NPARAM];memcpy(p,ed_factory[scenario%ED_FACTORY_COUNT].voice[t],sizeof p);
            memcpy(ed_snapshot[t],p,sizeof p);memset(&ed_voices[t],0,sizeof(ed_voice_t));ed_configure(&ed_voices[t],p);
            if((scenario>>t)&1u)ed_trigger(&ed_voices[t],100);
            if(scenario==4) {ed_voices[t].drive_weight=12345;}
            if(scenario==5) {ed_voices[t].channel[0].dc_output=12345;ed_voices[t].channel[0].tail=-500;}
            ed_voice_peak[t]=1234;
        }
        for(i=0;i<1000;++i)for(g=0;g<2;++g)compare_group(g,(int)(i&1));
    }
    sq.running=sq.rec=0;ed_qr=ed_qw=0;ed_load_pending=0;
    for(t=0;t<ED_NVOICE;++t) {memcpy((void *)ed_control[t],ed_factory[3].voice[t],ED_NPARAM);memcpy(ed_snapshot[t],ed_factory[3].voice[t],ED_NPARAM);ed_configure(&ed_voices[t],ed_snapshot[t]);ed_trigger(&ed_voices[t],127);}
    for(unsigned h=0;h<4;++h)for(unsigned m=0;m<4;++m)for(unsigned n=0;n<5;++n)for(unsigned hush=0;hush<2;++hush) {
        int gain=gains[n],target=hush ? 0 : 4096;master_q12=hardware[h];ed_master=(uint8_t)master[m];out_gain=gain;out_hush=(uint8_t)hush;
        ed_render(out);
        for(i=0;i<BLOCK;++i) {
            if(gain<target)gain=gain+16>target ? target : gain+16;
            if(gain>target)gain=gain-16<target ? target : gain-16;
            assert(out[2*i]==old_mix(ed_mix[0][i].left+ed_mix[1][i].left,master[m])*gain/4096*hardware[h]/4096);
            assert(out[2*i+1]==old_mix(ed_mix[0][i].right+ed_mix[1][i].right,master[m])*gain/4096*hardware[h]/4096);
        }
        assert(out_gain==gain);
    }
    ed_page=ED_MIXPAGE;ed_menu_mode=0;ed_draw(1);assert(ed_meter_enabled);
    ed_page=ED_SEQPAGE;ed_draw(1);assert(!ed_meter_enabled);
    ed_page=ED_MIXPAGE;ed_menu_open(ED_MENU_LOAD);ed_draw(1);assert(!ed_meter_enabled);
    ed_menu_close();ed_draw(1);assert(ed_meter_enabled);
    puts("PASS: block-idle skip, active/idle combinations and smoothing/tails vs scalar renderer complete state, meter on/off mixing, exact unity/fade/hush output across 160 gain combinations and visible-Mixer-only metering");
}
