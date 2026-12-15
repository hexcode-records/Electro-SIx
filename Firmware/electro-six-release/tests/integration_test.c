#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
static unsigned canvas_begins;
#define GFX_HOOKS 0
#define GFX_HOOK_TEXT(x0,y0,x1,y1,s,flags) ((void)0)
#define GFX_HOOK_BLIT(x,y,r0) ((void)0)
#define GFX_HOOK_BEGIN() (++canvas_begins)
#define GFX_HOOK_PIXELS(n) ((void)0)
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"
static void advance(unsigned ms) {while(ms--)web_render(45);}
static void button(unsigned b) {web_buttons(1u<<b);advance(30);web_buttons(0);advance(30);}
static void tap(unsigned key) {web_keys(1u<<key);advance(20);web_keys(0);advance(20);}
/* Individual-page regression fixtures; SELECT navigation is covered by workflow_test.c. */
static void page(unsigned target) {ed_delete_ask=0;ed_page=target;ed_draw(1);advance(30);assert(ed_page==target);}

static void shot(unsigned n)
{
    unsigned i;char name[64];FILE *f;
    snprintf(name,sizeof name,"build/screen-%u.ppm",n);f=fopen(name,"wb");assert(f);
    fprintf(f,"P6\n240 240\n255\n");
    for(i=0;i<240*240;++i) {
        uint16_t px=(uint16_t)((web_fb[i]>>8)|(web_fb[i]<<8));
        unsigned char rgb[3]={(unsigned char)((px>>11)*255/31),
            (unsigned char)(((px>>5)&63)*255/63),(unsigned char)((px&31)*255/31)};
        fwrite(rgb,1,3,f);
    }
    fclose(f);
}
static double output_energy(void)
{
    unsigned i,j;int32_t out[2*BLOCK];double energy=0;
    ed_silence();ed_trigger(&ed_voices[0],127);out_hush=0;out_gain=4096;
    for(j=0;j<16;++j) {
        engine_block(out);
        for(i=0;i<2*BLOCK;++i)energy+=(double)out[i]*out[i];
    }
    return energy;
}
int main(void)
{
    unsigned i,before,t,mask;uint32_t counts[4],flash_at_boot;
    web_boot();advance(ED_BOOT_HOLD_MS+200);assert(!sq.running && ED_NVOICE==4 && ed_page==ED_SEQPAGE);
    flash_at_boot=web_flash_writes;
    before=canvas_begins;advance(200);assert(canvas_begins==before);
    for(t=0;t<4;++t) {
        tap(ED_BLACK[t]);assert(ed_selected==t);
        assert(ed_trigger_count[t]);
    }
    page(0);before=canvas_begins;
    web_enc(EN_K1,1);advance(30);assert(ed_control[3][ED_WAVE]==ED_TRIANGLE);
    assert(ed_control[0][ED_WAVE]==ED_SINE && canvas_begins==before+1);
    web_enc(EN_K1,-1);advance(30);
    before=ed_control[3][ED_VOLUME];web_enc(EN_ALGO,-5);advance(30);
    assert(ed_control[3][ED_VOLUME]==before-10 && ed_control[0][ED_VOLUME]==ed_defaults[ED_VOLUME]);
    web_enc(EN_ALGO,5);advance(30);
    /* Continuous knobs move by two; selectors and page/preset navigation retain every item. */
    page(ED_OSC1PAGE);before=ed_control[3][ED_FREQ];web_enc(EN_K2,1);advance(30);assert(ed_control[3][ED_FREQ]==before+2);
    web_enc(EN_K2,-1);advance(30);assert(ed_control[3][ED_FREQ]==before);
    before=ed_control[3][ED_LEVEL];web_enc(EN_K3,200);advance(30);assert(ed_control[3][ED_LEVEL]==127);
    web_enc(EN_K3,-200);advance(30);assert(ed_control[3][ED_LEVEL]==0);ed_control[3][ED_LEVEL]=(uint8_t)before;
    page(ED_CRUSHPAGE);web_enc(EN_K1,-1);advance(30);assert(ed_control[3][ED_CRUSH_BITS]==14);
    web_enc(EN_K1,1);web_enc(EN_K3,1);advance(30);assert(ed_control[3][ED_CRUSH_MIX]==2);
    web_enc(EN_K3,-1);advance(30);
    /* Step keys edit only the selected voice and never become pitched notes. */
    mask=pat[0].main[3][0];before=ed_trigger_count[3];
    tap(ED_WHITE[0]);assert(pat[0].main[3][0]==(mask^1u));
    assert(ed_trigger_count[3]==before);
    assert(pat[0].main[0][0]==0x1111u);
    tap(ED_WHITE[0]);assert(pat[0].main[3][0]==mask);
    tap(ED_BLACK[8]);assert(ed_bar==1);
    tap(ED_WHITE[2]);assert(main_on(&pat[0],3,18));
    button(B_SEQ);assert(ed_page==ED_PATTERNPAGE);button(B_SEQ);assert(ed_page==ED_SEQPAGE);
    web_enc(EN_K3,1);advance(30);assert(ed_length==32 && pat[0].len[0]==32);
    before=ed_trigger_count[ed_selected];ed_bar=0;
    tap(ED_BLACK[8]);assert(ed_bar==1);tap(ED_BLACK[7]);assert(ed_bar==0);
    web_enc(EN_K3,2);advance(30);assert(ed_length==64);
    for(i=1;i<4;++i) {tap(ED_BLACK[7+i]);assert(ed_bar==i);}
    for(i=3;i>0;--i) {tap(ED_BLACK[6+i]);assert(ed_bar==i-1);}
    assert(ed_trigger_count[ed_selected]==before);
    tap(ED_BLACK[10]);assert(ed_bar==3);
    web_enc(EN_K3,-2);advance(30);assert(ed_length==32 && ed_bar==1);
    web_enc(EN_K3,-1);advance(30);assert(ed_length==16 && !ed_bar);
    web_enc(EN_K1,10);advance(30);assert(ed_bpm==140 && par[PAR_BPM]==140);
    web_enc(EN_K1,-10);advance(30);assert(ed_bpm==120);
    web_enc(EN_K2,20);advance(30);assert(ed_swing==40 && par[PAR_SHUFFLE]==40);
    web_enc(EN_K2,-20);advance(30);assert(ed_swing==0);
    tap(ED_BLACK[7]);assert(ed_bar==0);
    for(t=0;t<4;++t)counts[t]=ed_trigger_count[t];
    button(B_PLAY);assert(sq.running);
    advance(4000);
    /* 120 BPM: eight kick hits in four seconds, with an immediate first hit. */
    assert(ed_trigger_count[0]-counts[0]>=8 && ed_trigger_count[0]-counts[0]<=9);
    assert(ed_trigger_count[1]-counts[1]>=4 && ed_trigger_count[1]-counts[1]<=5);
    assert(ed_trigger_count[2]-counts[2]>=16 && ed_trigger_count[2]-counts[2]<=17);
    assert(ed_trigger_count[3]-counts[3]>=4 && ed_trigger_count[3]-counts[3]<=5);
    shot(100);
    button(B_PLAY);assert(!sq.running);advance(2200);
    for(t=0;t<4;++t) {counts[t]=ed_trigger_count[t];assert(!ed_voices[t].active);}
    advance(500);for(t=0;t<4;++t)assert(counts[t]==ed_trigger_count[t]);
    /* Physical ADC MASTER must scale both output channels, independent of kit master. */
    {
        double full,half,kit_half;
        web_master(1023);advance(600);full=output_energy();assert(full>1000000);
        web_master(512);advance(600);half=output_energy();
        assert(half/full>.060 && half/full<.066);
        web_master(0);advance(600);assert(!output_energy());
        web_master(1023);advance(600);ed_master=0;assert(!output_energy());
        ed_master=64;kit_half=output_energy();assert(kit_half/full>.250 && kit_half/full<.257);
        ed_master=127;web_master(700);advance(600);
    }
    /* MIDI drum note mapping, and direct voice channels with pitch ignored. */
    for(t=0;t<4;++t)web_midi(0x99,ED_NOTES[t],100);
    advance(20);
    for(t=0;t<4;++t)assert(ed_trigger_count[t]==counts[t]+1 && ed_voices[t].active);
    web_midi(0x99,99,100);advance(10);
    for(t=0;t<4;++t)assert(ed_trigger_count[t]==counts[t]+1);
    ed_control[2][ED_MIDI_CHANNEL]=2;web_midi(0x92,99,100);advance(10);assert(ed_trigger_count[2]==counts[2]+2);ed_control[2][ED_MIDI_CHANNEL]=9;
    /* New parameters are voice-local, and real stereo reaches the audio ISR buffers. */
    tap(ED_BLACK[2]);button(B_LFO);assert(ed_page==ED_MODPAGE);
    web_enc(EN_K4,1);advance(30);assert(!ed_control[2][ED_STEREO2] && ed_control[2][ED_SYNC]==2);
    web_enc(EN_K4,-1);advance(30);
    button(B_FX);assert(ed_page==ED_DRIVEPAGE);button(B_FX);assert(ed_page==ED_CRUSHPAGE);button(B_FX);assert(ed_page==ED_EQPAGE);
    web_enc(EN_K3,1);advance(30);
    ed_control[2][ED_WAVE2]=ED_NOISE;ed_control[2][ED_LEVEL2]=100;ed_control[2][ED_DECAY2]=50;
    assert(ed_control[2][ED_STEREO2]==1 && !ed_control[0][ED_STEREO2]);shot(103);
    button(B_SCL);assert(ed_page==ED_FILTERPAGE);
    web_enc(EN_K1,1);web_enc(EN_K2,-60);web_enc(EN_K3,40);web_enc(EN_K4,-1);advance(30);
    assert(ed_control[2][ED_FILTER_TYPE]==ED_LOWPASS && !ed_control[0][ED_FILTER_TYPE]);
    assert(ed_control[2][ED_FILTER_SOURCE]==ED_FILTER_OSC2);shot(101);
    button(B_GLO);assert(ed_page==ED_LEVELPAGE);button(B_FX);assert(ed_page==ED_DRIVEPAGE);
    web_enc(EN_K1,1);web_enc(EN_K2,80);web_enc(EN_K3,127);advance(30);
    assert(ed_control[2][ED_DRIVE_TYPE]==ED_FUZZ && !ed_control[0][ED_DRIVE_TYPE]);shot(102);
    web_midi(0x99,60,100);advance(10);
    before=0;for(i=0;i<2*HALF_WORDS;i+=2)if(abuf[i]!=abuf[i+1])++before;
    assert(before>0);
    ed_control[2][ED_STEREO2]=0;ed_control[2][ED_FILTER_TYPE]=ED_BYPASS;
    ed_control[2][ED_DRIVE_TYPE]=ED_OVERDRIVE;ed_control[2][ED_MIX]=ed_control[2][ED_DRIVE]=0;
    advance(50);
    for(i=0;i<2*HALF_WORDS;i+=2)assert(abuf[i]==abuf[i+1]);
    web_midi(0xB9,120,0);advance(10);
    for(t=0;t<4;++t)assert(!ed_voices[t].active);
    /* Mute through SHIFT+OP on HOME, then REC through the upstream quantizer. */
    page(ED_SEQPAGE);
    web_buttons(1u<<B_OCTDN);advance(20);tap(ED_BLACK[1]);web_buttons(0);advance(20);
    assert(sq.muted&2u);
    before=ed_trigger_count[1];web_midi(0x99,48,100);advance(10);assert(ed_trigger_count[1]==before);
    web_buttons(1u<<B_OCTDN);advance(20);tap(ED_BLACK[1]);web_buttons(0);advance(20);assert(!(sq.muted&2u));
    tap(ED_BLACK[2]);ed_post(ED_CLEAR,2,0);advance(10);assert(!pat[0].main[2][0]);
    button(B_REC);button(B_PLAY);advance(180);tap(ED_BLACK[2]);advance(30);
    assert(sq.rec && pat[0].main[2][0]);button(B_PLAY);button(B_REC);assert(!sq.running && !sq.rec);
    /* Kit menus open/cancel without loading or writing. */
    before=ed_control[2][ED_WAVE];web_enc(EN_PRESET,1);advance(30);assert(ed_menu_mode==ED_MENU_LOAD);
    web_enc(EN_PRESET,2);advance(30);assert(ed_load_index==2);button(B_OCTDN);
    assert(ed_menu_mode==ED_MENU_NONE && ed_control[2][ED_WAVE]==before);
    button(B_SAVE);assert(ed_menu_mode==ED_MENU_SAVE);button(B_OCTDN);assert(!ed_menu_mode);
    /* OCT navigation works on sound pages, and never auditions or edits steps. */
    page(ED_SEQPAGE);web_enc(EN_K3,2);advance(30);assert(ed_length==48);
    page(ED_OSC1PAGE);before=ed_trigger_count[2];mask=pat[0].main[2][0];
    button(B_OCTUP);assert(ed_bar==1);button(B_OCTUP);assert(ed_bar==2);
    button(B_OCTUP);assert(ed_bar==2);button(B_OCTDN);assert(ed_bar==1);
    web_buttons(1u<<B_OCTDN);advance(20);tap(ED_BLACK[1]);web_buttons(0);advance(20);
    assert(ed_bar==1); /* modifier chord must not navigate on release */
    web_buttons(1u<<B_OCTDN);advance(20);tap(ED_BLACK[1]);web_buttons(0);advance(20);
    button(B_OCTDN);assert(ed_bar==0 && ed_trigger_count[2]==before && pat[0].main[2][0]==mask);
    page(ED_SEQPAGE);web_enc(EN_K3,-2);advance(30);
    for(i=0;i<ED_NPAGE;++i){page(i);shot(i);}
    page(0);advance(2200);before=canvas_begins;advance(200);assert(canvas_begins==before);
    assert(!ed_queue_dropped && web_flash_writes==flash_at_boot);
    for(i=0;i<=131068;++i) {
        assert(ed_mix_output((int32_t)i,127)<32768);
        assert(ed_mix_output(-(int32_t)i,127)>-32768);
        assert(ed_mix_output((int32_t)i,0)==0);
    }
    assert(ed_mix_output(20000,127)==10000);
    /* Dense four-voice functional stress: every DSP feature active, all four routings. */
    {
        double energy=0;int32_t out[2*BLOCK];unsigned block;
        for(t=0;t<4;++t) {
            uint8_t p[ED_NPARAM];memcpy(p,ed_defaults,sizeof p);
            p[ED_WAVE]=ED_VOWEL;p[ED_WAVE2]=ED_NOISE;p[ED_STEREO2]=1;
            p[ED_DECAY]=p[ED_DECAY2]=96;p[ED_CRUSH_BITS]=4;p[ED_CRUSH_RATE]=50;p[ED_CRUSH_MIX]=127;
            p[ED_SYNC]=127;p[ED_FM]=100;p[ED_FMENV]=100;p[ED_RING]=64;
            p[ED_FILTER_TYPE]=(uint8_t)(1+t%3);p[ED_FILTER_SOURCE]=(uint8_t)(t%3);
            p[ED_CUTOFF]=(uint8_t)(40+20*t);p[ED_RESONANCE]=127;p[ED_DRIVE]=p[ED_MIX]=127;
            p[ED_DRIVE_TYPE]=t&1;p[ED_EQ_GAIN]=80;p[ED_EQ_FREQ]=(uint8_t)(32+24*t);
            memcpy((void *)ed_control[t],p,ED_NPARAM);
        }
        advance(30);ed_silence();
        for(block=0;block<4000;++block) {
            if(block%100==0)for(t=0;t<4;++t)ed_trigger(&ed_voices[t],127);
            engine_block(out);
            for(i=0;i<2*BLOCK;++i) {assert(out[i]>=-32767 && out[i]<=32767);energy+=(double)out[i]*out[i];}
        }
        assert(energy>1e8);
    }
    puts("PASS: four voices, OP selection, isolated edits, Elixir sequencer/REC, MIDI/mutes, filter/drive UI, stereo output, hardware/kit master volume, OCT 16-step navigation/modifiers, four-voice/all-feature stress, mix headroom, idle UI, no runtime flash writes");
    return 0;
}
