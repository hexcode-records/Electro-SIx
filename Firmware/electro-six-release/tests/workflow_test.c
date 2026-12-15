#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"
static uint16_t frame[240*240];
static ed_patterns_t factory;
static void advance(unsigned ms) {while(ms--)web_render(45);}
static void button(unsigned b) {web_buttons(1u<<b);advance(20);web_buttons(0);advance(20);}
static void tap(unsigned k) {web_keys(1u<<k);advance(20);web_keys(0);advance(20);}
static void enc(unsigned e,int n) {web_enc(e,n);advance(20);}
static void block(void) {int32_t out[2*BLOCK];ed_render(out);}
static void same_frame(void) {fm1_ms+=100;ed_draw(0);memcpy(frame,web_fb,sizeof frame);ed_draw(1);assert(!memcmp(frame,web_fb,sizeof frame));}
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
    unsigned i,t,k,counts[4],writes,mask;uint8_t volume[4];
    const unsigned pages[9]={ED_DRIVEPAGE,ED_CRUSHPAGE,ED_EQPAGE,ED_FILTERPAGE,ED_OSC1PAGE,ED_OSC2PAGE,ED_ENV1PAGE,ED_ENV2PAGE,ED_MODPAGE};
    web_nor_erase();web_boot();advance(ED_BOOT_HOLD_MS+100);writes=web_flash_writes;
    assert(ed_pattern_count==8);ed_patterns_capture(&factory);assert(ed_patterns_valid(&factory));
    for(i=0;i<8;++i) {
        for(t=0;t<4;++t) {mask=0;for(k=0;k<4;++k)mask|=pat[i].main[t][k];assert(mask);}
        for(k=0;k<i;++k)assert(memcmp(&factory.pattern[i],&factory.pattern[k],sizeof(ed_pattern_t)));
    }
    for(i=0;i<18;++i) {enc(EN_SELECT,1);assert(ed_page==pages[i%9]);}
    enc(EN_SELECT,-1);assert(ed_page==ED_ENV2PAGE);button(B_HOME);assert(ed_page==ED_SEQPAGE);
    enc(EN_SELECT,-1);assert(ed_page==ED_MODPAGE);button(B_HOME);button(B_HOME);assert(ed_page==ED_MIXPAGE);
    ed_selected=0;advance(20);
    for(i=0;i<4;++i) {counts[i]=ed_trigger_count[i];volume[i]=ed_control[i][ED_VOLUME];}
    for(i=1;i<=8;++i) {enc(EN_SELECT,1);assert(ed_page==ED_MIXPAGE && ed_selected==i%4);same_frame();}
    for(i=0;i<4;++i)assert(counts[i]==ed_trigger_count[i] && volume[i]==ed_control[i][ED_VOLUME]);
    for(t=0;t<4;++t) {
        ed_selected=t;advance(20);button(B_OCTUP);assert(sq.solo==(1u<<t));
        button(B_OCTDN);assert(!sq.solo && (sq.muted&15u)==(1u<<t) && (seq_mutes()&15u)==(1u<<t));
        same_frame();shot("mixer-ms");
        button(B_OCTUP);assert(sq.solo==(1u<<t) && !(sq.muted&15u));same_frame();
        button(B_OCTUP);assert(!sq.solo && !(sq.muted&15u));
    }
    ed_selected=0;advance(20);button(B_SEQ);assert(ed_page==ED_PATTERNPAGE);shot("factory-patterns");
    /* Keyboard edits the sounding pattern even while SELECT queues a different one. */
    button(B_PLAY);enc(EN_SELECT,1);assert(sq.pending==0 && sq.active==0 && ed_pattern_cursor==1);
    mask=pat[1].main[0][0];tap(ED_WHITE[1]);assert(pat[1].main[0][0]==(mask^2u));
    tap(ED_BLACK[1]);mask=pat[1].main[1][0];tap(ED_WHITE[0]);assert(pat[1].main[1][0]==(mask^1u));
    assert(ed_page==ED_PATTERNPAGE && sq.running);
    ed_post(ED_CLEAR,3,0);block();button(B_REC);assert(sq.rec);tap(ED_BLACK[3]);
    mask=0;for(k=0;k<4;++k)mask|=pat[0].main[3][k];assert(mask);button(B_REC);assert(!sq.rec);
    same_frame();
    button(B_SEQ);assert(ed_page==ED_SEQPAGE);button(B_PLAY);assert(!sq.running);
    ed_post(ED_PATTERN,0,0);block();button(B_SEQ);
    enc(EN_ALGO,2);assert(ed_pattern_source==2);enc(EN_SELECT,8);button(B_OCTUP);
    assert(ed_pattern_count==9 && sq.active==8 && ed_page==ED_SEQPAGE);
    assert(!memcmp(&pat[2],&pat[8],sizeof(pattern_t)));
    button(B_SEQ);enc(EN_ALGO,1);assert(ed_pattern_source==9);enc(EN_SELECT,1);button(B_OCTUP);
    assert(ed_pattern_count==10 && sq.active==9);
    for(t=0;t<4;++t)for(k=0;k<64;++k)assert(!main_on(&pat[9],t,k));
    /* Confirmation freezes the target; OCT+ cancels; no hidden creation. */
    button(B_SEQ);enc(EN_SELECT,-7);assert(ed_pattern_cursor==2 && sq.active==9);button(B_OCTUP);assert(sq.active==2);button(B_SEQ);
    button(B_OCTDN);assert(ed_delete_ask==3 && ed_pattern_count==10);shot("delete-confirm");same_frame();
    button(B_OCTUP);assert(!ed_delete_ask && ed_pattern_count==10 && ed_page==ED_PATTERNPAGE);same_frame();
    button(B_OCTDN);button(B_OCTDN);assert(ed_pattern_count==9 && sq.active==2);same_frame();
    assert(pat[2].main[0][0]==0x0921u);
    /* Removing an earlier slot remaps both playback and pending slot, without changing their contents. */
    button(B_SEQ);ed_post(ED_PATTERN,0,5);block();seq_start(1);block();ed_post(ED_PATTERN,0,7);block();
    ed_post(ED_DELETE_PATTERN,0,1);block();assert(sq.active==4 && sq.pending==6 && sq.running);
    ed_post(ED_DELETE_PATTERN,0,6);block();assert(sq.active==4 && sq.pending==4 && sq.running);
    ed_post(ED_DELETE_PATTERN,0,4);block();assert(sq.running && sq.active<ed_pattern_count && sq.pending==sq.active);
    seq_stop_now();
    while(ed_pattern_count>1) {ed_post(ED_DELETE_PATTERN,0,0);block();}
    ed_post(ED_DELETE_PATTERN,0,0);block();assert(ed_pattern_count==1 && sq.active==0 && ed_length==16);
    for(t=0;t<4;++t)for(k=0;k<64;++k)assert(!main_on(&pat[0],t,k));
    assert(web_flash_writes==writes && !ed_queue_dropped);
    assert(!ed_kit_save(0));ed_factory_patterns();assert(ed_pattern_count==8);
    assert(!ed_kit_load(ED_FACTORY_COUNT));advance(30);assert(ed_pattern_count==1 && ed_length==16);
    for(t=0;t<4;++t)for(k=0;k<64;++k)assert(!main_on(&pat[0],t,k));
    puts("PASS: eight distinct editable factory grooves, sound-only SELECT cycle, silent mixer voice selection, M/S transitions and full/partial frames, live browser step editing, queued selection, copy/empty creation, delete confirm/cancel, active/pending/index remap and last-pattern clear");
}
