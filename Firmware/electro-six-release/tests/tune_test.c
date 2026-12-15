#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "ed_kit.h"
int main(void)
{
    uint8_t p[ED_NPARAM];ed_voice_t voice={0};unsigned f,t,j,i;
    {
        ed_kit_t kit={0};kit.master=127;
        for(j=0;j<ED_NVOICE;++j)memcpy(kit.voice[j],ed_defaults,ED_NPARAM);
        assert(ed_kit_valid(&kit));kit.voice[0][ED_TUNE]=25;assert(!ed_kit_valid(&kit));
        kit.voice[0][ED_TUNE]=24;assert(ed_kit_valid(&kit));
    }
    memcpy(p,ed_defaults,sizeof p);assert(p[ED_TUNE]==12 && ed_param_max(ED_TUNE)==24);
    for(f=0;f<128;++f)for(t=0;t<=24;++t) {
        p[ED_FREQ]=(uint8_t)f;p[ED_FREQ2]=(uint8_t)(127-f);p[ED_TUNE]=(uint8_t)t;
        voice.osc[0].phase=123456;voice.osc[1].phase=987654;ed_configure(&voice,p);
        assert(voice.osc[0].phase==123456 && voice.osc[1].phase==987654);
        for(j=0;j<2;++j) {
            uint32_t base=ed_freq[p[j ? ED_FREQ2 : ED_FREQ]];double expected=base*pow(2.,((int)t-12)/12.);
            assert(fabs(voice.osc[j].base_inc-expected)<=base/131072.+1.);
            if(t==12)assert(voice.osc[j].base_inc==base);
            if(!t)assert(voice.osc[j].base_inc==base/2);
            if(t==24)assert(voice.osc[j].base_inc==base*2);
        }
    }
    /* Measure rendered sine cycles independently of the increment/table implementation. */
    for(t=0;t<=24;t+=12) {
        unsigned crossings=0;int32_t last=0;double expected;
        memcpy(p,ed_defaults,sizeof p);p[ED_WAVE]=ED_SINE;p[ED_FREQ]=70;p[ED_PITCH]=64;
        p[ED_LEVEL]=127;p[ED_LEVEL2]=0;p[ED_DECAY]=127;p[ED_TUNE]=(uint8_t)t;
        memset(&voice,0,sizeof voice);ed_configure(&voice,p);ed_trigger(&voice,127);
        for(i=0;i<44100;++i) {
            int32_t sample=ed_next(&voice,p);if(sample>0 && last<=0)crossings++;last=sample;
        }
        expected=20*pow(100.,70./127.)*pow(2.,((int)t-12)/12.);
        assert(fabs(crossings-expected)<2.);
    }
    puts("PASS: both oscillators x all 128 frequencies x 25 semitones vs independent double reference, exact neutral/octaves, live phase preservation and rendered sine frequencies");
}
