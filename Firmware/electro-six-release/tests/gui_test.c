#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static unsigned blits,pixels,seen_old_header,seen_sequencer;
static uint16_t saved_frame[240*240];
static void log_text(const char *s)
{
    if(strstr(s,"ELECTRO DRUM") || strstr(s,"STOP BAR") || strstr(s,"RUN BAR"))++seen_old_header;
    if(!strcmp(s,"SEQUENCER"))++seen_sequencer;
}
#define GFX_HOOKS 1
#define GFX_HOOK_TEXT(x0,y0,x1,y1,s,flags) log_text(s)
#define GFX_HOOK_BLIT(x,y,r0) (pixels+=cv_w*(cv_h-(r0)),++blits)
#define GFX_HOOK_BEGIN() ((void)0)
#define GFX_HOOK_PIXELS(n) ((void)0)
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"
static void advance(unsigned ms) {while(ms--)web_render(45);}
static void button(unsigned b) {web_buttons(1u<<b);advance(30);web_buttons(0);advance(30);}
static unsigned hash_region(unsigned x,unsigned y,unsigned w,unsigned h)
{
    unsigned a,b,hash=2166136261u;
    for(b=y;b<y+h;++b)for(a=x;a<x+w;++a)hash=(hash^web_fb[b*240+a])*16777619u;
    return hash;
}
static void shot(const char *name)
{
    unsigned i;char path[96];FILE *f;
    snprintf(path,sizeof path,"build/gui-%s.ppm",name);f=fopen(path,"wb");assert(f);fprintf(f,"P6\n240 240\n255\n");
    for(i=0;i<240*240;++i) {
        uint16_t px=swap16(web_fb[i]);uint8_t rgb[3]={(uint8_t)((px>>11)*255/31),(uint8_t)(((px>>5)&63)*255/63),(uint8_t)((px&31)*255/31)};
        fwrite(rgb,1,3,f);
    }
    fclose(f);
}
static void matches_full_draw(void)
{
    memcpy(saved_frame,web_fb,sizeof saved_frame);ed_draw(1);
    assert(!memcmp(saved_frame,web_fb,sizeof saved_frame));
}
static int led_bit(const uint8_t *mask,unsigned id)
{
    unsigned col,row;
    for(col=0;col<FM1_NCOL;++col)for(row=1;row<5;++row)
        if(FM1_KEYMAP[row][col]==(int)id)return (mask[col]>>row)&1;
    assert(0);return 0;
}
static void function_lights(void)
{
    unsigned i,page,col,row;uint8_t old_page=(uint8_t)ed_page;
    const unsigned buttons[]={B_EDIT,B_EDIT,B_LFO,B_ENV,B_ENV,B_FX,B_FX,B_FX,B_SCL,B_HOME,B_GLO,B_HOME,B_SEQ};
    assert(sizeof buttons/sizeof *buttons==ED_NPAGE);
    for(page=0;page<ED_NPAGE;++page) {
        ed_page=page;ed_leds();
        for(i=0;i<NB;++i) {
            assert(led_bit(fm1_led_dim,panel.btn[i]));
            assert(led_bit(fm1_led,panel.btn[i])==(i==buttons[page]));
        }
        for(col=0;col<FM1_NCOL;++col)for(row=1;row<5;++row)
            if(FM1_KEYMAP[row][col]>=14)assert(!(fm1_led_dim[col]&(1u<<row)));
        for(i=0;i<ED_NVOICE;++i)assert(led_bit(fm1_led,14+ED_BLACK[i])==(i==ed_selected));
        for(i=0;i<16;++i)assert(led_bit(fm1_led,14+ED_WHITE[i])==main_on(&pat[0],ed_selected,ed_bar*16+i));
    }
    sq.running=1;sq.rec=1;ed_leds();assert(led_bit(fm1_led,panel.btn[B_PLAY]) && led_bit(fm1_led,panel.btn[B_REC]));
    sq.running=0;sq.rec=0;ed_leds();assert(!led_bit(fm1_led,panel.btn[B_PLAY]) && !led_bit(fm1_led,panel.btn[B_REC]));
    for(i=0;i<NB;++i) {
        fm1_in.buttons=1u<<panel.btn[i];ed_leds();assert(led_bit(fm1_led,panel.btn[i]));fm1_in.buttons=0;
    }
    ed_menu_mode=ED_MENU_SAVE;ed_leds();assert(led_bit(fm1_led,panel.btn[B_SAVE]));
    ed_menu_mode=ED_MENU_OVERWRITE;ed_leds();assert(led_bit(fm1_led,panel.btn[B_SAVE]));
    ed_menu_mode=ED_MENU_LOAD;ed_leds();assert(!led_bit(fm1_led,panel.btn[B_SAVE]));
    ed_menu_mode=ED_MENU_NONE;ed_page=old_page;ed_leds();
    puts("PASS: all 14 function LEDs glow, active pages/transport/save/held keys bright, voice/step LEDs preserved");
}
static void optimized_updates(void)
{
    unsigned page,k,partial_pixels,old_late=audio_late;
    ed_focus=-1;ed_focus_until=0;
    for(page=0;page<ED_NPAGE;++page) {
        if(page==ED_SEQPAGE || page>=ED_MIXPAGE)continue;
        ed_page=page;ed_draw(1);
        for(k=0;k<4;++k) {
            int p=ed_pages[page][k];uint8_t value;
            if(p<0)continue;
            value=ed_control[ed_selected][p];
            ed_control[ed_selected][p]=value==ed_param_max(p) ? value-1 : value+1;
            ed_draw(0);matches_full_draw();
            ed_control[ed_selected][p]=value;ed_draw(0);matches_full_draw();
        }
    }
    /* Existing focus does not redraw labels or their background on every detent. */
    ed_page=ED_OSC1PAGE;ed_focus_set(ED_FREQ);ed_draw(1);pixels=0;
    ed_control[ed_selected][ED_FREQ]^=1;ed_draw(0);partial_pixels=pixels;
    assert(partial_pixels==59*59+82*15);matches_full_draw();
    ed_control[ed_selected][ED_FREQ]^=1;ed_draw(0);
    ed_focus=-1;ed_focus_until=0;ed_page=ED_SEQPAGE;ed_bar=0;ed_length=64;sq.running=1;
    for(k=0;k<4;++k)sq.idx[k]=0;
    ed_draw(1);for(k=0;k<4;++k)sq.idx[k]=1;
    pixels=0;ed_draw(0);assert(pixels==4*2*9*2);matches_full_draw();
    for(k=0;k<4;++k)sq.idx[k]=35;
    ed_draw(0);matches_full_draw();
    for(k=0;k<4;++k)sq.idx[k]=36;
    pixels=0;ed_draw(0);assert(!pixels);matches_full_draw();
    pat[0].main[0][0]^=1;ed_draw(0);matches_full_draw();pat[0].main[0][0]^=1;
    ed_bar=2;ed_draw(0);matches_full_draw();sq.running=0;ed_draw(0);matches_full_draw();
    ed_page=ED_LEVELPAGE;ed_draw(1);audio_late=old_late+7;ed_draw(0);assert(ed_meter_values[2]==old_late);
    fm1_ms+=199;ed_draw(0);assert(ed_meter_values[2]==old_late);
    fm1_ms++;ed_draw(0);assert(ed_meter_values[2]==old_late+7);matches_full_draw();
    audio_late=old_late;ed_draw(1);shot("level");
    printf("PASS: partial/full framebuffer equality for every control, focus, step edits, play/stop and offscreen bars; knob %u vs 9180 pixels; four-row playhead 144 vs 21600 pixels; diagnostics 5 Hz\n",partial_pixels);
}
int main(void)
{
    unsigned before,quiet,normal,active,i;uint8_t controls[sizeof ed_control];uint32_t writes;
    web_nor_erase();web_boot();shot("boot");
    assert(swap16(web_fb[0])==RGB(16,20,22));
    assert(hash_region(16,103,208,17)!=hash_region(16,50,208,17));
    advance(1200);assert(!seen_sequencer);
    advance(ED_BOOT_HOLD_MS-1000);assert(ed_page==ED_SEQPAGE && seen_sequencer);
    button(B_EDIT);assert(ed_page==ED_OSC1PAGE);writes=web_flash_writes;shot("osc");
    quiet=blits;advance(200);assert(quiet==blits);
    web_enc(EN_K2,1);advance(30);active=hash_region(126,48,102,90);shot("focus");
    advance(700);normal=hash_region(126,48,102,90);assert(active!=normal);
    before=blits;advance(200);assert(blits==before); /* focus expiry draws once, then sleeps */
    button(B_ENV);ed_control[0][ED_ATTACK]=32;ed_control[0][ED_DECAY]=64;advance(30);shot("env");
    before=hash_region(12,48,216,99);web_enc(EN_K1,40);advance(30);
    assert(hash_region(12,48,216,99)!=before);
    ed_control[0][ED_ATTACK]=ed_control[0][ED_DECAY]=127;advance(30);shot("env-long");
    assert(ed_env_window(500,2000)==3200 && ed_env_window(31,511)==800);
    web_enc(EN_K4,1);advance(30);shot("env-linear");
    button(B_EDIT);assert(ed_page==ED_OSC1PAGE);button(B_EDIT);assert(ed_page==ED_OSC2PAGE);
    button(B_EDIT);assert(ed_page==ED_OSC1PAGE);
    button(B_ENV);assert(ed_page==ED_ENV1PAGE);button(B_ENV);assert(ed_page==ED_ENV2PAGE);
    button(B_ENV);assert(ed_page==ED_ENV1PAGE);
    button(B_FX);assert(ed_page==ED_DRIVEPAGE);button(B_FX);assert(ed_page==ED_CRUSHPAGE);
    web_enc(EN_K1,-8);web_enc(EN_K2,-30);web_enc(EN_K3,35);advance(30);shot("crush");
    button(B_FX);assert(ed_page==ED_EQPAGE);shot("eq");button(B_FX);assert(ed_page==ED_DRIVEPAGE);
    button(B_SCL);assert(ed_page==ED_FILTERPAGE);ed_control[0][ED_FILTER_SOURCE]=0;
    for(i=1;i<3;++i) {web_enc(EN_K4,1);advance(30);assert(ed_control[0][ED_FILTER_SOURCE]==i);}
    shot("filter-all");
    button(B_LFO);web_enc(EN_K4,127);advance(30);assert(ed_control[0][ED_SYNC]==127);shot("sync");
    {
        uint8_t master=ed_master,volume=ed_control[0][ED_VOLUME];
        button(B_GLO);web_enc(EN_K1,-10);advance(30);assert(ed_control[0][ED_MIDI_CHANNEL]==0 && ed_control[0][ED_VOLUME]==volume && ed_master==master);
        web_enc(EN_K1,9);web_enc(EN_ALGO,-1);advance(30);assert(ed_control[0][ED_VOLUME]==volume-2 && ed_master==master);web_enc(EN_ALGO,1);advance(30);
    }
    button(B_SEQ);shot("patterns");button(B_SEQ);shot("seq");assert(seen_sequencer);
    ed_length=64;web_keys(1u<<ED_BLACK[8]);advance(20);web_keys(0);advance(20);shot("seq-32");assert(ed_bar==1);
    memcpy(controls,(const void *)ed_control,sizeof controls);
    web_enc(EN_PRESET,1);advance(30);assert(ed_menu_mode==ED_MENU_LOAD);
    shot("presets-first");web_enc(EN_SELECT,4);advance(30);shot("presets");
    assert(ed_load_index==4 && ed_list_top(4,36)==2);
    assert(swap16(web_fb[120*240+15])==ED_PINK);
    for(i=5;i<36;++i) {web_enc(EN_SELECT,1);advance(30);}
    shot("presets-users");assert(ed_load_index==35 && ed_list_top(35,36)==31);
    assert(!memcmp(controls,(const void *)ed_control,sizeof controls));
    button(B_OCTUP);assert(ed_menu_mode==ED_MENU_LOAD); /* empty slot does not load */
    button(B_OCTDN);assert(!ed_menu_mode && ed_bar==1);
    button(B_SAVE);shot("save");assert(ed_menu_mode==ED_MENU_SAVE);button(B_OCTDN);
    assert(web_flash_writes==writes && !seen_old_header);
    function_lights();
    optimized_updates();
    /* RLE image restore may use partial strips, never a new framebuffer. */
    ed_gui_frame();ed_gui_begin(0,60,240,60);
    for(i=0;i<240*60;++i)assert(cv_px[i]==web_fb[240*60+i]);
    puts("PASS: GUI splash, idle/focus expiry, envelope updates/adaptive scale, headers, 36-slot scrolling/selection, empty/cancel, row-RLE restore, no flash writes");
    return 0;
}
