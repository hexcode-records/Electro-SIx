#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"
static uint16_t frame[240*240];
static void advance(unsigned ms) {while(ms--)web_render(45);}
static void button(unsigned b) {web_buttons(1u<<b);advance(20);web_buttons(0);advance(20);}
static void tap(unsigned k) {web_keys(1u<<k);advance(20);web_keys(0);advance(20);}
/* Let the decimated meters sample the same audio state before comparing frames. */
static void matches_full(void) {fm1_ms+=100;ed_draw(0);memcpy(frame,web_fb,sizeof frame);ed_draw(1);assert(!memcmp(frame,web_fb,sizeof frame));}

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
static int key_light(unsigned key)
{
    unsigned c,r;
    for(c=0;c<FM1_NCOL;++c)for(r=1;r<5;++r)if(FM1_KEYMAP[r][c]==(int)(14+key))return (fm1_led[c]>>r)&1;
    abort();
}
int main(void)
{
    unsigned page,t,k,writes,before[4],mask;uint8_t controls[4][ED_NPARAM];
    web_nor_erase();web_boot();advance(ED_BOOT_HOLD_MS+100);writes=web_flash_writes;
    memcpy(controls,(const void *)ed_control,sizeof controls);
    /* Every voice on every step: silence must be caused by mute/solo, not missing steps. */
    for(t=0;t<4;++t)for(k=0;k<16;++k) {
        pat[0].step[t][k].volume=STEP_ACTIVE_MASK|100;main_set(&pat[0],t,k,1);
    }
    button(B_PLAY);
    for(page=0;page<2;++page)for(t=0;t<4;++t) {
        ed_page=page ? ED_MIXPAGE : ED_SEQPAGE;advance(20);tap(ED_BLACK[t]);assert(ed_selected==t);
        mask=sq.muted;button(B_OCTDN);assert(sq.muted==(mask^(1u<<t)) && !sq.solo && !ed_bar);
        for(k=0;k<4;++k)before[k]=ed_trigger_count[k];
        advance(300);assert(sq.running && sq.idx[t]==sq.idx[(t+1)%4]);
        for(k=0;k<4;++k)assert(k==t ? ed_trigger_count[k]==before[k] : ed_trigger_count[k]>before[k]);
        matches_full();if(page==0 && t==1)shot("sequencer-mute");
        /* Lauflicht keeps moving on the physical keyboard of the muted/soloed selected voice. */
        ed_leds();for(k=0;k<16;++k)assert(key_light(ED_WHITE[k])==(sq.idx[t]!=(int)k));
        button(B_OCTDN);assert(sq.muted==mask);
        button(B_OCTUP);assert(sq.solo==(1u<<t));
        for(k=0;k<4;++k)before[k]=ed_trigger_count[k];
        advance(300);assert(sq.running && sq.idx[t]==sq.idx[(t+1)%4]);
        for(k=0;k<4;++k)assert(k==t ? ed_trigger_count[k]>before[k] : ed_trigger_count[k]==before[k]);
        matches_full();button(B_OCTUP);assert(!sq.solo && sq.muted==mask);
    }
    /* Independent multi-solo and mute states: releasing solo restores prior mutes. */
    ed_page=ED_SEQPAGE;advance(20);ed_selected=0;button(B_OCTDN);button(B_OCTUP);ed_selected=1;button(B_OCTUP);
    assert(sq.solo==3 && (sq.muted&15u)==1 && (seq_mutes()&15u)==13);matches_full();ed_page=ED_MIXPAGE;ed_draw(1);shot("mixer-solo");ed_page=ED_SEQPAGE;ed_draw(1);
    button(B_OCTUP);ed_selected=0;button(B_OCTUP);assert(!sq.solo && (sq.muted&15u)==1);
    button(B_OCTDN);assert(!(sq.muted&15u));button(B_PLAY);assert(!sq.running);
    /* Other pages retain OCT bar navigation and cannot change mutes/solos, including chords. */
    ed_length=64;advance(20);
    for(page=0;page<ED_NPAGE;++page) {
        if(page==ED_SEQPAGE || page==ED_MIXPAGE || page==ED_PATTERNPAGE)continue;
        ed_page=page;ed_bar=0;advance(20);button(B_OCTUP);assert(ed_bar==1);
        button(B_OCTDN);assert(!ed_bar && sq.muted==0x70u && !sq.solo);
        web_buttons(1u<<B_OCTDN);advance(20);tap(ED_BLACK[1]);web_buttons(0);advance(20);
        assert(!ed_bar && sq.muted==0x70u && !sq.solo);
    }
    assert(!memcmp(controls,(const void *)ed_control,sizeof controls));
    for(t=0;t<4;++t)assert(pat[0].main[t][0]==65535);
    assert(web_flash_writes==writes && !ed_queue_dropped);
    puts("PASS: all four voices x HOME pages mute/solo audio isolation, uninterrupted track clocks and keyboard playheads, independent multi-solo/mute restore, status partial/full redraw equality, no mute/solo on sound/GLO pages, unchanged sounds/steps/flash");
}
