#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ed_voice.h"
static void init(ed_voice_t *v, uint8_t *p)
{
    *v=(ed_voice_t){0}; memcpy(p,ed_defaults,ED_NPARAM); ed_configure(v,p);
}
static double energy(ed_voice_t *v,const uint8_t *p,unsigned n)
{
    double e=0; unsigned i;
    for(i=0;i<n;++i) {double x=ed_next(v,p);e+=x*x;}
    return e;
}
int main(void)
{
    ed_voice_t v={0}; uint8_t p[ED_NPARAM];
    unsigned c,i,j,w; int peak=0;
    for(c=0;c<8;++c) for(i=0;i<256;++i) {
        double x=i/256.0,curve=c+1;
        double reference=(exp(-curve*x)-exp(-curve))/(1-exp(-curve));
        assert(fabs(ed_envelope(i<<24,c,0)/32767.0-reference)<0.00004);
    }
    /* Each oscillator must work independently with all waveforms. */
    for(j=0;j<2;++j) for(w=0;w<ED_NWAVE;++w) {
        init(&v,p); p[ED_LEVEL]=p[ED_LEVEL2]=0;
        p[ED_LEVEL+8*j]=100;p[ED_WAVE+8*j]=(uint8_t)w;
        ed_configure(&v,p);ed_trigger(&v,100);
        assert(energy(&v,p,5000)>1e6);
    }
    /* Independent envelope lifetime: oscillator 2 outlives oscillator 1. */
    init(&v,p);p[ED_DECAY]=0;p[ED_DECAY2]=100;p[ED_WAVE2]=ED_SINE;
    p[ED_LEVEL]=0;p[ED_LEVEL2]=100;ed_configure(&v,p);ed_trigger(&v,100);
    energy(&v,p,1000);assert(!v.osc[0].active && v.osc[1].active);
    assert(energy(&v,p,1000)>1e6);
    /* Modulator level 0 must still change the carrier through FM/ring. */
    for(j=0;j<3;++j) {
        ed_voice_t dry={0},wet={0}; double difference=0;
        init(&dry,p);p[ED_LEVEL2]=0;p[ED_WAVE2]=ED_SINE;p[ED_PITCH]=64;
        ed_configure(&dry,p);ed_trigger(&dry,100);
        ed_configure(&wet,p);ed_trigger(&wet,100);
        for(i=0;i<4000;++i) {
            int a=ed_next(&dry,p),b;uint8_t q[ED_NPARAM];memcpy(q,p,sizeof q);
            q[j==0 ? ED_FM : j==1 ? ED_FMENV : ED_RING]=j==1 ? 100 : 80;
            b=ed_next(&wet,q);difference+=abs(a-b);
        }
        assert(difference>10000);
    }
    /* White noise continues changing, S&H stays held until phase wrap. */
    {
        ed_source_t s={0};int32_t previous;unsigned changes=0;
        s.rng=123;s.held=ed_random(&s);previous=s.held;
        for(i=0;i<100;++i) assert(ed_oscillator(&s,ED_SH,s.phase,1000,1000)==previous);
        for(i=0;i<100;++i) {int32_t x=ed_oscillator(&s,ED_NOISE,s.phase,1000,1000);changes+=x!=previous;previous=x;}
        assert(changes>90);
        s.phase=UINT32_MAX-10;s.held=12345;
        assert(ed_oscillator(&s,ED_SH,s.phase,1000,1000)==12345);
        assert(s.held!=12345);
    }
    /* Coherent high notes: mipmaps retain only allowed harmonic bins. */
    for(w=ED_TRIANGLE;w<=ED_PULSE;++w) {
        ed_source_t s={0};double samples[1024],total=0,outside=0;
        uint32_t inc=160u<<22;
        for(i=0;i<1024;++i) {samples[i]=ed_oscillator(&s,(uint8_t)w,s.phase,inc,inc);total+=samples[i]*samples[i];}
        for(c=1;c<512;++c) if(c!=160 && c!=320) {
            double re=0,im=0;
            for(i=0;i<1024;++i) {double a=6.283185307179586*c*i/1024;re+=samples[i]*cos(a);im+=samples[i]*sin(a);}
            outside+=re*re+im*im;
        }
        assert(total>1e8 && outside/(total*512)<0.000001);
    }
    /* Extremes, mixed waveforms and retriggers, checked with sanitizers. */
    init(&v,p);
    for(c=0;c<128;++c) {
        for(j=0;j<2;++j) {
            p[ED_FREQ+8*j]=(uint8_t)(j ? 127-c : c);
            p[ED_DECAY+8*j]=(uint8_t)c;p[ED_PITCH+8*j]=(uint8_t)c;
            p[ED_ATTACK+8*j]=(uint8_t)(127-c);p[ED_WAVE+8*j]=(uint8_t)((c+j)%ED_NWAVE);
            p[ED_CURVE+8*j]=(uint8_t)(c%8);p[ED_SHAPE+8*j]=(uint8_t)(c&1);
            p[ED_LEVEL+8*j]=127;
        }
        p[ED_FM]=(uint8_t)c;p[ED_FMENV]=(uint8_t)c;p[ED_RING]=(uint8_t)c;
        p[ED_DRIVE]=(uint8_t)c;p[ED_MIX]=(uint8_t)c;
        ed_configure(&v,p);ed_trigger(&v,(uint8_t)(c+1));
        for(i=0;i<115000;++i) {
            int x=ed_next(&v,p);assert(x>=-32767 && x<=32767);
            if(abs(x)>peak)peak=abs(x);
            if(i==150)ed_trigger(&v,100);
        }
        assert(!v.active && !v.channel[0].tail && !v.last);
    }
    init(&v,p);ed_trigger(&v,0);assert(!v.active);
    printf("PASS: two sources, nine waves, independent envelopes, FM/env-FM/ring, noise/S&H, spectral limits, extremes/retrigger (peak %d)\n",peak);
    return 0;
}
