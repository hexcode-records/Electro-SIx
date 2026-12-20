/* Print the exact runtime patch for each selected factory roll. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ed_kit.h"
#include "ed_random_apply.h"

int main(void)
{
    unsigned kit,track,wide,variant,volume;
    while(scanf("%u %u %u %u %u",&kit,&track,&wide,&variant,&volume)==5) {
        assert(kit<ED_RANDOM_SEED_COUNT && track<ED_NVOICE && wide<2);
        assert(variant<ED_RANDOM_VARIANTS && volume>0 && volume<=127);
        uint8_t p[ED_NPARAM];
        memcpy(p,ed_random_seeds[kit].voice[track],sizeof p);
        p[ED_VOLUME]=volume;
        ed_random_apply(p,track,wide,variant);
        for(unsigned i=0;i<ED_NPARAM;++i) {
            assert(p[i]<=ed_param_max(i));
            printf("%u%c",p[i],i+1==ED_NPARAM ? '\n' : ' ');
        }
    }
}
