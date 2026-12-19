#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ed_kit.h"
#include "reference_0150/ed_factory.h"
void ref140_reset(const uint8_t*);void ref140_configure(const uint8_t*);void ref140_trigger(uint8_t);void ref140_next(const uint8_t*,int32_t*);
_Static_assert(sizeof(((ed_voice_t *)0)->channel)==sizeof(ed_channel_t),"one DSP channel per voice");
static unsigned long samples;
static void compare(const uint8_t *initial,unsigned scenario) {
 ed_voice_t voice={0},dry={0};uint8_t p[ED_NPARAM],reference[ED_NPARAM];
 memcpy(p,initial,sizeof p);memcpy(reference,p,sizeof p);reference[ED_STEREO2]=0;
 ed_configure(&voice,p);ed_configure(&dry,reference);ref140_reset(reference);
 ed_trigger(&voice,127);ed_trigger(&dry,127);ref140_trigger(127);
 for(unsigned i=0;i<132300;++i) {
  if(i%1024==0) {
   p[ED_DRIVE]=(uint8_t)((scenario+i/1024)%128);p[ED_DRIVE_TYPE]=(uint8_t)((i/1024)&1);
   p[ED_MIX]=(uint8_t)((scenario*13+i/1024)%128);p[ED_CRUSH_BITS]=(uint8_t)((i/1024)%16);
   p[ED_CRUSH_RATE]=(uint8_t)((scenario+i/1024*7)%128);p[ED_CRUSH_MIX]=(uint8_t)((i/1024*11)%128);
  }
  if(i%1024==0)p[ED_STEREO2]^=1;
  if(i==8192) {p[ED_LEVEL2]=0;p[ED_FM]=90;p[ED_RING]=50;}
  if(i==16384) {p[ED_LEVEL2]=100;p[ED_EQ_GAIN]=60;p[ED_EQ_FREQ]=(uint8_t)(scenario%129);}
  if(i==24576)p[ED_PAN]=(uint8_t)(scenario%129);
  if(i==32768) {p[ED_FILTER_TYPE]=(uint8_t)(scenario%4);p[ED_FILTER_SOURCE]=(uint8_t)(scenario%3);}
  if(i==49152) {p[ED_TUNE]=(uint8_t)(scenario%25);p[ED_EQ_GAIN]=40;}
  if(i%64==0) {memcpy(reference,p,sizeof reference);reference[ED_STEREO2]=0;ed_configure(&voice,p);ed_configure(&dry,reference);ref140_configure(reference);}
  if(i==137 || i==12288 || i==73728) {ed_trigger(&voice,83);ed_trigger(&dry,83);ref140_trigger(83);}
  ed_sample_t now=ed_next_stereo(&voice,p),off=ed_next_stereo(&dry,reference);int32_t old[2];ref140_next(reference,old);
  if(now.left!=old[0] || now.right!=old[1] || now.left!=off.left || now.right!=off.right) {fprintf(stderr,"No-FX difference %u/%u\n",scenario,i);assert(0);}
  assert(!memcmp(&voice,&dry,sizeof voice));++samples;
 }
}
int main(void) {
 for(unsigned k=0;k<20;++k)for(unsigned t=0;t<6;++t)compare(ed_factory[k].voice[t],k*6+t);
 for(unsigned k=0;k<25;++k) {
  uint8_t p[ED_NPARAM];memcpy(p,ed_defaults,sizeof p);p[ED_TUNE]=(uint8_t)k;
  p[ED_WAVE]=(uint8_t)(k%ED_WAVETABLE);p[ED_WAVE2]=(uint8_t)((k+4)%ED_WAVETABLE);p[ED_FREQ]=p[ED_FREQ2]=127;
  p[ED_FILTER_TYPE]=(uint8_t)(k%4);p[ED_RESONANCE]=127;p[ED_EQ_GAIN]=(uint8_t)(k&1 ? 80 : 0);p[ED_STEREO2]=1;
  p[ED_DRIVE]=p[ED_MIX]=p[ED_CRUSH_MIX]=127;p[ED_CRUSH_BITS]=(uint8_t)(k%16);compare(p,120+k);
 }
 printf("PASS: %lu stereo samples identical to shipped 0.14.0 with original Drive/Fuzz/Crusher active and OSC2 mono; all 120 sounds +25 tune/stress cases, live Drive/Fuzz/Crusher and ignored-stereo changes, retriggers, mono/Pan/FM/ring/filter/EQ/tails; complete voice state independent of ignored stereo bit\n",samples);
}
