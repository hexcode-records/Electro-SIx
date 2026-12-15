/* ELECTRO DRUM hardware experiment. SPDX-License-Identifier: GPL-3.0-only */
#ifndef ED_VOICE_H
#define ED_VOICE_H
#include <stdint.h>
#include "ed_tables.h"
enum { ED_WAVE, ED_FREQ, ED_LEVEL, ED_PITCH, ED_ATTACK, ED_DECAY, ED_CURVE, ED_SHAPE,
       ED_WAVE2, ED_FREQ2, ED_LEVEL2, ED_PITCH2, ED_ATTACK2, ED_DECAY2, ED_CURVE2, ED_SHAPE2,
       ED_FM, ED_FMENV, ED_RING, ED_DRIVE, ED_MIX, ED_VOLUME,
       ED_FILTER_TYPE, ED_CUTOFF, ED_RESONANCE, ED_FILTER_SOURCE, ED_STEREO3, ED_DRIVE_TYPE, ED_EQ_FREQ, ED_EQ_GAIN, ED_PAN,
       ED_NOISE_TYPE, ED_RESERVED_NOISE_CUTOFF, ED_RESERVED_NOISE_RESONANCE, ED_LEVEL3,
       ED_ATTACK3, ED_DECAY3, ED_CURVE3, ED_SHAPE3, ED_SYNC, ED_NPARAM };
enum { ED_SINE, ED_TRIANGLE, ED_SAW, ED_PULSE, ED_NOISE, ED_SH, ED_PULSE25, ED_TRIANGLE2, ED_VOWEL, ED_NWAVE };
enum {ED_WHITE_NOISE,ED_PINK_NOISE,ED_BROWN_NOISE};
typedef struct {
    uint32_t phase, position, attack_inc, decay_inc, base_inc, rng;
    int32_t held;
    uint8_t attack, active;
} ed_source_t;
enum { ED_BYPASS, ED_LOWPASS, ED_BANDPASS, ED_HIGHPASS };
enum { ED_OVERDRIVE, ED_FUZZ };
enum { ED_FILTER_OSC1, ED_FILTER_OSC2, ED_FILTER_OSC3, ED_FILTER_ALL };
typedef struct {int32_t left,right;} ed_sample_t;
typedef struct {
    int32_t last_pre,tail,dc_input,dc_output,ic1,ic2,eq1,eq2;
} ed_channel_t;
typedef struct {
    ed_source_t osc[2],noise;
    int32_t pink[3],brown,pink_right[3],brown_right;
    ed_channel_t channel[2];
    uint32_t rng_right;
    int32_t held_right,last,width,drive_weight,a1,a2,a3,k,eq_a1,eq_a2,eq_a3;
    uint16_t quiet_samples;
    uint8_t active,velocity,onset,configured,filter_cut,filter_res,eq_freq,eq_gain;
} ed_voice_t;
static const uint8_t ed_defaults[ED_NPARAM] = {
    ED_SINE,26,114,80,0,58,4,0,
    ED_NOISE,54,24,64,0,24,4,0,
    0,64,0,0,0,96,
    ED_BYPASS,127,13,ED_FILTER_ALL,0,ED_OVERDRIVE,64,40,64,
    ED_WHITE_NOISE,0,0,0,0,36,4,0,0
};
static int32_t ed_mul(int32_t a, int32_t b) { return (int32_t)(((int64_t)a*b)/32767); }
static int32_t ed_envelope(uint32_t position, uint8_t curve, uint8_t linear)
{
    uint32_t i=position >> 24, f=(position >> 8)&65535;
    const uint16_t *t=ed_env+(curve>7 ? 7 : curve)*257;
    if (linear) return (int32_t)((UINT32_MAX-position) >> 17);
    return t[i]+(int32_t)(((int64_t)((int32_t)t[i+1]-t[i])*f)/65536);
}
static int32_t ed_random_word(uint32_t *state)
{
    uint32_t r=*state;
    r^=r<<13;r^=r>>17;r^=r<<5;*state=r;
    return (int32_t)(r>>16)-32768;
}
static void ed_configure(ed_voice_t *v, const uint8_t *p)
{
    uint32_t j;
    for (j=0;j<2;++j) {
        ed_source_t *s=&v->osc[j];
        const uint8_t *q=p+8*j;
        uint32_t a=q[ED_ATTACK]*q[ED_ATTACK]*500u/16129;
        uint32_t d=5+q[ED_DECAY]*q[ED_DECAY]*1995u/16129;
        s->attack_inc=a ? UINT32_MAX/(a*44100/1000) : 0;
        s->decay_inc=UINT32_MAX/(d*44100/1000);
        s->base_inc=ed_freq[q[ED_FREQ]];
        if (!s->rng) s->rng=0x9e3779b9u^(j*0x85ebca6bu);
    }
    if(p[ED_LEVEL3]) {
        uint32_t a=p[ED_ATTACK3]*p[ED_ATTACK3]*500u/16129u;
        uint32_t d=5u+p[ED_DECAY3]*p[ED_DECAY3]*1995u/16129u;
        v->noise.attack_inc=a ? UINT32_MAX/(a*44100u/1000u) : 0;
        v->noise.decay_inc=UINT32_MAX/(d*44100u/1000u);
    }
    if(!v->noise.rng)v->noise.rng=0x1234abcdu;
    if(!v->rng_right)v->rng_right=0x7f4a7c15u;
    if(!v->configured || v->filter_cut!=p[ED_CUTOFF] || v->filter_res!=p[ED_RESONANCE]) {
        int32_t g=(int32_t)ed_filter_g[p[ED_CUTOFF]];
        uint32_t denominator;
        v->k=524288-(int32_t)p[ED_RESONANCE]*503317/127; /* 2 - 1.92 R, Q18 */
        denominator=262144u+(uint32_t)(((uint64_t)(uint32_t)g*(uint32_t)(g+v->k))>>18);
        /* Positive 64/32 division is supported directly by the JieLi backend. */
        v->a1=(int32_t)(((uint64_t)1<<46)/denominator); /* Q28 */
        v->a2=(int32_t)(((int64_t)g*v->a1)/262144);
        v->a3=(int32_t)(((int64_t)g*v->a2)/262144);
        v->filter_cut=p[ED_CUTOFF];v->filter_res=p[ED_RESONANCE];
    }
    if(!v->configured || v->eq_freq!=p[ED_EQ_FREQ] || v->eq_gain!=p[ED_EQ_GAIN]) {
        uint32_t g=ed_eq_g[p[ED_EQ_FREQ]],k=ed_eq_k[p[ED_EQ_GAIN]];
        uint32_t denominator=4194304u+(uint32_t)(((uint64_t)g*(g+k))>>22);
        v->eq_a1=(int32_t)(((uint64_t)1<<52)/denominator);
        v->eq_a2=(int32_t)(((int64_t)g*v->eq_a1)/4194304);
        v->eq_a3=(int32_t)(((int64_t)g*v->eq_a2)/4194304);
        v->eq_freq=p[ED_EQ_FREQ];v->eq_gain=p[ED_EQ_GAIN];
    }
    if(!v->configured) {
        v->width=p[ED_STEREO3] && p[ED_LEVEL3] ? 32767 : 0;
        v->drive_weight=p[ED_DRIVE_TYPE] ? 32767 : 0;
        v->configured=1;
    }
}
static int32_t ed_random(ed_source_t *s)
{
    return ed_random_word(&s->rng);
}
static void ed_trigger(ed_voice_t *v, uint8_t velocity)
{
    uint32_t j;
    if (!velocity) return;
    for(j=0;j<2;++j) {
        v->channel[j].tail=v->channel[j].last_pre;
        v->channel[j].ic1=v->channel[j].ic2=v->channel[j].eq1=v->channel[j].eq2=0;
    }
    v->held_right=ed_random_word(&v->rng_right);
    v->quiet_samples=0;
    for (j=0;j<2;++j) {
        ed_source_t *s=&v->osc[j];
        s->phase=s->position=0;
        s->attack=s->attack_inc!=0; s->active=1;
        s->held=ed_random(s);
    }
    v->noise.phase=v->noise.position=0;v->noise.attack=v->noise.attack_inc!=0;
    v->noise.active=1;
    v->pink[0]=v->pink[1]=v->pink[2]=v->brown=0;
    v->pink_right[0]=v->pink_right[1]=v->pink_right[2]=v->brown_right=0;
    v->active=1; v->onset=0;
    v->velocity=velocity>127 ? 127 : velocity;
}
static int32_t ed_lookup(const int16_t *table, uint32_t phase)
{
    uint32_t i=phase>>22, f=(phase>>6)&65535;
    return table[i]+(int32_t)(((int64_t)(table[i+1]-table[i])*f)/65536);
}
static uint32_t ed_increment(const ed_source_t *s, uint8_t pitch, int32_t envelope)
{
    int32_t index=1536+ed_mul(((int32_t)pitch-64)*24,envelope);
    uint64_t increment;
    if (index<0) index=0;
    if (index>3072) index=3072;
    increment=((uint64_t)s->base_inc*ed_ratio[index])>>16;
    return (uint32_t)(increment>1717986918u ? 1717986918u : increment);
}
static int32_t ed_oscillator(ed_source_t *s, uint8_t wave, uint32_t phase, uint32_t inc, uint32_t bandwidth)
{
    uint32_t level=0, limit=3774873u, blend;
    int32_t x;
    const int16_t *table;
    if (wave==ED_NOISE) x=ed_random(s);
    else if (wave==ED_SH) x=s->held;
    else if (wave==ED_SINE) x=ed_lookup(ed_sine,phase);
    else {
        /* Band-limited mipmaps: crossfade over the octave below each cutoff. */
        while (level<9 && bandwidth>limit) { ++level; limit*=2; }
        table=wave==ED_TRIANGLE ? ed_triangle : wave==ED_SAW ? ed_saw :
            wave==ED_PULSE25 ? ed_pulse25 : wave==ED_TRIANGLE2 ? ed_triangle2 :
            wave==ED_VOWEL ? ed_vowel : ed_pulse;
        x=ed_lookup(table+level*1025,phase);
        if (level<9) {
            uint32_t start=limit/2;
            blend=bandwidth<=start ? 0 : (uint32_t)(((uint64_t)(bandwidth-start)*32767)/start);
            x+=ed_mul(ed_lookup(table+(level+1)*1025,phase)-x,(int32_t)blend);
        }
    }
    s->phase+=inc;
    if (s->phase<inc) s->held=ed_random(s);
    return x;
}
static int32_t ed_source_envelope(const ed_source_t *s, const uint8_t *p)
{
    return !s->active ? 0 : s->attack ? (int32_t)(s->position>>17) :
        ed_envelope(s->position,p[ED_CURVE],p[ED_SHAPE]);
}
static void ed_advance(ed_source_t *s)
{
    uint32_t next,inc;
    if (!s->active) return;
    inc=s->attack ? s->attack_inc : s->decay_inc;
    next=s->position+inc;
    if (next<s->position) {
        if (s->attack) { s->attack=0; s->position=0; }
        else { s->active=0; s->position=UINT32_MAX; }
    } else s->position=next;
}
static int32_t ed_state_limit(int64_t x)
{
    return (int32_t)(x>536870912 ? 536870912 : x< -536870912 ? -536870912 : x);
}
static int32_t ed_filter(ed_voice_t *v,ed_channel_t *c,int32_t input,uint8_t type)
{
    int64_t x=(int64_t)input*256;
    int64_t v3=x-c->ic2;
    int32_t v1,v2;
    if(type==ED_BYPASS) {c->ic1=c->ic2=0;return input;}
    /* TPT state-variable filter, same topology as the plugin. States carry
     * eight fractional bits beyond audio Q15 to reduce low-cutoff limit cycles. */
    v1=ed_state_limit(((int64_t)v->a1*c->ic1+(int64_t)v->a2*v3)/268435456);
    v2=ed_state_limit(c->ic2+((int64_t)v->a2*c->ic1+(int64_t)v->a3*v3)/268435456);
    c->ic1=ed_state_limit(2*(int64_t)v1-c->ic1);
    c->ic2=ed_state_limit(2*(int64_t)v2-c->ic2);
    if(type==ED_LOWPASS)return v2/256;
    if(type==ED_BANDPASS)return v1/256;
    return (int32_t)((x-((int64_t)v->k*v1)/262144-v2)/256);
}
/* Three inexpensive colour poles; approximates pink, rather than the plugin's ten bands. */
static int32_t ed_noise_colour_channel(ed_voice_t *v,uint8_t type,int right)
{
    int32_t *pink=right ? v->pink_right : v->pink;
    int32_t *brown=right ? &v->brown_right : &v->brown;
    int32_t white=ed_random_word(right ? &v->rng_right : &v->noise.rng),out;
    if(type==ED_PINK_NOISE) {
        pink[0]=(int32_t)(((int64_t)pink[0]*32691+(int64_t)white*3245)/32768);
        pink[1]=(int32_t)(((int64_t)pink[1]*31586+(int64_t)white*9703)/32768);
        pink[2]=(int32_t)(((int64_t)pink[2]*18694+(int64_t)white*34459)/32768);
        out=(pink[0]+pink[1]+pink[2]+white/5)/6;
    } else if(type==ED_BROWN_NOISE) {
        *brown=(int32_t)(((int64_t)*brown*32712+(int64_t)white*1915)/32768);out=*brown;
    } else out=white;
    return out>32767 ? 32767 : out< -32767 ? -32767 : out;
}
static int32_t ed_noise_channel(ed_voice_t *v,const uint8_t *p,int right)
{
    int32_t raw,level;
    if(!p[ED_LEVEL3] || !v->noise.active)return 0;
    raw=ed_noise_colour_channel(v,p[ED_NOISE_TYPE],right);
    level=v->noise.attack ? (int32_t)(v->noise.position>>17) :
        ed_envelope(v->noise.position,p[ED_CURVE3],p[ED_SHAPE3]);
    return ed_mul(raw,level)*p[ED_LEVEL3]/127;
}
static int32_t ed_noise_sample(ed_voice_t *v,const uint8_t *p) {return ed_noise_channel(v,p,0);}
/* Advance the slave reset at the master's wrap, retaining fractional sample time. */
static void ed_sync(ed_voice_t *v,uint32_t master_inc,uint32_t slave_inc,uint8_t amount)
{
    if(amount && v->osc[0].phase<master_inc) {
        uint32_t reset=(uint32_t)(((uint64_t)v->osc[0].phase*slave_inc)/master_inc);
        int64_t delta=(int64_t)reset-v->osc[1].phase;
        v->osc[1].phase=(uint32_t)((int64_t)v->osc[1].phase+delta*amount/127);
    }
}
static int32_t ed_filtered_mix(ed_voice_t *v,ed_channel_t *c,int32_t source1,int32_t source2,int32_t source3,const uint8_t *p)
{
    /* Ring belongs to OSC 1; every unselected source remains dry. */
    switch(p[ED_FILTER_SOURCE]) {
    case ED_FILTER_OSC1:return ed_filter(v,c,source1,p[ED_FILTER_TYPE])+source2+source3;
    case ED_FILTER_OSC2:return ed_filter(v,c,source2,p[ED_FILTER_TYPE])+source1+source3;
    case ED_FILTER_OSC3:return ed_filter(v,c,source3,p[ED_FILTER_TYPE])+source1+source2;
    default:return ed_filter(v,c,source1+source2+source3,p[ED_FILTER_TYPE]);
    }
}
static int64_t ed_eq_round(int64_t value)
{
    return (value+(value>=0 ? 536870912 : -536870912))/1073741824;
}
/* PeakEQ.h: Q=1 bell, symmetric boost/cut with compensation above +12 dB. */
static int32_t ed_eq_process(ed_voice_t *v,ed_channel_t *c,int32_t input)
{
    int64_t x=(int64_t)input*256,v3,y;
    int32_t v1,v2;
    if(v->eq_gain==40) {c->eq1=c->eq2=0;return input;}
    v3=x-c->eq2;
    v1=ed_state_limit(ed_eq_round((int64_t)v->eq_a1*c->eq1+(int64_t)v->eq_a2*v3));
    v2=ed_state_limit(c->eq2+ed_eq_round((int64_t)v->eq_a2*c->eq1+(int64_t)v->eq_a3*v3));
    c->eq1=ed_state_limit(2*(int64_t)v1-c->eq1);
    c->eq2=ed_state_limit(2*(int64_t)v2-c->eq2);
    y=x+((int64_t)ed_eq_mix[v->eq_gain]*v1)/4194304;
    return (int32_t)((y*ed_eq_trim[v->eq_gain])/32767/256);
}
static ed_sample_t ed_pan_sample(ed_sample_t input,uint8_t pan)
{
    uint32_t distance=pan>64 ? pan-64 : 64-pan;
    ed_sample_t result;
    if(pan==64)return input;
    if(pan>64) {
        result.left=ed_mul(input.left,ed_pan_remain[distance]);
        result.right=ed_mul(input.right,ed_pan_norm[distance])+ed_mul(input.left,ed_pan_cross[distance]);
    } else {
        result.left=ed_mul(input.left,ed_pan_norm[distance])+ed_mul(input.right,ed_pan_cross[distance]);
        result.right=ed_mul(input.right,ed_pan_remain[distance]);
    }
    return result;
}
static int32_t ed_tanh_lookup(int32_t x)
{
    uint32_t mag=(uint32_t)(x<0 ? -(int64_t)x : x),i,f;
    int32_t y;
    if(mag>=262144)return x<0 ? -32767 : 32767;
    i=mag>>7;f=mag&127u;
    y=ed_tanh[i]+(ed_tanh[i+1]-ed_tanh[i])*(int32_t)f/128;
    return x<0 ? -y : y;
}
static int32_t ed_drive(int32_t x,uint8_t gain,int32_t fuzz_weight)
{
    int32_t over=0,fuzz=0;
    if(fuzz_weight<32767) {
        int32_t boosted=(int32_t)(((int64_t)x*(127+15*(int32_t)gain))/127);
        over=ed_mul(ed_tanh_lookup(boosted),ed_drive_norm[gain]);
    }
    if(fuzz_weight>0) {
        int64_t boosted=((int64_t)x*(508+60*(int32_t)gain))/127;
        if(boosted>32767)boosted=32767;
        if(boosted< -32767)boosted=-32767;
        fuzz=ed_mul((int32_t)boosted,21299); /* .65 hard clip, plugin Fuzz */
    }
    if(fuzz_weight==0)return over;
    if(fuzz_weight==32767)return fuzz;
    return over+ed_mul(fuzz-over,fuzz_weight);
}
static int32_t ed_approach(int32_t value,int32_t target)
{
    int32_t delta=target-value;
    if(delta<128 && delta> -128)return target;
    return value+delta/128;
}
static int ed_channel_idle(const ed_channel_t *c)
{
    return !c->tail && !c->dc_input && !c->dc_output && !c->ic1 && !c->ic2 && !c->eq1 && !c->eq2;
}
static ed_sample_t ed_next_stereo(ed_voice_t *v,const uint8_t *p)
{
    int32_t e1,e2,a,b,body,second,ring,index,third,third_right;
    int32_t output[2]={0,0};
    uint32_t i1,i2,bandwidth,ch;
    int64_t offset;
    v->width=ed_approach(v->width,p[ED_STEREO3] && p[ED_LEVEL3] && v->noise.active ? 32767 : 0);
    v->drive_weight=ed_approach(v->drive_weight,p[ED_DRIVE_TYPE] ? 32767 : 0);
    if(!v->active && ed_channel_idle(&v->channel[0]) && ed_channel_idle(&v->channel[1])) {
        v->last=0;return (ed_sample_t){0,0};
    }
    e1=ed_source_envelope(&v->osc[0],p);e2=ed_source_envelope(&v->osc[1],p+8);
    i1=ed_increment(&v->osc[0],p[ED_PITCH],e1);i2=ed_increment(&v->osc[1],p[ED_PITCH2],e2);
    b=ed_oscillator(&v->osc[1],p[ED_WAVE2],v->osc[1].phase,i2,i2);
    index=p[ED_FM]*387+ed_mul(((int32_t)p[ED_FMENV]-64)*768,e2);
    if(index<0)index=0;if(index>98304)index=98304;
    offset=((int64_t)b*index*20861)/4096;
    {
        uint64_t bw=(uint64_t)i1+(((uint64_t)i2*(uint32_t)index)>>12);
        bandwidth=(uint32_t)(bw>UINT32_MAX ? UINT32_MAX : bw);
    }
    a=ed_oscillator(&v->osc[0],p[ED_WAVE],v->osc[0].phase+(uint32_t)offset,i1,bandwidth);
    ed_sync(v,i1,i2,p[ED_SYNC]);
    third=ed_noise_sample(v,p)*v->velocity/127;
    third_right=third;
    if(v->width)third_right=third+ed_mul(ed_noise_channel(v,p,1)*v->velocity/127-third,v->width);
    body=ed_mul(a,e1)*p[ED_LEVEL]/127;
    for(ch=0;ch<(v->width ? 2u : 1u);++ch) {
        ed_channel_t *c=&v->channel[ch];
        int32_t source=b,x,src1,src2,noise=ch ? third_right : third;
        second=ed_mul(source,e2)*p[ED_LEVEL2]/127;
        ring=ed_mul(ed_mul(ed_mul(a,source),e1),e2)*p[ED_LEVEL]/127;
        src1=(body*(127-p[ED_RING])+ring*p[ED_RING])/127;
        src2=second*(127-p[ED_RING])/127;
        src1=src1*v->velocity/127;src2=src2*v->velocity/127;
        x=ed_filtered_mix(v,c,src1,src2,noise,p);
        if(p[ED_MIX])x+=(ed_drive(x,p[ED_DRIVE],v->drive_weight)-x)*p[ED_MIX]/127;
        if(v->onset<12)x=x*v->onset/12;
        x+=c->tail;c->tail=(int32_t)(((int64_t)c->tail*32275)/32768);
        if(x>32767)x=32767;if(x< -32767)x=-32767;
        c->last_pre=x;
        {
            int32_t dc=x-c->dc_input+(int32_t)(((int64_t)c->dc_output*32712)/32768);
            c->dc_input=x;c->dc_output=dc;x=dc;
        }
        if(x>32767)x=32767;if(x< -32767)x=-32767;
        x=ed_eq_process(v,c,x);
        if(x>32767)x=32767;if(x< -32767)x=-32767;
        output[ch]=x*p[ED_VOLUME]/127;
    }
    if(!v->width) {v->channel[1]=v->channel[0];output[1]=output[0];}
    if(v->onset<12)++v->onset;
    ed_advance(&v->osc[0]);ed_advance(&v->osc[1]);
    if(p[ED_LEVEL3])ed_advance(&v->noise);else v->noise.active=0;
    v->active=v->osc[0].active || v->osc[1].active || v->noise.active;
    if(!v->active) {
        int quiet=1;
        for(ch=0;ch<2;++ch) {
            const ed_channel_t *c=&v->channel[ch];
            if(output[ch]<=-2 || output[ch]>=2 || c->tail || c->dc_output<=-2 || c->dc_output>=2 || c->last_pre<=-4 || c->last_pre>=4)quiet=0;
        }
        if(quiet) {
            if(++v->quiet_samples>=512) {
                for(ch=0;ch<2;++ch)v->channel[ch]=(ed_channel_t){0};
                output[0]=output[1]=0;
            }
        } else v->quiet_samples=0;
    }
    v->last=(output[0]+output[1])/2;
    return ed_pan_sample((ed_sample_t){output[0],output[1]},p[ED_PAN]);
}
/* Mono convenience renderer for existing offline voice tests. */
static int32_t ed_next(ed_voice_t *v,const uint8_t *p)
{
    ed_sample_t s=ed_next_stereo(v,p);return (s.left+s.right)/2;
}
#endif
