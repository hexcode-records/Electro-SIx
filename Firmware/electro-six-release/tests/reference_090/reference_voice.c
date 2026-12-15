/* Archived 0.9.0 voice is compiled separately as the unchanged PCM reference. GPL-3.0-only. */
#include <string.h>
#include "ed_voice.h"
static ed_voice_t reference;
void reference_reset(const uint8_t *p) {memset(&reference,0,sizeof reference);ed_configure(&reference,p);}
void reference_configure(const uint8_t *p) {ed_configure(&reference,p);}
void reference_trigger(uint8_t velocity) {ed_trigger(&reference,velocity);}
void reference_next(const uint8_t *p,int32_t *out)
{
    ed_sample_t sample=ed_next_stereo(&reference,p);out[0]=sample.left;out[1]=sample.right;
}
void reference_rates(uint32_t *rates)
{
    rates[0]=reference.osc[0].attack_inc;rates[1]=reference.osc[0].decay_inc;
    rates[2]=reference.osc[1].attack_inc;rates[3]=reference.osc[1].decay_inc;
    rates[4]=reference.noise.attack_inc;rates[5]=reference.noise.decay_inc;
}
