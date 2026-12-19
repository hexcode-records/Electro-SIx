#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "ed_kit.h"
#include "ed_factory.h"
int main(void)
{
    unsigned k,t,i;
    for(k=0;k<ED_FACTORY_COUNT;++k)for(t=0;t<ED_NVOICE;++t) {
        ed_voice_t v={0},fixed={0};const uint8_t *p=ed_factory[k].voice[t];
        int peak=0,last40=0;double energy=0,early=0,difference=0;
        uint8_t steady[ED_NPARAM];
        memcpy(steady,p,sizeof steady);steady[ED_WT_DEPTH]=steady[ED_WT_DEPTH2]=64;
        ed_configure(&fixed,steady);ed_trigger(&fixed,127);
        ed_configure(&v,p);ed_trigger(&v,127);
        for(i=0;i<132300;++i) {
            ed_sample_t s=ed_next_stereo(&v,p);int a=abs(s.left),b=abs(s.right);if(a>peak)peak=a;if(b>peak)peak=b;
            assert(a<=46340 && b<=46340);
            double e=(double)s.left*s.left+(double)s.right*s.right;energy+=e;if(i<1764)early+=e;
            if(i<44100) {
                ed_sample_t a=ed_next_stereo(&fixed,steady);
                double l=(double)s.left-a.left,r=(double)s.right-a.right;
                difference+=l*l+r*r;
            }
            if(a>80 || b>80)last40=(int)i;
        }
        assert(ed_kit_valid(&ed_factory[k]) && peak>32 && energy>10000 && !v.active && !v.last);
        printf("%u %u %d %u %.0f %.0f %d %.5f\n",k,t,peak,p[ED_VOLUME],energy,early,last40,difference/energy);
    }
    return 0;
}
