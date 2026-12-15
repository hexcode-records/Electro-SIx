#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"
/* Fresh process for dry, Drive/Fuzz, Crusher, both, or both + ignored stereo bit. */
int main(int argc,char **argv)
{
    ed_kit_t kit={"Mono FX test",{{0}},127};unsigned t,i,n,left,part=argc>1 ? (unsigned)atoi(argv[1]) : 0u;int peak=0;
    assert(part<=4);
    for(t=0;t<ED_NVOICE;++t) {
        uint8_t *p=kit.voice[t];memcpy(p,ed_defaults,ED_NPARAM);
        p[ED_WAVE]=(uint8_t)(ED_PULSE25+t%3);p[ED_WAVE2]=(uint8_t)(t&1 ? ED_NOISE : ED_SH);
        p[ED_FREQ]=(uint8_t)(26+15*t);p[ED_LEVEL2]=35;p[ED_FM]=10;p[ED_SYNC]=(uint8_t)(t&1 ? 127 : 48);
        p[ED_EQ_GAIN]=45;p[ED_STEREO2]=(uint8_t)(part==4);
        p[ED_DRIVE_TYPE]=(uint8_t)(t&1);p[ED_DRIVE]=95;p[ED_MIX]=(part==1 || part>=3) ? 100 : 0;
        p[ED_CRUSH_BITS]=7;p[ED_CRUSH_RATE]=80;p[ED_CRUSH_MIX]=(part==2 || part>=3) ? 100 : 0;
    }
    web_nor_erase();web_boot();for(i=0;i<ED_BOOT_HOLD_MS+200;++i)web_render(45);
    for(t=4;t<ED_NVOICE;++t)for(i=t;i<16;i+=4) {main_set(&pat[0],t,i,1);pat[0].step[t][i].volume=STEP_ACTIVE_MASK|100u;}
    seq_stop_now();assert(!ed_request_kit(&kit));for(i=0;i<12;++i)web_render(64);seq_start(1);
    left=44100*4;
    while(left) {
        n=left>512 ? 512 : left;web_render(n);
        for(i=0;i<n;++i) {
            int32_t l=(int32_t)(web_out_l()[i]*32767),r=(int32_t)(web_out_r()[i]*32767);
            uint8_t b[4]={(uint8_t)l,(uint8_t)((uint32_t)l>>8),(uint8_t)r,(uint8_t)((uint32_t)r>>8)};
            assert(abs(l)<=32767 && abs(r)<=32767 && l==r);if(abs(l)>peak)peak=abs(l);fwrite(b,1,4,stdout);
        }
        left-=n;
    }
    assert(peak>1000);for(t=0;t<ED_NVOICE;++t)assert(ed_trigger_count[t]>0);
    return 0;
}
