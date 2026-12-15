#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
static unsigned footer_seen,group_labels;
static void text_log(const char *s)
{
    if(!strcmp(s,"OCT- DELETE / ALGO COPY / OCT+ OK"))footer_seen++;
    if(strstr(s,"V1/2 ") || strstr(s,"V3/4 "))group_labels++;
}
#define GFX_HOOKS 1
#define GFX_HOOK_TEXT(x0,y0,x1,y1,s,flags) text_log(s)
#define GFX_HOOK_BLIT(x,y,r0) ((void)0)
#define GFX_HOOK_BEGIN() ((void)0)
#define GFX_HOOK_PIXELS(n) ((void)0)
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"
static uint16_t frame[240*240];static pattern_t source,target;
static void advance(unsigned ms) {while(ms--)web_render(45);}
static void button(unsigned b) {web_buttons(1u<<b);advance(20);web_buttons(0);advance(20);}
static void tap(unsigned k) {web_keys(1u<<k);advance(20);web_keys(0);advance(20);}
static void enc(unsigned e,int n) {web_enc(e,n);advance(20);}
static void same_frame(void) {fm1_ms+=200;ed_draw(0);memcpy(frame,web_fb,sizeof frame);ed_draw(1);assert(!memcmp(frame,web_fb,sizeof frame));}
static void shot(const char *name)
{
    unsigned i;char path[128];snprintf(path,sizeof path,"build/%s.ppm",name);
    FILE *f=fopen(path,"wb");assert(f);fprintf(f,"P6\n240 240\n255\n");
    for(i=0;i<240*240;++i) {
        uint16_t p=swap16(web_fb[i]);uint8_t rgb[3]={(uint8_t)((p>>11)*255/31),(uint8_t)(((p>>5)&63)*255/63),(uint8_t)((p&31)*255/31)};
        fwrite(rgb,1,3,f);
    }
    fclose(f);
}
int main(void)
{
    unsigned p,t,k,before[4],writes;const uint8_t tunes[4]={0,8,12,24};
    web_nor_erase();web_boot();advance(ED_BOOT_HOLD_MS+100);writes=web_flash_writes;
    /* No sequencing hits: every OP-induced trigger would be a false audition. Test every page. */
    for(t=0;t<4;++t)seq_clear_track(t,&pat[0]);
    button(B_PLAY);assert(sq.running);
    for(p=0;p<ED_NPAGE;++p) {
        ed_page=p;ed_draw(1);advance(20);
        for(t=0;t<4;++t)before[t]=ed_trigger_count[t];
        for(t=0;t<4;++t) {tap(ED_BLACK[t]);assert(ed_selected==t);}
        for(t=0;t<4;++t)assert(before[t]==ed_trigger_count[t]);
        /* Blank gutter pixels cover the previous quantized-black band on every page. */
        for(k=190;k<234;++k)assert(swap16(web_fb[k*240+8])==RGB(8,10,12));
    }
    ed_page=ED_SEQPAGE;button(B_PLAY);assert(!sq.running);
    for(t=0;t<4;++t) {unsigned n=ed_trigger_count[t];tap(ED_BLACK[t]);assert(ed_trigger_count[t]==n+1);}
    /* REC records on selection without a separate audition event. */
    seq_start(1);sq.rec=1;sq.idx[2]=3;before[2]=ed_trigger_count[2];
    ed_post(ED_AUDITION,2,0);ed_commands();assert(ed_trigger_count[2]==before[2]);
    assert(pat[0].main[2][0]);seq_stop_now();sq.rec=0;
    ed_factory_patterns();ed_length=16;ed_swing=0;ed_selected=0;
    /* Arm copy with Algorithm; prompt is non-destructive, cancellable and freezes source/target. */
    button(B_SEQ);enc(EN_ALGO,2);enc(EN_SELECT,1);
    assert(ed_copy_armed && ed_pattern_source==2 && ed_pattern_cursor==1 && sq.active==0);
    source=pat[2];target=pat[1];button(B_OCTUP);
    assert(ed_copy_ask==2 && !memcmp(&target,&pat[1],sizeof target));shot("copy-confirm");same_frame();
    button(B_OCTDN);assert(!ed_copy_ask && !memcmp(&target,&pat[1],sizeof target));same_frame();
    button(B_OCTUP);assert(ed_copy_ask);
    enc(EN_PRESET,1);assert(ed_menu_mode && !ed_copy_ask && !ed_copy_armed);
    button(B_OCTDN);assert(!ed_menu_mode && !memcmp(&target,&pat[1],sizeof target));
    enc(EN_ALGO,-1);enc(EN_ALGO,1);button(B_OCTUP);button(B_OCTUP);
    assert(!ed_copy_ask && !ed_copy_armed && ed_pattern_count==8 && sq.active==0 && sq.pending==0);
    assert(!memcmp(&source,&pat[1],sizeof source) && !memcmp(&source,&pat[2],sizeof source));same_frame();shot("patterns-large");
    assert(footer_seen && !group_labels && web_flash_writes==writes);
    button(B_HOME);button(B_SEQ);enc(EN_SELECT,1);button(B_OCTUP);
    assert(ed_page==ED_SEQPAGE && sq.active==1 && ed_pattern_count==8); /* Normal confirm still plays. */
    button(B_PLAY);button(B_SEQ);enc(EN_ALGO,-1);button(B_OCTUP);button(B_OCTUP);
    assert(sq.running && out_gain==4096 && sq.active==1 && ed_length==16); /* Overwrite active, no stop/fade. */
    assert(!memcmp(&pat[0],&pat[1],sizeof(pattern_t)));button(B_HOME);button(B_PLAY);
    button(B_GLO);assert(ed_pages[ED_LEVELPAGE][0]==ED_MIDI_CHANNEL && ed_pages[ED_LEVELPAGE][1]==ED_TUNE);
    for(t=0;t<4;++t) {
        tap(ED_BLACK[t]);enc(EN_K2,-999);assert(!ed_control[t][ED_TUNE]);
        enc(EN_K2,999);assert(ed_control[t][ED_TUNE]==24);enc(EN_K2,-12);assert(ed_control[t][ED_TUNE]==12);
        assert(ed_knob_position(ED_TUNE,12)==64 && ed_bipolar(ED_TUNE));same_frame();
    }
    cpu_q8=128;audio_max_us=1000;fm1_ms+=200;ed_draw(0);same_frame();
    cpu_q8=64;fm1_ms+=200;ed_draw(0);assert(ed_meter_values[0]==25);same_frame();
    audio_max_us=1500;fm1_ms+=200;ed_draw(0);same_frame();shot("glo-tune");assert(!group_labels);
    for(t=0;t<4;++t) {ed_control[t][ED_TUNE]=tunes[t];ed_control[t][ED_MIDI_CHANNEL]=(uint8_t)(t+1);}
    assert(!ed_kit_save(0));for(t=0;t<4;++t)ed_control[t][ED_TUNE]=12;
    assert(!ed_kit_load(ED_FACTORY_COUNT));advance(30);
    for(t=0;t<4;++t)assert(ed_control[t][ED_TUNE]==tunes[t] && ed_control[t][ED_MIDI_CHANNEL]==t+1);
    /* A v5 fixture keeps its MIDI settings and patterns while gaining neutral Tune, without writes. */
    {
        ed_bank_head_t h;unsigned off=ed_store_base+ed_copy_offset((unsigned)ed_store_active);
        memcpy(&h,nor+off+32,sizeof h);h.version=5;
        for(t=0;t<4;++t)nor[off+256+2+ED_KIT_NAME+t*ED_NPARAM+ED_TUNE]=0;
        h.crc=st_crc32(nor+off+256,h.len);h.hcrc=st_crc32(&h,sizeof h-4);memcpy(nor+off+32,&h,sizeof h);
        writes=web_flash_writes;ed_store_scanned=0;ed_store_scan();assert(ed_store_version==5 && web_flash_writes==writes);
        assert(!ed_kit_load(ED_FACTORY_COUNT));advance(30);
        for(t=0;t<4;++t)assert(ed_control[t][ED_TUNE]==12 && ed_control[t][ED_MIDI_CHANNEL]==t+1);
        assert(ed_pattern_count==8 && !memcmp(&pat[0],&pat[1],sizeof(pattern_t)));
    }
    assert(!ed_queue_dropped);
    puts("PASS: silent PLAY voice-selection on all pages, STOP auditions and isolated REC, nonblack footer background on all pages, large untruncated footer, copy confirm/cancel/source preservation/active overwrite, normal playback confirmation, Tune UI and persistence, v5 neutral migration and merged CPU partial/full updates");
}
