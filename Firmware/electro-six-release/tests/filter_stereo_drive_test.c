#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ed_voice.h"
static void init(ed_voice_t *v,uint8_t *p)
{
    memset(v,0,sizeof *v);memcpy(p,ed_defaults,ED_NPARAM);ed_configure(v,p);
}
static double response(unsigned type,unsigned resonance,double frequency)
{
    ed_voice_t v={0};uint8_t p[ED_NPARAM];unsigned i;double e=0;
    init(&v,p);p[ED_FILTER_TYPE]=(uint8_t)type;p[ED_CUTOFF]=70;p[ED_RESONANCE]=(uint8_t)resonance;
    ed_configure(&v,p);
    for(i=0;i<16000;++i) {
        int32_t input=(int32_t)(8192*sin(6.283185307179586*frequency*i/44100));
        double y=ed_filter(&v,&v.channel[0],input,(uint8_t)type);
        if(i>2000)e+=y*y;
    }
    return e;
}
static double model_response(uint8_t model,uint8_t type,uint8_t slope,uint8_t resonance,double frequency)
{
    ed_voice_t v;
    uint8_t p[ED_NPARAM];
    double energy=0;
    init(&v,p);
    p[ED_FILTER_MODEL]=model;
    p[ED_FILTER_TYPE]=type;
    p[ED_FILTER_SLOPE]=slope;
    p[ED_CUTOFF]=70;
    p[ED_RESONANCE]=resonance;
    ed_configure(&v,p);
    for(unsigned i=0;i<12000;++i) {
        int32_t x=(int32_t)(2048*sin(6.283185307179586*frequency*i/44100));
        double y=ed_filtered_mix(&v,&v.channel[0],x,0,p);
        if(i>2000)energy+=y*y;
    }
    return energy;
}
static void check_ladder(void)
{
    const double cutoff=ed_filter_hz[70];
    for(uint8_t slope=0;slope<2;++slope) {
        assert(model_response(ED_LADDER,ED_LOWPASS,slope,0,100)>100*model_response(ED_LADDER,ED_LOWPASS,slope,0,9000));
        assert(model_response(ED_LADDER,ED_HIGHPASS,slope,0,9000)>100*model_response(ED_LADDER,ED_HIGHPASS,slope,0,100));
        assert(model_response(ED_LADDER,ED_BANDPASS,slope,0,cutoff)>8*model_response(ED_LADDER,ED_BANDPASS,slope,0,100));
        assert(model_response(ED_LADDER,ED_LOWPASS,slope,96,cutoff)>4*model_response(ED_LADDER,ED_LOWPASS,slope,0,cutoff));

        double low=model_response(ED_LADDER,ED_LOWPASS,slope,96,cutoff/4)/
            model_response(ED_CLASSIC,ED_LOWPASS,slope,96,cutoff/4);
        double high=model_response(ED_LADDER,ED_HIGHPASS,slope,0,cutoff*4)/
            model_response(ED_CLASSIC,ED_HIGHPASS,slope,0,cutoff*4);
        double band=model_response(ED_LADDER,ED_BANDPASS,slope,0,cutoff)/
            model_response(ED_CLASSIC,ED_BANDPASS,slope,0,cutoff);
        assert(low>0.71 && low<1.42); /* Keep bass within ±1.5 dB at high resonance. */
        assert(high>0.79 && high<1.26); /* Within ±1 dB in the highpass passband. */
        assert(band>0.79 && band<2.8); /* Leave room for the different bandpass shape. */
    }
    assert(model_response(ED_LADDER,ED_LOWPASS,0,0,5000)>15*model_response(ED_LADDER,ED_LOWPASS,1,0,5000));

    for(uint8_t route=0;route<3;++route) {
        ed_voice_t v;
        ed_ladder_t expected={0};
        uint8_t p[ED_NPARAM];
        init(&v,p);
        p[ED_FILTER_TYPE]=ED_BANDPASS;
        p[ED_FILTER_MODEL]=ED_LADDER;
        p[ED_FILTER_SLOPE]=1;
        p[ED_FILTER_DRIVE]=90;
        p[ED_FILTER_SOURCE]=route;
        ed_configure(&v,p);
        for(unsigned i=0;i<1000;++i) {
            int32_t a=(int32_t)(i*97%4000)-2000,b=(int32_t)(i*211%6000)-3000;
            int32_t selected=route==ED_FILTER_OSC1 ? a : route==ED_FILTER_OSC2 ? b : a+b;
            int32_t wet=ed_ladder_process(&expected,&v.ladder_config,selected,ED_BANDPASS,1);
            assert(ed_filtered_mix(&v,&v.channel[0],a,b,p)==wet+a+b-selected);
        }
        p[ED_FILTER_TYPE]=ED_BYPASS;
        ed_configure(&v,p);
        assert(ed_filtered_mix(&v,&v.channel[0],12345,-2345,p)==10000);
        assert(!v.ladder_active && ed_channel_idle(&v.channel[0]));
    }

    ed_voice_t v;
    uint8_t p[ED_NPARAM];
    init(&v,p);
    p[ED_FILTER_MODEL]=ED_LADDER;
    p[ED_FILTER_TYPE]=ED_LOWPASS;
    ed_configure(&v,p);
    int32_t gentle=v.ladder_config.output_gain;
    p[ED_FILTER_SLOPE]=1;
    ed_configure(&v,p);
    assert(v.ladder_config.output_gain>gentle);
    p[ED_FILTER_TYPE]=ED_BANDPASS;
    ed_configure(&v,p);
    assert(v.ladder_config.output_gain<gentle);
}
int main(void)
{
    ed_voice_t v;uint8_t p[ED_NPARAM];unsigned i,j,type,c,r;
    assert(response(ED_LOWPASS,0,100)>1000*response(ED_LOWPASS,0,9000));
    assert(response(ED_HIGHPASS,0,9000)>1000*response(ED_HIGHPASS,0,100));
    assert(response(ED_BANDPASS,0,ed_filter_hz[70])>10*response(ED_BANDPASS,0,100));
    assert(response(ED_BANDPASS,127,ed_filter_hz[70])>200*response(ED_BANDPASS,0,ed_filter_hz[70]));
    /* Compare the fixed-point TPT with a double-precision reference across the range. */
    for(c=0;c<5;++c)for(r=0;r<3;++r)for(type=1;type<=3;++type) {
        const uint8_t cuts[]={0,20,70,110,127},res[]={0,64,127};
        double ic1=0,ic2=0,err=0,ref=0,g,k,a1,a2,a3;
        uint32_t rng=123;
        init(&v,p);p[ED_CUTOFF]=cuts[c];p[ED_RESONANCE]=res[r];ed_configure(&v,p);
        g=tan(3.141592653589793*30*pow(600,cuts[c]/127.0)/44100);
        k=2-1.92*res[r]/127.0;a1=1/(1+g*(g+k));a2=g*a1;a3=g*a2;
        for(i=0;i<12000;++i) {
            int32_t input;double v3,v1,v2,y,actual;
            rng=1664525u*rng+1013904223u;input=(int32_t)(rng>>19)-4096;
            v3=input-ic2;v1=a1*ic1+a2*v3;v2=ic2+a2*ic1+a3*v3;
            ic1=2*v1-ic1;ic2=2*v2-ic2;
            y=type==ED_LOWPASS ? v2 : type==ED_BANDPASS ? v1 : input-k*v1-v2;
            actual=ed_filter(&v,&v.channel[0],input,(uint8_t)type);
            err+=(actual-y)*(actual-y);ref+=y*y;
            assert(abs(v.channel[0].ic1)<536870912 && abs(v.channel[0].ic2)<536870912);
        }
        assert(sqrt(err/(ref+1))<0.03);
    }
    /* Each unselected oscillator stays dry. */
    for(j=0;j<3;++j) {
        ed_voice_t reference;ed_channel_t expected={0};
        init(&v,p);p[ED_FILTER_TYPE]=ED_LOWPASS;p[ED_CUTOFF]=20;p[ED_FILTER_SOURCE]=(uint8_t)j;
        ed_configure(&v,p);reference=v;
        for(i=0;i<1000;++i) {
            int32_t a=(int32_t)(i*97%4000)-2000,b=(int32_t)(i*211%6000)-3000;
            int32_t selected=j==0?a:j==1?b:a+b,dry=a+b-selected;
            assert(ed_filtered_mix(&v,&v.channel[0],a,b,p)==ed_filter(&reference,&expected,selected,ED_LOWPASS)+dry);
        }
        p[ED_FILTER_TYPE]=ED_BYPASS;assert(ed_filtered_mix(&v,&v.channel[0],12345,-2345,p)==10000);
    }
    /* Overdrive/Fuzz use the plugin transfer functions, without oversampling. */
    for(j=0;j<2;++j)for(r=0;r<128;r+=7)for(i=0;i<1000;++i) {
        int32_t x=(int32_t)i*131-65500;
        double input=x/32767.0,gain=r/127.0,reference,actual;
        if(!j)reference=tanh(input*(1+15*gain))/sqrt(1+15*gain);
        else {reference=input*(4+60*gain);if(reference>1)reference=1;if(reference< -1)reference=-1;reference*=.65;}
        ed_drive_config_t config=ed_drive_config((uint8_t)r);
        actual=ed_drive(x,&config,j ? 32767 : 0)/32767.0;
        assert(fabs(reference-actual)<0.0003);
    }
    /* All OSC2 waves stay mono even with the stored stereo bit set. */
    for(type=0;type<ED_NWAVE;++type)for(j=0;j<2;++j) {
        unsigned different=0;
        init(&v,p);p[ED_STEREO2]=(uint8_t)j;p[ED_LEVEL]=0;p[ED_LEVEL2]=100;p[ED_WAVE2]=(uint8_t)type;
        ed_configure(&v,p);ed_trigger(&v,100);
        for(i=0;i<8000;++i) {ed_sample_t sample=ed_next_stereo(&v,p);different+=sample.left!=sample.right;}
        assert(!different);
    }
    /* Filter/resonance/stereo/drive combinations must remain bounded and decay. */
    for(unsigned model=ED_CLASSIC;model<=ED_LADDER;++model)for(j=0;j<24;++j) {
        init(&v,p);p[ED_WAVE]=(uint8_t)(j%6);p[ED_WAVE2]=(uint8_t)((j+4)%6);
        p[ED_FILTER_TYPE]=(uint8_t)(j%4);p[ED_CUTOFF]=(uint8_t)(j*127/23);
        p[ED_FILTER_MODEL]=(uint8_t)model;p[ED_FILTER_SLOPE]=(uint8_t)((j/4)&1);p[ED_FILTER_DRIVE]=127;
        p[ED_RESONANCE]=127;p[ED_FILTER_SOURCE]=(uint8_t)(j%3);p[ED_STEREO2]=1;
        p[ED_DRIVE_TYPE]=(uint8_t)(j&1);p[ED_DRIVE]=p[ED_MIX]=127;p[ED_RING]=(uint8_t)(j*127/23);
        p[ED_FM]=60;p[ED_DECAY]=p[ED_DECAY2]=64;p[ED_CRUSH_BITS]=(uint8_t)(j%16);p[ED_CRUSH_RATE]=(uint8_t)(j*127/23);p[ED_CRUSH_MIX]=127;
        ed_configure(&v,p);ed_trigger(&v,127);
        for(i=0;i<160000;++i) {
            ed_sample_t s=ed_next_stereo(&v,p);
            assert(s.left>=-32767 && s.left<=32767 && s.right>=-32767 && s.right<=32767);
        }
        assert(!v.active && !ed_next(&v,p));
    }
    check_ladder();
    puts("PASS: LP/BP/HP response + resonance, TPT reference, OSC1/OSC2/ALL routing, plugin OD/Fuzz curves, OSC2 mono, bounded tails");
    puts("PASS: Ladder LP/BP/HP, 12/24 dB, resonance, source routing, bypass, maximum drive and bounded tails");
    puts("PASS: Ladder wet output level vs Classic, bass at high resonance and gain refresh on type/slope changes");
    return 0;
}
