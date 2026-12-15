#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "ed_kit.h"
#include "ed_factory.h"
int main(void) {
 for(unsigned k=0;k<ED_FACTORY_COUNT;++k) {
  ed_voice_t voice={0};uint8_t p[ED_NPARAM];memcpy(p,ed_factory[k].voice[2],sizeof p);p[ED_LEVEL]=0;
  ed_configure(&voice,p);ed_trigger(&voice,127);double total=0,late=0;unsigned last=0;
  for(unsigned i=0;i<44100;++i) {
   ed_sample_t s=ed_next_stereo(&voice,p);double e=(double)s.left*s.left+(double)s.right*s.right;total+=e;if(i>=4410)late+=e;
   if(abs(s.left)>80 || abs(s.right)>80)last=i;
  }
  assert(total>100000 && late/total>.07 && last>6615);
  printf("%u %.6f %.3f\n",k,late/total,last*1000.0/44100);
 }
 return 0;
}
