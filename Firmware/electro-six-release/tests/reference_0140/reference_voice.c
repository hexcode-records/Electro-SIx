/* Shipped 0.14.0 DSP reference. GPL-3.0-only. */
#include <string.h>
#include "ed_voice.h"
static ed_voice_t reference;
void ref140_reset(const uint8_t *p) {memset(&reference,0,sizeof reference);ed_configure(&reference,p);}
void ref140_configure(const uint8_t *p) {ed_configure(&reference,p);}
void ref140_trigger(uint8_t velocity) {ed_trigger(&reference,velocity);}
void ref140_next(const uint8_t *p,int32_t out[2]) {ed_sample_t s=ed_next_stereo(&reference,p);out[0]=s.left;out[1]=s.right;}
