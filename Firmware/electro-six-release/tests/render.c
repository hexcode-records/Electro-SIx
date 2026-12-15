#include <stdio.h>
#include <string.h>
#include "ed_voice.h"
int main(void)
{
    ed_voice_t v={0};
    uint8_t p[ED_NPARAM];
    unsigned i,sound;
    for(sound=0;sound<6;++sound) {
        memcpy(p,ed_defaults,sizeof p);
        if(sound==1) {p[ED_FREQ]=60;p[ED_PITCH]=69;p[ED_DECAY]=34;
            p[ED_LEVEL]=70;p[ED_LEVEL2]=100;p[ED_DECAY2]=45;}
        if(sound==2) {p[ED_FREQ]=73;p[ED_PITCH]=64;p[ED_WAVE2]=ED_SINE;
            p[ED_FREQ2]=83;p[ED_LEVEL2]=0;p[ED_FM]=45;p[ED_FMENV]=90;p[ED_DECAY2]=35;}
        if(sound==3) {p[ED_WAVE]=ED_PULSE;p[ED_FREQ]=85;p[ED_PITCH]=64;
            p[ED_WAVE2]=ED_PULSE;p[ED_FREQ2]=98;p[ED_LEVEL2]=0;
            p[ED_RING]=100;p[ED_DECAY]=23;p[ED_DECAY2]=27;}
        if(sound==4) {p[ED_FREQ]=40;p[ED_PITCH]=110;p[ED_DECAY]=72;
            p[ED_WAVE2]=ED_SH;p[ED_FREQ2]=60;p[ED_LEVEL2]=0;p[ED_FM]=16;}
        if(sound==5) {p[ED_WAVE]=ED_SAW;p[ED_FREQ]=70;p[ED_PITCH]=67;
            p[ED_WAVE2]=ED_TRIANGLE;p[ED_FREQ2]=82;p[ED_LEVEL2]=60;
            p[ED_DECAY]=25;p[ED_DECAY2]=16;p[ED_DRIVE]=60;p[ED_MIX]=70;}
        ed_configure(&v,p);
        for(i=0;i<44100*2;++i) {
            int32_t x;
            unsigned char b[2];
            if(i%22050==0) ed_trigger(&v,100);
            x=ed_next(&v,p);
            b[0]=(unsigned char)(x&255); b[1]=(unsigned char)((uint32_t)x>>8);
            fwrite(b,1,2,stdout);
        }
    }
    return 0;
}
