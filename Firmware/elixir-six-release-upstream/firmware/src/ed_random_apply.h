/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ED_RANDOM_APPLY_H
#define ED_RANDOM_APPLY_H
#include "ed_random_patch.h"
#include "ed_random_levels.h"

/* Preserve the destination's mixer and routing during a roll. */
static void ed_random_apply(uint8_t *p,uint32_t track,int wide,uint32_t variant)
{
    uint8_t volume=p[ED_VOLUME],pan=p[ED_PAN],tune=p[ED_TUNE],channel=p[ED_MIDI_CHANNEL];
    ed_random_patch(p,track,wide,variant);
    p[ED_LEVEL]=ed_random_levels[wide][track][variant][0];
    p[ED_LEVEL2]=ed_random_levels[wide][track][variant][1];
    p[ED_VOLUME]=volume;p[ED_PAN]=pan;p[ED_TUNE]=tune;p[ED_MIDI_CHANNEL]=channel;
}
#endif
