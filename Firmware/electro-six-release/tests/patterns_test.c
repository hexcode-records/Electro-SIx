#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"
static uint8_t before_flash[0x100000],after_flash[0x100000];
static void advance(unsigned ms) {while(ms--)web_render(45);}
static void button(unsigned b) {web_buttons(1u<<b);advance(20);web_buttons(0);advance(20);}
static void shot(const char *name)
{
    char path[128];unsigned i;snprintf(path,sizeof path,"build/%s.ppm",name);
    FILE *f=fopen(path,"wb");assert(f);fprintf(f,"P6\n240 240\n255\n");
    for(i=0;i<240*240;++i) {
        uint16_t px=swap16(web_fb[i]);uint8_t rgb[3]={(uint8_t)((px>>11)*255/31),(uint8_t)(((px>>5)&63)*255/63),(uint8_t)((px&31)*255/31)};
        fwrite(rgb,1,3,f);
    }
    fclose(f);
}
static void block(void) {int32_t out[2*BLOCK];ed_render(out);}
int main(void)
{
    unsigned i,t,k,n,writes;uint8_t v[4];
    web_nor_erase();web_boot();advance(ED_BOOT_HOLD_MS+100);
    /* Single-pattern legacy kit fixture; factory-eight defaults are covered separately. */
    ed_pattern_count=1;
    button(B_EDIT);button(B_HOME);assert(ed_page==ED_SEQPAGE);
    button(B_HOME);assert(ed_page==ED_MIXPAGE);
    for(i=0;i<4;++i)v[i]=ed_control[i][ED_VOLUME];
    for(i=0;i<4;++i) {web_enc(EN_K1+i,-3);advance(20);}
    for(i=0;i<4;++i)assert(ed_control[i][ED_VOLUME]==v[i]-6);
    ed_post(ED_AUDITION,0,0);advance(20);assert(ed_voice_peak[0]>0);
    ed_post(ED_TRANSPORT,0,0);advance(130);shot("mixer");ed_post(ED_TRANSPORT,0,0);advance(20);
    advance(1500);for(i=0;i<4;++i)assert(ed_voice_peak[i]<100);
    button(B_SEQ);assert(ed_page==ED_PATTERNPAGE && ed_pattern_count==1);shot("patterns-first");
    web_enc(EN_SELECT,1);advance(20);assert(ed_pattern_cursor==1);
    button(B_SEQ);assert(ed_page==ED_SEQPAGE && ed_pattern_count==1 && !ed_bar);
    button(B_SEQ);assert(ed_pattern_source==sq.active);
    assert(swap16(web_fb[60*240+12])==ED_TEXT);
    web_enc(EN_SELECT,1);web_enc(EN_ALGO,1);advance(20);assert(ed_pattern_source==1);assert(swap16(web_fb[60*240+67])==ED_TEXT);
    for(i=0;i<4;++i)assert(ed_control[i][ED_VOLUME]==v[i]-6);
    button(B_OCTUP);
    assert(ed_page==ED_SEQPAGE && ed_pattern_count==2 && sq.active==1);
    for(i=0;i<4;++i)for(k=0;k<64;++k)assert(!main_on(&pat[1],i,k));
    ed_post(ED_TOGGLE,2,7);block();assert(main_on(&pat[1],2,7) && !main_on(&pat[0],2,7));
    /* Build different-length grooves with one downbeat hit each; measure the real block clock. */
    for(n=0;n<2;++n) {
        seq_clear_pattern(&pat[n]);
        for(t=0;t<NTRACK;++t)pat[n].len[t]=n ? 32 : 16;
        pat[n].shuffle=0;pat[n].step[0][0].volume=STEP_ACTIVE_MASK|100;main_set(&pat[n],0,0,1);
    }
    ed_length=32;ed_post(ED_PATTERN,0,0);block();assert(sq.active==0 && ed_length==16);
    seq_start(1);block();assert(sq.running);
    {
        unsigned blocks=1,first=ed_trigger_count[0],limit=FS*3/BLOCK;
        /* Queue after the first beat; neither requesting nor browsing restarts the clock. */
        for(i=0;i<FS/4/BLOCK;++i) {block();blocks++;}
        ed_post(ED_PATTERN,0,1);block();blocks++;
        assert(sq.active==0 && sq.pending==1 && sq.running);
        while(sq.active==0 && blocks<limit) {block();blocks++;}
        assert(sq.active==1 && ed_length==32 && sq.running && out_gain==4096);
        assert(ed_trigger_count[0]==first+1 && sq.idx[0]==0);
        assert(abs((int)(blocks*BLOCK)-(int)(2*FS))<=(int)(2*BLOCK));
        first=ed_trigger_count[0];blocks=0;
        ed_post(ED_PATTERN,0,0);block();blocks++;
        while(sq.active==1 && blocks<FS*5/BLOCK) {block();blocks++;}
        assert(sq.active==0 && sq.running && ed_trigger_count[0]==first+1 && ed_length==16);
        assert(abs((int)(blocks*BLOCK)-(int)(4*FS))<=(int)(2*BLOCK));
        /* Selecting the currently playing pattern cancels a queued change. */
        ed_post(ED_PATTERN,0,1);block();assert(sq.pending==1);
        ed_post(ED_PATTERN,0,0);block();assert(sq.pending==0 && !sq.load_pending);
    }
    seq_stop_now();
    /* White source frame is independent of SELECT. Plus clones a non-playing source. */
    button(B_SEQ);assert(ed_pattern_source==0);web_enc(EN_ALGO,1);web_enc(EN_SELECT,2);advance(20);
    assert(ed_pattern_source==1 && ed_pattern_cursor==2);shot("patterns-copy");button(B_OCTUP);
    assert(ed_pattern_count==3 && sq.active==2 && !memcmp(&pat[1],&pat[2],sizeof(pattern_t)));
    ed_post(ED_TOGGLE,1,3);block();assert(main_on(&pat[2],1,3) && !main_on(&pat[1],1,3));
    /* HOME closes all browsers, neither confirming selection nor writing flash. */
    writes=web_flash_writes;button(B_SEQ);web_enc(EN_SELECT,1);advance(20);button(B_HOME);
    assert(ed_page==ED_SEQPAGE && ed_pattern_count==3 && sq.active==2);
    button(B_EDIT);web_enc(EN_PRESET,1);advance(20);assert(ed_menu_mode==ED_MENU_LOAD);button(B_HOME);
    assert(ed_page==ED_SEQPAGE && !ed_menu_mode && web_flash_writes==writes);
    button(B_SAVE);assert(ed_menu_mode==ED_MENU_SAVE);button(B_HOME);assert(!ed_menu_mode && ed_page==ED_SEQPAGE);
    for(n=ed_pattern_count;n<16;++n) {ed_post(ED_NEW_PATTERN,0,0);block();}
    assert(ed_pattern_count==16);ed_post(ED_NEW_PATTERN,0,0);block();assert(ed_pattern_count==16);
    button(B_SEQ);web_enc(EN_SELECT,999);advance(20);assert(ed_pattern_cursor==15);shot("patterns-full");button(B_OCTUP);
    /* All slots, all patterns, all steps, including recorded velocities, length and swing. */
    for(n=0;n<16;++n) {
        for(t=0;t<NTRACK;++t)pat[n].len[t]=(uint8_t)(16*(1+n%4));
        pat[n].shuffle=(uint8_t)(n*7);
        for(t=0;t<4;++t)for(k=0;k<64;++k) {
            uint8_t vel=(uint8_t)(1+(n*7+t*13+k)%127);
            pat[n].step[t][k].volume=STEP_ACTIVE_MASK|vel;main_set(&pat[n],t,k,(k+n+t)%3!=0);
        }
    }
    ed_length=pat[sq.active].len[0];ed_swing=pat[sq.active].shuffle;
    for(i=0;i<16;++i) {ed_bpm=(uint16_t)(100+i);assert(!ed_kit_save(i));}
    writes=web_flash_writes;
    for(i=0;i<16;++i) {
        ed_store_scanned=0;ed_store_scan();assert(ed_user_exists(i));
        for(n=0;n<16;++n)seq_clear_pattern(&pat[n]);
        assert(!ed_kit_load(ED_FACTORY_COUNT+i));advance(30);
        assert(ed_pattern_count==16 && sq.active==0 && ed_length==16 && ed_swing==0);
        for(n=0;n<16;++n) {
            assert(pat[n].len[0]==16*(1+n%4) && pat[n].shuffle==n*7);
            for(t=0;t<4;++t)for(k=0;k<64;++k) {
                assert(main_on(&pat[n],t,k)==((k+n+t)%3!=0));
                if(main_on(&pat[n],t,k))assert((pat[n].step[t][k].volume&127)==1+(n*7+t*13+k)%127);
            }
        }
    }
    assert(web_flash_writes==writes && !ed_queue_dropped);
    /* A hidden upstream track must not extend a shortened 64-step pattern to 64. */
    ed_length=16;for(t=4;t<NTRACK;++t)pat[0].len[t]=64;block();assert(pat_ticks()==16*24u);
    {
        unsigned base=ed_store_base,old_seq=ed_store_seq,copy,offset,cut;
        memcpy(before_flash,nor,sizeof nor);ed_control[0][ED_PAN]=128;assert(!ed_kit_save(0));
        copy=(unsigned)ed_store_active;offset=ed_copy_offset(copy);memcpy(after_flash,nor,sizeof nor);
        for(cut=0;cut<ED_PAYLOAD_BYTES;cut+=256) {
            memcpy(nor,before_flash,sizeof nor);memset(nor+base+offset,255,ED_BANK_STRIDE);
            memcpy(nor+base+offset,after_flash+base+offset,32);
            memcpy(nor+base+offset+256,after_flash+base+offset+256,cut);
            ed_store_scanned=0;ed_store_scan();assert(ed_store_seq==old_seq && ed_user_exists(0));
        }
        memcpy(nor,after_flash,sizeof nor);ed_store_scanned=0;ed_store_scan();assert(ed_store_seq==old_seq+1);
        nor[base+offset+256+ED_PAYLOAD_BYTES-1]^=1;
        ed_store_scanned=0;ed_store_scan();assert(ed_store_seq==old_seq);
        memcpy(nor,after_flash,sizeof nor);ed_store_scanned=0;ed_store_scan();
    }
    puts("PASS: HOME/mixer routing, four independent faders, decaying audio peaks, pattern selection/cancel/create/limit, 16->32->16 seamless downbeat timing, queue cancellation, 16 kits x 16 patterns with all steps/velocities/length/swing across reload, all payload-page write interruptions and late-pattern CRC fallback");
}
