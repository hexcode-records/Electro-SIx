#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"
int main(void)
{
    unsigned p,i,n,total;
    web_master(1023);web_nor_erase();web_boot();for(i=0;i<ED_BOOT_HOLD_MS+100;++i)web_render(45);
    assert(ed_pattern_count==ED_FACTORY_PATTERN_COUNT);
    for(p=0;p<ED_FACTORY_PATTERN_COUNT;++p) {
        seq_stop_now();ed_bpm=ed_factory_grooves[p].bpm;
        assert(!ed_kit_load(ed_factory_grooves[p].kit));for(i=0;i<12;++i)web_render(64);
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
