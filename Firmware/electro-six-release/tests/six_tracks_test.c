#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"
static uint16_t frame[240*240];
static void advance(unsigned ms) {while(ms--)web_render(45);}
static void button(unsigned b) {web_buttons(1u<<b);advance(30);web_buttons(0);advance(30);}
static void tap(unsigned k) {web_keys(1u<<k);advance(20);web_keys(0);advance(20);}
static void full_match(void) {fm1_ms+=101;ed_draw(0);memcpy(frame,web_fb,sizeof frame);ed_draw(1);if(memcmp(frame,web_fb,sizeof frame)) {for(unsigned i=0;i<240*240;++i)if(frame[i]!=web_fb[i]) {fprintf(stderr,"partial p%u v%u mute%u solo%u at %u,%u\n",ed_page,ed_selected,sq.muted,sq.solo,i%240,i/240);break;}assert(0);}}
static void shot(const char *name) {
 char path[100];snprintf(path,sizeof path,"build/%s.ppm",name);FILE *f=fopen(path,"wb");assert(f);fprintf(f,"P6\n240 240\n255\n");
 for(unsigned i=0;i<240*240;++i) {uint16_t c=swap16(web_fb[i]);uint8_t rgb[3]={(uint8_t)((c>>11)*255/31),(uint8_t)(((c>>5)&63)*255/63),(uint8_t)((c&31)*255/31)};fwrite(rgb,1,3,f);}fclose(f);
}
static void page(unsigned p) {ed_page=p;ed_menu_mode=0;ed_draw(1);}
int main(void) {
 unsigned t,v,n,writes;int32_t out[2*BLOCK];
 web_nor_erase();web_boot();shot("boot");advance(ED_BOOT_HOLD_MS+100);writes=web_flash_writes;
 assert(ED_NVOICE==6 && ED_GROUP_VOICES==3 && sq.muted==64 && ed_pattern_count==12);
 assert((const void *)ed_wavetable_audio==(const void *)ed_wavetable_ram);
 assert(!memcmp(ed_wavetable_audio,ed_wavetable,sizeof ed_wavetable));
 assert(!memcmp(ed_env_audio,ed_env,sizeof ed_env));
 assert(!memcmp(ed_ratio_audio,ed_ratio,sizeof ed_ratio));
 assert(!memcmp(ed_tanh_audio,ed_tanh,sizeof ed_tanh));
 assert(ed_ladder_eco_requested);
 for(t=0;t<6;++t)assert(ed_voices[t].ladder_eco);
 assert(ed_voices[3].ladder_active);
 assert(ed_voices[3].ladder_config.alpha==ed_ladder_eco_calibration[ed_control[3][ED_CUTOFF]][0]);
 page(ED_EQPAGE);ed_selected=5;ed_control[5][ED_STEREO2]=1;
 ed_control[5][ED_PAN]=61;web_enc(EN_K3,12);advance(30);assert(ed_control[5][ED_STEREO2]==1 && ed_control[5][ED_PAN]==61);
 web_enc(EN_K4,1);advance(30);assert(ed_control[5][ED_PAN]==64);
 ed_control[5][ED_PAN]=67;web_enc(EN_K4,-2);advance(30);assert(ed_control[5][ED_PAN]==60);
 ed_control[5][ED_EQ_GAIN]=38;web_enc(EN_K2,1);advance(30);assert(ed_control[5][ED_EQ_GAIN]==40);
 ed_control[5][ED_STEREO2]=0;
 assert(ED_NPAGE==17);page(ED_SEQPAGE);button(B_FX);assert(ed_page==ED_DRIVEPAGE);button(B_FX);assert(ed_page==ED_CRUSHPAGE);button(B_FX);assert(ed_page==ED_EQPAGE);
 const unsigned sound_pages[]={ED_DRIVEPAGE,ED_CRUSHPAGE,ED_EQPAGE,ED_FILTERPAGE,ED_FILTERMODELPAGE,ED_OSC1PAGE,ED_OSC2PAGE,ED_MODPAGE};
 page(ED_DRIVEPAGE);for(unsigned turn=0;turn<16;++turn) {web_enc(EN_SELECT,1);advance(30);assert(ed_page==sound_pages[(turn+1)%8]);}
 button(B_SCL);assert(ed_page==ED_FILTERPAGE);button(B_SCL);assert(ed_page==ED_FILTERMODELPAGE);
 ed_selected=5;web_enc(EN_K2,1);web_enc(EN_K3,16);advance(30);
 assert(ed_control[5][ED_FILTER_SLOPE]==0 && ed_control[5][ED_FILTER_DRIVE]==0);
 web_enc(EN_K1,1);web_enc(EN_K2,1);web_enc(EN_K3,16);advance(30);full_match();
 assert(ed_control[5][ED_FILTER_MODEL]==ED_LADDER && ed_control[5][ED_FILTER_SLOPE]==1 && ed_control[5][ED_FILTER_DRIVE]==64);
 assert(ed_control[0][ED_FILTER_MODEL]==ed_factory[0].voice[0][ED_FILTER_MODEL]);button(B_SCL);assert(ed_page==ED_FILTERPAGE);
 ed_control[5][ED_CUTOFF]=0;web_enc(EN_K2,31);advance(30);assert(ed_control[5][ED_CUTOFF]==124);
 web_enc(EN_K2,1);advance(30);assert(ed_control[5][ED_CUTOFF]==127);
 web_enc(EN_K2,-31);advance(30);assert(ed_control[5][ED_CUTOFF]==3);
 web_enc(EN_K2,-1);advance(30);assert(ed_control[5][ED_CUTOFF]==0);
 ed_control[5][ED_RESONANCE]=60;web_enc(EN_K3,1);advance(30);assert(ed_control[5][ED_RESONANCE]==64);
 page(ED_DRIVEPAGE);ed_selected=5;ed_control[5][ED_DRIVE_TYPE]=0;ed_control[5][ED_DRIVE]=60;ed_control[5][ED_MIX]=60;
 web_enc(EN_K1,1);web_enc(EN_K2,1);web_enc(EN_K3,1);advance(30);
 assert(ed_control[5][ED_DRIVE_TYPE]==1 && ed_control[5][ED_DRIVE]==64 && ed_control[5][ED_MIX]==64);
 page(ED_CRUSHPAGE);ed_control[5][ED_CRUSH_BITS]=10;ed_control[5][ED_CRUSH_RATE]=60;ed_control[5][ED_CRUSH_MIX]=60;
 web_enc(EN_K1,1);web_enc(EN_K2,1);web_enc(EN_K3,1);advance(30);
 assert(ed_control[5][ED_CRUSH_BITS]==11 && ed_control[5][ED_CRUSH_RATE]==64 && ed_control[5][ED_CRUSH_MIX]==64);
 page(ED_OSC1PAGE);
 ed_control[5][ED_WAVE]=ED_SINE;
 ed_control[5][ED_WT_POSITION]=ed_control[5][ED_WT_POSITION2]=0;
 ed_control[5][ED_WT_ATTACK2]=0;ed_control[5][ED_WT_DECAY2]=34;
 ed_control[5][ED_WT_CURVE2]=3;ed_control[5][ED_WT_DEPTH]=ed_control[5][ED_WT_DEPTH2]=64;
 ed_control[5][ED_VOLUME]=60;web_enc(EN_ALGO,1);advance(30);assert(ed_control[5][ED_VOLUME]==64);
 shot("wavetable-static");
 ed_control[5][ED_WAVE]=ED_VOWEL;web_enc(EN_K1,1);advance(30);
 assert(ed_control[5][ED_WAVE]==ED_WAVETABLE);full_match();
 web_enc(EN_K1,1);advance(30);assert(ed_control[5][ED_WAVE]==ED_WT_SNAP);full_match();
 memcpy(frame,web_fb,sizeof frame);
 web_enc(EN_ALGO,11);advance(30);assert(ed_control[5][ED_WT_POSITION]==44 && ed_control[5][ED_VOLUME]==64);
 assert(memcmp(frame+64*240,web_fb+64*240,17*240*sizeof frame[0]));full_match();shot("wavetable-osc1");
 button(B_EDIT);assert(ed_page==ED_OSC2PAGE);ed_control[5][ED_WAVE2]=ED_VOWEL;
 web_enc(EN_K1,3);advance(30);web_enc(EN_ALGO,21);advance(30);
 assert(ed_control[5][ED_WAVE2]==ED_WT_METAL && ed_control[5][ED_WT_POSITION2]==84);
 assert(ed_control[5][ED_WAVE]==ED_WT_SNAP);
 assert(ed_control[5][ED_WT_POSITION]==44 && ed_control[4][ED_WT_POSITION2]==ed_factory[0].voice[4][ED_WT_POSITION2]);
 full_match();shot("wavetable-osc2");
 web_enc(EN_K1,1);advance(30);
 assert(ed_control[5][ED_WAVE2]==ED_WT_LASER && ed_control[5][ED_WT_POSITION2]==84);full_match();
 web_enc(EN_K1,-4);advance(30);assert(ed_control[5][ED_WAVE2]==ED_VOWEL);full_match();

 button(B_ENV);assert(ed_page==ED_ENV2PAGE);
 button(B_ENV);assert(ed_page==ED_WTENV2PAGE);
 web_enc(EN_K1,1);web_enc(EN_K2,1);web_enc(EN_K3,1);web_enc(EN_K4,-16);advance(30);
 assert(ed_control[5][ED_WT_ATTACK2]==4 && ed_control[5][ED_WT_DECAY2]==38);
 assert(ed_control[5][ED_WT_CURVE2]==4 && ed_control[5][ED_WT_DEPTH2]==0);
 assert(ed_control[5][ED_WT_DEPTH]==64 && ed_control[5][ED_ATTACK2]==ed_factory[0].voice[5][ED_ATTACK2]);
 full_match();shot("wavetable-env2");
 web_enc(EN_SELECT,-1);advance(30);assert(ed_page==ED_WTENV1PAGE);
 ed_control[5][ED_WAVE]=ED_WAVETABLE;ed_control[5][ED_WT_POSITION]=0;
 web_enc(EN_K4,16);advance(30);assert(ed_control[5][ED_WT_DEPTH]==128);
 full_match();shot("wavetable-env1");
 button(B_ENV);assert(ed_page==ED_ENV1PAGE);
 web_enc(EN_SELECT,1);advance(30);assert(ed_page==ED_ENV2PAGE);
 web_enc(EN_SELECT,-1);advance(30);assert(ed_page==ED_ENV1PAGE);
 button(B_EDIT);assert(ed_page==ED_OSC1PAGE);
 advance(50);assert(ed_drawn_wt_morph==0);
 ed_post(ED_AUDITION,5,0);advance(60);full_match();
 assert(ed_drawn_wt_morph>0 && ed_drawn_wt_morph<ED_WT_END);
 advance(200);full_match();assert(ed_drawn_wt_morph==0);
 button(B_GLO);assert(ed_page==ED_LEVELPAGE && ed_ladder_eco_requested);
 audio_max_us=3077;fm1_ms+=201;ed_draw(0);assert(ed_meter_values[1]==106);
 web_enc(EN_K3,1);advance(30);full_match();
 assert(!ed_ladder_eco_requested && audio_max_us==0 && !ed_meter_values[1] && ed_voices[5].ladder_eco);
 tap(ED_BLACK[5]);assert(!ed_voices[5].ladder_eco && ed_voices[5].ladder_active);
 assert(ed_voices[5].ladder_config.alpha==ed_ladder_calibration[ed_control[5][ED_CUTOFF]][0]);
 web_enc(EN_K3,-1);advance(30);full_match();
 assert(ed_ladder_eco_requested && !ed_voices[5].ladder_eco);
 ed_midi(0x90|ed_control[5][ED_MIDI_CHANNEL],ED_NOTES[5],100);
 assert(ed_voices[5].ladder_eco);
 assert(ed_voices[5].ladder_config.alpha==ed_ladder_eco_calibration[ed_control[5][ED_CUTOFF]][0]);
 button(B_GLO);assert(ed_page==ED_RANDOMPAGE);button(B_GLO);assert(ed_page==ED_LEVELPAGE);
 puts("PASS: Ladder ECO coefficients loaded at boot; GLO K3 switches at retrigger via keys and MIDI, resets CPU PEAK and keeps RANDOM on second press");
 puts("PASS: shared RAM copies of wavetable, envelope, pitch ratio and overdrive tables");
 ed_control[5][ED_MIDI_CHANNEL]=9;ed_control[5][ED_TUNE]=12;
 web_enc(EN_K1,1);web_enc(EN_K2,1);advance(30);
 assert(ed_control[5][ED_MIDI_CHANNEL]==10 && ed_control[5][ED_TUNE]==13);
 page(ED_SEQPAGE);ed_bpm=120;ed_swing=0;ed_master=127;
 web_enc(EN_K1,1);web_enc(EN_K2,1);web_enc(EN_K4,-1);advance(30);
 assert(ed_bpm==124 && ed_swing==4 && ed_master==123);
 ed_bpm=120;ed_swing=0;ed_master=127;

 for(t=0;t<6;++t) {n=ed_trigger_count[t];tap(ED_BLACK[t]);assert(ed_selected==t && ed_trigger_count[t]==n+1);page(ED_OSC1PAGE);n=ed_control[t][ED_FREQ];web_enc(EN_K2,1);advance(30);assert(ed_control[t][ED_FREQ]==n+4);}
 page(ED_SEQPAGE);button(B_PLAY);
 for(t=0;t<6;++t)for(n=0;n<64;++n)main_set(&pat[0],t,n,0);
 advance(100);
 for(t=0;t<6;++t) {n=ed_trigger_count[t];tap(ED_BLACK[t]);assert(ed_selected==t && ed_trigger_count[t]==n);}
 button(B_PLAY);assert(!sq.running);
 for(t=0;t<6;++t)ed_control[t][ED_MIDI_CHANNEL]=9;
 for(n=0;n<128;++n) {uint32_t before[6];memcpy(before,ed_trigger_count,sizeof before);ed_midi(0x99,n,100);for(t=0;t<6;++t)assert(ed_trigger_count[t]==before[t]+(n>=36+12*t && n<48+12*t));}
 for(t=0;t<6;++t)ed_control[t][ED_MIDI_CHANNEL]=(uint8_t)t;
 for(t=0;t<6;++t)for(n=0;n<128;++n) {uint32_t before[6];memcpy(before,ed_trigger_count,sizeof before);ed_midi(0x90|t,n,100);for(v=0;v<6;++v)assert(ed_trigger_count[v]==before[v]+(v==t));}
 ed_control[1][ED_MIDI_CHANNEL]=ed_control[5][ED_MIDI_CHANNEL]=7;
 for(n=0;n<128;++n) {uint32_t before[6];memcpy(before,ed_trigger_count,sizeof before);ed_midi(0x97,n,100);for(t=0;t<6;++t)assert(ed_trigger_count[t]==before[t]+((t==1 || t==5) && n>=36+12*t && n<48+12*t));}
 page(ED_MIXPAGE);ed_selected=0;
 for(t=0;t<4;++t) {ed_control[t][ED_VOLUME]=70;web_enc(EN_K1+t,1);}advance(30);for(t=0;t<4;++t)assert(ed_control[t][ED_VOLUME]==74);
 ed_selected=4;ed_control[4][ED_VOLUME]=ed_control[5][ED_VOLUME]=70;
 for(t=0;t<4;++t)web_enc(EN_K1+t,1);advance(30);assert(ed_control[4][ED_VOLUME]==74 && ed_control[5][ED_VOLUME]==74 && ed_control[2][ED_VOLUME]==74);
 web_enc(EN_SELECT,1);advance(30);assert(ed_selected==5);web_enc(EN_SELECT,1);advance(30);assert(ed_selected==0);web_enc(EN_SELECT,-1);advance(30);assert(ed_selected==5);
 for(t=0;t<6;++t) {
  ed_selected=(uint8_t)t;sq.muted=ED_HIDDEN_MASK;sq.solo=0;
  button(B_OCTUP);assert(sq.solo==(1u<<t));button(B_OCTDN);assert(!sq.solo && sq.muted==(ED_HIDDEN_MASK|(1u<<t)));button(B_OCTUP);assert(sq.solo==(1u<<t) && sq.muted==ED_HIDDEN_MASK);full_match();
 }
 sq.solo=0;sq.muted=ED_HIDDEN_MASK;ed_selected=5;full_match();shot("six-mixer");
 page(ED_SEQPAGE);web_enc(EN_K3,3);advance(30);web_enc(EN_SELECT,3);advance(30);assert(ed_bar==3);
 for(t=0;t<6;++t) {tap(ED_BLACK[t]);unsigned mask=pat[0].main[t][3];tap(ED_WHITE[t]);assert(pat[0].main[t][3]==(mask^(1u<<t)));full_match();}
 shot("six-sequencer");button(B_PLAY);for(n=0;n<120;++n) {advance(15);full_match();}button(B_PLAY);
 ed_pattern_open();web_enc(EN_SELECT,1);advance(30);assert(sq.active==0 && sq.pending==0 && ed_pattern_cursor==1);
 ed_selected=5;tap(ED_BLACK[8]);n=pat[1].main[5][1];tap(ED_WHITE[8]);assert(pat[1].main[5][1]==(n^256u));
 button(B_OCTUP);assert(ed_page==ED_SEQPAGE && sq.active==1);
 ed_pattern_open();ed_pattern_cursor=ed_pattern_count;button(B_OCTUP);assert(ed_pattern_count==13 && !memcmp(&pat[12],&pat[1],sizeof(pattern_t)));
 ed_pattern_open();ed_pattern_cursor=1;ed_pattern_source=12;ed_copy_armed=1;button(B_OCTUP);assert(ed_copy_ask==2);button(B_OCTDN);assert(!ed_copy_ask);
 ed_copy_armed=1;button(B_OCTUP);button(B_OCTUP);assert(!memcmp(&pat[1],&pat[12],sizeof(pattern_t)));
 button(B_OCTDN);assert(ed_delete_ask==2);button(B_OCTUP);assert(!ed_delete_ask);button(B_OCTDN);button(B_OCTDN);assert(ed_pattern_count==12);
 button(B_SEQ);assert(ed_page==ED_SEQPAGE);
 seq_start(1);for(v=0;v<20;++v)ed_render(out);ed_post(ED_PATTERN,0,(sq.active+1)%ed_pattern_count);ed_render(out);assert(sq.pending!=sq.active && sq.running && !out_hush);
 n=sq.pending;for(v=0;v<7000 && sq.active!=n;++v)ed_render(out);assert(sq.active==n && sq.running && !out_hush);seq_stop_now();
 for(t=0;t<6;++t) {memcpy((void *)ed_control[t],ed_factory[3].voice[t],ED_NPARAM);ed_control[t][ED_DECAY]=ed_control[t][ED_DECAY2]=127;ed_control[t][ED_STEREO2]=1;ed_control[t][ED_FILTER_TYPE]=1;ed_control[t][ED_RESONANCE]=110;ed_control[t][ED_EQ_GAIN]=65;ed_control[t][ED_DRIVE]=100;ed_control[t][ED_MIX]=127;ed_control[t][ED_CRUSH_MIX]=64;ed_control[t][ED_FILTER_MODEL]=ED_LADDER;ed_control[t][ED_FILTER_SLOPE]=(uint8_t)(t&1);ed_control[t][ED_FILTER_DRIVE]=127;}
 for(n=0;n<2500;++n) {
  if(n%80==0)for(t=0;t<6;++t) {
   if(n>=1280) {
    ed_control[t][ED_WAVE]=(uint8_t)(ED_WAVETABLE+t%ED_WT_BANKS);
    ed_control[t][ED_WAVE2]=(uint8_t)(ED_WAVETABLE+(t+1)%ED_WT_BANKS);
    ed_control[t][ED_LEVEL]=ed_control[t][ED_LEVEL2]=100;
    ed_control[t][ED_WT_POSITION]=(uint8_t)((n/80*7+t*16)%128);
    ed_control[t][ED_WT_POSITION2]=(uint8_t)(127-ed_control[t][ED_WT_POSITION]);
    ed_control[t][ED_WT_DEPTH]=128;ed_control[t][ED_WT_DEPTH2]=0;
    ed_control[t][ED_WT_ATTACK2]=38;
   }
   ed_post(ED_AUDITION,t,0);
  }
  ed_render(out);
  for(v=0;v<2*BLOCK;++v)assert(out[v]>=-32767 && out[v]<=32767);
 }
 page(ED_MIXPAGE);advance(30);shot("six-mixer-active");
 for(unsigned p=0;p<ED_NPAGE;++p) {page(p);for(t=0;t<6;++t) {ed_selected=(uint8_t)t;ed_draw(0);full_match();}char name[32];snprintf(name,sizeof name,"screen-%u",p);shot(name);}
 page(ED_LEVELPAGE);shot("six-glo");ed_pattern_open();ed_draw(1);shot("six-patterns");assert(web_flash_writes==writes);
 puts("PASS: independent voices, MIDI split, mixer, pattern navigation, six-voice Ladder stress and sound-page redraws");
 puts("PASS: four-unit sound, mixer and sequencer edits, 32-detent cutoff travel, exact bipolar center, endpoints and one-step discrete controls");
 puts("PASS: both OSC pages show independent ALGO positions and redraw correctly; six voices render two wavetables each with Ladder and FX active");
 puts("PASS: SELECT switches envelope oscillators, ENV switches destinations, depth and timing edit independently, preview follows the playing envelope");
}
