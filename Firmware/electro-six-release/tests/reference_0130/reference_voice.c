/* Frozen 0.13.0 DSP reference for sample/state regression. GPL-3.0-only. */
#include <string.h>
#include "ed_voice.h"
static ed_voice_t reference;
void ref130_reset(const uint8_t *p) {memset(&reference,0,sizeof reference);ed_configure(&reference,p);}
void ref130_configure(const uint8_t *p) {ed_configure(&reference,p);}
void ref130_trigger(uint8_t velocity) {ed_trigger(&reference,velocity);}
void ref130_next(const uint8_t *p,int32_t *out) {ed_sample_t s=ed_next_stereo(&reference,p);out[0]=s.left;out[1]=s.right;}
void ref130_state(void *out) {memcpy(out,&reference,sizeof reference);}
void ref130_set_state(const void *in) {memcpy(&reference,in,sizeof reference);}
