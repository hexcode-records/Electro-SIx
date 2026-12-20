#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"
static void advance(unsigned ms) {while(ms--)web_render(45);}
static void button(unsigned b) {web_buttons(1u<<b);advance(30);web_buttons(0);advance(30);}
static void tap(unsigned key) {web_keys(1u<<key);advance(30);web_keys(0);advance(30);}
static void turn(unsigned encoder,int steps) {web_enc(encoder,steps);advance(30);}
static int lit(unsigned id) {for(unsigned c=0;c<FM1_NCOL;++c)for(unsigned r=1;r<5;++r)if(FM1_KEYMAP[r][c]==(int8_t)id)return (fm1_led[c]>>r)&1;assert(0);return 0;}
static void blink(int available) {
 fm1_in.buttons=0;fm1_ms=120;ed_leds();assert(lit(panel.btn[B_OCTUP])==available);
 fm1_ms=420;ed_leds();assert(!lit(panel.btn[B_OCTUP]));
}
static void shot(const char *name) {
 char path[100];snprintf(path,sizeof path,"build/%s.ppm",name);FILE *f=fopen(path,"wb");assert(f);fprintf(f,"P6\n240 240\n255\n");
 for(unsigned i=0;i<240*240;++i) {uint16_t c=swap16(web_fb[i]);uint8_t rgb[3]={(uint8_t)((c>>11)*255/31),(uint8_t)(((c>>5)&63)*255/63),(uint8_t)((c&31)*255/31)};fwrite(rgb,1,3,f);}fclose(f);
}
static void full_match(void) {uint16_t frame[240*240];fm1_ms+=101;ed_draw(0);memcpy(frame,web_fb,sizeof frame);ed_draw(1);assert(!memcmp(frame,web_fb,sizeof frame));}
static void voice_five_last_step(unsigned length)
{
    ed_factory_patterns();sq.active=sq.pending=0;ed_pattern_sync();
    for(unsigned t=0;t<NTRACK;++t)pat[1].len[t]=(uint8_t)length;
    unsigned last_step=length-1,section_key=ED_BLACK[7+last_step/16];
    ed_pattern_open();turn(EN_SELECT,1);
    tap(ED_BLACK[4]);tap(section_key);
    assert(ed_pattern_cursor==1 && ed_selected==4 && ed_bar==last_step/16 && track_len(&pat[1],4)==length);
    unsigned first_pattern=main_on(&pat[0],4,last_step);
    assert(!main_on(&pat[1],4,last_step));

    /* A tap may end before the UI polls the hardware scanner. */
    web_keys(1u<<ED_WHITE[15]);web_keys(0);advance(30);
    assert(main_on(&pat[1],4,last_step) && main_on(&pat[0],4,last_step)==first_pattern);
    advance(30);assert(main_on(&pat[1],4,last_step));

    button(B_OCTUP);assert(sq.active==1 && ed_page==ED_SEQPAGE);
    tap(section_key);turn(EN_ALGO,-1);
    assert(track_len(&pat[1],4)==last_step);
    tap(ED_WHITE[15]);assert(main_on(&pat[1],4,last_step));
    turn(EN_ALGO,1);tap(ED_WHITE[15]);
    assert(track_len(&pat[1],4)==length && !main_on(&pat[1],4,last_step));
}
static void track_lengths(void)
{
 static const unsigned length[ED_NVOICE]={1,5,7,9,11,15};
 uint32_t before[ED_NVOICE];
 assert(!sq.running && ed_page==ED_SEQPAGE && ed_length==64);
 turn(EN_SELECT,20);assert(ed_bar==3);
 turn(EN_SELECT,-20);assert(ed_bar==0 && ed_page==ED_SEQPAGE);
 turn(EN_K3,-3);assert(ed_length==16);
 ed_swing=0;advance(10);
 for(unsigned t=0;t<ED_NVOICE;++t) {
  tap(ED_BLACK[t]);
  for(unsigned step=0;step<64;++step)main_set(&pat[4],t,step,0);
  tap(ED_WHITE[0]);turn(EN_ALGO,(int)length[t]-16);
  for(unsigned voice=0;voice<ED_NVOICE;++voice)assert(pat[4].len[voice]==(voice<=t ? length[voice] : 16));
 }
 assert(pat_ticks()==16*24);
 tap(ED_BLACK[1]);turn(EN_ALGO,20);assert(pat[4].len[1]==16);
 tap(ED_WHITE[9]);assert(main_on(&pat[4],1,9));
 turn(EN_ALGO,-11);assert(pat[4].len[1]==5);
 tap(ED_WHITE[9]);tap(ED_WHITE[10]);assert(main_on(&pat[4],1,9) && !main_on(&pat[4],1,10));
 assert(!lit(14+ED_WHITE[9]) && lit(14+ED_WHITE[0]));
 full_match();
 assert(swap16(web_fb[91*240+39])==ED_PINK);
 assert(swap16(web_fb[91*240+50])==ED_LINE);
 assert(swap16(web_fb[91*240+39+11*9])==ED_GRID_INACTIVE);
 shot("sequencer-sections");
 ed_post(ED_CLEAR,1,0);ed_commands();assert(!main_on(&pat[4],1,0) && main_on(&pat[4],1,9));
 tap(ED_WHITE[0]);turn(EN_ALGO,5);tap(ED_WHITE[9]);assert(!main_on(&pat[4],1,9));
 tap(ED_WHITE[9]);turn(EN_ALGO,-5);assert(pat[4].len[1]==5 && main_on(&pat[4],1,9));
 turn(EN_K3,1);assert(ed_length==32 && pat[4].len[1]==5);turn(EN_K3,-1);
 seq_start(1);memcpy(before,ed_trigger_count,sizeof before);
 for(unsigned step=0;step<33;++step) {
  for(unsigned tick=0;tick<24;++tick)seq_advance(1);
  for(unsigned t=0;t<ED_NVOICE;++t) {
   assert(sq.idx[t]==(int)(step%length[t]));
   assert(ed_trigger_count[t]-before[t]==step/length[t]+1);
  }
  assert(sq.idx[ED_PATTERN_CLOCK]==(int)(step%16));
 }
 /* Confirm a different pattern through the menu, driven at the next master boundary. */
 ed_pattern_open();turn(EN_SELECT,-3);assert(ed_pattern_cursor==1);button(B_OCTUP);
 assert(ed_page==ED_SEQPAGE && sq.active==4 && sq.pending==1);
 while(sq.ptick<16*24)seq_advance(1);
 assert(sq.active==4);
 seq_advance(1);ed_pattern_sync();
 assert(sq.active==1 && ed_bar==0 && ed_length==32);
 for(unsigned t=0;t<ED_NVOICE;++t)assert(sq.idx[t]==0 && pat[1].len[t]==32);
 seq_stop_now();
}
int main(void) {
 web_nor_erase();web_boot();advance(ED_BOOT_HOLD_MS+100);
 ed_menu_open(ED_MENU_LOAD);ed_load_index=0;blink(1);ed_load_index=ED_FACTORY_COUNT;blink(0);
 ed_menu_mode=ED_MENU_SAVE;blink(1);sq.running=1;blink(0);sq.running=0;
 ed_menu_mode=ED_MENU_OVERWRITE;blink(1);ed_menu_mode=0;
 ed_pattern_open();blink(1);ed_delete_ask=1;blink(0);ed_delete_ask=0;ed_copy_ask=2;blink(1);ed_copy_ask=0;
 button(B_SEQ);assert(ed_page==ED_SEQPAGE);blink(0);
 /* Sixteen patterns: + is reachable by SELECT, SEQ still returns home. */
 while(ed_pattern_count<16) {ed_post(ED_NEW_PATTERN,1,0);ed_commands();}sq.active=sq.pending=0;ed_pattern_open();button(B_SEQ);assert(ed_page==ED_SEQPAGE);
 ed_pattern_open();web_enc(EN_SELECT,16);advance(30);assert(ed_pattern_cursor==16 && ed_pattern_page==1 && ed_pattern_count==16);button(B_OCTUP);assert(ed_pattern_count==17 && ed_page==ED_SEQPAGE);
 ed_pattern_open();assert(ed_pattern_page==1);button(B_SEQ);assert(ed_page==ED_PATTERNPAGE && ed_pattern_page==0);button(B_SEQ);assert(ed_pattern_page==1);button(B_HOME);assert(ed_page==ED_SEQPAGE);
 while(ed_pattern_count<32) {ed_post(ED_NEW_PATTERN,1,0);ed_commands();}sq.active=sq.pending=4;ed_pattern_open();
 ed_draw(1);shot("patterns-page-1");button(B_SEQ);assert(ed_pattern_page==1 && ed_pattern_cursor==20);ed_draw(1);shot("patterns-page-2");full_match();
 /* SELECT previews only; selecting P32 queues it without stopping the running pattern. */
 web_enc(EN_SELECT,11);advance(30);assert(ed_pattern_cursor==31 && sq.active==4 && sq.pending==4);sq.load_pending=0;seq_start(1);advance(30);button(B_OCTUP);if(!(ed_page==ED_SEQPAGE && sq.pending==31 && sq.active==4 && sq.running))fprintf(stderr,"p%u active%u pending%u running%u cursor%u\n",ed_page,sq.active,sq.pending,sq.running,ed_pattern_cursor);assert(ed_page==ED_SEQPAGE && sq.pending==31 && sq.active==4 && sq.running);seq_stop_now();
 /* No 33rd pattern, and second-page deletion/copy can address index 31. */
 ed_post(ED_NEW_PATTERN,0,0);ed_commands();assert(ed_pattern_count==32);
 ed_post(ED_COPY_PATTERN,4,31);ed_commands();assert(!memcmp(&pat[4],&pat[31],sizeof pat[4]));
 sq.active=sq.pending=31;ed_pattern_open();button(B_OCTDN);assert(ed_delete_ask==32);blink(0);button(B_OCTDN);assert(ed_pattern_count==31);button(B_HOME);
 /* Four equal sections, playing segment differs from the viewed segment. */
 sq.active=sq.pending=4;ed_pattern_sync();ed_page=ED_SEQPAGE;ed_selected=0;ed_bar=0;
 for(unsigned len=16;len<=64;len+=16) {
  ed_resize_pattern((uint8_t)len);ed_draw(1);
  for(unsigned k=0;k<4;++k) {uint16_t expected=k>=len/16 ? ED_DARK : k==0 ? ED_PINK : RGB(115,123,128);assert(swap16(web_fb[53*240+40+44*k])==expected);}
 }
 sq.running=1;sq.idx[ED_PATTERN_CLOCK]=32;ed_bar=1;ed_draw(1);full_match();
 sq.idx[ED_PATTERN_CLOCK]=48;full_match();assert(swap16(web_fb[53*240+40+44*3])==ED_PINK);sq.running=0;
 assert(!ed_ok_available());
 track_lengths();
 voice_five_last_step(32);
 voice_five_last_step(64);
 puts("PASS: OCT+ bright/dim confirmation states, two 16-cell pages and HOME, 16-pattern + access, SELECT preview/OCT+ downbeat queue/P32 copy/delete, 32-pattern limit, four aligned bars and independent view/play indication, partial/full redraw equality");
 puts("PASS: SELECT pages, ALGO per-voice step lengths, locked dark-grey steps preserve hidden notes, six independent loops cross master boundaries with all tracks shortened, menu switch starts every voice on step 1");
 puts("PASS: P2 V5 steps 32 and 64 catch a brief key press, edit the correct pattern and respect track length");
}
