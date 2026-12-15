#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"
static uint8_t old_flash[0x100000],new_pair[ED_STORE_SPAN];
static void advance(unsigned ms) {while(ms--)web_render(45);}
static void button(unsigned b) {web_buttons(1u<<b);advance(30);web_buttons(0);advance(30);}
static void screenshot(const char *name)
{
    unsigned i;FILE *f=fopen(name,"wb");assert(f);fprintf(f,"P6\n240 240\n255\n");
    for(i=0;i<240*240;++i) {
        uint16_t px=(uint16_t)((web_fb[i]>>8)|(web_fb[i]<<8));
        uint8_t rgb[3]={(uint8_t)((px>>11)*255/31),(uint8_t)(((px>>5)&63)*255/63),(uint8_t)((px&31)*255/31)};
        fwrite(rgb,1,3,f);
    }
    fclose(f);
}
int main(void)
{
    uint32_t writes,i,base,target;uint16_t steps[4][4];uint8_t volume;
    web_nor_erase();web_boot();advance(ED_BOOT_HOLD_MS+200);writes=web_flash_writes;
    /* Loading a factory kit changes all voices together but preserves the beat and tempo. */
    for(i=0;i<4;++i)memcpy(steps[i],pat[0].main[i],sizeof steps[i]);
    web_enc(EN_PRESET,1);advance(30);assert(ed_menu_mode==ED_MENU_LOAD && ed_load_index==0);
    screenshot("build/kit-load.ppm");button(B_OCTUP);advance(30);
    assert(!ed_menu_mode && !ed_load_pending && !memcmp(ed_current_kit_name,ed_factory[0].name,ED_KIT_NAME));
    for(i=0;i<4;++i) {
        assert(!memcmp((const void *)ed_control[i],ed_factory[0].voice[i],ED_NPARAM));
        assert(!memcmp(steps[i],pat[0].main[i],sizeof steps[i]));
    }
    assert(web_flash_writes==writes && ed_bpm==120);
    button(B_GLO);volume=ed_control[0][ED_VOLUME];web_enc(EN_ALGO,-7);advance(30);assert(ed_control[0][ED_VOLUME]==volume-14);
    button(B_SAVE);assert(ed_menu_mode==ED_MENU_SAVE);screenshot("build/kit-save.ppm");
    button(B_OCTDN);assert(!ed_menu_mode && web_flash_writes==writes);
    button(B_SAVE);button(B_OCTUP);assert(ed_user_exists(0));
    assert(ed_user_bank.kit[0].voice[0][ED_VOLUME]==volume-14 && web_flash_writes>writes);
    screenshot("build/kit-saved.ppm");button(B_OCTDN);writes=web_flash_writes;
    ed_store_scanned=0;ed_store_scan();assert(ed_user_exists(0)); /* new scan after simulated power cycle */
    web_enc(EN_PRESET,1);advance(30);web_enc(EN_PRESET,ED_FACTORY_COUNT);advance(30);
    assert(ed_load_index==ED_FACTORY_COUNT);button(B_OCTUP);advance(30);assert(ed_control[0][ED_VOLUME]==volume-14);
    button(B_SAVE);button(B_OCTUP);assert(ed_menu_mode==ED_MENU_OVERWRITE);
    screenshot("build/kit-overwrite.ppm");button(B_OCTDN);assert(web_flash_writes==writes);
    /* Save refuses playback without touching flash. */
    ed_post(ED_TRANSPORT,0,0);advance(30);assert(sq.running);
    assert(ed_kit_save(1)==-5 && web_flash_writes==writes);
    ed_post(ED_TRANSPORT,0,0);advance(30);assert(!sq.running);
    /* Save a changed bank in B, then simulate power loss at every write stage. */
    base=ed_store_base;memcpy(old_flash,nor,sizeof nor);
    ed_control[0][ED_PAN]=128;assert(!ed_kit_save(0));
    target=(uint32_t)ed_store_active;memcpy(new_pair,nor+base,sizeof new_pair);
    for(i=0;i<32;++i) { /* owner record torn */
        memcpy(nor,old_flash,sizeof nor);memset(nor+base+ed_copy_offset(target),255,ED_BANK_STRIDE);
        memcpy(nor+base+ed_copy_offset(target),new_pair+ed_copy_offset(target),i);
        ed_store_scanned=0;ed_store_scan();assert(ed_user_exists(0) && ed_user_bank.kit[0].voice[0][ED_PAN]==64);
    }
    for(i=0;i<=sizeof(ed_bank_t);i+=127) { /* payload torn, commit absent */
        memcpy(nor,old_flash,sizeof nor);memset(nor+base+ed_copy_offset(target),255,ED_BANK_STRIDE);
        memcpy(nor+base+ed_copy_offset(target),new_pair+ed_copy_offset(target),32);
        memcpy(nor+base+ed_copy_offset(target)+256,new_pair+ed_copy_offset(target)+256,i);
        ed_store_scanned=0;ed_store_scan();assert(ed_user_bank.kit[0].voice[0][ED_PAN]==64);
    }
    for(i=0;i<32;++i) { /* commit torn after complete owner/payload */
        memcpy(nor,old_flash,sizeof nor);memcpy(nor+base+ed_copy_offset(target),new_pair+ed_copy_offset(target),ED_BANK_STRIDE);
        memset(nor+base+ed_copy_offset(target)+32,255,32);memcpy(nor+base+ed_copy_offset(target)+32,new_pair+ed_copy_offset(target)+32,i);
        ed_store_scanned=0;ed_store_scan();assert(ed_user_bank.kit[0].voice[0][ED_PAN]==64);
    }
    memcpy(nor,old_flash,sizeof nor);memcpy(nor+base,new_pair,sizeof new_pair);
    ed_store_scanned=0;ed_store_scan();assert(ed_user_bank.kit[0].voice[0][ED_PAN]==128);
    nor[base+ed_copy_offset(target)+256+10]^=1;ed_store_scanned=0;ed_store_scan();
    assert(ed_user_bank.kit[0].voice[0][ED_PAN]==64); /* CRC fallback */
    /* Existing foreign project data is never reclaimed, even when all store slots are occupied. */
    memset(nor+PROJ_BASE,0,PROJ_SLOT*PROJ_NPHYS);ed_store_scanned=0;ed_store_scan();writes=web_flash_writes;
    assert(ed_kit_save(0)==-2 && web_flash_writes==writes);
    /* An otherwise blank region containing foreign bytes is skipped as a whole. */
    memset(nor+PROJ_BASE,255,PROJ_SLOT*PROJ_NPHYS);nor[PROJ_BASE+12345]=0;
    ed_store_scanned=0;ed_store_scan();assert(!ed_kit_save(0));
    assert(ed_store_base==PROJ_BASE+PROJ_SLOT && nor[PROJ_BASE+12345]==0);
    /* Read all 16 pre-0.7 records without writes, expand backwards, then save v0.7 in B. */
    {
        typedef struct {char name[24];uint8_t voice[4][31],master;} old_kit_t;
        typedef struct {uint16_t used;old_kit_t kit[16];} old_bank_t;
        static old_bank_t legacy;ed_owner_t owner={0};ed_bank_head_t head={0};unsigned k,t;
        _Static_assert(sizeof legacy==2386,"legacy layout fixture");
        legacy.used=65535;
        for(k=0;k<16;++k) {
            snprintf(legacy.kit[k].name,24,"Legacy kit %u",k+1);legacy.kit[k].master=(uint8_t)(80+k);
            for(t=0;t<4;++t) {memcpy(legacy.kit[k].voice[t],ed_factory[k].voice[t],31);legacy.kit[k].voice[t][ED_VOLUME]=(uint8_t)(k*4+t);legacy.kit[k].voice[t][ED_FILTER_SOURCE]=2;}
        }
        base=PROJ_BASE;memset(nor+base,255,PROJ_SLOT*PROJ_NPHYS);
        owner.magic=ED_OWNER_MAGIC;owner.version=1;owner.base=base;owner.board=0x464D3100u;owner.crc=st_crc32(&owner,sizeof owner-4);
        head.magic=ED_BANK_MAGIC;head.version=1;head.nparam=31;head.len=sizeof legacy;head.seq=5;head.voices=4;
        head.crc=st_crc32(&legacy,sizeof legacy);head.hcrc=st_crc32(&head,sizeof head-4);
        memcpy(nor+base,&owner,sizeof owner);memcpy(nor+base+32,&head,sizeof head);memcpy(nor+base+256,&legacy,sizeof legacy);
        writes=web_flash_writes;ed_store_scanned=0;ed_store_scan();assert(ed_user_bank.used==65535 && web_flash_writes==writes);
        for(k=0;k<16;++k) {
            assert(!memcmp(ed_user_bank.kit[k].name,legacy.kit[k].name,24));assert(ed_user_bank.kit[k].master==80+k);
            for(t=0;t<4;++t) {
                uint8_t expected[31];memcpy(expected,legacy.kit[k].voice[t],31);expected[ED_FILTER_SOURCE]=ED_FILTER_ALL;
                assert(!memcmp(ed_user_bank.kit[k].voice[t],expected,31));
                assert(!memcmp(ed_user_bank.kit[k].voice[t]+31,ed_defaults+31,ED_NPARAM-31));
            }
        }
        assert(!ed_kit_load(ED_FACTORY_COUNT+15));advance(50);assert(ed_control[0][ED_VOLUME]==60 && !ed_control[0][ED_CRUSH_MIX]);
        ed_control[0][ED_CRUSH_MIX]=77;
        nor[base+PROJ_SLOT+10]=0;writes=web_flash_writes;
        assert(ed_kit_save(15)==-2 && web_flash_writes==writes);nor[base+PROJ_SLOT+10]=255;
        assert(!ed_kit_save(15));assert(ed_store_active==1);
        ed_store_scanned=0;ed_store_scan();assert(ed_user_bank.kit[15].voice[0][ED_CRUSH_MIX]==77);
        nor[base+ED_BANK_STRIDE+32]^=1;ed_store_scanned=0;ed_store_scan();
        assert(ed_store_active==0 && !ed_user_bank.kit[15].voice[0][ED_CRUSH_MIX]);
    }
    /* Version-1 40-parameter banks (0.7/0.8): route 2 means ALL, not OSC 3. */
    {
        ed_bank_head_t head={0};static ed_bank_t previous;unsigned k,t;
        base=ed_store_base;previous=ed_user_bank;previous.used=7;memset(nor+base+ED_BANK_STRIDE,255,ED_BANK_STRIDE);
        for(k=0;k<3;++k) {
            previous.kit[k]=ed_factory[k];
            for(t=0;t<4;++t)previous.kit[k].voice[t][ED_FILTER_SOURCE]=(uint8_t)k;
        }
        head.magic=ED_BANK_MAGIC;head.version=1;head.nparam=ED_NPARAM;head.len=sizeof previous;
        head.seq=10;head.voices=4;head.crc=st_crc32(&previous,sizeof previous);head.hcrc=st_crc32(&head,sizeof head-4);
        memcpy(nor+base+32,&head,sizeof head);memcpy(nor+base+256,&previous,sizeof previous);
        writes=web_flash_writes;ed_store_scanned=0;ed_store_scan();assert(web_flash_writes==writes);
        for(k=0;k<3;++k)for(t=0;t<4;++t)
            assert(ed_user_bank.kit[k].voice[t][ED_FILTER_SOURCE]==(k==2 ? ED_FILTER_ALL : k));
        assert(!ed_kit_load(ED_FACTORY_COUNT+2));advance(50);
        ed_control[0][ED_FILTER_SOURCE]=ED_FILTER_OSC2;assert(!ed_kit_save(2));
        ed_store_scanned=0;ed_store_scan();assert(ed_user_bank.kit[2].voice[0][ED_FILTER_SOURCE]==ED_FILTER_OSC2);
        memcpy(&head,nor+ed_store_base+ed_copy_offset((unsigned)ed_store_active)+32,sizeof head);assert(head.version==ED_BANK_VERSION);
    }
    puts("PASS: factory load/atomic apply, pattern preserved, user save/load, cancel/overwrite, playback refusal, A/B torn-write + CRC recovery, foreign-data preservation, 31/40-parameter kit migration + two-source routing version + old-copy fallback");
    return 0;
}
