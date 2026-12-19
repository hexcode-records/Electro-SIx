#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ed_voice.h"
int main(void) {
 unsigned i,j;
 for(j=0;j<16;++j)for(int x=-32767;x<=32767;x+=17) {
   int step=1<<(15-j),expected;
   if(!j)expected=x<0?-32767:x>0?32767:0;
   else {expected=(abs(x)+step/2)/step*step;if(x<0)expected=-expected;else if(expected>32768-step)expected=32768-step;}
   assert(ed_quantize(x,(uint8_t)j)==expected);
 }
 for(j=0;j<128;++j) {
   ed_voice_t v={0};ed_channel_t c={0};uint8_t p[ED_NPARAM];unsigned ticks=0;
   memcpy(p,ed_defaults,sizeof p);p[ED_CRUSH_RATE]=(uint8_t)j;ed_configure(&v,p);
   for(i=0;i<100;++i)assert(ed_crush(&v,&c,(int)i-50,15,0)==(int)i-50);
   for(i=0;i<44101;++i) {
     c.crush_held=12344;
     ticks+=ed_crush(&v,&c,12345,15,127)==12345;
   }
   assert(ticks==1u+ed_crush_hz[j]);
   assert(ed_crush(&v,&c,-500,15,0)==-500 && !v.crush_on);
   assert(ed_crush(&v,&c,1700,15,127)==1700);
 }
    {
        ed_voice_t v={0};v.osc[0].phase=25;v.osc[1].phase=1000000;
        ed_sync(&v,100,40,0);assert(v.osc[1].phase==1000000);
        ed_sync(&v,100,40,64);assert(v.osc[1].phase>10 && v.osc[1].phase<1000000);
        ed_sync(&v,100,40,127);assert(v.osc[1].phase==10);
        v.osc[0].phase=100;v.osc[1].phase=900;
        ed_sync(&v,100,40,127);assert(v.osc[1].phase==900); /* no wrap */
        ed_sync(&v,0,40,127);assert(v.osc[1].phase==900);
    }
    {
        ed_voice_t free={0},sync={0};uint8_t p[ED_NPARAM],q[ED_NPARAM];double difference=0;
        memcpy(p,ed_defaults,sizeof p);p[ED_WAVE]=ED_SAW;p[ED_WAVE2]=ED_PULSE25;
        p[ED_PITCH]=p[ED_PITCH2]=64;p[ED_FREQ]=90;p[ED_FREQ2]=100;p[ED_LEVEL]=0;p[ED_LEVEL2]=100;
        memcpy(q,p,sizeof q);q[ED_SYNC]=127;ed_configure(&free,p);ed_configure(&sync,q);ed_trigger(&free,127);ed_trigger(&sync,127);
        for(i=0;i<10000;++i)difference+=abs(ed_next(&free,p)-ed_next(&sync,q));
        assert(difference>1e6);
    }
 puts("PASS: 1..16-bit quantization reference, all 128 hold rates, exact dry bypass, immediate enable, fractional sync/new waves");return 0;
}
