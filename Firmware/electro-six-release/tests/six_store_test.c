#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#define ED_FLASH_FAULT_TEST
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"
static uint8_t saved_flash[0x100000],new_flash[0x100000];
static ed_v7_patterns_t v7patterns;
static ed_patterns_t loaded;
static void advance(unsigned ms) {while(ms--)web_render(45);}
static void scan(void) {ed_store_scanned=0;ed_store_scan();}
static void button(unsigned b) {web_buttons(1u<<b);advance(30);web_buttons(0);advance(30);}
static void fixture(unsigned copy,unsigned seq) {
 ed_owner_t owner={0};ed_bank_head_t head={0};ed_v7_bank_t bank={0};unsigned k,t,n,j;uint32_t base=ED_SIX_BASE+ed_copy_offset(copy);
 bank.used=65535;
 for(k=0;k<16;++k) {snprintf(bank.kit[k].name,24,"Six kit %u",k+1);bank.kit[k].master=100;
  for(t=0;t<6;++t) {memcpy(bank.kit[k].voice[t],ed_factory[k%ED_FACTORY_COUNT].voice[t],ED_V9_NPARAM);bank.kit[k].voice[t][ED_VOLUME]=(uint8_t)(seq+k+t);}}
 owner.magic=ED_OWNER_MAGIC;owner.version=1;owner.base=ED_SIX_BASE;owner.copy=copy;owner.board=0x464D3100u;owner.crc=st_crc32(&owner,sizeof owner-4);
 head.magic=ED_BANK_MAGIC;head.version=7;head.nparam=ED_V9_NPARAM;head.len=ED_PAYLOAD_BYTES;head.seq=seq;head.voices=6;
 memcpy(nor+base,&owner,sizeof owner);memcpy(nor+base+256,&bank,sizeof bank);
 for(k=0;k<16;++k) {memset(&v7patterns,0,sizeof v7patterns);v7patterns.count=16;
  for(n=0;n<16;++n) {v7patterns.pattern[n].length=64;v7patterns.pattern[n].swing=(uint8_t)n;
   for(t=0;t<6;++t)for(j=0;j<64;++j)v7patterns.pattern[n].velocity[t][j]=(uint8_t)((k+n+t+j)%128);}
  memcpy(nor+base+256+sizeof bank+k*sizeof v7patterns,&v7patterns,sizeof v7patterns);}
 head.crc=st_crc32(nor+base+256,head.len);head.hcrc=st_crc32(&head,sizeof head-4);memcpy(nor+base+32,&head,sizeof head);
}
static void check_legacy(void) {
 assert(ed_user_bank.used==65535);
 for(unsigned k=0;k<16;++k) {
  assert(ed_user_bank.kit[k].voice[5][ED_VOLUME]==8+k+5);
  assert(!ed_read_patterns(k,&loaded) && loaded.count==16);
  for(unsigned n=0;n<16;++n)for(unsigned t=0;t<6;++t)for(unsigned j=0;j<64;++j)assert(loaded.pattern[n].velocity[t][j]==(k+n+t+j)%128);
 }
}
static void pattern32(unsigned k) {
 ed_pattern_count=32;
 for(unsigned n=0;n<32;++n) {pat[n].shuffle=(uint8_t)(n+1);for(unsigned t=0;t<NTRACK;++t)pat[n].len[t]=64;
  for(unsigned t=0;t<6;++t)for(unsigned j=0;j<64;++j) {uint8_t v=(uint8_t)((k+n+t+j+1)%128);main_set(&pat[n],t,j,v!=0);pat[n].step[t][j].volume=STEP_ACTIVE_MASK|v;}}
}

static void four_fixture(unsigned copy,unsigned seq,unsigned version) {
 ed_owner_t o={0};ed_bank_head_t h={0};ed_old_bank_t bank={0};ed_old_patterns_t p={0};unsigned k,t,n,j;
 uint32_t base=PROJ_BASE+ed_old_copy_offset(copy);bank.used=65535;
 for(k=0;k<16;++k) {snprintf(bank.kit[k].name,24,"Four kit %u",k+1);bank.kit[k].master=100;
  for(t=0;t<4;++t)memcpy(bank.kit[k].voice[t],ed_factory[k%ED_FACTORY_COUNT].voice[t],ED_V9_NPARAM);}
 o.magic=0x4F4B4445u;o.version=1;o.base=PROJ_BASE;o.copy=copy;o.board=0x464D3100u;o.crc=st_crc32(&o,sizeof o-4);
 h.magic=0x424B4445u;h.version=version;h.nparam=ED_V9_NPARAM;h.len=ED_OLD_PAYLOAD;h.seq=seq;h.voices=4;
 memcpy(nor+base,&o,sizeof o);memcpy(nor+base+256,&bank,sizeof bank);
 for(k=0;k<16;++k) {p.count=16;for(n=0;n<16;++n) {p.pattern[n].length=64;p.pattern[n].swing=(uint8_t)n;
  for(t=0;t<4;++t)for(j=0;j<64;++j)p.pattern[n].velocity[t][j]=(uint8_t)((k+n+t+j)%128);}
  memcpy(nor+base+256+sizeof bank+k*sizeof p,&p,sizeof p);}
 h.crc=st_crc32(nor+base+256,h.len);h.hcrc=st_crc32(&h,sizeof h-4);memcpy(nor+base+32,&h,sizeof h);
}
static void check_four(void) {
 assert(ed_user_bank.used==65535);
 for(unsigned k=0;k<16;++k) {assert(!ed_read_patterns(k,&loaded) && loaded.count==16);
  for(unsigned n=0;n<16;++n)for(unsigned t=0;t<6;++t)for(unsigned j=0;j<64;++j)assert(loaded.pattern[n].velocity[t][j]==(t<4 ? (k+n+t+j)%128 : 0));}
}

static void shared_flash_save(void)
{
    uint32_t foreign=ed_unit_address(1)+4096;
    web_nor_erase();
    memset(nor+foreign,0x53,4096);
    memcpy(saved_flash,nor,sizeof nor);
    scan();pattern32(0);ed_menu_close();ed_save_slot=0;
    ed_control[4][ED_VOLUME]=77;
    button(B_SAVE);assert(ed_menu_mode==ED_MENU_SAVE);
    button(B_OCTUP);assert(!strcmp(ed_menu_notice,"SAVED"));
    scan();
    assert(ed_user_exists(0) && ed_user_bank.kit[0].voice[4][ED_VOLUME]==77);
    assert(ed_record_unit[0]>=2 && ed_journal_complete && !ed_journal_owned);

    ed_control[4][ED_VOLUME]=78;
    button(B_OCTUP);assert(ed_menu_mode==ED_MENU_OVERWRITE);
    web_flash_budget=5;
    button(B_OCTUP);assert(!strcmp(ed_menu_notice,"SAVE FAILED"));
    web_flash_budget=-1;
    assert(ed_user_bank.kit[0].voice[4][ED_VOLUME]==77);
    button(B_OCTUP);button(B_OCTUP);assert(!strcmp(ed_menu_notice,"SAVED"));
    scan();assert(ed_user_bank.kit[0].voice[4][ED_VOLUME]==78 && !ed_journal_owned);
    for(unsigned k=1;k<16;++k) {assert(!ed_kit_save(k));scan();}
    assert(ed_user_bank.used==65535 && !memcmp(nor+foreign,saved_flash+foreign,4096));
    ed_menu_close();
}

int main(void) {
 unsigned k,t,n,j,writes,operations,target;
 web_nor_erase();web_boot();advance(ED_BOOT_HOLD_MS+100);
 fixture(0,7);fixture(1,8);writes=web_flash_writes;scan();check_legacy();assert(web_flash_writes==writes);
 assert(!ed_kit_load(ED_FACTORY_COUNT+15));advance(30);memcpy(saved_flash,nor,sizeof nor);
 writes=web_flash_writes;assert(!ed_kit_save(15));operations=web_flash_writes-writes;check_legacy();assert(ed_journal_complete && ed_store_version==ED_JOURNAL_VERSION);
 /* Abort at EVERY erase/program boundary during all-slot migration and first save. */
 for(j=0;j<operations;++j) {
  memcpy(nor,saved_flash,sizeof nor);scan();web_flash_budget=(int)j;assert(ed_kit_save(15));web_flash_budget=-1;scan();check_legacy();
  if(j%23==0) {int rc=ed_kit_save(15);if(rc)fprintf(stderr,"resume cut %u rc %d owned %llx live %llx legacy %llx\n",j,rc,(unsigned long long)ed_owned_units,(unsigned long long)ed_live_units,(unsigned long long)ed_legacy_units);assert(!rc);scan();check_legacy();}
 }
 memcpy(nor,saved_flash,sizeof nor);scan();assert(!ed_kit_save(15));
 /* Dense worst case: all 16 kits, all 32 patterns, all six voices, all velocities. */
 for(k=0;k<16;++k) {
  for(t=0;t<6;++t) {
   ed_control[t][ED_MIDI_CHANNEL]=(uint8_t)((k+t)%16);ed_control[t][ED_TUNE]=(uint8_t)((k+t)%25);
   ed_control[t][ED_FILTER_MODEL]=(uint8_t)((k+t)%2);
   ed_control[t][ED_FILTER_SLOPE]=(uint8_t)(t%2);
   ed_control[t][ED_FILTER_DRIVE]=(uint8_t)(k*6+t);
   ed_control[t][ED_WAVE]=(uint8_t)(ED_WAVETABLE+(k+t)%ED_WT_BANKS);
   ed_control[t][ED_WAVE2]=(uint8_t)(ED_WAVETABLE+(k+t+1)%ED_WT_BANKS);
   ed_control[t][ED_WT_POSITION]=(uint8_t)(k*6+t);
   ed_control[t][ED_WT_POSITION2]=(uint8_t)(127-k*6-t);
   for(unsigned osc=0;osc<2;++osc) {
    ed_control[t][ED_WT_ATTACK+4*osc]=(uint8_t)(k+t+osc);
    ed_control[t][ED_WT_DECAY+4*osc]=(uint8_t)(t*9+osc);
    ed_control[t][ED_WT_CURVE+4*osc]=(uint8_t)((k+t+osc)%8);
    ed_control[t][ED_WT_DEPTH+4*osc]=(uint8_t)(osc ? k+t : 128-k-t);
   }
  }
  pattern32(k);
  for(n=0;n<32;++n)for(t=0;t<6;++t)pat[n].len[t]=(uint8_t)(1+(k+n+t*7)%64);
  assert(!ed_kit_save(k));scan();assert(ed_journal_complete && ed_user_bank.used==65535);
 }
 for(k=0;k<16;++k) {
  assert(!ed_kit_load(ED_FACTORY_COUNT+k));advance(30);assert(ed_pattern_count==32);
  for(t=0;t<6;++t) {
   assert(ed_control[t][ED_MIDI_CHANNEL]==(k+t)%16 && ed_control[t][ED_TUNE]==(k+t)%25);
   assert(ed_control[t][ED_FILTER_MODEL]==(k+t)%2 && ed_control[t][ED_FILTER_SLOPE]==t%2);
   assert(ed_control[t][ED_FILTER_DRIVE]==k*6+t);
   assert(ed_control[t][ED_WAVE]==ED_WAVETABLE+(k+t)%ED_WT_BANKS);
   assert(ed_control[t][ED_WAVE2]==ED_WAVETABLE+(k+t+1)%ED_WT_BANKS);
   assert(ed_control[t][ED_WT_POSITION]==k*6+t && ed_control[t][ED_WT_POSITION2]==127-k*6-t);
   for(unsigned osc=0;osc<2;++osc) {
    assert(ed_control[t][ED_WT_ATTACK+4*osc]==k+t+osc && ed_control[t][ED_WT_DECAY+4*osc]==t*9+osc);
    assert(ed_control[t][ED_WT_CURVE+4*osc]==(k+t+osc)%8);
    assert(ed_control[t][ED_WT_DEPTH+4*osc]==(osc ? k+t : 128-k-t));
   }
  }
  for(n=0;n<32;++n) {assert(pat[n].shuffle==n+1 && pat[n].len[ED_PATTERN_CLOCK]==64);
   for(t=0;t<6;++t) {assert(pat[n].len[t]==1+(k+n+t*7)%64);
    for(j=0;j<64;++j) {unsigned v=(k+n+t+j+1)%128;assert(main_on(&pat[n],t,j)==(v!=0));if(v)assert((pat[n].step[t][j].volume&127)==v);}}}
 }
 memcpy(saved_flash,nor,sizeof nor);ed_control[5][ED_TUNE]=24;writes=web_flash_writes;assert(!ed_kit_save(15));operations=web_flash_writes-writes;target=(unsigned)ed_record_unit[15];memcpy(new_flash,nor,sizeof nor);
 /* Ordinary saves remain atomic at capacity, including torn commit-header bytes. */
 for(j=0;j<operations;++j) {memcpy(nor,saved_flash,sizeof nor);scan();web_flash_budget=(int)j;assert(ed_kit_save(15));web_flash_budget=-1;scan();assert(ed_user_bank.used==65535 && ed_user_bank.kit[15].voice[5][ED_TUNE]==20);}
 for(j=0;j<32;++j) {memcpy(nor,new_flash,sizeof nor);unsigned base=ed_unit_address(target)+32;memset(nor+base,255,32);memcpy(nor+base,new_flash+base,j);scan();assert(ed_user_bank.kit[15].voice[5][ED_TUNE]==20);}
 memcpy(nor,new_flash,sizeof nor);scan();assert(ed_user_bank.kit[15].voice[5][ED_TUNE]==24);nor[ed_unit_address(target)+256+sizeof(ed_kit_t)+sizeof(ed_patterns_t)-1]^=1;scan();assert(ed_user_bank.kit[15].voice[5][ED_TUNE]==20);
 writes=web_flash_writes;sq.running=1;assert(ed_kit_save(0)==-5 && web_flash_writes==writes);sq.running=0;
 web_nor_erase();fixture(0,7);fixture(1,8);nor[PROJ_BASE+17*4096]=0;scan();writes=web_flash_writes;assert(ed_kit_save(0)==-2 && web_flash_writes==writes);
 /* Empty flash can fill all slots and overwrite repeatedly without fragmentation. */
 web_nor_erase();scan();pattern32(0);for(k=0;k<64;++k)assert(!ed_kit_save(k%16));scan();assert(ed_user_bank.used==65535);

 /* A byte-torn FIRST owner leaves an erased payload and can be retried safely. */
 web_nor_erase();scan();pattern32(0);assert(!ed_kit_save(0));memcpy(new_flash,nor,sizeof nor);
 for(j=0;j<32;++j) {web_nor_erase();memcpy(nor+PROJ_BASE,new_flash+PROJ_BASE,j);scan();assert(!ed_kit_save(0));scan();assert(ed_user_bank.used==1);}
 /* Rewrite a fixture with the original 40-byte voice layout, with and without lengths. */
 memcpy(new_flash,nor,sizeof nor);
 for(unsigned version=8;version<=9;++version) {
  memcpy(nor,new_flash,sizeof nor);scan();
  ed_record_t old;ed_v9_kit_t kit={0};unsigned base=ed_unit_address((uint32_t)ed_record_unit[0]);
  memcpy(&old,nor+base+32,sizeof old);old.version=version;
  for(t=0;t<6;++t)memcpy(kit.voice[t],ed_factory[0].voice[t],ED_V9_NPARAM);
  kit.master=100;
  memmove(nor+base+256+sizeof kit,nor+base+256+sizeof(ed_kit_t),sizeof(ed_patterns_t));
  memcpy(nor+base+256,&kit,sizeof kit);
  if(version==9)nor[base+256+sizeof kit+ED_V8_PATTERN_BYTES]=23;
  old.len=sizeof kit+(version==8 ? ED_V8_PATTERN_BYTES : sizeof(ed_patterns_t));
  old.crc=st_crc32(nor+base+256,old.len);old.hcrc=st_crc32(&old,sizeof old-4);memcpy(nor+base+32,&old,sizeof old);
  writes=web_flash_writes;scan();assert(ed_user_exists(0) && ed_store_version==version);
  assert(!ed_kit_load(ED_FACTORY_COUNT));advance(30);assert(web_flash_writes==writes);
  assert(ed_length==64 && ed_pattern_count==32);
  for(n=0;n<32;++n)for(t=0;t<6;++t)assert(pat[n].len[t]==(version==9 && n==0 && t==0 ? 23u : 64u));
  for(t=0;t<6;++t)assert(ed_control[t][ED_WAVE]==kit.voice[t][ED_WAVE] &&
      ed_control[t][ED_WT_POSITION]==0 && ed_control[t][ED_WT_POSITION2]==0);
  assert(main_on(&pat[31],5,63) && (pat[31].step[5][63].volume&127)==100);
  assert(!ed_kit_save(1));scan();assert(ed_user_exists(0) && ed_user_exists(1) && ed_store_version==ED_JOURNAL_VERSION);
 }
 /* A format 10 record from the preceding test preserves banks and positions. */
 memcpy(nor,new_flash,sizeof nor);scan();
 {
  unsigned base=ed_unit_address((uint32_t)ed_record_unit[0]);
  ed_record_t old;ed_v10_kit_t kit={0};
  memcpy(&old,nor+base+32,sizeof old);old.version=10;
  for(t=0;t<6;++t) {
   memcpy(kit.voice[t],ed_factory[0].voice[t],ED_V10_NPARAM);
   kit.voice[t][ED_WAVE]=ED_WT_METAL;kit.voice[t][ED_WAVE2]=ED_WT_LASER;
   kit.voice[t][ED_WT_POSITION]=(uint8_t)(24+t);kit.voice[t][ED_WT_POSITION2]=(uint8_t)(99-t);
  }
  kit.master=100;
  memmove(nor+base+256+sizeof kit,nor+base+256+sizeof(ed_kit_t),sizeof(ed_patterns_t));
  memcpy(nor+base+256,&kit,sizeof kit);
  old.len=sizeof kit+sizeof(ed_patterns_t);
  old.crc=st_crc32(nor+base+256,old.len);old.hcrc=st_crc32(&old,sizeof old-4);memcpy(nor+base+32,&old,sizeof old);
  writes=web_flash_writes;scan();assert(ed_store_version==10 && !ed_kit_load(ED_FACTORY_COUNT));
  advance(30);assert(web_flash_writes==writes && ed_pattern_count==32);
  for(t=0;t<6;++t) {
   assert(ed_control[t][ED_WAVE]==ED_WT_METAL && ed_control[t][ED_WAVE2]==ED_WT_LASER);
   assert(ed_control[t][ED_WT_POSITION]==24+t && ed_control[t][ED_WT_POSITION2]==99-t);
   assert(ed_control[t][ED_WT_DEPTH]==64 && ed_control[t][ED_WT_DEPTH2]==64);
  }
 }
 /* Previous four-track formats retain default conversions and all original velocities. */
 for(n=4;n<=6;++n) {web_nor_erase();four_fixture(0,7,n);four_fixture(1,8,n);scan();check_four();
  for(t=0;t<4;++t) {if(n<6)assert(ed_user_bank.kit[0].voice[t][ED_TUNE]==12);if(n<5)assert(ed_user_bank.kit[0].voice[t][ED_MIDI_CHANNEL]==9);}
  assert(!ed_kit_load(ED_FACTORY_COUNT+15));advance(30);assert(!ed_kit_save(15));scan();check_four();}
 shared_flash_save();
 /* A shared partition can also migrate a valid legacy bank if it has enough room. */
 web_nor_erase();fixture(1,8);nor[PROJ_BASE+4096]=0x42;scan();check_legacy();
 assert(!ed_kit_load(ED_FACTORY_COUNT+15));advance(30);assert(!ed_kit_save(15));
 scan();check_legacy();assert(ed_journal_complete && !ed_journal_owned && nor[PROJ_BASE+4096]==0x42);
 puts("PASS: 16 kits x32 patterns x6 lengths with dense velocities, Ladder and both WT envelopes, v4-v10 import, interrupted saves, CRC fallback, journal rotation");
 puts("PASS: SAVE/OCT+ and overwrite on shared flash, interrupted write retry, all 16 slots and legacy migration preserve foreign sectors");
}
