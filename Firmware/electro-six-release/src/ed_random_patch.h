/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ED_RANDOM_PATCH_H
#define ED_RANDOM_PATCH_H
#include "ed_random_seeds.h"

enum { ED_RANDOM_VARIANTS=8*ED_RANDOM_SEED_COUNT, ED_RANDOM_SNARE_TRACK=2 };

static uint32_t ed_random_below(uint32_t *state,uint32_t count)
{
    return (uint32_t)(ed_random_word(state)+32768)*count>>16;
}

static uint8_t ed_random_range(uint32_t *state,uint32_t lo,uint32_t hi)
{
    return (uint8_t)(lo+ed_random_below(state,hi-lo+1));
}

static void ed_random_offset(uint32_t *state,uint8_t *p,uint32_t parameter,int32_t radius)
{
    int32_t value=(int32_t)p[parameter]+(int32_t)ed_random_below(state,(uint32_t)(2*radius+1))-radius;
    int32_t maximum=ed_param_max(parameter);
    p[parameter]=(uint8_t)(value<0 ? 0 : value>maximum ? maximum : value);
}

static void ed_random_fx(uint8_t *p,uint32_t *state,uint32_t track,int wide)
{
    static const uint8_t eq_band[][2]={{17,45},{55,104},{39,85},{35,88},{88,120},{67,116}};
    p[ED_DRIVE_TYPE]=ed_random_below(state,wide ? 2 : 5)==0 ? ED_FUZZ : ED_OVERDRIVE;
    p[ED_DRIVE]=ed_random_range(state,wide ? 24 : 10,wide ? 100 : 61);
    p[ED_MIX]=ed_random_range(state,wide ? 19 : 6,wide ? 62 : 34);

    p[ED_CRUSH_BITS]=ed_random_range(state,wide ? 7 : 11,wide ? 13 : 15);
    p[ED_CRUSH_RATE]=ed_random_range(state,wide ? 88 : 105,wide ? 121 : 127);
    p[ED_CRUSH_MIX]=ed_random_below(state,wide ? 5 : 3)==0 ? 0 :
                    ed_random_range(state,wide ? 12 : 5,wide ? 44 : 26);

    p[ED_EQ_FREQ]=ed_random_range(state,eq_band[track][0],eq_band[track][1]);
    p[ED_EQ_GAIN]=ed_random_range(state,wide ? 35 : 38,wide ? 45 : 42);
}

static void ed_snare_reference(uint8_t *p)
{
    memcpy(p,ed_defaults,ED_NPARAM);
    /* Panel settings: ~80 Hz, +30 st, 0.40 and ~170 Hz, +60 st, 0.50. */
    p[ED_WAVE]=ED_WT_TOM;
    p[ED_FREQ]=38;
    p[ED_PITCH]=84;
    p[ED_LEVEL]=51;
    p[ED_WAVE2]=ED_NOISE;
    p[ED_FREQ2]=59;
    p[ED_PITCH2]=104;
    p[ED_LEVEL2]=64;

    /* Knob positions around 11 o'clock for decay and 10 o'clock for curve. */
    p[ED_DECAY]=p[ED_DECAY2]=49;
    p[ED_CURVE]=p[ED_CURVE2]=2;
    p[ED_WT_POSITION]=36;
    p[ED_FILTER_TYPE]=ED_HIGHPASS;
    p[ED_FILTER_SOURCE]=ED_FILTER_OSC2;
    p[ED_CUTOFF]=64; /* 754 Hz */
    p[ED_RESONANCE]=17;
    p[ED_DRIVE]=p[ED_MIX]=102;
    p[ED_VOLUME]=83;
}

static void ed_random_snare(uint8_t *p,uint32_t *state,int wide)
{
    ed_snare_reference(p);
    ed_random_offset(state,p,ED_FREQ,wide ? 8 : 4);
    ed_random_offset(state,p,ED_PITCH,wide ? 4 : 2);
    ed_random_offset(state,p,ED_WT_POSITION,wide ? 17 : 8);
    ed_random_offset(state,p,ED_LEVEL,wide ? 6 : 3);
    ed_random_offset(state,p,ED_LEVEL2,wide ? 6 : 3);
    ed_random_offset(state,p,ED_DECAY,wide ? 7 : 3);
    ed_random_offset(state,p,ED_DECAY2,wide ? 7 : 3);
    ed_random_offset(state,p,ED_CURVE,wide ? 1 : 0);
    ed_random_offset(state,p,ED_CURVE2,wide ? 1 : 0);
    ed_random_offset(state,p,ED_CUTOFF,wide ? 6 : 3);
    ed_random_offset(state,p,ED_RESONANCE,wide ? 6 : 3);
    ed_random_offset(state,p,ED_DRIVE,wide ? 12 : 6);
    ed_random_offset(state,p,ED_MIX,wide ? 10 : 6);
}

/* Calibration and the device use the same integer recipe for each variation. */
static void ed_random_patch(uint8_t *p,uint32_t track,int wide,uint32_t variant)
{
    uint32_t state=(0x9e3779b9u*(variant+1)^0x85ebca6bu*(track+1)^(wide ? 0x7f4a7c15u : 0))|1u;
    if(track==ED_RANDOM_SNARE_TRACK) {
        ed_random_snare(p,&state,wide);
        return;
    }
    const uint8_t *seed=ed_random_seeds[variant%ED_RANDOM_SEED_COUNT].voice[track];
    memcpy(p,seed,ED_NPARAM);
    for(uint32_t osc=0;osc<2;++osc) {
        uint32_t offset=8*osc,env=4*osc;
        if(p[ED_WAVE+offset]!=ED_NOISE)ed_random_offset(&state,p,ED_FREQ+offset,wide ? 5 : 2);
        ed_random_offset(&state,p,ED_DECAY+offset,wide ? 7 : 3);
        if(p[ED_WAVE+offset]<ED_WAVETABLE)continue;
        ed_random_offset(&state,p,ED_WT_POSITION+osc,wide ? 14 : 5);
        ed_random_offset(&state,p,ED_WT_DECAY+env,wide ? 7 : 3);
        uint32_t parameter=ED_WT_DEPTH+env;
        int32_t depth=seed[parameter];
        if(depth!=64) {
            ed_random_offset(&state,p,parameter,wide ? 11 : 4);
            if(depth>64 && p[parameter]<76)p[parameter]=76;
            if(depth<64 && p[parameter]>52)p[parameter]=52;
        }
    }
    ed_random_fx(p,&state,track,wide);
}

#endif
