#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"
static uint16_t frame[240*240];
static void advance(unsigned ms) {while(ms--)web_render(45);}
static void button(unsigned b) {web_buttons(1u<<b);advance(20);web_buttons(0);advance(20);}
static void enc(unsigned e,int n) {web_enc(e,n);advance(20);}
static void tap(unsigned k) {web_keys(1u<<k);advance(20);web_keys(0);advance(20);}
static void block(void) {int32_t out[2*BLOCK];ed_render(out);}
static int light(unsigned key)
{
    unsigned c,r;
    for(c=0;c<FM1_NCOL;++c)for(r=1;r<5;++r)if(FM1_KEYMAP[r][c]==(int)(14+key))return (fm1_led[c]>>r)&1;
    abort();
}
static void shot(const char *name)
{
    char path[128];unsigned i;snprintf(path,sizeof path,"build/%s.ppm",name);
    FILE *f=fopen(path,"wb");assert(f);fprintf(f,"P6\n240 240\n255\n");
    for(i=0;i<240*240;++i) {
        uint16_t p=swap16(web_fb[i]);uint8_t rgb[3]={(uint8_t)((p>>11)*255/31),(uint8_t)(((p>>5)&63)*255/63),(uint8_t)((p&31)*255/31)};
        fwrite(rgb,1,3,f);
    }
    fclose(f);
}
int main(void)
{
    unsigned i,t,old,length;uint8_t volume[4];
    web_nor_erase();web_boot();advance(ED_BOOT_HOLD_MS+100);
    for(t=0;t<4;++t)volume[t]=ed_control[t][ED_VOLUME];
    /* Browsing at STOP neither selects playback nor creates a slot; preview LEDs and edits agree. */
    button(B_SEQ);enc(EN_SELECT,2);assert(sq.active==0 && sq.pending==0 && ed_pattern_cursor==2);
    ed_leds();for(i=0;i<16;++i)assert(light(ED_WHITE[i])==main_on(&pat[2],0,i));
    old=pat[2].main[0][0];tap(ED_WHITE[3]);assert(pat[2].main[0][0]==(old^8u) && pat[0].main[0][0]==0x1111u);
    memcpy(frame,web_fb,sizeof frame);ed_draw(1);assert(!memcmp(frame,web_fb,sizeof frame));shot("pattern-preview");
    button(B_OCTUP);assert(sq.active==2 && ed_page==ED_SEQPAGE && ed_pattern_count==8);
    /* Manual confirmation still waits for the entire 32-step pattern. */
    button(B_PLAY);button(B_SEQ);enc(EN_SELECT,1);assert(sq.active==2 && sq.pending==2);
    advance(250);assert(sq.active==2 && sq.pending==2);button(B_OCTUP);
    assert(ed_page==ED_SEQPAGE && sq.active==2 && sq.pending==3);
    for(i=0;i<300 && sq.active==2;++i)advance(20);
    assert(sq.active==3 && sq.running);
    /* Algorithm selects visible 16-step sections only, at all supported lengths and both ends. */
    for(length=16;length<=64;length+=16) {
        ed_length=(uint8_t)length;ed_bar=0;advance(20);
        for(i=0;i<length/16;++i) {enc(EN_ALGO,1);assert(ed_bar==(i+1<length/16 ? i+1 : length/16-1));}
        enc(EN_ALGO,999);assert(ed_bar==length/16-1);
        enc(EN_ALGO,-999);assert(!ed_bar);
        assert(ed_page==ED_SEQPAGE && sq.active==3 && sq.pending==3 && sq.running);
        for(t=0;t<4;++t)assert(volume[t]==ed_control[t][ED_VOLUME]);
    }
    enc(EN_ALGO,3);assert(ed_bar==3);old=pat[3].main[0][3];tap(ED_WHITE[1]);
    assert(pat[3].main[0][3]==(old^2u) && ed_bar==3);shot("sequencer-scroll");
    enc(EN_ALGO,-2);assert(ed_bar==1);enc(EN_ALGO,-1);assert(!ed_bar);
    /* Manual SEQ pages remain open across loops; Algorithm there still chooses the copy source. */
    button(B_SEQ);enc(EN_ALGO,1);assert(ed_pattern_source==4 && ed_pattern_cursor==3);
    advance(8500);assert(ed_page==ED_PATTERNPAGE && sq.active==3 && sq.pending==3);
    button(B_SEQ);button(B_PLAY);assert(!sq.running);
    enc(EN_ALGO,2);assert(ed_page==ED_SEQPAGE && ed_bar==2);enc(EN_ALGO,-2);assert(!ed_bar);
    /* A full bank can confirm existing slots. Only '+' creates, preserving source-copy semantics. */
    for(i=ed_pattern_count;i<16;++i) {ed_post(ED_NEW_PATTERN,0,0);block();}
    button(B_SEQ);enc(EN_SELECT,-15);button(B_OCTUP);assert(ed_pattern_count==16 && sq.active==0);
    ed_pattern_count=8;button(B_SEQ);enc(EN_SELECT,8);assert(ed_pattern_cursor==8);
    button(B_OCTUP);assert(ed_pattern_count==9 && sq.active==8 && !memcmp(&pat[0],&pat[8],sizeof(pattern_t)));
    button(B_SEQ);enc(EN_ALGO,1);enc(EN_SELECT,1);button(B_OCTUP);
    assert(ed_pattern_count==10 && sq.active==9);
    for(t=0;t<4;++t)for(i=0;i<64;++i)assert(!main_on(&pat[9],t,i));
    assert(!ed_queue_dropped);
    puts("PASS: explicit OCT+ playback confirmation, preview LED/edit isolation, existing/full-bank selection vs plus-only copy/empty creation, Algorithm 16-step scrolling at 16/32/48/64 steps, endpoint clamps, visible-section edits, unchanged volume/transport/pattern selection, manual-page copy source and persistence");
}
