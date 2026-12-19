#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "ed_kit.h"
#include "ed_factory.h"
#undef ED_FACTORY_COUNT
#define ed_factory ed_factory_0150
#include "reference_0150/ed_factory.h"
#undef ed_factory
#undef ED_FACTORY_COUNT
static void write_sample(ed_sample_t s) {
 assert(s.left>=-32767 && s.left<=32767 && s.right>=-32767 && s.right<=32767);
 uint8_t b[4]={(uint8_t)s.left,(uint8_t)((uint32_t)s.left>>8),(uint8_t)s.right,(uint8_t)((uint32_t)s.right>>8)};fwrite(b,1,4,stdout);
}
int main(void) {
 const unsigned kits[]={0,2,7,10,13,18},voices[]={0,2,5};
 for(unsigned k=0;k<6;++k)for(unsigned t=0;t<3;++t) {
  for(unsigned version=0;version<2;++version) {
   const uint8_t *p=version ? ed_factory[kits[k]].voice[voices[t]] : ed_factory_0150[kits[k]].voice[voices[t]];
   ed_voice_t v={0};ed_configure(&v,p);ed_trigger(&v,110);
   for(unsigned i=0;i<44100;++i)write_sample(ed_next_stereo(&v,p));
  }
  for(unsigned i=0;i<8820;++i)write_sample((ed_sample_t){0,0});
 }
 return 0;
}
