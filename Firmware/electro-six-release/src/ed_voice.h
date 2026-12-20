/* Original Drive/Fuzz and Bitcrush restored on the 0.14.3 single-channel DSP. SPDX-License-Identifier: GPL-3.0-only */
#ifndef ED_VOICE_H
#define ED_VOICE_H
#include <stdint.h>
#include "ed_tables.h"
#include "ed_wavetable_data.h"
#ifdef POOL
static const int16_t (*ed_wavetable_audio)[ED_WT_FRAMES][ED_WT_LENGTH+1]=ed_wavetable;
static uint16_t ed_env_audio[sizeof ed_env/sizeof ed_env[0]] POOL;
static uint32_t ed_ratio_audio[sizeof ed_ratio/sizeof ed_ratio[0]] POOL;
static int16_t ed_tanh_audio[sizeof ed_tanh/sizeof ed_tanh[0]] POOL;
#else
#define ed_wavetable_audio ed_wavetable
#define ed_env_audio ed_env
#define ed_ratio_audio ed_ratio
#define ed_tanh_audio ed_tanh
#endif
enum { ED_WAVE, ED_FREQ, ED_LEVEL, ED_PITCH, ED_ATTACK, ED_DECAY, ED_CURVE, ED_SHAPE,
       ED_WAVE2, ED_FREQ2, ED_LEVEL2, ED_PITCH2, ED_ATTACK2, ED_DECAY2, ED_CURVE2, ED_SHAPE2,
       ED_FM, ED_FMENV, ED_RING, ED_DRIVE, ED_MIX, ED_VOLUME,
       ED_FILTER_TYPE, ED_CUTOFF, ED_RESONANCE, ED_FILTER_SOURCE, ED_STEREO2, ED_DRIVE_TYPE, ED_EQ_FREQ, ED_EQ_GAIN, ED_PAN,
       ED_CRUSH_BITS, ED_CRUSH_RATE, ED_CRUSH_MIX,
       ED_RESERVED34, ED_RESERVED35, ED_RESERVED36, ED_RESERVED37, ED_RESERVED38, ED_SYNC,
       ED_WT_POSITION, ED_WT_POSITION2,
       ED_WT_ATTACK, ED_WT_DECAY, ED_WT_CURVE, ED_WT_DEPTH,
       ED_WT_ATTACK2, ED_WT_DECAY2, ED_WT_CURVE2, ED_WT_DEPTH2, ED_NPARAM };
#define ED_TUNE ED_RESERVED35 /* 0..24 encodes -12..+12 semitones. */
#define ED_MIDI_CHANNEL ED_RESERVED34 /* UI/kit-only, zero-based channel; ignored by DSP. */
#define ED_FILTER_MODEL ED_RESERVED36
#define ED_FILTER_SLOPE ED_RESERVED37
#define ED_FILTER_DRIVE ED_RESERVED38
enum { ED_SINE, ED_TRIANGLE, ED_SAW, ED_PULSE, ED_NOISE, ED_SH, ED_PULSE25, ED_TRIANGLE2, ED_VOWEL,
       ED_WAVETABLE, ED_WT_SNAP, ED_WT_METAL, ED_WT_LASER, ED_WT_RIM, ED_WT_TOM, ED_NWAVE };
_Static_assert(ED_NWAVE-ED_WAVETABLE==ED_WT_BANKS,"bank count matches the wave selector");
_Static_assert(ED_WT_LENGTH==128,"wavetable phase uses seven index bits");
enum { ED_WT_END=(ED_WT_FRAMES-1)*4096 };
typedef struct {
    uint32_t position,attack_inc,decay_inc;
    int32_t depth;
    uint8_t attack,active,curve,attack_value,decay_value;
} ed_wt_env_t;
typedef struct {
    uint32_t phase, position, attack_inc, decay_inc, base_inc, rng, periodic_bandwidth;
    int32_t held;
    uint8_t attack, active, periodic_level;
    uint16_t table_position,periodic_blend;
    ed_wt_env_t wt_env;
} ed_source_t;
enum { ED_BYPASS, ED_LOWPASS, ED_BANDPASS, ED_HIGHPASS };
enum { ED_CLASSIC, ED_LADDER };
enum { ED_OVERDRIVE, ED_FUZZ };
enum { ED_FILTER_OSC1, ED_FILTER_OSC2, ED_FILTER_ALL };
#ifdef RAMHOT
#define ED_DSP_HOT RAMHOT
#else
#define ED_DSP_HOT
#endif
#include "ed_ladder.h"
typedef struct {int32_t left,right;} ed_sample_t;
typedef struct {
    uint16_t over_factor,fuzz_factor,fuzz_limit,normal;
    uint32_t over_limit;
} ed_drive_config_t;
typedef struct {
    int32_t last_pre,tail,dc_input,dc_output,ic1,ic2,eq1,eq2,crush_held;
    ed_ladder_t ladder;
} ed_channel_t;
typedef struct {
    ed_source_t osc[2];
    uint8_t env_attack[2],env_decay[2],env_timing_valid,crush_on;
    uint32_t crush_phase;uint16_t crush_rate;
    ed_channel_t channel[1];
    int32_t last,drive_weight,a1,a2,a3,k,eq_a1,eq_a2,eq_a3,eq_mix;
    uint16_t quiet_samples,eq_trim;
    uint8_t active,velocity,onset,configured,filter_cut,filter_res,eq_freq,eq_gain;
    uint8_t ladder_active,ladder_drive,ladder_mode,ladder_slope,ladder_eco;
    uint8_t drive_gain;
    ed_drive_config_t drive_config;
    ed_ladder_config_t ladder_config;
} ed_voice_t;
static const uint8_t ed_defaults[ED_NPARAM] = {
    ED_SINE,26,114,80,0,58,4,0,
    ED_NOISE,54,24,64,0,24,4,0,
    0,64,0,0,0,96,
    ED_BYPASS,127,13,ED_FILTER_ALL,0,ED_OVERDRIVE,64,40,64,
    15,127,0,9,12,0,0,0,0,0,0,
    0,34,3,64, 0,34,3,64
};
/* The target uses division instructions for signed constants. These shifts
 * retain division's rounding toward zero on architectures with arithmetic right shift. */
static inline __attribute__((always_inline)) int32_t ed_shr32(int32_t x,unsigned shift)
{
    return (x+((x>>31)&(int32_t)((1u<<shift)-1u)))>>shift;
}
static inline __attribute__((always_inline)) int64_t ed_shr64(int64_t x,unsigned shift)
{
    return (x+((x>>63)&((INT64_C(1)<<shift)-1)))>>shift;
}
/* Signed invariant division via multiply-high, shift and correction toward
 * zero. The JieLi compiler otherwise emits a division for these constants.
 * The signed reciprocals are ceil(2^38/127)-2^32 and
 * ceil(2^46/32767)-2^32, respectively. */
static inline __attribute__((always_inline)) int32_t ed_div127(int32_t x)
{
    const int32_t reciprocal=(int32_t)(((INT64_C(1)<<38)+126)/127-(INT64_C(1)<<32));
    int32_t q=x+(int32_t)(((int64_t)x*reciprocal)>>32);
    return (q>>6)+(int32_t)((uint32_t)q>>31);
}
/* All Q15 call sites: |a| <= 65535, |b| <= 32767; product fits signed 32 bits. */
static inline __attribute__((always_inline)) int32_t ed_mul(int32_t a,int32_t b)
{
    const int32_t reciprocal=(int32_t)(((INT64_C(1)<<46)+32766)/32767-(INT64_C(1)<<32));
    int32_t x=a*b;
    int32_t q=x+(int32_t)(((int64_t)x*reciprocal)>>32);
    return (q>>14)+(int32_t)((uint32_t)q>>31);
}
static inline __attribute__((always_inline)) int32_t ed_envelope(uint32_t position,uint8_t curve,uint8_t linear)
{
    uint32_t i=position >> 24, f=(position >> 8)&65535;
    const uint16_t *t=ed_env_audio+(curve>7 ? 7 : curve)*257;
    if (linear) return (int32_t)((UINT32_MAX-position) >> 17);
    /* Curve tables are nonincreasing, so the interpolation magnitude is unsigned. */
    return t[i]-(int32_t)(((uint32_t)(t[i]-t[i+1])*f)>>16);
}
static inline __attribute__((always_inline)) int32_t ed_random_word(uint32_t *state)
{
    uint32_t r=*state;
    r^=r<<13;r^=r>>17;r^=r<<5;*state=r;
    return (int32_t)(r>>16)-32768;
}
static uint16_t ed_wavetable_position(uint8_t position)
{
    return (uint16_t)((position*ED_WT_END+63u)/127u);
}
static uint32_t ed_attack_ms(uint32_t value) {return value*value*500u/16129u;}
static uint32_t ed_decay_ms(uint32_t value) {return 5u+value*value*1995u/16129u;}
static uint32_t ed_env_increment(uint32_t ms) {return ms ? UINT32_MAX/(ms*44100u/1000u) : 0;}
static int32_t ed_wavetable_depth(uint8_t depth) {return ((int32_t)depth-64)*(ED_WT_END/64);}
static inline __attribute__((always_inline)) uint16_t ed_wavetable_modulate(uint16_t base,int32_t depth,int32_t level)
{
    int32_t position=base+ed_mul(depth,level);
    return (uint16_t)(position<0 ? 0 : position>ED_WT_END ? ED_WT_END : position);
}
static inline __attribute__((always_inline)) uint16_t ed_wavetable_morph(const ed_source_t *s)
{
    const ed_wt_env_t *env=&s->wt_env;
    if(!env->active || !env->depth)return s->table_position;
    int32_t level=env->attack ? (int32_t)(env->position>>17) : ed_envelope(env->position,env->curve,0);
    return ed_wavetable_modulate(s->table_position,env->depth,level);
}
static inline __attribute__((always_inline)) void ed_env_step(uint32_t *position,uint8_t *attack,
                                                              uint8_t *active,uint32_t increment)
{
    uint32_t next=*position+increment;
    if(next<*position) {
        if(*attack) {*attack=0;*position=0;}
        else {*active=0;*position=UINT32_MAX;}
    } else *position=next;
}
static inline __attribute__((always_inline)) void ed_wavetable_env_step(ed_wt_env_t *env)
{
    if(env->active)ed_env_step(&env->position,&env->attack,&env->active,
                               env->attack ? env->attack_inc : env->decay_inc);
}
/* Per-voice cache: no shared mutable state between the two render cores. */
static void ed_configure_envelope(ed_voice_t *v,ed_source_t *source,uint32_t index,uint8_t attack,uint8_t decay)
{
    uint32_t mask=1u<<index;
    int valid=(v->env_timing_valid&mask)!=0;
    if(!valid || v->env_attack[index]!=attack) {
        source->attack_inc=ed_env_increment(ed_attack_ms(attack));
        v->env_attack[index]=attack;
    }
    if(!valid || v->env_decay[index]!=decay) {
        source->decay_inc=ed_env_increment(ed_decay_ms(decay));
        v->env_decay[index]=decay;
    }
    v->env_timing_valid|=(uint8_t)mask;
}
static ed_drive_config_t ed_drive_config(uint8_t gain)
{
    uint32_t over=127u+15u*gain,fuzz=508u+60u*gain;
    /* Largest input magnitude below the saturation threshold for each effect. */
    return (ed_drive_config_t){(uint16_t)over,(uint16_t)fuzz,
        (uint16_t)((32767u*127u-1u)/fuzz),ed_drive_norm[gain],(262144u*127u-1u)/over};
}
static void ed_configure(ed_voice_t *v, const uint8_t *p)
{
    uint32_t j,tune=p[ED_TUNE]>24 ? 24u : p[ED_TUNE];
    for (j=0;j<2;++j) {
        ed_source_t *s=&v->osc[j];
        const uint8_t *q=p+8*j;
        const uint8_t *wt=p+4*j;
        ed_wt_env_t *env=&s->wt_env;
        ed_configure_envelope(v,s,j,q[ED_ATTACK],q[ED_DECAY]);
        s->table_position=ed_wavetable_position(p[ED_WT_POSITION+j]);
        env->depth=q[ED_WAVE]>=ED_WAVETABLE ? ed_wavetable_depth(wt[ED_WT_DEPTH]) : 0;
        env->curve=wt[ED_WT_CURVE];
        if(!v->configured || env->attack_value!=wt[ED_WT_ATTACK]) {
            env->attack_value=wt[ED_WT_ATTACK];
            env->attack_inc=ed_env_increment(ed_attack_ms(env->attack_value));
            if(!env->attack_inc && env->attack) {env->attack=0;env->position=0;}
        }
        if(!v->configured || env->decay_value!=wt[ED_WT_DECAY]) {
            env->decay_value=wt[ED_WT_DECAY];
            env->decay_inc=ed_env_increment(ed_decay_ms(env->decay_value));
        }
        s->base_inc=ed_freq[q[ED_FREQ]];
        if(tune!=12)s->base_inc=(uint32_t)(((uint64_t)s->base_inc*ed_ratio[1536+((int32_t)tune-12)*16])>>16);
        if (!s->rng) s->rng=0x9e3779b9u^(j*0x85ebca6bu);
    }
    v->crush_rate=ed_crush_hz[p[ED_CRUSH_RATE]];
    int ladder=p[ED_FILTER_MODEL]==ED_LADDER && p[ED_FILTER_TYPE]!=ED_BYPASS;
    if(ladder!=v->ladder_active) {
        v->channel[0].ladder=(ed_ladder_t){.previous_input=0};
        v->channel[0].ic1=v->channel[0].ic2=0;
    }
    if(ladder && (!v->ladder_active || v->ladder_drive!=p[ED_FILTER_DRIVE] ||
                  v->filter_cut!=p[ED_CUTOFF] || v->filter_res!=p[ED_RESONANCE] ||
                  v->ladder_mode!=p[ED_FILTER_TYPE] || v->ladder_slope!=p[ED_FILTER_SLOPE])) {
        v->ladder_drive=p[ED_FILTER_DRIVE];
        v->ladder_mode=p[ED_FILTER_TYPE];
        v->ladder_slope=p[ED_FILTER_SLOPE];
        v->ladder_config=ed_ladder_config(p[ED_CUTOFF],p[ED_RESONANCE],v->ladder_drive,
                                          v->ladder_mode,v->ladder_slope,v->ladder_eco);
    }
    v->ladder_active=(uint8_t)ladder;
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
        v->eq_mix=ed_eq_mix[p[ED_EQ_GAIN]];
        v->eq_trim=ed_eq_trim[p[ED_EQ_GAIN]];
        v->eq_freq=p[ED_EQ_FREQ];v->eq_gain=p[ED_EQ_GAIN];
    }
    if(!v->configured)v->drive_weight=p[ED_DRIVE_TYPE] ? 32767 : 0;
    if(!v->configured || v->drive_gain!=p[ED_DRIVE]) {
        v->drive_gain=p[ED_DRIVE];
        v->drive_config=ed_drive_config(v->drive_gain);
    }
    v->configured=1;
}
static inline void ed_ladder_quality(ed_voice_t *v,uint8_t eco)
{
    if(v->ladder_eco==eco)return;
    v->ladder_eco=eco;
    if(v->ladder_active)
        v->ladder_config=ed_ladder_config(v->filter_cut,v->filter_res,v->ladder_drive,
                                          v->ladder_mode,v->ladder_slope,eco);
}
static inline __attribute__((always_inline)) int32_t ed_random(ed_source_t *s)
{
    return ed_random_word(&s->rng);
}
static void ed_trigger(ed_voice_t *v, uint8_t velocity)
{
    uint32_t j;
    if (!velocity) return;
    v->channel[0].tail=v->channel[0].last_pre;
    v->channel[0].ic1=v->channel[0].ic2=v->channel[0].eq1=v->channel[0].eq2=0;
    if(v->ladder_active)v->channel[0].ladder=(ed_ladder_t){.previous_input=0};
    v->quiet_samples=0;
    for (j=0;j<2;++j) {
        ed_source_t *s=&v->osc[j];
        s->phase=s->position=0;
        s->attack=s->attack_inc!=0; s->active=1;
        s->wt_env.position=0;
        s->wt_env.attack=s->wt_env.attack_inc!=0;
        s->wt_env.active=s->wt_env.depth!=0;
        s->held=ed_random(s);
    }
    v->crush_phase=0;v->crush_on=0;v->channel[0].crush_held=0;
    v->active=1; v->onset=0;
    v->velocity=velocity>127 ? 127 : velocity;
}
static inline __attribute__((always_inline)) int32_t ed_lookup_sample(const int16_t *sample,uint32_t fraction)
{
    int32_t delta=(int32_t)sample[1]-sample[0];
    /* |delta| and fraction <= 65535: the product fits uint32_t, including opposite int16 extremes.
     * Restore sign AFTER shifting to retain signed division's truncation toward zero. */
    uint32_t magnitude=(uint32_t)(delta<0 ? -delta : delta);
    int32_t interpolated=(int32_t)((magnitude*fraction)>>16);
    return sample[0]+(delta<0 ? -interpolated : interpolated);
}
static inline __attribute__((always_inline)) int32_t ed_lookup(const int16_t *table,uint32_t phase)
{
    return ed_lookup_sample(table+(phase>>22),(phase>>6)&65535u);
}
static inline __attribute__((always_inline)) const int16_t *ed_periodic_wave(uint8_t wave)
{
    return wave==ED_SINE ? ed_sine : wave==ED_TRIANGLE ? ed_triangle : wave==ED_SAW ? ed_saw :
           wave==ED_PULSE25 ? ed_pulse25 : wave==ED_TRIANGLE2 ? ed_triangle2 :
           wave==ED_VOWEL ? ed_vowel : ed_pulse;
}
static inline __attribute__((always_inline)) int32_t ed_wavetable_interpolate(const int16_t frames[][ED_WT_LENGTH+1],
                                                                              uint32_t frame,int32_t blend,
                                                                              uint32_t i,uint32_t fraction)
{
    int32_t value=ed_lookup_sample(frames[frame]+i,fraction);
    if(blend) {
        int32_t next=ed_lookup_sample(frames[frame+1]+i,fraction);
        value+=ed_shr32((next-value)*blend,12);
    }
    return value;
}
static inline int32_t ed_wavetable_level(const int16_t frames[][ED_WT_LENGTH+1],uint16_t position,uint32_t phase)
{
    return ed_wavetable_interpolate(frames,position>>12,position&4095u,phase>>25,(phase>>9)&65535u);
}
static inline __attribute__((always_inline)) int32_t ed_wavetable_sample(uint32_t bank,uint16_t position,
                                                                       uint32_t phase,uint32_t bandwidth)
{
    uint32_t first=ed_wavetable_layout[bank].first,count=ED_WT_LEVELS-first;
    const int16_t (*levels)[ED_WT_FRAMES][ED_WT_LENGTH+1]=ed_wavetable_audio+ed_wavetable_layout[bank].offset;
    const uint32_t half_cutoff=1u<<24;
    /* Each successive level halves the harmonics. Fade it in over the octave
       before the highest harmonic of the current level reaches Nyquist. */
    bandwidth>>=first;
    uint32_t octaves=bandwidth>>25;
    uint32_t level=octaves ? 32u-(uint32_t)__builtin_clz(octaves) : 0;
    if(level>=count)level=count-1;
    bandwidth>>=level;
    uint32_t frame=position>>12,i=phase>>25,fraction=(phase>>9)&65535u;
    int32_t blend=position&4095u;
    int32_t value=ed_wavetable_interpolate(levels[level],frame,blend,i,fraction);
    if(level+1<count && bandwidth>half_cutoff) {
        int32_t next=ed_wavetable_interpolate(levels[level+1],frame,blend,i,fraction);
        value+=ed_mul(next-value,(int32_t)((bandwidth-half_cutoff)>>9));
    }
    return value;
}
static uint32_t ED_DSP_HOT ed_increment(const ed_source_t *s, uint8_t pitch, int32_t envelope)
{
    int32_t index;
    if(pitch==64 || !envelope)return s->base_inc>1717986918u ? 1717986918u : s->base_inc;
    index=1536+ed_mul(((int32_t)pitch-64)*24,envelope);
    uint64_t increment;
    if (index<0) index=0;
    if (index>3072) index=3072;
    increment=((uint64_t)s->base_inc*ed_ratio_audio[index])>>16;
    return (uint32_t)(increment>1717986918u ? 1717986918u : increment);
}
static int32_t ED_DSP_HOT ed_oscillator(ed_source_t *s, uint8_t wave, uint32_t phase, uint32_t inc, uint32_t bandwidth)
{
    int32_t x;
    if (wave==ED_NOISE) x=ed_random(s);
    else if (wave==ED_SH) x=s->held;
    else if (wave==ED_SINE) x=ed_lookup(ed_sine,phase);
    else if (wave>=ED_WAVETABLE) {
        x=ed_wavetable_sample(wave-ED_WAVETABLE,ed_wavetable_morph(s),phase,bandwidth);
        ed_wavetable_env_step(&s->wt_env);
    }
    else {
        /* Band-limited mipmaps: crossfade over the octave below each cutoff. */
        if(s->periodic_bandwidth!=bandwidth) {
            uint32_t level=0,limit=3774873u,blend=0;
            while(level<9 && bandwidth>limit) {++level;limit*=2;}
            if(level<9 && bandwidth>limit/2) {
                uint64_t numerator=(uint64_t)(bandwidth-limit/2)*32767;
                /* Exact floor(n/(C*2^k)) = floor((n>>k)/C). */
                blend=level ? (uint32_t)((numerator>>(level-1))/3774873u) : (uint32_t)(numerator/1887436u);
            }
            s->periodic_bandwidth=bandwidth;
            s->periodic_level=(uint8_t)level;
            s->periodic_blend=(uint16_t)blend;
        }
        const int16_t *table=ed_periodic_wave(wave)+s->periodic_level*1025;
        x=ed_lookup(table,phase);
        if(s->periodic_blend)
            x+=ed_mul(ed_lookup(table+1025,phase)-x,s->periodic_blend);
    }
    s->phase+=inc;
    if (s->phase<inc) s->held=ed_random(s);
    return x;
}
/* Preserve every phase/RNG/held update when this oscillator's VALUE cannot reach the output.
 * In particular a zero-level OSC2 still needs its waveform for FM or ring. */
static int32_t ED_DSP_HOT ed_oscillator_silent(ed_source_t *s,uint8_t wave,uint32_t inc)
{
    if(wave==ED_NOISE)(void)ed_random(s);
    else if(wave>=ED_WAVETABLE)ed_wavetable_env_step(&s->wt_env);
    s->phase+=inc;
    if(s->phase<inc)s->held=ed_random(s);
    return 0;
}
static int32_t ED_DSP_HOT ed_source_envelope(const ed_source_t *s, const uint8_t *p)
{
    return !s->active ? 0 : s->attack ? (int32_t)(s->position>>17) :
        ed_envelope(s->position,p[ED_CURVE],p[ED_SHAPE]);
}
static void ED_DSP_HOT ed_advance(ed_source_t *s)
{
    if(s->active)ed_env_step(&s->position,&s->attack,&s->active,s->attack ? s->attack_inc : s->decay_inc);
}
static inline __attribute__((always_inline)) int32_t ed_state_limit(int32_t x)
{
    return x>536870912 ? 536870912 : x< -536870912 ? -536870912 : x;
}
static int32_t ED_DSP_HOT ed_filter(ed_voice_t *v,ed_channel_t *c,int32_t input,uint8_t type)
{
    int32_t x=input*256,v3=x-c->ic2;
    int32_t v1,v2;
    if(type==ED_BYPASS) {c->ic1=c->ic2=0;return input;}
    /* TPT state-variable filter, same topology as the plugin. States carry
     * eight fractional bits beyond audio Q15 to reduce low-cutoff limit cycles. */
    /* Each coefficient is at most 1.0, so scaled products plus state fit int32. */
    v1=ed_state_limit((int32_t)ed_shr64((int64_t)v->a1*c->ic1+(int64_t)v->a2*v3,28));
    v2=ed_state_limit(c->ic2+(int32_t)ed_shr64((int64_t)v->a2*c->ic1+(int64_t)v->a3*v3,28));
    c->ic1=ed_state_limit(2*v1-c->ic1);
    c->ic2=ed_state_limit(2*v2-c->ic2);
    if(type==ED_LOWPASS)return ed_shr32(v2,8);
    if(type==ED_BANDPASS)return ed_shr32(v1,8);
    return ed_shr32(x-(int32_t)ed_shr64((int64_t)v->k*v1,18)-v2,8);
}
/* Advance the slave reset at the master's wrap, retaining fractional sample time. */
static inline __attribute__((always_inline)) void ed_sync(ed_voice_t *v,uint32_t master_inc,uint32_t slave_inc,uint8_t amount)
{
    if(amount && v->osc[0].phase<master_inc) {
        uint32_t reset=(uint32_t)(((uint64_t)v->osc[0].phase*slave_inc)/master_inc);
        int64_t delta=(int64_t)reset-v->osc[1].phase;
        v->osc[1].phase=(uint32_t)((int64_t)v->osc[1].phase+delta*amount/127);
    }
}
static inline __attribute__((always_inline)) int32_t ed_filtered_mix(ed_voice_t *v,ed_channel_t *c,int32_t source1,
                                                                    int32_t source2,const uint8_t *p)
{
    /* Ring belongs to OSC 1; unselected source remains dry. */
    int32_t input=source1+source2,dry=0;
    if(p[ED_FILTER_TYPE]==ED_BYPASS) {c->ic1=c->ic2=0;return input;}
    if(p[ED_FILTER_SOURCE]==ED_FILTER_OSC1) {input=source1;dry=source2;}
    if(p[ED_FILTER_SOURCE]==ED_FILTER_OSC2) {input=source2;dry=source1;}
    if(v->ladder_active) {
        if(v->ladder_eco)
            return ed_ladder_process_eco(&c->ladder,&v->ladder_config,input,p[ED_FILTER_TYPE],p[ED_FILTER_SLOPE])+dry;
        return ed_ladder_process(&c->ladder,&v->ladder_config,input,p[ED_FILTER_TYPE],p[ED_FILTER_SLOPE])+dry;
    }
    return ed_filter(v,c,input,p[ED_FILTER_TYPE])+dry;
}
/* Integer quantizer, 1..16 bits; bypass mix preserves the original dry signal. */
static inline __attribute__((always_inline)) int32_t ed_quantize(int32_t x,uint8_t depth)
{
    if(x>32767)x=32767;if(x< -32767)x=-32767;
    if(depth==15)return x;
    if(!depth)return !x ? 0 : x<0 ? -32767 : 32767;
    uint32_t shift=15u-depth,step=1u<<shift;
    int negative=x<0;
    uint32_t mag=(uint32_t)(negative ? -x : x);
    mag=((mag+step/2u)>>shift)<<shift;
    if(!negative && mag>32768u-step)mag=32768u-step;
    return negative ? -(int32_t)mag : (int32_t)mag;
}
static inline __attribute__((always_inline)) int ed_crush_tick(ed_voice_t *v)
{
    if(!v->crush_on) {v->crush_on=1;v->crush_phase=0;return 1;}
    if(v->crush_rate==44100u)return 1; /* Adding the period would leave the phase unchanged. */
    v->crush_phase+=v->crush_rate;
    if(v->crush_phase>=44100u) {v->crush_phase-=44100u;return 1;}
    return 0;
}
static int32_t ED_DSP_HOT ed_crush(ed_voice_t *v,ed_channel_t *c,int32_t x,uint8_t depth,uint8_t mix)
{
    if(!mix) {v->crush_on=0;return x;}
    if(ed_crush_tick(v))c->crush_held=ed_quantize(x,depth);
    if(mix==127)return c->crush_held;
    return x+ed_div127((c->crush_held-x)*mix);
}
static inline __attribute__((always_inline)) int32_t ed_eq_round(int64_t value)
{
    return (int32_t)((value+536870912+(value>>63))>>30);
}
/* PeakEQ.h: Q=1 bell, symmetric boost/cut with compensation above +12 dB. */
static int32_t ED_DSP_HOT ed_eq_process(ed_voice_t *v,ed_channel_t *c,int32_t input)
{
    int64_t y;
    int32_t x=input*256,v3,v1,v2;
    if(v->eq_gain==40) {c->eq1=c->eq2=0;return input;}
    v3=x-c->eq2;
    v1=ed_state_limit(ed_eq_round((int64_t)v->eq_a1*c->eq1+(int64_t)v->eq_a2*v3));
    v2=ed_state_limit(c->eq2+ed_eq_round((int64_t)v->eq_a2*c->eq1+(int64_t)v->eq_a3*v3));
    c->eq1=ed_state_limit(2*v1-c->eq1);
    c->eq2=ed_state_limit(2*v2-c->eq2);
    y=x+ed_shr64((int64_t)v->eq_mix*v1,22);
    /* Through +12 dB the trim is exactly unity. */
    if(v->eq_gain<=52)return (int32_t)ed_shr64(y,8);
    return (int32_t)((y*v->eq_trim)/(32767*256));
}
static inline __attribute__((always_inline)) ed_sample_t ed_pan_sample(ed_sample_t input,uint8_t pan)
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
static inline __attribute__((always_inline)) uint32_t ed_tanh_lookup(uint32_t mag)
{
    uint32_t i=mag>>7,f=mag&127u;
    return (uint32_t)ed_tanh_audio[i]+(((uint32_t)(ed_tanh_audio[i+1]-ed_tanh_audio[i])*f)>>7);
}
static int32_t ED_DSP_HOT ed_drive(int32_t x,const ed_drive_config_t *config,int32_t fuzz_weight)
{
    uint32_t magnitude=x<0 ? 0u-(uint32_t)x : (uint32_t)x;
    int32_t over=0,fuzz=0;
    if(fuzz_weight<32767)
        over=magnitude>config->over_limit ? config->normal :
            ed_mul((int32_t)ed_tanh_lookup((uint32_t)ed_div127((int32_t)(magnitude*config->over_factor))),config->normal);
    if(fuzz_weight>0)
        fuzz=magnitude>config->fuzz_limit ? 21299 :
            ed_mul(ed_div127((int32_t)(magnitude*config->fuzz_factor)),21299);
    /* Both transfer curves and the crossfade have odd symmetry. */
    if(x<0) {over=-over;fuzz=-fuzz;}
    if(fuzz_weight==0)return over;
    if(fuzz_weight==32767)return fuzz;
    return over+ed_mul(fuzz-over,fuzz_weight);
}
static inline __attribute__((always_inline)) int32_t ed_approach(int32_t value,int32_t target)
{
    int32_t delta=target-value;
    if(delta<128 && delta> -128)return target;
    return value+ed_shr32(delta,7);
}
static inline __attribute__((always_inline)) int ed_channel_idle(const ed_channel_t *c)
{
    return !c->tail && !c->dc_input && !c->dc_output && !c->ic1 && !c->ic2 && !c->eq1 && !c->eq2 &&
        !c->ladder.previous_input && !(c->ladder.output[0]|c->ladder.output[1]|c->ladder.output[2]|c->ladder.output[3]);
}
static inline __attribute__((always_inline)) ed_sample_t ed_next_stereo(ed_voice_t *v,const uint8_t *p)
{
    int32_t e1,e2,src1=0,src2=0,output;
    uint32_t i1,i2;
    v->drive_weight=ed_approach(v->drive_weight,p[ED_DRIVE_TYPE] ? 32767 : 0);
    if(!v->active && ed_channel_idle(&v->channel[0])) {
        v->last=0;return (ed_sample_t){0,0};
    }
    e1=ed_source_envelope(&v->osc[0],p);e2=ed_source_envelope(&v->osc[1],p+8);
    i1=ed_increment(&v->osc[0],p[ED_PITCH],e1);i2=ed_increment(&v->osc[1],p[ED_PITCH2],e2);
    if(e1 || e2) {
        int32_t a=0,b=0,index=p[ED_FM]*387;
        int osc1_audible=e1 && p[ED_LEVEL],osc2_audible=e2 && p[ED_LEVEL2];
        uint8_t ring=p[ED_RING];
        if(p[ED_FMENV]!=64 && e2)index+=ed_mul(((int32_t)p[ED_FMENV]-64)*768,e2);
        if(index<0)index=0;if(index>98304)index=98304;
        if((index && osc1_audible) || osc2_audible || (ring && osc1_audible && e2))
            b=ed_oscillator(&v->osc[1],p[ED_WAVE2],v->osc[1].phase,i2,i2);
        else ed_oscillator_silent(&v->osc[1],p[ED_WAVE2],i2);
        if(osc1_audible) {
            uint32_t phase=v->osc[0].phase,bandwidth=i1;
            if(index) {
                phase+=(uint32_t)ed_shr64((int64_t)b*(index*20861),12);
                uint64_t bw=(uint64_t)i1+(((uint64_t)i2*(uint32_t)index)>>12);
                bandwidth=(uint32_t)(bw>UINT32_MAX ? UINT32_MAX : bw);
            }
            a=ed_oscillator(&v->osc[0],p[ED_WAVE],phase,i1,bandwidth);
            src1=ed_div127(ed_mul(a,e1)*p[ED_LEVEL]);
        } else ed_oscillator_silent(&v->osc[0],p[ED_WAVE],i1);
        if(osc2_audible)src2=ed_div127(ed_mul(b,e2)*p[ED_LEVEL2]);
        if(ring) {
            int32_t wet=ed_div127(ed_mul(ed_mul(ed_mul(a,b),e1),e2)*p[ED_LEVEL]);
            src1=ed_div127(src1*(127-ring)+wet*ring);
            src2=ed_div127(src2*(127-ring));
        }
        if(v->velocity!=127) {
            src1=ed_div127(src1*v->velocity);
            src2=ed_div127(src2*v->velocity);
        }
    } else {
        ed_oscillator_silent(&v->osc[1],p[ED_WAVE2],i2);
        ed_oscillator_silent(&v->osc[0],p[ED_WAVE],i1);
    }
    ed_sync(v,i1,i2,p[ED_SYNC]);
    {
        ed_channel_t *c=&v->channel[0];int32_t x;
        x=ed_filtered_mix(v,c,src1,src2,p);
        if(p[ED_MIX])x+=ed_div127((ed_drive(x,&v->drive_config,v->drive_weight)-x)*p[ED_MIX]);
        if(p[ED_CRUSH_MIX]) {
            /* Do not amplify sub-LSB filter limit cycles after the source envelopes end. */
            if(!v->active && x>-4 && x<4)x=0;
            x=ed_crush(v,c,x,p[ED_CRUSH_BITS],p[ED_CRUSH_MIX]);
        } else v->crush_on=0;
        if(v->onset<12)x=x*v->onset/12;
        /* The retrigger tail starts from the clipped previous sample. */
        x+=c->tail;c->tail=ed_shr32(c->tail*32275,15);
        if(x>32767)x=32767;if(x< -32767)x=-32767;
        c->last_pre=x;
        {
            /* The DC blocker subtracts a bounded average of 16-bit inputs. */
            int32_t dc=x-c->dc_input+ed_shr32(c->dc_output*32712,15);
            c->dc_input=x;c->dc_output=dc;x=dc;
        }
        if(x>32767)x=32767;if(x< -32767)x=-32767;
        if(v->eq_gain!=40) {
            x=ed_eq_process(v,c,x);
            if(x>32767)x=32767;if(x< -32767)x=-32767;
        } else c->eq1=c->eq2=0;
        output=ed_div127(x*p[ED_VOLUME]);
    }
    if(v->onset<12)++v->onset;
    ed_advance(&v->osc[0]);ed_advance(&v->osc[1]);
    v->active=v->osc[0].active || v->osc[1].active;
    if(!v->active) {
        const ed_channel_t *c=&v->channel[0];
        int quiet=!(output<=-2 || output>=2 || c->tail || c->dc_output<=-2 || c->dc_output>=2 || c->last_pre<=-4 || c->last_pre>=4);
        if(quiet) {
            if(++v->quiet_samples>=512) {
                v->channel[0]=(ed_channel_t){0};
                output=0;
            }
        } else v->quiet_samples=0;
    }
    v->last=output;
    return ed_pan_sample((ed_sample_t){output,output},p[ED_PAN]);
}
/* Mono convenience renderer for existing offline voice tests. */
static int32_t ed_next(ed_voice_t *v,const uint8_t *p)
{
    ed_sample_t s=ed_next_stereo(v,p);return (s.left+s.right)/2;
}
#endif
