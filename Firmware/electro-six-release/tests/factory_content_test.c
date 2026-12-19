#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"
_Static_assert(FACTORY_NKITS==0, "Electro Six packages only its own factory bank");
static void advance(unsigned ms) {while(ms--)web_render(45);}
static uint32_t pattern_hash(void) {
 uint32_t h=2166136261u;
 for(unsigned n=0;n<ED_FACTORY_PATTERN_COUNT;++n)for(unsigned t=0;t<ED_NVOICE;++t) {
  h=(h^pat[n].len[t])*16777619u;
  for(unsigned k=0;k<64;++k) {h=(h^main_on(&pat[n],t,k))*16777619u;h=(h^pat[n].step[t][k].volume)*16777619u;}
 }
 return h;
}
int main(void) {
 int32_t out[2*BLOCK];uint32_t before[6];
 web_nor_erase();web_boot();advance(ED_BOOT_HOLD_MS+100);unsigned writes=web_flash_writes;
 assert(ed_pattern_count==ED_FACTORY_PATTERN_COUNT && ed_length==32 && ed_bpm==120 && !sq.running);
 assert(!memcmp(ed_current_kit_name,ed_factory[0].name,ED_KIT_NAME));
 for(unsigned t=0;t<6;++t)assert(!memcmp((const void *)ed_control[t],ed_factory[0].voice[t],ED_NPARAM));
 for(unsigned n=0;n<ED_FACTORY_PATTERN_COUNT;++n) {
  const ed_factory_groove_t *g=&ed_factory_grooves[n];assert(g->length==32 || g->length==64);
  for(unsigned t=0;t<NTRACK;++t)assert(pat[n].len[t]==g->length);
  unsigned hits[6]={0};
  for(unsigned t=0;t<6;++t)for(unsigned k=0;k<64;++k) {
   assert(main_on(&pat[n],t,k)==(g->velocity[t][k]!=0));
   if(g->velocity[t][k]) {assert((pat[n].step[t][k].volume&127)==g->velocity[t][k]);++hits[t];}
  }
  for(unsigned t=0;t<6;++t)assert(hits[t]>0);
  assert(pat[n].shuffle==g->swing);
  for(unsigned k=0;k<64;++k)assert(!main_on(&pat[n],6,k));
  for(unsigned other=0;other<n;++other)assert(memcmp(g->velocity,ed_factory_grooves[other].velocity,sizeof g->velocity));
 }
 uint32_t hash=pattern_hash();
 for(unsigned kit=0;kit<ED_FACTORY_COUNT;++kit) {
  assert(!ed_kit_load(kit));advance(30);assert(!ed_load_pending && pattern_hash()==hash);
  for(unsigned t=0;t<6;++t)assert(!memcmp((const void *)ed_control[t],ed_factory[kit].voice[t],ED_NPARAM));
 }
 assert(!ed_kit_load(0));advance(30);memcpy(before,ed_trigger_count,sizeof before);seq_start(1);
 for(unsigned b=0;b<3000;++b)ed_render(out);
 for(unsigned t=0;t<6;++t)assert(ed_trigger_count[t]>before[t]);
 /* A 64-step groove queues and switches at the existing downbeat without stopping audio. */
 ed_post(ED_PATTERN,0,2);ed_render(out);assert(sq.running && !out_hush);
 for(unsigned b=0;b<7000 && sq.active!=2;++b)ed_render(out);
 assert(sq.active==2 && ed_length==64 && sq.running && !out_hush);seq_stop_now();
 assert(pattern_hash()==hash && web_flash_writes==writes);
 puts("PASS: boot kit, distinct six-track factory grooves, all factory kits load without altering patterns, every role plays, seamless 64-step switch");
}
