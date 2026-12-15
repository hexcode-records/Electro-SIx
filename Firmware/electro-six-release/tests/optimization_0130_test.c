#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ed_kit.h"
#include "ed_factory.h"
void ref130_reset(const uint8_t *p);
void ref130_configure(const uint8_t *p);
void ref130_trigger(uint8_t velocity);
void ref130_next(const uint8_t *p,int32_t *out);
void ref130_state(void *out);
static uint32_t rng=0x12345678u;
static uint32_t random32(void) {rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static unsigned long compared;
static void state_equal(const ed_voice_t *v,unsigned scenario,unsigned sample)
{
    ed_voice_t old;ref130_state(&old);
    if(memcmp(&old,v,sizeof old)) {fprintf(stderr,"State mismatch scenario %u sample %u\n",scenario,sample);assert(0);}
}
static void compare_case(const uint8_t *initial,unsigned scenario)
{
    ed_voice_t v={0};uint8_t p[ED_NPARAM];unsigned i;memcpy(p,initial,sizeof p);
    ed_configure(&v,p);ref130_reset(p);ed_trigger(&v,127);ref130_trigger(127);
    for(i=0;i<132300;++i) {
        int32_t old[2];ed_sample_t now;
        /* Transition through inaudible values, FM-only modulators, ring, sync, stereo and effect tails. */
        if(i==2048) {p[ED_LEVEL]=0;p[ED_LEVEL2]=100;}
        if(i==4096) {p[ED_LEVEL]=100;p[ED_LEVEL2]=0;p[ED_FM]=0;p[ED_FMENV]=64;p[ED_RING]=0;}
        if(i==8192) {p[ED_FM]=100;p[ED_FMENV]=127;p[ED_SYNC]=127;}
        if(i==12288) {p[ED_RING]=100;p[ED_LEVEL2]=80;p[ED_STEREO2]^=1;}
        if(i==16384) {p[ED_LEVEL]=0;p[ED_LEVEL2]=0;p[ED_FM]=0;p[ED_FMENV]=64;}
        if(i==24576) {p[ED_LEVEL]=127;p[ED_LEVEL2]=127;p[ED_TUNE]=(uint8_t)(scenario%25);}
        if(i==32768) {p[ED_RING]=0;p[ED_SYNC]=0;p[ED_EQ_GAIN]=40;p[ED_FILTER_TYPE]=ED_BYPASS;p[ED_MIX]=0;p[ED_CRUSH_MIX]=0;}
        if(i==49152) {p[ED_STEREO2]=1;p[ED_DRIVE_TYPE]^=1;}
        if(i==65536) {memset(&v,0,sizeof v);ed_configure(&v,p);ref130_reset(p);ed_trigger(&v,100);ref130_trigger(100);}
        if(i%64==0) {ed_configure(&v,p);ref130_configure(p);state_equal(&v,scenario,i);}
        if(i==137 || i==12288 || i==24576 || i==73728) {ed_trigger(&v,83);ref130_trigger(83);}
        now=ed_next_stereo(&v,p);ref130_next(p,old);
        if(now.left!=old[0] || now.right!=old[1]) {fprintf(stderr,"PCM mismatch %u/%u\n",scenario,i);assert(0);}
        if(i%64==63)state_equal(&v,scenario,i);
        ++compared;
    }
}
int main(void)
{
    uint8_t p[ED_NPARAM];unsigned i,j;int16_t table[1025]={0};
    /* Independent signed-wide reference at every fractional position of worst-case endpoints. */
    const int16_t edges[6][2]={{-32768,32767},{32767,-32768},{-32768,-32767},{0,-1},{0,1},{-30000,12345}};
    for(j=0;j<6;++j)for(i=0;i<65536;++i) {
        int32_t want;table[0]=edges[j][0];table[1]=edges[j][1];
        want=table[0]+(int32_t)(((int64_t)((int32_t)table[1]-table[0])*i)/65536);
        assert(ed_lookup(table,i<<6)==want);
    }
    for(i=0;i<1000000;++i) {
        uint32_t phase=random32();j=phase>>22;table[j]=(int16_t)random32();table[j+1]=(int16_t)random32();
        assert(ed_lookup(table,phase)==table[j]+(int32_t)(((int64_t)((int32_t)table[j+1]-table[j])*((phase>>6)&65535))/65536));
    }
    for(i=0;i<ED_FACTORY_COUNT;++i)for(j=0;j<ED_NVOICE;++j)compare_case(ed_factory[i].voice[j],i*ED_NVOICE+j);
    for(i=0;i<25;++i) {
        memcpy(p,ed_defaults,sizeof p);p[ED_TUNE]=(uint8_t)i;
        p[ED_WAVE]=(uint8_t)(i%ED_NWAVE);p[ED_WAVE2]=(uint8_t)((i+4)%ED_NWAVE);
        p[ED_FREQ]=p[ED_FREQ2]=127;p[ED_ATTACK]=p[ED_ATTACK2]=0;p[ED_DECAY]=p[ED_DECAY2]=(uint8_t)(i*5);
        p[ED_FILTER_TYPE]=(uint8_t)(i%4);p[ED_FILTER_SOURCE]=(uint8_t)(i%3);p[ED_RESONANCE]=127;
        p[ED_EQ_GAIN]=80;p[ED_DRIVE]=p[ED_MIX]=127;p[ED_DRIVE_TYPE]=i&1;
        p[ED_CRUSH_BITS]=i%16;p[ED_CRUSH_MIX]=127;p[ED_CRUSH_RATE]=(uint8_t)(i*5);p[ED_STEREO2]=1;
        compare_case(p,120+i);
    }
    printf("PASS: %lu stereo samples + complete voice state identical to pinned 0.13.0, 120 sounds, all 25 tunes, live silent/FM/ring/sync/stereo transitions, retriggers and tails; 1.39M independent interpolation checks\n",compared);
}
