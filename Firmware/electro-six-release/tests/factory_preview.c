#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"
/* Four seconds per kit, one identical two-bar groove; stereo firmware output. */
int main(void)
{
    unsigned k,i,n,total;
    web_master(1023);web_nor_erase();web_boot();for(i=0;i<ED_BOOT_HOLD_MS+200;++i)web_render(45);
    for(k=0;k<ED_FACTORY_COUNT;++k) {
        seq_stop_now();assert(!ed_kit_load(k));for(i=0;i<12;++i)web_render(64);
        seq_start(1);total=44100u*4u;
        while(total) {
            n=total>512 ? 512 : total;web_render(n);
            for(i=0;i<n;++i) {
                int32_t l=(int32_t)(web_out_l()[i]*32767),r=(int32_t)(web_out_r()[i]*32767);
                uint8_t b[4]={(uint8_t)l,(uint8_t)((uint32_t)l>>8),(uint8_t)r,(uint8_t)((uint32_t)r>>8)};
                assert(l>=-32767 && l<=32767 && r>=-32767 && r<=32767);fwrite(b,1,4,stdout);
            }
            total-=n;
        }
    }
    return 0;
}
