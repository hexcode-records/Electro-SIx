#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"
int main(void)
{
    static const uint8_t kits[12]={0,1,8,17,12,5,11,19,3,10,15,18};unsigned p,i,n,total;
    web_nor_erase();web_boot();for(i=0;i<ED_BOOT_HOLD_MS+100;++i)web_render(45);
    assert(ed_pattern_count==12);
    for(p=0;p<12;++p) {
        seq_stop_now();assert(!ed_kit_load(kits[p]));for(i=0;i<12;++i)web_render(64);
        ed_post(ED_PATTERN,0,p);for(i=0;i<12;++i)web_render(64);assert(sq.active==p);seq_start(1);
        total=8*FS;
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
}
