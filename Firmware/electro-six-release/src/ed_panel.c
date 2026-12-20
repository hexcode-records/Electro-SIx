/* SPDX-License-Identifier: GPL-3.0-only */
#include "ed_graphics.c"
static int32_t ed_focus=-1;
static uint32_t ed_focus_until;
static void ed_focus_set(int32_t parameter) {ed_focus=parameter;ed_focus_until=fm1_ms+650u;}
static uint8_t ed_octdn_pending,ed_octdn_used;
static uint8_t ed_drawn_pattern=255,ed_drawn_pending=255;
static uint32_t ed_drawn_page=UINT32_MAX,ed_drawn_voice=UINT32_MAX,ed_drawn_status=UINT32_MAX;
static uint32_t ed_drawn_values[4],ed_grid_cache[ED_NVOICE];
static uint8_t ed_drawn_wt_position,ed_drawn_wt_focus;
static uint16_t ed_drawn_wt_morph;
static uint32_t ed_wt_curve_ms;
static uint8_t ed_grid_length_cache[ED_NVOICE],ed_drawn_track_length;
#define ED_GRID_INACTIVE RGB(32,36,38)
/* Diagnostic reads are throttled; controls and step input keep their normal response. */
static uint32_t ed_meter_ms,ed_meter_values[3];
static uint8_t ed_meter_two,ed_drawn_two;
static uint8_t ed_drawn_ladder_eco;
static uint32_t ed_drawn_cpu_avg;
static void ed_meters_sample(void)
{
    ed_meter_values[0]=cpu_q8*100u/256u;
    ed_meter_values[1]=audio_max_us*100u/(HALF_FRAMES*1000000u/FS);
    ed_meter_values[2]=audio_late;
    ed_meter_two=ed_two_cores;ed_meter_ms=fm1_ms;
}
static const uint8_t ED_WHITE[16]={0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26};
static const uint8_t ED_BLACK[11]={1,3,5,8,10,13,15,17,20,22,25};
enum {ED_OSC1PAGE,ED_OSC2PAGE,ED_MODPAGE,ED_ENV1PAGE,ED_ENV2PAGE,
      ED_DRIVEPAGE,ED_CRUSHPAGE,ED_EQPAGE,ED_FILTERPAGE,ED_SEQPAGE,ED_LEVELPAGE,ED_MIXPAGE,ED_PATTERNPAGE,
      ED_FILTERMODELPAGE,ED_WTENV1PAGE,ED_WTENV2PAGE,ED_RANDOMPAGE,ED_NPAGE};
static uint32_t ed_page=ED_SEQPAGE;
static const char *const ed_titles[]={"EDIT / OSC 1","EDIT / OSC 2","MODULATION",
    "OSC 1 / AMP ENV","OSC 2 / AMP ENV","FX / DRIVE","FX / CRUSH","FX / EQ + PAN","SCL / FILTER",
    "SEQUENCER","MIDI / CPU","MIXER","PATTERNS","SCL / MODEL","OSC 1 / WT ENV","OSC 2 / WT ENV","RANDOM"};
static const int8_t ed_pages[ED_NPAGE][4]={
    {ED_WAVE,ED_FREQ,ED_LEVEL,ED_PITCH},{ED_WAVE2,ED_FREQ2,ED_LEVEL2,ED_PITCH2},
    {ED_FM,ED_FMENV,ED_RING,ED_SYNC},{ED_ATTACK,ED_DECAY,ED_CURVE,ED_SHAPE},
    {ED_ATTACK2,ED_DECAY2,ED_CURVE2,ED_SHAPE2},
    {ED_DRIVE_TYPE,ED_DRIVE,ED_MIX,ED_VOLUME},{ED_CRUSH_BITS,ED_CRUSH_RATE,ED_CRUSH_MIX,-1},
    {ED_EQ_FREQ,ED_EQ_GAIN,-1,ED_PAN},
    {ED_FILTER_TYPE,ED_CUTOFF,ED_RESONANCE,ED_FILTER_SOURCE},{-1,-1,-1,-1},{ED_MIDI_CHANNEL,ED_TUNE,-3,-4},{ED_VOLUME,ED_VOLUME,ED_VOLUME,ED_VOLUME},{-1,-1,-1,-1},
    {ED_FILTER_MODEL,ED_FILTER_SLOPE,ED_FILTER_DRIVE,-1},
    {ED_WT_ATTACK,ED_WT_DECAY,ED_WT_CURVE,ED_WT_DEPTH},
    {ED_WT_ATTACK2,ED_WT_DECAY2,ED_WT_CURVE2,ED_WT_DEPTH2},{-1,-1,-1,-1}
};
static const char *const ed_labels[ED_NPARAM]={
    "WAVE","FREQ / RATE","LEVEL","PITCH ENV","ATTACK","DECAY","CURVE","SHAPE",
    "WAVE","FREQ / RATE","LEVEL","PITCH ENV","ATTACK","DECAY","CURVE","SHAPE",
    "FM 2 > 1","ENV 2 > FM","RING MIX","GAIN","DRIVE MIX","VOLUME",
    "FILTER TYPE","CUTOFF Hz","RESONANCE","FILTER SOURCE","","DRIVE TYPE","EQ FREQ Hz","EQ GAIN dB","PAN",
    "BIT","kHz","CRUSH MIX","MIDI CH","TUNE","MODEL","SLOPE","FILTER DRIVE","SYNC 1 > 2",
    "POSITION","POSITION",
    "ATTACK","DECAY","CURVE","DEPTH","ATTACK","DECAY","CURVE","DEPTH"
};
static uint8_t ed_delete_ask,ed_copy_armed,ed_copy_ask,ed_copy_from;
static uint8_t ed_pattern_source,ed_pattern_cursor,ed_pattern_page;
static uint8_t ed_random_all,ed_random_wide,ed_random_result;
static uint8_t ed_drawn_section=255;
static const char *const ed_wave_names[ED_NWAVE]={
    "SINE","TRI","SAW","PULSE","NOISE","S&H","PULSE25","TRI 2","VOWEL",
    "WT BODY","WT SNAP","WT METAL","WT LASER","WT RIM","WT TOM"
};
static int ed_osc_page(void) {return ed_page==ED_OSC1PAGE || ed_page==ED_OSC2PAGE;}
static uint32_t ed_position_param(void) {return ed_page==ED_OSC1PAGE ? ED_WT_POSITION : ED_WT_POSITION2;}
static int ed_wt_env_page(void) {return ed_page==ED_WTENV1PAGE || ed_page==ED_WTENV2PAGE;}
static int ed_env_page(void) {return ed_page==ED_ENV1PAGE || ed_page==ED_ENV2PAGE || ed_wt_env_page();}
static int ed_second_env(void) {return ed_page==ED_ENV2PAGE || ed_page==ED_WTENV2PAGE;}
static uint32_t ed_env_target(int wavetable,int second)
{
    return (wavetable ? ED_WTENV1PAGE : ED_ENV1PAGE)+(uint32_t)second;
}
static uint32_t ed_preview_pattern(void)
{
    return ed_page==ED_PATTERNPAGE && ed_pattern_cursor<ed_pattern_count ? ed_pattern_cursor : sq.active;
}
static void ed_pattern_open(void)
{
    ed_delete_ask=ed_copy_armed=ed_copy_ask=0;
    ed_pattern_cursor=sq.pending;ed_pattern_source=sq.active;ed_pattern_page=ed_pattern_cursor/16u;ed_page=ED_PATTERNPAGE;
    ed_octdn_pending=0;
}
static void ed_panel_boot(void) {ed_page=ED_SEQPAGE;}
enum {ED_MENU_NONE,ED_MENU_LOAD,ED_MENU_SAVE,ED_MENU_OVERWRITE};
static uint8_t ed_menu_mode,ed_menu_dirty,ed_force_redraw,ed_save_slot;
static uint32_t ed_load_index;
static const char *ed_menu_notice="";
static void ed_menu_open(uint8_t mode)
{
    ed_delete_ask=ed_copy_ask=ed_copy_armed=0;
    ed_octdn_pending=0;ed_store_scan();ed_menu_mode=mode;ed_menu_dirty=1;ed_force_redraw=1;ed_menu_notice="";
}
static void ed_menu_close(void)
{
    ed_menu_mode=0;ed_force_redraw=1;ed_menu_notice="";
}
static void ed_menu_input(uint32_t press,int32_t preset,int32_t select)
{
    int32_t step=preset+select,value;
    if(press&(1u<<panel.btn[B_HOME])) {ed_menu_close();ed_page=ED_SEQPAGE;return;}
    if(press&(1u<<panel.btn[B_OCTDN])) {ed_menu_close();return;}
    if(press&(1u<<panel.btn[B_PLAY]))ed_post(ED_TRANSPORT,0,0);
    if(press&(1u<<panel.btn[B_SAVE]))ed_menu_open(ED_MENU_SAVE);
    if(step) {
        if(ed_menu_mode==ED_MENU_LOAD) {
            value=(int32_t)ed_load_index+step;
            ed_load_index=(uint32_t)(value<0 ? 0 : value>=(int32_t)(ED_FACTORY_COUNT+ED_USER_KITS) ? ED_FACTORY_COUNT+ED_USER_KITS-1 : value);
        } else {
            value=(int32_t)ed_save_slot+step;ed_save_slot=(uint8_t)(value<0 ? 0 : value>=16 ? 15 : value);
            ed_menu_mode=ED_MENU_SAVE;
        }
        ed_menu_notice="";ed_menu_dirty=1;
    }
    if(press&(1u<<panel.btn[B_OCTUP])) {
        if(ed_menu_mode==ED_MENU_LOAD) {
            int rc=ed_kit_load(ed_load_index);
            if(!rc)ed_menu_close();
            else {ed_menu_notice=rc==-3 ? "EMPTY USER SLOT" : "LOAD BUSY";ed_menu_dirty=1;}
        } else if(ed_menu_mode==ED_MENU_SAVE && ed_user_exists(ed_save_slot)) {
            ed_menu_mode=ED_MENU_OVERWRITE;ed_menu_dirty=1;ed_menu_notice="";
        } else {
            int rc=ed_kit_save(ed_save_slot);
            ed_menu_mode=ED_MENU_SAVE;ed_menu_dirty=1;
            ed_menu_notice=!rc ? "SAVED" : rc==-5 ? "STOP PLAYBACK TO SAVE" :
                rc==-2 ? "NO FREE KIT STORE" : rc==-6 ? "LOAD BUSY" :
                rc==-4 ? (flash_ok ? "FLASH LOCKED" : "FLASH UNAVAILABLE") : "SAVE FAILED";
        }
    }
}
static void ed_keyboard(uint32_t down,uint32_t shift,int32_t length_delta)
{
    uint32_t k,pattern=ed_preview_pattern();
    for(k=0;k<ED_NVOICE;++k)if(down&(1u<<ED_BLACK[k])) {
        if(shift) {ed_octdn_used=1;if(ed_page==ED_SEQPAGE || ed_page==ED_MIXPAGE)ed_post(ed_page==ED_MIXPAGE ? ED_MIX_MUTE : ED_MUTE,k,0);}
        else {ed_selected=(uint8_t)k;ed_post(ED_AUDITION,k,0);}
    }
    if(length_delta) {
        uint32_t delta=(uint32_t)(clamp32(length_delta,-63,63)+64);
        ed_post(ED_TRACK_LENGTH|(delta<<24),ed_selected,sq.active);
    }
    for(k=0;k<pat[pattern].len[ED_PATTERN_CLOCK]/16u;++k)
        if(down&(1u<<ED_BLACK[7+k]))ed_bar=(uint8_t)k;
    for(k=0;k<16;++k)if(down&(1u<<ED_WHITE[k]))
        ed_post(ED_PATTERN_TOGGLE|(pattern<<24),ed_selected,ed_bar*16+k);
}
static void ed_sound_page_step(int32_t step)
{
    static const uint8_t pages[]={ED_DRIVEPAGE,ED_CRUSHPAGE,ED_EQPAGE,ED_FILTERPAGE,
        ED_FILTERMODELPAGE,ED_OSC1PAGE,ED_OSC2PAGE,ED_MODPAGE};
    const int32_t count=(int32_t)sizeof pages;
    int32_t at;uint32_t i;
    if(ed_page==ED_MIXPAGE) {
        at=(int32_t)ed_selected+step;ed_selected=(uint8_t)(((at%(int32_t)ED_NVOICE)+(int32_t)ED_NVOICE)%(int32_t)ED_NVOICE);return;
    }
    if(ed_env_page()) {
        if(step%2)ed_page=ed_env_target(ed_wt_env_page(),!ed_second_env());
        return;
    }
    at=step>0 ? -1 : 0;
    for(i=0;i<sizeof pages;++i)if(ed_page==pages[i]) {at=(int32_t)i;break;}
    at=(at+step%count+count)%count;ed_page=pages[at];
}
static int ed_ladder_control(int32_t parameter) {return parameter==ED_FILTER_SLOPE || parameter==ED_FILTER_DRIVE;}
enum {ED_ENCODER_STRIDE=4};
static int ed_bipolar(int32_t p)
{
    return p==ED_TUNE || p==ED_PITCH || p==ED_PITCH2 || p==ED_FMENV || p==ED_EQ_GAIN || p==ED_PAN ||
           p==ED_WT_DEPTH || p==ED_WT_DEPTH2;
}
static uint8_t ed_edit_value(int32_t p,int32_t value,int32_t detents)
{
    int32_t limit=ed_param_max((uint32_t)p);
    int32_t stride=limit>8 && p!=ED_WAVE && p!=ED_WAVE2 && p!=ED_CRUSH_BITS &&
                   p!=ED_MIDI_CHANNEL && p!=ED_TUNE ? ED_ENCODER_STRIDE : 1;
    int32_t next=value+stride*detents;
    if(stride>1 && ed_bipolar(p)) {
        /* Count the detent across neutral as a stop, then apply any remaining detents. */
        int32_t center=p==ED_EQ_GAIN ? 40 : 64;
        if(value<center && next>center)next-=(next-center)%stride;
        if(value>center && next<center)next+=(center-next)%stride;
    }
    return (uint8_t)clamp32(next,0,limit);
}
static void ed_input(void)
{
    uint32_t rel,press=fm1_input_edges(&rel),k,down=fm1_input_note_edges();
    uint32_t shift=fm1_in.buttons&(1u<<panel.btn[B_OCTDN]);
    int32_t step=panel_enc(EN_SELECT),preset=panel_enc(EN_PRESET),algorithm=panel_enc(EN_ALGO);
    if(algorithm && ed_page!=ED_PATTERNPAGE && ed_page!=ED_SEQPAGE) {
        uint32_t p=ED_VOLUME;
        if(ed_osc_page() && ed_control[ed_selected][ed_pages[ed_page][0]]>=ED_WAVETABLE)
            p=ed_position_param();
        ed_control[ed_selected][p]=ed_edit_value(p,ed_control[ed_selected][p],algorithm);
        ed_focus_set(p);
    }
    if(ed_menu_mode) {
        ed_menu_input(press,preset,step);
        for(k=0;k<4;++k)(void)panel_enc(EN_K1+k);
        return;
    }
    if(preset || (press&(1u<<panel.btn[B_SAVE]))) {
        ed_menu_open((press&(1u<<panel.btn[B_SAVE])) ? ED_MENU_SAVE : ED_MENU_LOAD);
        for(k=0;k<4;++k)(void)panel_enc(EN_K1+k);
        return;
    }
    if(ed_page==ED_PATTERNPAGE) {
        int32_t n=(int32_t)ed_pattern_cursor+step,hi=ed_pattern_count<ED_PATTERNS ? ed_pattern_count : ED_PATTERNS-1;
        if(ed_pattern_cursor>hi)ed_pattern_cursor=(uint8_t)hi;
        if(ed_pattern_source>hi)ed_pattern_source=(uint8_t)hi;
        if(ed_pattern_page && hi<16)ed_pattern_page=0;
        if((press&(1u<<panel.btn[B_SEQ])) && ed_pattern_count>16) {
            ed_pattern_page^=1u;
            n=(int32_t)(ed_pattern_page*16u+ed_pattern_cursor%16u);
            ed_pattern_cursor=(uint8_t)(n>hi ? hi : n);ed_delete_ask=ed_copy_ask=ed_copy_armed=0;
        } else if(press&((1u<<panel.btn[B_HOME])|(1u<<panel.btn[B_SEQ]))) {
            ed_page=ED_SEQPAGE;ed_delete_ask=ed_copy_ask=ed_copy_armed=0;ed_octdn_pending=0;
        } else if(ed_copy_ask) {
            if(press&(1u<<panel.btn[B_OCTUP])) {
                ed_post(ED_COPY_PATTERN,ed_copy_from,ed_copy_ask-1u);
                ed_copy_ask=ed_copy_armed=0;
            } else if(step || algorithm || (press&(1u<<panel.btn[B_OCTDN])))ed_copy_ask=0;
        } else if(ed_delete_ask) {
            if(press&(1u<<panel.btn[B_OCTDN])) {
                uint32_t index=ed_delete_ask-1;
                ed_post(ED_DELETE_PATTERN,0,index);ed_copy_armed=0;
                if(ed_pattern_source>index)--ed_pattern_source;
                ed_delete_ask=0;
            } else if(step || algorithm || (press&(1u<<panel.btn[B_OCTUP])))ed_delete_ask=0;
        } else {
            ed_pattern_cursor=(uint8_t)(n<0 ? 0 : n>hi ? hi : n);
            if(step)ed_pattern_page=ed_pattern_cursor/16u;
            n=(int32_t)ed_pattern_source+algorithm;
            if(algorithm)ed_copy_armed=1;
            ed_pattern_source=(uint8_t)(n<0 ? 0 : n>hi ? hi : n);
            if(press&(1u<<panel.btn[B_OCTDN])) {
                if(ed_pattern_cursor<ed_pattern_count)ed_delete_ask=ed_pattern_cursor+1u;
            } else if(press&(1u<<panel.btn[B_OCTUP])) {
                if(ed_copy_armed && ed_pattern_source<ed_pattern_count && ed_pattern_cursor<ed_pattern_count && ed_pattern_source!=ed_pattern_cursor) {
                    ed_copy_ask=ed_pattern_cursor+1u;ed_copy_from=ed_pattern_source;
                } else {
                    if(ed_pattern_cursor<ed_pattern_count)ed_post(ED_PATTERN,0,ed_pattern_cursor);
                    else if(ed_pattern_count<ED_PATTERNS)
                        ed_post(ED_NEW_PATTERN,ed_pattern_source<ed_pattern_count ? ed_pattern_source+1u : 0u,0);
                    ed_page=ED_SEQPAGE;ed_octdn_pending=0;ed_copy_armed=0;
                }
            } else ed_keyboard(down,0,0);
        }
        if(press&(1u<<panel.btn[B_PLAY]))ed_post(ED_TRANSPORT,0,0);
        if(press&(1u<<panel.btn[B_REC]))ed_post(ED_RECORD,0,0);
        for(k=0;k<4;++k)(void)panel_enc(EN_K1+k);
        return;
    }
    if(step) {
        if(ed_page==ED_SEQPAGE)
            ed_bar=(uint8_t)clamp32((int32_t)ed_bar+clamp32(step,-3,3),0,ed_length/16-1);
        else ed_sound_page_step(step);
    }
    if(press&(1u<<panel.btn[B_EDIT]))ed_page=ed_page==ED_OSC1PAGE ? ED_OSC2PAGE : ED_OSC1PAGE;
    if(press&(1u<<panel.btn[B_ENV])) {
        int second=ed_page==ED_OSC2PAGE || ed_second_env();
        ed_page=ed_env_target(ed_page==ED_ENV1PAGE || ed_page==ED_ENV2PAGE,second);
    }
    if(press&(1u<<panel.btn[B_FX]))ed_page=ed_page==ED_DRIVEPAGE ? ED_CRUSHPAGE : ed_page==ED_CRUSHPAGE ? ED_EQPAGE : ED_DRIVEPAGE;
    if(press&(1u<<panel.btn[B_SCL]))ed_page=ed_page==ED_FILTERPAGE ? ED_FILTERMODELPAGE : ED_FILTERPAGE;
    if(press&(1u<<panel.btn[B_LFO]))ed_page=ED_MODPAGE;
    if(press&(1u<<panel.btn[B_GLO]))ed_page=ed_page==ED_LEVELPAGE ? ED_RANDOMPAGE : ED_LEVELPAGE;
    if(press&(1u<<panel.btn[B_SEQ])) {
        ed_pattern_open();
        for(k=0;k<4;++k)(void)panel_enc(EN_K1+k);
        return;
    }
    if(press&(1u<<panel.btn[B_HOME])) {
        if(shift)ed_post(ED_CLEAR,ed_selected,0);else ed_page=ed_page==ED_SEQPAGE ? ED_MIXPAGE : ED_SEQPAGE;
    }
    if(press&(1u<<panel.btn[B_PLAY]))ed_post(ED_TRANSPORT,0,0);
    if(press&(1u<<panel.btn[B_REC]))ed_post(ED_RECORD,0,0);
    /* OCT- remains a modifier; navigate only on release without a chord. */
    if(press&(1u<<panel.btn[B_OCTDN])) {ed_octdn_pending=1;ed_octdn_used=0;}
    if(shift && (press&(1u<<panel.btn[B_HOME])))ed_octdn_used=1;
    if(rel&(1u<<panel.btn[B_OCTDN])) {
        if(ed_octdn_pending && !ed_octdn_used) {
            if(ed_page==ED_SEQPAGE || ed_page==ED_MIXPAGE)ed_post(ed_page==ED_MIXPAGE ? ED_MIX_MUTE : ED_MUTE,ed_selected,0);
            else if(ed_page!=ED_RANDOMPAGE && ed_bar)--ed_bar;
        }
        ed_octdn_pending=0;
    }
    if((press&(1u<<panel.btn[B_OCTUP])) && !shift) {
        if(ed_page==ED_SEQPAGE || ed_page==ED_MIXPAGE)ed_post(ed_page==ED_MIXPAGE ? ED_MIX_SOLO : ED_SOLO,ed_selected,0);
        else if(ed_page!=ED_RANDOMPAGE && ed_bar+1u<ed_length/16u)++ed_bar;
    }
    ed_keyboard(down,shift,ed_page==ED_SEQPAGE ? algorithm : 0);
    if(ed_page==ED_RANDOMPAGE) {
        int32_t scope=panel_enc(EN_K1),range=panel_enc(EN_K2);
        if(scope || range || down)ed_random_result=0;
        if(scope)ed_random_all=scope>0;
        if(range)ed_random_wide=range>0;
        (void)panel_enc(EN_K3);(void)panel_enc(EN_K4);
        if(!shift && (press&(1u<<panel.btn[B_OCTUP])))
            ed_random_result=ed_randomize(ed_selected,ed_random_all,ed_random_wide) ? 2 : 1;
        return;
    }
    for(k=0;k<4;++k) {
        int32_t n=panel_enc(EN_K1+k),p=ed_pages[ed_page][k];
        if(!n)continue;
        if(ed_page==ED_LEVELPAGE && k==2) {
            uint8_t eco=n<0;
            if(ed_ladder_eco_requested!=eco) {
                ed_ladder_eco_requested=eco;
                audio_max_us=0;
                ed_meter_values[1]=0;
            }
            continue;
        }
        ed_focus_set(ed_page==ED_SEQPAGE ? 100+(int32_t)k : p);
        if(ed_page==ED_SEQPAGE) {
            if(k==0)ed_bpm=(uint16_t)clamp32(ed_bpm+ED_ENCODER_STRIDE*n,20,240);
            else if(k==1)ed_swing=(uint8_t)clamp32(ed_swing+ED_ENCODER_STRIDE*n,0,127);
            else if(k==2) ed_post(ED_PATTERN_LENGTH,(uint32_t)(clamp32(n,-3,3)+4),sq.active);
            else ed_master=(uint8_t)clamp32(ed_master+ED_ENCODER_STRIDE*n,0,127);
            continue;
        }
        if(ed_page==ED_MIXPAGE) {
            uint32_t track=(ed_selected<4 ? 0u : 4u)+k;
            if(track>=ED_NVOICE)continue;
            ed_control[track][ED_VOLUME]=ed_edit_value(ED_VOLUME,ed_control[track][ED_VOLUME],n);
            continue;
        }
        if(p<0 || (ed_ladder_control(p) && ed_control[ed_selected][ED_FILTER_MODEL]==ED_CLASSIC))continue;
        ed_control[ed_selected][p]=ed_edit_value(p,ed_control[ed_selected][p],n);
    }
}
static void ed_led_put(uint32_t id,int on)
{
    uint32_t c,r;
    if(!on)return;
    for(c=0;c<FM1_NCOL;++c)for(r=1;r<5;++r)
        if(FM1_KEYMAP[r][c]==(int8_t)id)fm1_led[c]|=(uint8_t)(1u<<r);
}
static int ed_ok_available(void)
{
    if(ed_menu_mode==ED_MENU_LOAD)return !ed_load_pending && (ed_load_index<ED_FACTORY_COUNT || ed_user_exists(ed_load_index-ED_FACTORY_COUNT));
    if(ed_menu_mode)return !sq.running && !ed_load_pending && flash_ok && !data_locked;
    if(ed_page==ED_RANDOMPAGE)return !ed_load_pending;
    return ed_page==ED_PATTERNPAGE && !ed_delete_ask &&
        (ed_copy_ask || ed_pattern_cursor<ed_pattern_count || (ed_pattern_cursor==ed_pattern_count && ed_pattern_count<ED_PATTERNS));
}
static void ed_leds(void)
{
    uint32_t i;
    if(fm1_led_anim_on())return;
    memset(fm1_led,0,sizeof fm1_led);memset(fm1_led_dim,0,sizeof fm1_led_dim);
    memset(fm1_led_breath,0,sizeof fm1_led_breath);memset(fm1_led_mid,0,sizeof fm1_led_mid);
    /* All 14 physical function buttons stay findable; no dim on note/step keys. */
    {
        uint32_t col,row;
        for(col=0;col<FM1_NCOL;++col)for(row=1;row<5;++row) {
            int32_t id=FM1_KEYMAP[row][col];
            if(id>=0 && id<NB) {
                fm1_led_dim[col]|=(uint8_t)(1u<<row);
                if(fm1_in.buttons&(1u<<(uint32_t)id))fm1_led[col]|=(uint8_t)(1u<<row);
            }
        }
    }
    if(!ed_menu_mode) {
        ed_led_put(panel.btn[B_FX],ed_page==ED_DRIVEPAGE || ed_page==ED_CRUSHPAGE || ed_page==ED_EQPAGE);
        ed_led_put(panel.btn[B_SCL],ed_page==ED_FILTERPAGE || ed_page==ED_FILTERMODELPAGE);
        ed_led_put(panel.btn[B_ENV],ed_env_page());
        ed_led_put(panel.btn[B_LFO],ed_page==ED_MODPAGE);
        ed_led_put(panel.btn[B_EDIT],ed_page==ED_OSC1PAGE || ed_page==ED_OSC2PAGE);
        ed_led_put(panel.btn[B_GLO],ed_page==ED_LEVELPAGE || ed_page==ED_RANDOMPAGE);
        ed_led_put(panel.btn[B_HOME],ed_page==ED_SEQPAGE || ed_page==ED_MIXPAGE);
        ed_led_put(panel.btn[B_SEQ],ed_page==ED_PATTERNPAGE);
    }
    if(ed_ok_available() && (fm1_ms%600u)<300u)ed_led_put(panel.btn[B_OCTUP],1);
    ed_led_put(panel.btn[B_SAVE],ed_menu_mode==ED_MENU_SAVE || ed_menu_mode==ED_MENU_OVERWRITE);
    for(i=0;i<ED_NVOICE;++i)ed_led_put(14+ED_BLACK[i],i==ed_selected);
    for(i=0;i<4;++i)ed_led_put(14+ED_BLACK[7+i],i==ed_bar);
    uint32_t preview=ed_preview_pattern(),length=track_len(&pat[preview],ed_selected);
    for(i=0;i<16;++i) {
        uint32_t s=ed_bar*16+i;
        if(s>=length)break;
        int on=main_on(&pat[preview],ed_selected,s);
        if(sq.running && sq.idx[ed_selected]==(int32_t)s)on=!on;
        ed_led_put(14+ED_WHITE[i],on);
    }
    ed_led_put(panel.btn[B_PLAY],sq.running);
    ed_led_put(panel.btn[B_REC],sq.rec);
}
static void ed_decimal(char *b, int32_t tenths)
{
    if (tenths>-10 && tenths<10) {
        uint32_t i=0;
        if (tenths<0) {b[i++]='-';tenths=-tenths;}
        b[i++]='0';b[i++]='.';b[i++]=(char)('0'+tenths);b[i]=0;
    } else fmt_fix(b,tenths,1);
}
static void ed_value(char *b, uint32_t size, int32_t p, int32_t v)
{
    if(p==ED_TUNE) {if(v>12) {b[0]='+';fmt_int(b+1,v-12);}else fmt_int(b,v-12);}
    else if(p==ED_MIDI_CHANNEL)fmt_int(b,v+1);
    else if (p==ED_WAVE || p==ED_WAVE2) put_str(b,ed_wave_names[v],size);
    else if(p==ED_CRUSH_BITS)fmt_int(b,v+1);
    else if(p==ED_CRUSH_RATE)ed_decimal(b,(ed_crush_hz[v]+50)/100);
    else if(p==ED_SYNC) {if(!v)put_str(b,"FREE",size);else if(v==127)put_str(b,"HARD",size);else {fmt_int(b,v*100/127);put_str(b+str_len(b)," %",size-str_len(b));}}
    else if(p==ED_FILTER_TYPE) {
        const char *names[]={"BYPASS","LOWPASS","BANDPASS","HIGHPASS"};put_str(b,names[v],size);
    }
    else if(p==ED_FILTER_SOURCE) {
        const char *names[]={"OSC 1","OSC 2","ALL"};put_str(b,names[v],size);
    }
    else if(p==ED_FILTER_MODEL)put_str(b,v==ED_LADDER ? "LADDER" : "CLASSIC",size);
    else if(p==ED_FILTER_SLOPE)put_str(b,v ? "24 dB" : "12 dB",size);
    else if(p==ED_EQ_FREQ)fmt_int(b,ed_eq_hz[v]);
    else if(p==ED_EQ_GAIN)fmt_int(b,v-40);
    else if(p==ED_PAN) {
        if(v==64)put_str(b,"CENTER",size);
        else {b[0]=v<64 ? 'L' : 'R';b[1]=' ';fmt_int(b+2,(v<64 ? 64-v : v-64)*100/64);}
    }
    else if(p==ED_CUTOFF)fmt_int(b,ed_filter_hz[v]);
    else if(p==ED_DRIVE_TYPE)put_str(b,v ? "FUZZ" : "OVERDRIVE",size);
    else if (p==ED_SHAPE || p==ED_SHAPE2) put_str(b,v ? "LINEAR" : "EXP",size);
    else if (p==ED_PITCH || p==ED_PITCH2) ed_decimal(b,(v-64)*15);
    else if (p==ED_FM) ed_decimal(b,(v*120+63)/127);
    else if (p==ED_FMENV) ed_decimal(b,((v-64)*120+(v<64 ? -32 : 32))/64);
    else if (p==ED_FREQ || p==ED_FREQ2) fmt_int(b,(int32_t)(((uint64_t)ed_freq[v]*44100)>>32));
    else if (p==ED_ATTACK || p==ED_ATTACK2 || p==ED_WT_ATTACK || p==ED_WT_ATTACK2) fmt_int(b,ed_attack_ms(v));
    else if (p==ED_DECAY || p==ED_DECAY2 || p==ED_WT_DECAY || p==ED_WT_DECAY2) fmt_int(b,ed_decay_ms(v));
    else if(p==ED_WT_DEPTH || p==ED_WT_DEPTH2) {
        int32_t percent=(v-64)*100/64;
        if(percent>0) {*b++='+';}
        fmt_int(b,percent);put_str(b+str_len(b),"%",3);
    }
    else fmt_int(b,(p==ED_CURVE || p==ED_CURVE2 || p==ED_WT_CURVE || p==ED_WT_CURVE2) ? v+1 : v);
}
static uint32_t ed_status(void)
{
    return ed_selected|(uint32_t)ed_bar<<4|(uint32_t)sq.running<<8|(uint32_t)sq.rec<<9|
        (uint32_t)(seq_mutes()&ED_VOICE_MASK)<<12|(uint32_t)(sq.solo&ED_VOICE_MASK)<<18|(uint32_t)(sq.muted&ED_VOICE_MASK)<<24;
}
static void ed_gui_value(char *b,int32_t p,uint32_t value)
{
    if(p==ED_LEVEL || p==ED_LEVEL2 || p==ED_VOLUME || p==ED_DRIVE || p==ED_MIX ||
       p==ED_CRUSH_MIX || p==ED_RING || p==ED_RESONANCE || p==ED_FILTER_DRIVE) {
        uint32_t n=(value*100u+63u)/127u;
        b[0]=(char)('0'+n/100u);b[1]='.';b[2]=(char)('0'+n/10u%10u);b[3]=(char)('0'+n%10u);b[4]=0;
    }
    else ed_value(b,32,p,(int32_t)value);
    if(p==ED_FREQ || p==ED_FREQ2 || p==ED_CUTOFF || p==ED_EQ_FREQ)put_str(b+str_len(b)," Hz",8);
    if(p==ED_PITCH || p==ED_PITCH2 || p==ED_TUNE)put_str(b+str_len(b)," st",8);
    if(p==ED_EQ_GAIN)put_str(b+str_len(b)," dB",8);
    if(p==ED_WT_ATTACK || p==ED_WT_ATTACK2 || p==ED_WT_DECAY || p==ED_WT_DECAY2)
        put_str(b+str_len(b)," ms",8);
}
static uint32_t ed_knob_position(int32_t p,uint32_t value)
{
    if(p==ED_TUNE)return value*128u/24u;
    if(p==ED_PITCH || p==ED_PITCH2 || p==ED_FMENV)return value;
    return value*128u/ed_param_max((uint32_t)p);
}
static void ed_control_draw(uint32_t k,int32_t p,uint32_t value,int focused,int envelope,int disabled,int full)
{
    char b[32];uint32_t x=envelope ? 10+56*k : (k&1u) ? 126 : 12;
    uint32_t y=envelope ? 151 : k<2 ? 48 : 145,w=envelope ? 52 : 102,h=envelope ? 83 : 90;
    int32_t cx=envelope ? 26 : 51,cy=envelope ? 39 : 43;
    uint16_t ink=disabled ? RGB(100,108,111) : focused ? ED_PINK : ED_TEXT;
    int wt_envelope=envelope && ed_wt_env_page();
    if(!full && p>=0 && !wt_envelope) {
        /* Labels stay in place. Restore only the opaque knob and numeric field. */
        uint32_t half=envelope ? 20u : 29u,size=2u*half+1u;
        ed_gui_begin(x+cx-half,y+cy-half,size,size);
        ed_gui_knob((int32_t)half,(int32_t)half,ed_knob_position(p,value),ed_bipolar(p),envelope,disabled,k/2);
        cv_blit(x+cx-half,y+cy-half);
        if(!envelope) {
            ed_gui_begin(x+10,y+75,82,15);ed_gui_value(b,p,value);
            cv_rrect(0,0,82,14,1,focused ? ED_PINK : ED_LINE,ed_plate_color(y+h-8));
            cv_rect(1,1,80,12,ED_DARK);ed_text(1,7,80,&AF_EDH,b,ink,ED_DARK);
            cv_blit(x+10,y+75);
        }
        return;
    }
    ed_gui_begin(x,y,w,h);
    if(p>=0) {
        const char *label=ed_labels[p];
        if(envelope && !wt_envelope) {const char *labels[]={"A","D","C","S"};label=labels[k];}
        if(p==ED_FILTER_SOURCE)label="SOURCE";
        ed_text(0,envelope ? 9 : 5,w,wt_envelope ? &AF_EDS : &AF_EDH,label,ink,ed_plate_color(y));
        ed_gui_knob(cx,cy,ed_knob_position(p,value),ed_bipolar(p),envelope,disabled,k/2);
        if(wt_envelope) {
            ed_gui_value(b,p,value);
            cv_rrect(0,65,w,15,2,focused ? ED_PINK : ED_LINE,ed_plate_color(y+72));
            cv_rect(1,66,w-2,13,ED_DARK);
            ed_text(0,72,w,&AF_EDS,b,ink,ED_DARK);
        } else if(!envelope) {
            ed_gui_value(b,p,value);
            cv_rrect(cx-41,75,82,14,1,focused ? ED_PINK : ED_LINE,ed_plate_color(y+h-8));
            cv_rect(cx-40,76,80,12,ED_DARK);
            ed_text(cx-40,82,80,&AF_EDH,b,ink,ED_DARK);
        }
    } else if(p==-3) {
        ed_text(0,5,w,&AF_EDH,"CPU",ED_MID,ed_plate_color(y));
        put_str(b,"AVG ",sizeof b);fmt_int(b+4,(int32_t)ed_meter_values[0]);put_str(b+str_len(b)," %",4);
        ed_text(0,33,w,&AF_EDH,b,ED_TEXT,ed_plate_color(y+33));
        put_str(b,"PEAK ",sizeof b);fmt_int(b+5,(int32_t)ed_meter_values[1]);put_str(b+str_len(b)," %",4);
        ed_text(0,57,w,&AF_EDH,b,ED_TEXT,ed_plate_color(y+57));
        ed_text(0,79,w,&AF_EDS,ed_ladder_eco_requested ? "K3  LADDER ECO" : "K3  LADDER 2X",
                ed_ladder_eco_requested ? ED_PINK : ED_MID,ed_plate_color(y+79));
    } else if(p==-4) {
        ed_text(0,5,w,&AF_EDH,"AUDIO LATE",ED_MID,ed_plate_color(y));
        fmt_int(b,(int32_t)value);ed_text(0,43,w,&AF_EDH,b,ED_TEXT,ed_plate_color(y+43));
        ed_text(0,69,w,&AF_EDH,ed_meter_two ? "2 CORES" : "1 CORE",ED_MID,ed_plate_color(y+69));
    }
    cv_blit(x,y);
}
static void ed_osc_control_draw(uint32_t k,int32_t p,uint32_t value,int focused)
{
    uint32_t x=10+55*k,y=135,w=53,h=91;
    uint16_t ink=focused ? ED_PINK : ED_TEXT;
    static const char *const labels[]={"WAVE","FREQ","LEVEL","PITCH ENV"};
    char text[32],fit[32];
    ed_gui_begin(x,y,w,h);
    ed_text(0,9,w,&AF_EDS,labels[k],ink,ed_plate_color(y+9));
    ed_gui_knob(26,42,ed_knob_position(p,value),ed_bipolar(p),1,0,0);
    cv_rrect(0,70,w,16,2,focused ? ED_PINK : ED_LINE,ed_plate_color(y+78));
    cv_rect(1,71,w-2,14,ED_DARK);
    if(p==ED_PITCH || p==ED_PITCH2)ed_value(text,sizeof text,p,(int32_t)value);
    else ed_gui_value(text,p,value);
    text_fit(fit,sizeof fit,text,&AF_EDS,w-4);
    ed_text(0,77,w,&AF_EDS,fit,ink,ED_DARK);
    cv_blit(x,y);
}
static void ed_osc_trace(uint8_t wave,uint16_t morph,int32_t depth,uint16_t color)
{
    const int16_t *table=ed_periodic_wave(wave);
    int32_t left=10+9*depth,width=184-5*depth,axis=51-7*depth;
    int32_t amplitude=16-2*depth,last_x=left,last_y=axis,sample=0;
    uint32_t rng=0x9e3779b9u;
    uint32_t step=wave==ED_NOISE ? 4u : depth ? 2u : 1u;
    for(uint32_t i=0;i<=128;i+=step) {
        uint32_t phase=i<<25;
        if(wave>=ED_WAVETABLE)sample=ed_wavetable_level(ed_wavetable[ed_wavetable_layout[wave-ED_WAVETABLE].offset],morph,phase);
        else if(wave==ED_NOISE)sample=ed_random_word(&rng);
        else if(wave==ED_SH) {if(i%32==0)sample=ed_random_word(&rng);}
        else sample=ed_lookup(table,phase);
        int32_t x=left+(int32_t)i*width/128,y=axis-sample*amplitude/32768;
        if(i) {
            if(wave==ED_SH && y!=last_y) {
                cv_line(last_x,last_y,x,last_y,color);
                last_x=x;
            }
            cv_line(last_x,last_y,x,y,color);
        }
        last_x=x;last_y=y;
    }
}
static void ed_osc_curve_draw(uint8_t wave,uint8_t position,uint16_t morph,int focused)
{
    const uint32_t w=216,h=70;
    static const uint16_t colors[]={ED_PINK,RGB(150,63,120),RGB(110,49,94),RGB(75,41,70),RGB(57,36,55)};
    ed_gui_begin(12,48,w,h);
    cv_rrect(0,0,w,h,2,ED_LINE,ed_plate_color(82));
    cv_rect(1,1,w-2,h-2,ED_DARK);
    cv_line(10,51,46,23,RGB(38,42,49));
    cv_line(194,51,210,23,RGB(38,42,49));
    cv_line(10,51,194,51,RGB(50,53,60));
    /* Sample the region around the current morph. Narrow the window at either edge. */
    uint32_t lower=morph>8192 ? morph-8192 : 0;
    uint32_t upper=morph+8192u<ED_WT_END ? morph+8192u : ED_WT_END;
    for(int32_t depth=4;depth>0;--depth) {
        uint16_t neighbor=(uint16_t)(lower+(upper-lower)*depth/5u);
        ed_osc_trace(wave,neighbor,depth,colors[depth]);
    }
    ed_osc_trace(wave,morph,0,colors[0]);
    if(wave>=ED_WAVETABLE) {
        char text[20]="ALGO ";
        fmt_int(text+5,(int32_t)((position*100u+63u)/127u));
        put_str(text+str_len(text),"%",3);
        ed_text(7,9,83,&AF_EDS,ed_wave_names[wave],ED_TEXT,ED_DARK);
        ed_text(145,9,65,&AF_EDS,text,focused ? ED_PINK : ED_TEXT,ED_DARK);
    }
    cv_blit(12,48);
}
static void ed_envelope_draw(const uint32_t *values,int wavetable,uint8_t position)
{
    uint32_t a=ed_attack_ms(values[0]),d=ed_decay_ms(values[1]);
    uint32_t window=wavetable ? 100u : 800u,x,part;
    uint16_t base=ed_wavetable_position(position);
    int32_t depth=wavetable ? ed_wavetable_depth(values[3]) : 0;
    int32_t guide=84-(int32_t)base*63/ED_WT_END;
    int16_t curve[197];
    while(window<a+d)window*=2;
    for(x=0;x<=196;++x) {
        uint32_t time=x*window/196u;int32_t level;
        if(a && time<a)level=(int32_t)(time*32767u/a);
        else if(time>=a+d)level=0;
        else level=ed_envelope((uint32_t)((uint64_t)(time-a)*UINT32_MAX/d),(uint8_t)values[2],!wavetable && values[3]);
        if(wavetable)curve[x]=(int16_t)(84-ed_wavetable_modulate(base,depth,level)*63/ED_WT_END);
        else curve[x]=(int16_t)(84-level*63/32767);
    }
    for(part=0;part<99;part+=50) {
        uint32_t height=99-part;if(height>50)height=50;
        char text[24];ed_gui_begin(12,48+part,216,height);
        cv_rrect(0,-(int32_t)part,216,99,2,RGB(83,96,100),ed_plate_color(90));
        cv_rect(1,1-(int32_t)part,214,97,ED_DARK);
        for(x=10;x<=206;x+=14)cv_line(x,21-(int32_t)part,x,84-(int32_t)part,RGB(28,37,40));
        for(x=21;x<=84;x+=9)cv_line(10,x-(int32_t)part,206,x-(int32_t)part,RGB(28,37,40));
        for(x=0;x<=196;++x)cv_line(10+x,curve[x]-(int32_t)part,10+x,84-(int32_t)part,RGB(40,21,33));
        cv_line(10,84-(int32_t)part,206,84-(int32_t)part,RGB(72,82,86));
        if(wavetable && guide!=84)cv_line(10,guide-(int32_t)part,206,guide-(int32_t)part,RGB(72,82,86));
        for(x=1;x<=196;++x)cv_line(9+x,curve[x-1]-(int32_t)part,10+x,curve[x]-(int32_t)part,RGB(255,99,205));
        ed_text(8,10-(int32_t)part,88,&AF_EDH,wavetable ? "WT POSITION" : "ENVELOPE",ED_MID,ED_DARK);
        fmt_int(text,(int32_t)window);put_str(text+str_len(text)," ms",8);
        ed_text(128,10-(int32_t)part,80,&AF_EDH,text,ED_MID,ED_DARK);
        cv_blit(12,48+part);
    }
}
static void ed_grid_row(uint32_t t,uint32_t length)
{
    uint32_t i,mask=pat[sq.active].main[t][ed_bar],muted=(seq_mutes()>>t)&1u;
    int32_t play=sq.running ? sq.idx[t]-(int32_t)(ed_bar*16) : -1;
    char name[4]={(sq.solo&(1u<<t)) ? 'S' : (sq.muted&(1u<<t)) ? 'M' : 'V',(char)('1'+t),0,0};
    ed_gui_begin(12,70+18*t,216,18);
    ed_text(0,7,20,&AF_EDM,name,t==ed_selected ? ED_PINK : ED_MID,ed_plate_color(77+18*t));
    for(i=0;i<16;++i) {
        uint16_t ink=ed_bar*16+i>=length ? ED_GRID_INACTIVE :
            (mask&(1u<<i)) ? (muted ? ED_MID : ED_PINK) : ED_LINE;
        cv_rect(26+11*i,2,9,9,ink);
        if(ed_bar*16+i<length && play==(int32_t)i)cv_rect(26+11*i,14,9,2,ED_TEXT);
    }
    cv_blit(12,70+18*t);
}
/* Lauflicht alone changes two 9x2 markers, not the complete 216x25 track. */
static void ed_grid_marker(uint32_t track,uint32_t key,int on)
{
    int32_t step=(int32_t)((key>>16)&127u)-1-(int32_t)(ed_bar*16);
    uint32_t x,y=84+18*track;
    if(step<0 || step>=16)return;
    x=38+11*(uint32_t)step;ed_gui_begin(x,y,9,2);
    if(on)cv_rect(0,0,9,2,ED_TEXT);
    cv_blit(x,y);
}
static uint32_t ed_list_top(uint32_t selected,uint32_t total)
{
    return selected<2 ? 0 : selected+3>total ? total-5 : selected-2;
}
static void ed_menu_draw(uint32_t force)
{
    uint32_t selected=ed_menu_mode==ED_MENU_LOAD ? ed_load_index : ed_save_slot;
    uint32_t total=ed_menu_mode==ED_MENU_LOAD ? ED_FACTORY_COUNT+ED_USER_KITS : ED_USER_KITS;
    uint32_t top=ed_list_top(selected,total),i;char right[24];
    if(!force && !ed_menu_dirty)return;
    if(force)ed_gui_frame();
    fmt_int(right,(int32_t)selected+1);put_str(right+str_len(right)," / ",8);fmt_int(right+str_len(right),(int32_t)total);
    ed_gui_header(ed_menu_mode==ED_MENU_LOAD ? "PRESETS" : ed_menu_mode==ED_MENU_OVERWRITE ? "OVERWRITE?" : "SAVE KIT",8,right,1);
    for(i=0;i<5;++i) {
        uint32_t index=top+i;int chosen=index==selected;char name[48],number[8];
        uint32_t absolute=ed_menu_mode==ED_MENU_LOAD ? index : ED_FACTORY_COUNT+index;
        ed_gui_begin(12,51+30*i,208,29);
        if(chosen)cv_rect(0,0,208,28,ED_PINK);else cv_line(4,28,205,28,ED_LINE);
        if(absolute<ED_FACTORY_COUNT)put_str(name,ed_factory[absolute].name,sizeof name);
        else {
            uint32_t slot=absolute-ED_FACTORY_COUNT;
            put_str(name,"U",sizeof name);fmt_int(number,(int32_t)slot+1);put_str(name+1,number,sizeof name-1);
            put_str(name+str_len(name)," ",sizeof name-str_len(name));
            put_str(name+str_len(name),ed_user_exists(slot) ? ed_user_bank.kit[slot].name : "EMPTY",sizeof name-str_len(name));
        }
        {
            const aafont_t *font=chosen ? &AF_EDH : &AF_EDR;
            const aag_t *cap=&font->g[glyph(font,'H')];
            char fit[48];text_fit(fit,sizeof fit,name,font,190);
            cv_text_on(10,14-cap->by-cap->bh/2,font,fit,chosen ? RGB(16,20,22) : ED_TEXT,chosen ? ED_PINK : ed_plate_color(65+30*i));
        }
        cv_blit(12,51+30*i);
    }
    for(i=0;i<3;++i) {
        uint32_t yy=51+i*50,height=i==2 ? 49 : 50;
        ed_gui_begin(224,yy,5,height);cv_rect(1,0,2,height,RGB(16,22,24));
        cv_rect(1,2+144*top/total-(int32_t)i*50,2,144*5/total,RGB(125,137,142));cv_blit(224,yy);
    }
    ed_gui_begin(12,203,216,31);cv_line(1,4,215,4,RGB(74,81,84));
    if(ed_menu_notice[0])ed_text(0,17,216,&AF_EDH,ed_menu_notice,ED_PINK,ed_plate_color(222));
    else {
        ed_text(0,19,90,&AF_EDH,"OCT- BACK",ED_MID,ed_plate_color(222));
        ed_text(102,19,114,&AF_EDH,ed_menu_mode==ED_MENU_LOAD ? "OCT+ LOAD" : ed_menu_mode==ED_MENU_OVERWRITE ? "OCT+ CONFIRM" : "OCT+ SAVE",ED_TEXT,ed_plate_color(222));
    }
    cv_blit(12,203);ed_menu_dirty=0;
}
/* Selection and queued playback have distinct outlines; only existing cells and + are drawn. */
static void ed_pattern_draw(uint32_t force)
{
    static uint32_t cache=UINT32_MAX,source_cache=UINT32_MAX;
    uint32_t key=ed_pattern_cursor|((uint32_t)ed_pattern_count<<8)|((uint32_t)sq.active<<16)|((uint32_t)sq.pending<<24)|((uint32_t)ed_pattern_page<<31),i;
    char text[32];
    if(!force && cache==key && source_cache==((uint32_t)ed_pattern_source|((uint32_t)ed_selected<<8)|((uint32_t)(ed_delete_ask|((uint32_t)ed_copy_ask<<6))<<16)|((uint32_t)ed_copy_armed<<31)))return;
    if(ed_copy_ask) {
        ed_gui_frame();ed_gui_header("COPY?",6,"OVERWRITE",1);
        ed_gui_begin(12,72,216,50);ed_text(0,18,216,&AF_EDH,"Are you sure?",ED_TEXT,ed_plate_color(90));
        put_str(text,"P",sizeof text);fmt_int(text+1,ed_copy_from+1);put_str(text+str_len(text)," > P",8);fmt_int(text+str_len(text),ed_copy_ask);
        ed_text(0,42,216,&AF_EDH,text,ED_PINK,ed_plate_color(114));cv_blit(12,72);
        ed_gui_begin(12,136,216,50);ed_text(0,12,216,&AF_EDH,"OCT+ COPY",ED_TEXT,ed_plate_color(148));
        ed_text(0,38,216,&AF_EDM,"OCT- CANCEL",ED_MID,ed_plate_color(174));cv_blit(12,136);
        cache=key;source_cache=(uint32_t)ed_pattern_source|((uint32_t)ed_selected<<8)|((uint32_t)(ed_copy_ask<<6)<<16)|((uint32_t)ed_copy_armed<<31);return;
    }
    if(ed_delete_ask) {
        ed_gui_frame();
        ed_gui_header("DELETE?",6,"PATTERN",1);
        ed_gui_begin(12,82,216,50);ed_text(0,22,216,&AF_EDH,"Are you sure?",ED_TEXT,ed_plate_color(104));cv_blit(12,82);
        ed_gui_begin(12,133,216,50);ed_text(0,12,216,&AF_EDH,"OCT- DELETE",ED_PINK,ed_plate_color(145));
        ed_text(0,38,216,&AF_EDS,"OCT+ CANCEL / SEQ HOME",ED_MID,ed_plate_color(171));cv_blit(12,133);
        cache=key;source_cache=(uint32_t)ed_pattern_source|((uint32_t)ed_selected<<8)|((uint32_t)(ed_delete_ask|((uint32_t)ed_copy_ask<<6))<<16)|((uint32_t)ed_copy_armed<<31);return;
    }
    /* Restore the browser after confirmation/cancel without leaving the page. */
    if(source_cache&(0x7fffu<<16))ed_gui_frame();
    {
        char right[20];
        if(ed_copy_armed) {
            put_str(right,"S",sizeof right);
            if(ed_pattern_source==ed_pattern_count)put_str(right+1,"+",2);else fmt_int(right+1,ed_pattern_source+1);
            put_str(right+str_len(right),">P",4);fmt_int(right+str_len(right),ed_pattern_cursor+1);
        } else {
            put_str(right,ed_pattern_page ? "2/2 V" : (ed_pattern_count>16 ? "1/2 V" : "V"),sizeof right);
            fmt_int(right+str_len(right),ed_selected+1);
        }
        ed_gui_header(ed_copy_armed ? "COPY" : "PATTERNS",6,right,1);
    }
    for(i=ed_pattern_page*16u;i<(ed_pattern_page+1u)*16u;++i) {
        uint32_t x=12+55*(i%4),y=48+37*((i%16)/4);int selected=i==ed_pattern_cursor;
        uint16_t bg=ed_plate_color(y+16),ink=selected ? ED_DARK : ED_TEXT;
        ed_gui_begin(x,y,51,33);
        if(i<ed_pattern_count || (i==ed_pattern_count && i<ED_PATTERNS)) {
            cv_rrect(0,0,51,33,3,i==ed_pattern_source ? ED_TEXT : selected ? ED_PINK : ED_LINE,selected ? ED_PINK : bg);
            if(i==ed_pattern_count)put_str(text,"+",sizeof text);else fmt_int(text,(int32_t)i+1);
            cv_rrect(2,2,47,29,1,selected ? ED_PINK : bg,selected ? ED_PINK : bg);
            ed_text(0,14,51,&AF_EDP,text,ink,selected ? ED_PINK : bg);
            if(i==sq.active)cv_rect(8,27,35,2,selected ? ED_DARK : ED_PINK);
            else if(i==sq.pending)cv_rect(21,27,9,2,selected ? ED_DARK : ED_TEXT);
        }
        cv_blit(x,y);
    }
    ed_gui_begin(12,203,216,31);cv_line(1,4,215,4,RGB(74,81,84));
    ed_text(0,19,216,&AF_EDF,"OCT- DELETE / ALGO COPY / OCT+ OK",ED_TEXT,ed_plate_color(222));cv_blit(12,203);
    cache=key;source_cache=(uint32_t)ed_pattern_source|((uint32_t)ed_selected<<8)|((uint32_t)ed_copy_armed<<31);
}
static void ed_mixer_draw(uint32_t force)
{
    static uint32_t ms,volumes[ED_NVOICE],levels[ED_NVOICE],states[ED_NVOICE],bank=255;
    uint32_t t,current_bank=ed_selected<4 ? 0u : 4u;
    int sample=force || fm1_ms-ms>=100u;
    if(force)ed_gui_header("MIXER / 6",7,"SELECT V",1);
    if(force || bank!=current_bank) {
        ed_gui_begin(12,210,216,24);
        ed_text(0,6,216,&AF_EDS,current_bank ? "K1 V5 / K2 V6" : "K1-K4 V1-V4",ED_MID,ed_plate_color(216));
        ed_text(0,19,216,&AF_EDS,"OCT- MUTE / OCT+ SOLO",ED_MID,ed_plate_color(229));cv_blit(12,210);bank=current_bank;
    }
    for(t=0;t<ED_NVOICE;++t) {
        uint32_t x=12+36*t,v=ed_control[t][ED_VOLUME],state=((sq.solo>>t)&1u)|((uint32_t)((sq.muted>>t)&1u)<<1)|((uint32_t)(ed_selected==t)<<2),level=0,j;
        static const uint16_t threshold[12]={32,64,128,256,512,1024,2048,4096,8192,16384,24576,32000};
        while(level<12 && ed_voice_peak[t]>=threshold[level])++level;
        if(force || states[t]!=state) {
            char name[4]={'V',(char)('1'+t),0};
            ed_gui_begin(x,46,34,24);ed_text(0,12,34,&AF_EDH,name,ed_selected==t ? ED_PINK : ED_TEXT,ed_plate_color(58));cv_blit(x,46);
            ed_gui_begin(x,190,34,18);
            for(j=0;j<2;++j) {
                int on=state&(j ? 1u : 2u);uint16_t bg=on ? ED_PINK : ED_DARK;
                cv_rrect(j*18,0,16,17,2,on ? ED_PINK : ED_LINE,ed_plate_color(198));
                cv_rect(j*18+1,1,14,15,bg);ed_text(j*18,8,16,&AF_EDM,j ? "S" : "M",on ? ED_DARK : ED_MID,bg);
            }
            cv_blit(x,190);
        }
        if(force || volumes[t]!=v || ((states[t]^state)&4u)) {
            char name[8];
            for(j=0;j<3;++j) {
                int32_t top=(int32_t)j*30,knob=80-(int32_t)(v*80/127);
                ed_gui_begin(x,73+top,24,30);
                cv_rect(10,0,3,30,ED_LINE);cv_rect(10,knob-top,3,90-knob,ED_PINK);
                cv_rrect(1,knob-top,22,9,2,ED_TEXT,ED_PINK);
                cv_rect(3,knob-top+2,18,5,ed_selected==t ? RGB(54,62,67) : ED_TEXT);
                cv_blit(x,73+top);
            }
            ed_gui_begin(x,168,24,18);fmt_int(name,(int32_t)(v*100/127));
            ed_text(0,9,24,&AF_EDS,name,ED_TEXT,ed_plate_color(177));cv_blit(x,168);volumes[t]=v;
        }
        if(sample && (force || levels[t]!=level)) {
            for(j=0;j<3;++j) {
                uint32_t k;ed_gui_begin(x+27,74+j*30,6,30);
                for(k=0;k<4;++k) {
                    uint32_t segment=11u-(j*4+k);
                    uint16_t color=segment>=10 ? RGB(248,74,80) : segment>=8 ? RGB(240,192,65) : RGB(75,213,150);
                    cv_rect(0,k*7,6,5,segment<level ? color : ED_LINE);
                }
                cv_blit(x+27,74+j*30);
            }
            levels[t]=level;
        }
        states[t]=state;
    }
    if(sample)ms=fm1_ms;
}
static void ed_random_draw(int force)
{
    static uint32_t previous=UINT32_MAX;
    uint32_t state=ed_random_all|(ed_random_wide<<1)|(ed_random_result<<2)|(ed_load_pending<<4)|(ed_selected<<5);
    if(!force && state==previous)return;
    previous=state;
    const char *roles[]={"KICK","RIM / CLAP","SNARE","PERCUSSION","CLOSED HAT","HAT / ZAP"};
    const char *labels[]={"Target","Range"};
    const char *values[]={ed_random_all ? "WHOLE KIT" : roles[ed_selected],ed_random_wide ? "WIDE" : "TIGHT"};
    for(uint32_t k=0;k<2;++k) {
        uint32_t x=12+k*110;
        ed_gui_begin(x,61,106,65);
        cv_rrect(0,0,106,65,2,ED_LINE,ed_plate_color(90));cv_rect(1,1,104,63,ED_DARK);
        ed_text(0,17,106,&AF_EDH,labels[k],ED_MID,ED_DARK);
        ed_text(0,40,106,&AF_EDH,values[k],ED_TEXT,ED_DARK);
        cv_blit(x,61);
    }
    ed_gui_begin(12,154,216,54);
    cv_rrect(0,0,216,54,2,ED_LINE,ed_plate_color(180));cv_rect(1,1,214,52,ED_DARK);
    uint16_t button=ed_load_pending ? ED_LINE : ED_PINK;
    cv_rrect(4,4,208,25,2,button,ED_DARK);
    cv_rect(6,5,204,23,button);
    ed_text(4,16,208,&AF_EDH,"OCT+ Generate",ED_DARK,button);
    const char *status=ed_load_pending ? "APPLYING" : ed_random_result==2 ? "BUSY" :
                       ed_random_result==1 ? "GENERATED" : "BLACK KEYS SELECT VOICE";
    ed_text(0,37,216,&AF_EDS,status,ED_MID,ED_DARK);cv_blit(12,154);
}
static void ed_draw(uint32_t force)
{
    ed_meter_enabled=ed_page==ED_MIXPAGE && !ed_menu_mode;
    static uint8_t drawn_focus[4],drawn_disabled[4];
    uint32_t k,status=ed_status(),page_changed,voice_changed;
    int32_t focus=(int32_t)(fm1_ms-ed_focus_until)<0 ? ed_focus : -1;
    force|=ed_force_redraw;ed_force_redraw=0;
    if(ed_menu_mode || !ed_osc_page())ed_wt_preview_request=0;
    if(ed_menu_mode) {ed_menu_draw(force);return;}
    page_changed=force || ed_drawn_page!=ed_page;voice_changed=ed_drawn_voice!=ed_selected;
    if(page_changed)ed_gui_frame();
    if(ed_page==ED_PATTERNPAGE) {
        ed_pattern_draw(page_changed);ed_drawn_page=ed_page;return;
    }
    if(ed_page==ED_MIXPAGE) {
        ed_mixer_draw(page_changed);ed_drawn_page=ed_page;return;
    }
    if(page_changed || voice_changed) {
        const uint8_t icons[]={0,0,2,1,1,3,3,4,5,6,7,7,6,5,1,1,2};
        char voice[4]={'V',(char)('1'+ed_selected),0,0};ed_gui_header(ed_titles[ed_page],icons[ed_page],voice,0);
    }
    if(ed_page==ED_RANDOMPAGE)ed_random_draw(page_changed || voice_changed);
    else if(ed_page==ED_SEQPAGE) {
        const char *labels[4]={"BPM","SWING","STEPS","MASTER"};
        uint32_t values[4]={ed_bpm,ed_swing,ed_length,ed_master};
        uint32_t section=sq.running && sq.idx[ED_PATTERN_CLOCK]>=0 ? (uint32_t)sq.idx[ED_PATTERN_CLOCK]/16u : ed_bar;
        uint8_t selected_length=(uint8_t)track_len(&pat[sq.active],ed_selected);
        if(page_changed || voice_changed || selected_length!=ed_drawn_track_length) {
            char label[10]="LEN ";fmt_int(label+4,selected_length);
            ed_gui_begin(151,11,46,20);ed_text(0,10,46,&AF_EDS,label,ED_MID,ED_HEAD);cv_blit(151,11);
            ed_drawn_track_length=selected_length;
        }
        if(page_changed || ed_drawn_pattern!=sq.active || ed_drawn_pending!=sq.pending ||
           ed_bar!=((ed_drawn_status>>4)&15u) || ed_drawn_values[2]!=ed_length || ed_drawn_section!=section) {
            char label[8];put_str(label,"P",sizeof label);fmt_int(label+1,sq.active+1);
            ed_gui_begin(12,44,216,20);
            ed_text(0,10,24,&AF_EDM,label,sq.pending!=sq.active ? ED_PINK : ED_TEXT,ed_plate_color(54));
            for(k=0;k<4;++k) {
                uint16_t fill=k>=ed_length/16u ? ED_DARK : k==section ? ED_PINK : RGB(115,123,128);
                cv_rrect(26+44*k,6,42,9,1,k==ed_bar ? ED_TEXT : ED_LINE,ed_plate_color(54));
                cv_rect(27+44*k,7,40,7,fill);
            }
            cv_blit(12,44);ed_drawn_section=(uint8_t)section;
        }
        for(k=0;k<ED_NVOICE;++k) {
            uint8_t length=(uint8_t)track_len(&pat[sq.active],k);
            uint32_t play=sq.running && sq.idx[k]<length ? (uint32_t)(sq.idx[k]+1) : 0;
            uint32_t key=pat[sq.active].main[k][ed_bar]|play<<16|(uint32_t)(ed_selected==k)<<24|
                (uint32_t)((seq_mutes()>>k)&1u)<<25|(uint32_t)((sq.solo>>k)&1u)<<31|(uint32_t)ed_bar<<29;
            if(page_changed || length!=ed_grid_length_cache[k] || ((key^ed_grid_cache[k])&~(127u<<16)) || ((ed_drawn_status^status)&(ED_VOICE_MASK<<24)))ed_grid_row(k,length);
            else if(key!=ed_grid_cache[k]) {
                ed_grid_marker(k,ed_grid_cache[k],0);ed_grid_marker(k,key,1);
            }
            ed_grid_cache[k]=key;ed_grid_length_cache[k]=length;
        }
        for(k=0;k<4;++k) {
            if(page_changed || ed_drawn_values[k]!=values[k]) {
                char b[16];ed_gui_begin(14+108*(k&1u),180+27*(k/2),104,25);
                cv_text_on(0,3,&AF_EDH,labels[k],ED_MID,ed_plate_color(193+27*(k/2)));
                fmt_int(b,(int32_t)values[k]);ed_text(56,11,46,&AF_EDH,b,ED_TEXT,ed_plate_color(193+27*(k/2)));
                cv_blit(14+108*(k&1u),180+27*(k/2));ed_drawn_values[k]=values[k];
            }
        }
    } else if(ed_osc_page()) {
        uint32_t position_param=ed_position_param();
        uint8_t wave=ed_control[ed_selected][ed_pages[ed_page][0]];
        uint8_t position=wave>=ED_WAVETABLE ? ed_control[ed_selected][position_param] : 0;
        uint8_t position_focus=wave>=ED_WAVETABLE && focus==(int32_t)position_param;
        uint32_t osc=ed_page==ED_OSC2PAGE;
        uint32_t request=wave>=ED_WAVETABLE && ed_control[ed_selected][ED_WT_DEPTH+4*osc]!=64 ?
                         1u+2u*ed_selected+osc : 0;
        ed_wt_preview_request=request;
        uint32_t sample=ed_wt_preview_sample;
        uint16_t morph=request && (sample>>16)==request ? (uint16_t)sample : ed_wavetable_position(position);
        if(page_changed || voice_changed || wave!=ed_drawn_values[0] ||
           position!=ed_drawn_wt_position || position_focus!=ed_drawn_wt_focus ||
           (morph!=ed_drawn_wt_morph && fm1_ms-ed_wt_curve_ms>=50u)) {
            ed_osc_curve_draw(wave,position,morph,position_focus);
            ed_drawn_wt_morph=morph;ed_wt_curve_ms=fm1_ms;
        }
        ed_drawn_wt_position=position;ed_drawn_wt_focus=position_focus;
        for(k=0;k<4;++k) {
            int32_t p=ed_pages[ed_page][k];
            uint32_t value=ed_control[ed_selected][p];
            uint8_t focused=focus==p;
            if(page_changed || voice_changed || value!=ed_drawn_values[k] || focused!=drawn_focus[k])
                ed_osc_control_draw(k,p,value,focused);
            drawn_focus[k]=focused;ed_drawn_values[k]=value;
        }
    } else {
        if(ed_page==ED_LEVELPAGE && (page_changed || fm1_ms-ed_meter_ms>=200u))ed_meters_sample();
        uint32_t values[4];
        int envelope=ed_env_page(),wt_envelope=ed_wt_env_page(),curve_changed=page_changed || voice_changed;
        for(k=0;k<4;++k) {
            int32_t p=ed_pages[ed_page][k];
            values[k]=p>=0 ? ed_control[ed_selected][p] : p<-1 ? ed_meter_values[-p-2] : 0;
            if(values[k]!=ed_drawn_values[k])curve_changed=1;
        }
        if(envelope) {
            uint8_t position=wt_envelope ? ed_control[ed_selected][ED_WT_POSITION+ed_second_env()] : 0;
            if(curve_changed || position!=ed_drawn_wt_position)ed_envelope_draw(values,wt_envelope,position);
            ed_drawn_wt_position=position;
        }
        for(k=0;k<4;++k) {
            int32_t p=ed_pages[ed_page][k];int active=p>=0 && focus==p;
            int disable=(envelope && !wt_envelope && k==2 && values[3]) ||
                (ed_ladder_control(p) && ed_control[ed_selected][ED_FILTER_MODEL]==ED_CLASSIC);
            int full=page_changed || voice_changed || drawn_focus[k]!=active || drawn_disabled[k]!=disable;
            if(page_changed || voice_changed || values[k]!=ed_drawn_values[k] || drawn_focus[k]!=active ||
               drawn_disabled[k]!=disable ||
               (ed_page==ED_LEVELPAGE && ((k==2 && (ed_drawn_cpu_avg!=ed_meter_values[0] ||
                 ed_drawn_ladder_eco!=ed_ladder_eco_requested)) || (k==3 && ed_drawn_two!=ed_meter_two))))
                ed_control_draw(k,p,values[k],active,envelope,disable,full);
            drawn_focus[k]=(uint8_t)active;drawn_disabled[k]=(uint8_t)disable;ed_drawn_values[k]=values[k];
        }
    }
    ed_drawn_cpu_avg=ed_meter_values[0];ed_drawn_two=ed_meter_two;
    ed_drawn_ladder_eco=ed_ladder_eco_requested;
    ed_drawn_pattern=sq.active;ed_drawn_pending=sq.pending;
    ed_drawn_page=ed_page;ed_drawn_voice=ed_selected;ed_drawn_status=status;
}
