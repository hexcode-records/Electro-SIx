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
static void check_wavetable(void)
{
    uint16_t start=ed_wavetable_position(0),end=ed_wavetable_position(127);
    assert(start==0 && end==(ED_WT_FRAMES-1u)*4096u);
    for(unsigned bank=0;bank<ED_WT_BANKS;++bank) {
        unsigned offset=ed_wavetable_layout[bank].offset,first_level=ed_wavetable_layout[bank].first;
        unsigned count=ED_WT_LEVELS-first_level;
        for(unsigned other=0;other<bank;++other)
            assert(memcmp(ed_wavetable[offset],ed_wavetable[ed_wavetable_layout[other].offset],sizeof ed_wavetable[0]));
        for(unsigned level=0;level<count;++level) {
            const int16_t (*frames)[ED_WT_LENGTH+1]=ed_wavetable[offset+level];
            for(unsigned frame=0;frame<ED_WT_FRAMES;++frame)
                assert(frames[frame][ED_WT_LENGTH]==frames[frame][0]);
            for(unsigned i=0;i<ED_WT_LENGTH;++i) {
                uint32_t phase=i<<25;
                int32_t first=frames[0][i],last=frames[ED_WT_FRAMES-1][i];
                assert(ed_wavetable_level(frames,start,phase)==first);
                assert(ed_wavetable_level(frames,end,phase)==last);
                int32_t next=frames[1][i];
                assert(ed_wavetable_level(frames,2048,phase)==first+(next-first)/2);
                if(level+1<count) {
                    uint32_t cutoff=1u<<(25+first_level+level);
                    uint16_t morph=ed_wavetable_position(99);
                    assert(abs(ed_wavetable_sample(bank,morph,phase,cutoff-1)-
                               ed_wavetable_sample(bank,morph,phase,cutoff))<=2);
                }
            }
        }
    }
    for(unsigned osc=0;osc<2;++osc) {
        ed_voice_t a,b;uint8_t p[ED_NPARAM],q[ED_NPARAM];
        init(&a,p);p[ED_WAVE+8*osc]=osc ? ED_WT_TOM : ED_WT_RIM;
        p[ED_LEVEL]=osc ? 0 : 100;p[ED_LEVEL2]=osc ? 100 : 0;
        p[ED_WT_POSITION]=15;p[ED_WT_POSITION2]=61;
        memcpy(q,p,sizeof q);q[ED_WT_POSITION+osc]=127;
        ed_configure(&a,p);b=a;ed_configure(&b,q);
        assert(a.osc[1-osc].table_position==b.osc[1-osc].table_position);
        ed_trigger(&a,100);ed_trigger(&b,100);
        unsigned difference=0;
        for(unsigned i=0;i<1024;++i)difference+=(unsigned)abs(ed_next(&a,p)-ed_next(&b,q));
        assert(difference>10000);
    }
    puts("PASS: six distinct 128-point banks, wavetable endpoints, frame interpolation, bandwidth transitions and independent audible OSC positions");
}
static void check_wavetable_envelopes(void)
{
    ed_voice_t moving,steady;
    uint8_t p[ED_NPARAM],q[ED_NPARAM];
    init(&moving,p);
    p[ED_WAVE]=p[ED_WAVE2]=ED_WAVETABLE;
    p[ED_WT_POSITION2]=127;p[ED_LEVEL2]=0;
    p[ED_WT_DEPTH]=128;p[ED_WT_DEPTH2]=0;p[ED_WT_ATTACK2]=40;
    memcpy(q,p,sizeof q);q[ED_WT_DEPTH]=q[ED_WT_DEPTH2]=64;
    steady=(ed_voice_t){0};
    ed_configure(&moving,p);ed_configure(&steady,q);
    ed_trigger(&moving,100);ed_trigger(&steady,100);
    assert(ed_wavetable_morph(&moving.osc[0])==ED_WT_END); /* Bright immediately. */
    assert(ed_wavetable_morph(&moving.osc[1])==ED_WT_END); /* Attack starts at base. */
    unsigned difference=0;
    for(unsigned i=0;i<1000;++i)difference+=(unsigned)abs(ed_next(&moving,p)-ed_next(&steady,q));
    assert(difference>10000);
    assert(ed_wavetable_morph(&moving.osc[0])>0 && ed_wavetable_morph(&moving.osc[0])<ED_WT_END);
    assert(ed_wavetable_morph(&moving.osc[1])>0 && ed_wavetable_morph(&moving.osc[1])<ED_WT_END);
    for(unsigned i=0;i<8000;++i)ed_next(&moving,p);
    assert(ed_wavetable_morph(&moving.osc[0])==0 && ed_wavetable_morph(&moving.osc[1])==ED_WT_END);
    assert(!moving.osc[0].wt_env.active && !moving.osc[1].wt_env.active);
    ed_trigger(&moving,100);assert(ed_wavetable_morph(&moving.osc[0])==ED_WT_END);
    assert(ed_wavetable_modulate(100,ED_WT_END,32767)==ED_WT_END);
    assert(ed_wavetable_modulate(100,-ED_WT_END,32767)==0);
    puts("PASS: per-hit rich-to-sine morph, independent positive and negative WT envelopes, muted oscillator attack, endpoint clipping and retrigger");
}
int main(void)
{
    ed_voice_t v={0}; uint8_t p[ED_NPARAM];
    unsigned c,i,j,w; int peak=0;
    check_wavetable();
    check_wavetable_envelopes();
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
            p[ED_WT_POSITION+j]=(uint8_t)(j ? 127-c : c);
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
    printf("PASS: two sources, nine waves and six wavetable banks, independent envelopes, FM/env-FM/ring, spectral limits, extremes/retrigger (peak %d)\n",peak);
    return 0;
}
