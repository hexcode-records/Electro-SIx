#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ed_kit.h"
#include "ed_factory.h"
void reference_reset(const uint8_t *p);
void reference_configure(const uint8_t *p);
void reference_trigger(uint8_t velocity);
void reference_next(const uint8_t *p,int32_t *out);
void reference_rates(uint32_t *rates);
static unsigned long compared;
static void compare_case(const uint8_t *initial,unsigned scenario)
{
    ed_voice_t voice={0};uint8_t p[ED_NPARAM];unsigned i;
    memcpy(p,initial,sizeof p);ed_configure(&voice,p);reference_reset(p);
    ed_trigger(&voice,127);reference_trigger(127);
    for(i=0;i<132300;++i) {
        int32_t old[2];ed_sample_t now;
        /* Change live parameters at block boundaries, including neutral FM/ring/pitch. */
        if(i==2048) {
            p[ED_ATTACK]=(uint8_t)(scenario%128);p[ED_DECAY2]=(uint8_t)((scenario*7)%128);
        }
        if(i==3072) {p[ED_RING]=0;p[ED_FM]=0;p[ED_FMENV]=64;p[ED_PITCH]=p[ED_PITCH2]=64;}
        if(i==4096)p[ED_STEREO2]^=1;
        if(i==8192) {
            p[ED_CURVE]=(uint8_t)(scenario%8);p[ED_CURVE2]=(uint8_t)((scenario+3)%8);
        }
        if(i==32768) {p[ED_FILTER_SOURCE]=(uint8_t)(scenario%3);p[ED_LEVEL2]=0;}
        if(i==49152) {p[ED_EQ_GAIN]=40;p[ED_FM]=100;p[ED_LEVEL2]=100;}
        if(i==65536) {
            memset(&voice,0,sizeof voice);ed_configure(&voice,p);reference_reset(p);
            ed_trigger(&voice,100);reference_trigger(100);
        }
        if(i%64==0) {ed_configure(&voice,p);reference_configure(p);}
        if(i==137 || i==12288 || i==24576 || i==73728) {ed_trigger(&voice,83);reference_trigger(83);}
        now=ed_next_stereo(&voice,p);reference_next(p,old);
        if(now.left!=old[0] || now.right!=old[1]) {
            fprintf(stderr,"PCM mismatch case %u sample %u: (%d,%d) vs (%d,%d)\n",scenario,i,now.left,now.right,old[0],old[1]);assert(0);
        }
        ++compared;
    }
}
int main(void)
{
    unsigned k,t,i;uint8_t p[ED_NPARAM];ed_voice_t voice={0};
    memcpy(p,ed_defaults,sizeof p);ed_configure(&voice,p);reference_reset(p);
    /* Every time-control value, repeated blocks, and cached timing. */
    for(i=0;i<128;++i) {
        uint32_t previous[4],actual[4];
        p[ED_ATTACK]=(uint8_t)i;p[ED_DECAY]=(uint8_t)(127-i);
        p[ED_ATTACK2]=(uint8_t)((i+19)%128);p[ED_DECAY2]=(uint8_t)i;
        for(k=0;k<8;++k) {ed_configure(&voice,p);reference_configure(p);}
        actual[0]=voice.osc[0].attack_inc;actual[1]=voice.osc[0].decay_inc;
        actual[2]=voice.osc[1].attack_inc;actual[3]=voice.osc[1].decay_inc;
        reference_rates(previous);assert(!memcmp(actual,previous,sizeof actual));
    }
    for(k=0;k<ED_FACTORY_COUNT;++k)for(t=0;t<4;++t)compare_case(ed_factory[k].voice[t],k*4+t);
    for(k=0;k<18;++k) {
        memcpy(p,ed_defaults,sizeof p);p[ED_WAVE]=(uint8_t)(k%ED_NWAVE);p[ED_WAVE2]=(uint8_t)((k+3)%ED_NWAVE);
        p[ED_STEREO2]=k&1;p[ED_SHAPE]=p[ED_SHAPE2]=k&1;
        p[ED_FILTER_TYPE]=(uint8_t)(k%4);p[ED_FILTER_SOURCE]=(uint8_t)(k%3);p[ED_RESONANCE]=127;
        p[ED_DRIVE]=p[ED_MIX]=127;p[ED_DRIVE_TYPE]=k&1;p[ED_EQ_GAIN]=80;p[ED_SYNC]=127;p[ED_FM]=127;p[ED_RING]=64;
        p[ED_CRUSH_MIX]=k%3 ? 127 : 0;p[ED_CRUSH_BITS]=k%16;p[ED_CRUSH_RATE]=(uint8_t)(k*7);
        compare_case(p,80+k);
    }
    printf("PASS: %lu stereo samples bit-identical to archived 0.10.0 across all 80 sounds + 18 stress patches, live edits, retriggers, mono/stereo, reset and complete timing-cache range\n",compared);
    return 0;
}
