/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ED_KIT_H
#define ED_KIT_H
#include "ed_voice.h"
#define ED_NVOICE 6u
#define ED_GROUP_VOICES 3u
#define ED_VOICE_MASK ((1u<<ED_NVOICE)-1u)
#define ED_HIDDEN_MASK (((1u<<NTRACK)-1u)&~ED_VOICE_MASK)
#define ED_USER_KITS 16u
#define ED_KIT_NAME 24u
typedef struct {char name[ED_KIT_NAME];uint8_t voice[ED_NVOICE][ED_NPARAM];uint8_t master;} ed_kit_t;
static uint8_t ed_param_max(uint32_t p)
{
    if(p==ED_WAVE || p==ED_WAVE2)return ED_NWAVE-1;
    if(p==ED_SHAPE || p==ED_SHAPE2 || p==ED_STEREO2 || p==ED_DRIVE_TYPE)return 1;
    if(p==ED_CURVE || p==ED_CURVE2 || p==ED_WT_CURVE || p==ED_WT_CURVE2)return 7;
    if(p==ED_CRUSH_BITS)return 15;
    if(p==ED_TUNE)return 24;
    if(p==ED_MIDI_CHANNEL)return 15;
    if(p==ED_FILTER_MODEL || p==ED_FILTER_SLOPE)return 1;
    if(p==ED_FILTER_TYPE)return 3;
    if(p==ED_FILTER_SOURCE)return ED_FILTER_ALL;
    if(p==ED_EQ_FREQ || p==ED_PAN || p==ED_WT_DEPTH || p==ED_WT_DEPTH2)return 128;
    if(p==ED_EQ_GAIN)return 80;
    return 127;
}
static int ed_kit_valid(const ed_kit_t *kit)
{
    uint32_t t,p,i;
    if(kit->name[ED_KIT_NAME-1] || kit->master>127)return 0;
    for(i=0;i<ED_KIT_NAME && kit->name[i];++i)if(kit->name[i]<32 || kit->name[i]>126)return 0;
    for(t=0;t<ED_NVOICE;++t)for(p=0;p<ED_NPARAM;++p)
        if(kit->voice[t][p]>ed_param_max(p))return 0;
    return 1;
}
#endif
