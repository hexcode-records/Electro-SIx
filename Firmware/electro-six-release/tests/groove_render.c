#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"
int main(void)
{
    unsigned i,n,total=44100u*8u;
    web_boot();for(i=0;i<ED_BOOT_HOLD_MS+200;++i)web_render(45);
    web_buttons(1u<<B_PLAY);
    while(total) {
        n=total>512 ? 512 : total;web_render(n);web_buttons(0);
        for(i=0;i<n;++i) {
            int32_t x=(int32_t)(web_out_l()[i]*32767);
            uint8_t b[2]={(uint8_t)(x&255),(uint8_t)((uint32_t)x>>8)};
            fwrite(b,1,2,stdout);
        }
        total-=n;
    }
    return 0;
}
