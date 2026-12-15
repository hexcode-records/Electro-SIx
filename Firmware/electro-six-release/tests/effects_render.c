#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "ed_voice.h"
int main(void)
{
    unsigned section,i,ch;
    for(section=0;section<5;++section) {
        ed_voice_t voice={0};uint8_t p[ED_NPARAM];
        memcpy(p,ed_defaults,sizeof p);
        if(section<3) {
            p[ED_LEVEL]=0;p[ED_LEVEL2]=100;p[ED_WAVE2]=ED_NOISE;p[ED_DECAY2]=100;p[ED_CURVE2]=2;
            p[ED_STEREO2]=1;p[ED_FILTER_SOURCE]=1;p[ED_FILTER_TYPE]=(uint8_t)(section+1);
            p[ED_RESONANCE]=65;
        } else {
            p[ED_WAVE]=ED_SAW;p[ED_FREQ]=40;p[ED_PITCH]=64;p[ED_LEVEL]=100;
            p[ED_WAVE2]=ED_SINE;p[ED_FREQ2]=70;p[ED_LEVEL2]=25;p[ED_PITCH2]=64;
            p[ED_DECAY]=p[ED_DECAY2]=64;p[ED_CURVE]=p[ED_CURVE2]=1;
            p[ED_DRIVE_TYPE]=(uint8_t)(section==4);p[ED_DRIVE]=75;p[ED_MIX]=127;
        }
        for(i=0;i<88200;++i) {
            ed_sample_t s;int32_t channels[2];
            if(section<3 && i%512==0)p[ED_CUTOFF]=(uint8_t)(115-i*90/88200);
            if(i%64==0)ed_configure(&voice,p);
            if(i%22050==0)ed_trigger(&voice,110);
            s=ed_next_stereo(&voice,p);channels[0]=s.left;channels[1]=s.right;
            for(ch=0;ch<2;++ch) {
                unsigned char b[2]={(unsigned char)(channels[ch]&255),(unsigned char)((uint32_t)channels[ch]>>8)};
                fwrite(b,1,2,stdout);
            }
        }
    }
    return 0;
}
