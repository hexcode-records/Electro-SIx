#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define FELUCCA_CPU2 1
static unsigned mode,runs,waits;
static uint32_t ld_acc[32];
static uint32_t fm1_cpu1_stack_used(void) {return 0;}
static int fm1_cpu1_run(void (*job)(uint32_t),uint32_t arg) {++runs;if(!mode)return 0;job(arg);return 1;}
static int fm1_cpu1_wait(void) {++waits;return mode==2 ? -1 : 0;}
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"
static ed_voice_t initial[6],expected[6];static int32_t reference[2*BLOCK];
int main(void) {
 int32_t out[2*BLOCK];web_nor_erase();web_boot();for(unsigned i=0;i<ED_BOOT_HOLD_MS+100;++i)web_render(45);sq.running=0;
 for(unsigned ladder=0;ladder<=1;++ladder)for(unsigned k=0;k<20;++k) {
  for(unsigned t=0;t<6;++t) {
   memcpy(ed_snapshot[t],ed_factory[k].voice[t],ED_NPARAM);
   if(ladder) {
    ed_snapshot[t][ED_FILTER_MODEL]=ED_LADDER;
    ed_snapshot[t][ED_FILTER_TYPE]=(uint8_t)(1+t%3);
    ed_snapshot[t][ED_FILTER_SLOPE]=(uint8_t)((k+t)%2);
    ed_snapshot[t][ED_FILTER_DRIVE]=(uint8_t)(k*6+t);
   }
   memcpy((void *)ed_control[t],ed_snapshot[t],ED_NPARAM);
   memset(&ed_voices[t],0,sizeof(ed_voice_t));ed_configure(&ed_voices[t],ed_snapshot[t]);ed_seed_voice(t);ed_trigger(&ed_voices[t],127);
  }
  memcpy(initial,ed_voices,sizeof initial);
  mode=0;out_gain=4096;out_hush=0;ed_render(reference);memcpy(expected,ed_voices,sizeof expected);assert(!ed_two_cores);
  for(mode=1;mode<=2;++mode) {memcpy(ed_voices,initial,sizeof initial);out_gain=4096;ed_render(out);assert(!memcmp(reference,out,sizeof out));assert(!memcmp(expected,ed_voices,sizeof expected));assert(ed_two_cores==(mode==1));}
 }
 assert(runs && waits);puts("PASS: six-voice 3+3 dispatch, single-core fallback and failed core-job recovery agree in audio and state across all 20 kits with Classic and Ladder");
}
