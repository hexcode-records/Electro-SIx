/* SPDX-License-Identifier: GPL-3.0-only */
/* Six Electro Six voices driven by the Elixir sequencer. */
#include "ed_kit.h"
#include "ed_factory.h"
#include "ed_factory_patterns.h"
#include "ed_random_patch.h"
#include "ed_random_levels.h"
#define ED_QUEUE 64u
#define ED_PATTERNS 32u
/* The first silent track carries the master pattern length and playhead. */
#define ED_PATTERN_CLOCK ED_NVOICE
_Static_assert(ED_PATTERN_CLOCK<NTRACK,"a silent track is required for the pattern clock");
/* Only the exposed drum data is persisted, never upstream locks/generators. */
typedef struct {uint8_t length,swing,velocity[ED_NVOICE][64];} ed_pattern_t;
typedef struct {
    uint8_t count;
    ed_pattern_t pattern[ED_PATTERNS];
    /* Appended after the format 8 data. Zero expands to the full pattern length. */
    uint8_t track_length[ED_PATTERNS][ED_NVOICE];
} ed_patterns_t;
static ed_patterns_t ed_pending_patterns;
static volatile uint8_t ed_patterns_pending,ed_pattern_count=ED_FACTORY_PATTERN_COUNT;
static uint8_t ed_pattern_seen;
static volatile uint16_t ed_voice_peak[ED_NVOICE];
/* UI requests meters; core 0 snapshots the flag once, before publishing core 1's job. */
static volatile uint8_t ed_meter_enabled;
static volatile uint8_t ed_ladder_eco_requested;
static volatile uint32_t ed_wt_preview_request,ed_wt_preview_sample;
static uint8_t ed_meter_block;
static void midi_service(void);
static volatile uint8_t out_hush;
static volatile int32_t out_gain;
static int32_t master_q12;
static ed_kit_t ed_pending_kit;
static volatile uint8_t ed_load_pending;
static char ed_current_kit_name[ED_KIT_NAME]="Electro Init";
static int ed_request_kit(const ed_kit_t *kit)
{
    if(ed_load_pending || !ed_kit_valid(kit))return -1;
    memcpy(&ed_pending_kit,kit,sizeof ed_pending_kit);
    RING_PUBLISH();ed_load_pending=1;return 0;
}
static ed_voice_t ed_voices[ED_NVOICE];
static int16_t ed_wavetable_ram[sizeof ed_wavetable/sizeof ed_wavetable[0]][ED_WT_FRAMES][ED_WT_LENGTH+1] POOL;
static volatile uint8_t ed_control[ED_NVOICE][ED_NPARAM];
static uint8_t ed_snapshot[ED_NVOICE][ED_NPARAM];
static volatile uint8_t ed_selected,ed_bar,ed_length=16,ed_swing,ed_master=127;
static volatile uint16_t ed_bpm=120;
static uint32_t ed_random_seed=0xb3a04371u;

static void ed_random_voice(uint8_t *p,uint32_t track,int wide)
{
    uint32_t variant=ed_random_below(&ed_random_seed,ED_RANDOM_VARIANTS);
    uint8_t volume=p[ED_VOLUME],pan=p[ED_PAN],tune=p[ED_TUNE],channel=p[ED_MIDI_CHANNEL];
    ed_random_patch(p,track,wide,variant);
    p[ED_LEVEL]=ed_random_levels[wide][track][variant][0];
    p[ED_LEVEL2]=ed_random_levels[wide][track][variant][1];
    p[ED_VOLUME]=volume;p[ED_PAN]=pan;p[ED_TUNE]=tune;p[ED_MIDI_CHANNEL]=channel;
}

static int ed_randomize(uint32_t track,int all,int wide)
{
    ed_kit_t kit;
    if(ed_load_pending || track>=ED_NVOICE)return -1;
    memcpy(kit.name,ed_current_kit_name,sizeof kit.name);
    if(all) {
        memset(kit.name,0,sizeof kit.name);
        memcpy(kit.name,"Random Electro",sizeof "Random Electro");
    }
    kit.master=ed_master;
    /* A roll assembles a complete patch on the UI side. The existing kit handoff
       applies it at an audio block boundary with a short fade. */
    ed_random_seed^=fm1_ticks();
    if(!ed_random_seed)ed_random_seed=0xb3a04371u;
    for(uint32_t t=0;t<ED_NVOICE;++t) {
        for(uint32_t p=0;p<ED_NPARAM;++p)kit.voice[t][p]=ed_control[t][p];
        if(all || t==track)ed_random_voice(kit.voice[t],t,wide);
    }
    return ed_request_kit(&kit);
}
static volatile uint32_t ed_q[ED_QUEUE];
static volatile uint8_t ed_qw,ed_qr;
static uint32_t ed_trigger_count[ED_NVOICE],ed_queue_dropped;
static ed_sample_t ed_mix[2][BLOCK] __attribute__((aligned(64)));
#if UAC_STEMS
_Static_assert(UAC_NCH == 2 + ED_NVOICE, "USB carries the stereo mix and all six tracks");
/* Published with the core job. Each core writes only its own stem channels. */
static int16_t *ed_usb_block;
#endif
#if FELUCCA_CPU2
static ed_voice_t ed_recovery[ED_GROUP_VOICES];
#endif
static uint8_t ed_two_cores;
static const uint8_t ED_NOTES[ED_NVOICE]={36,48,60,72,84,96};
enum { ED_AUDITION=1,ED_TRANSPORT,ED_TOGGLE,ED_MUTE,ED_RECORD,ED_CLEAR,ED_PATTERN,ED_NEW_PATTERN,ED_SOLO,ED_DELETE_PATTERN,ED_MIX_MUTE,ED_MIX_SOLO,ED_PATTERN_TOGGLE,ED_COPY_PATTERN,ED_TRACK_LENGTH,ED_PATTERN_LENGTH };
static void ed_post(uint32_t command,uint32_t track,uint32_t step)
{
    uint8_t w=ed_qw;
    if ((uint8_t)(w-ed_qr)>=ED_QUEUE) {++ed_queue_dropped;return;}
    ed_q[w%ED_QUEUE]=command|(track<<8)|((step&63u)<<16);
    RING_PUBLISH();ed_qw=(uint8_t)(w+1);
}
static void ed_seq_trigger(uint32_t track,uint32_t velocity)
{
    if (track>=ED_NVOICE || !velocity || (seq_mutes()&(1u<<track)))return;
    /* A rate change is applied at retrigger, where the ladder state is reset. */
    ed_ladder_quality(&ed_voices[track],ed_ladder_eco_requested);
    ed_trigger(&ed_voices[track],(uint8_t)velocity);
    ++ed_trigger_count[track];
}
static void ed_seed_voice(uint32_t t)
{
    /* Independent random streams for simultaneous identical patches. */
    ed_voices[t].osc[0].rng^=t*0x45d9f3bu;
    ed_voices[t].osc[1].rng^=t*0x27d4eb2du;
}
static void ed_silence(void)
{
    uint32_t t;
    uint8_t eco=ed_ladder_eco_requested;
    for(t=0;t<ED_NVOICE;++t) {
        memset(&ed_voices[t],0,sizeof ed_voices[t]);
        ed_voices[t].ladder_eco=eco;
        ed_configure(&ed_voices[t],ed_snapshot[t]);
        ed_seed_voice(t);
    }
}
static void ed_init(void)
{
    uint32_t t,i;
    ed_selected=ed_bar=ed_swing=ed_qw=ed_qr=0;
    ed_length=16;ed_bpm=120;ed_master=127;ed_two_cores=0;ed_queue_dropped=0;ed_load_pending=0;
    ed_ladder_eco_requested=1;
    /* Share one immutable RAM copy between the two render cores. */
    memcpy(ed_wavetable_ram,ed_wavetable,sizeof ed_wavetable_ram);
    ed_wavetable_audio=ed_wavetable_ram;
    memset((void *)ed_voice_peak,0,sizeof ed_voice_peak);ed_patterns_pending=0;ed_pattern_count=ED_FACTORY_PATTERN_COUNT;ed_pattern_seen=0;ed_meter_enabled=ed_meter_block=0;
    memcpy(ed_current_kit_name,ed_factory[0].name,ED_KIT_NAME);
    for(t=0;t<ED_NVOICE;++t) {
        for(i=0;i<ED_NPARAM;++i)ed_control[t][i]=ed_snapshot[t][i]=ed_factory[0].voice[t][i];
        ed_trigger_count[t]=0;
    }
    ed_silence();
}
/* Factory role order: kick, rim/percussion, snare, tom, short hat, laser/FX. */
static void ed_factory_patterns(void)
{
    uint32_t n,t,k;
    ed_pattern_count=ED_FACTORY_PATTERN_COUNT;
    for(n=0;n<ED_FACTORY_PATTERN_COUNT;++n) {
        const ed_factory_groove_t *g=&ed_factory_grooves[n];
        seq_clear_pattern(&pat[n]);pat[n].shuffle=g->swing;
        for(t=0;t<NTRACK;++t)pat[n].len[t]=g->length;
        for(t=0;t<ED_NVOICE;++t)for(k=0;k<g->length;++k)if(g->velocity[t][k]) {
            pat[n].step[t][k].volume=STEP_ACTIVE_MASK|g->velocity[t][k];main_set(&pat[n],t,k,1);
        }
    }
    ed_length=ed_factory_grooves[0].length;ed_swing=ed_factory_grooves[0].swing;
}
static void ed_sequence_init(void)
{
    par[PAR_BPM]=120;par[PAR_SHUFFLE]=0;sq.sync_ext=0;
    sq.active=sq.pending=0;sq.song_mode=sq.rec=0;pat_keep=1;sq.realign_pat=1;
    sq.solo=0;sq.muted=ED_HIDDEN_MASK; /* Upstream has seven tracks; only the first six are exposed. */
    ed_factory_patterns();
    seq_tempo_changed();
}
static void ed_patterns_capture(ed_patterns_t *out)
{
    uint32_t n,t,k;
    memset(out,0,sizeof *out);out->count=ed_pattern_count;
    for(n=0;n<out->count;++n) {
        out->pattern[n].length=pat[n].len[ED_PATTERN_CLOCK];out->pattern[n].swing=pat[n].shuffle;
        for(t=0;t<ED_NVOICE;++t) {
            out->track_length[n][t]=pat[n].len[t];
            for(k=0;k<64;++k)if(main_on(&pat[n],t,k))
                out->pattern[n].velocity[t][k]=pat[n].step[t][k].volume&STEP_VOLUME_MASK;
        }
    }
}
static int ed_patterns_valid(const ed_patterns_t *in)
{
    uint32_t n,t,k;
    if(!in->count || in->count>ED_PATTERNS)return 0;
    for(n=0;n<in->count;++n) {
        const ed_pattern_t *p=&in->pattern[n];
        if(p->length<16 || p->length>64 || p->length%16 || p->swing>127)return 0;
        for(t=0;t<ED_NVOICE;++t) {
            if(in->track_length[n][t]>p->length)return 0;
            for(k=0;k<64;++k)if(p->velocity[t][k]>127)return 0;
        }
    }
    return 1;
}
static void ed_pattern_sync(void)
{
    if(ed_pattern_seen!=sq.active) {
        ed_pattern_seen=sq.active;ed_length=pat[sq.active].len[ED_PATTERN_CLOCK];ed_swing=pat[sq.active].shuffle;ed_bar=0;
    }
}
static void ed_resize_pattern(uint8_t length)
{
    pattern_t *p=&pat[sq.active];
    uint32_t t,previous=p->len[ED_PATTERN_CLOCK];
    for(t=0;t<NTRACK;++t) {
        if(t>=ED_NVOICE || p->len[t]==previous || p->len[t]>length)p->len[t]=length;
    }
    ed_length=length;
    if(ed_bar>=length/16u)ed_bar=(uint8_t)(length/16u-1u);
}
static void ed_patterns_apply(void)
{
    uint32_t n,t,k;uint8_t was_running=sq.running;
    /* Kit changes use the existing mute/fade; pattern-only changes never enter here. */
    seq_stop_now();
    for(n=0;n<ED_PATTERNS;++n) {
        seq_clear_pattern(&pat[n]);
        if(n>=ed_pending_patterns.count)continue;
        pat[n].shuffle=ed_pending_patterns.pattern[n].swing;
        for(t=0;t<NTRACK;++t)pat[n].len[t]=ed_pending_patterns.pattern[n].length;
        for(t=0;t<ED_NVOICE;++t) {
            uint8_t length=ed_pending_patterns.track_length[n][t];
            if(length)pat[n].len[t]=length;
            for(k=0;k<64;++k) {
                uint8_t v=ed_pending_patterns.pattern[n].velocity[t][k];
                pat[n].step[t][k].volume=STEP_ACTIVE_MASK|v;main_set(&pat[n],t,k,v!=0);
            }
        }
    }
    ed_pattern_count=ed_pending_patterns.count;sq.active=sq.pending=0;sq.load_pending=0;
    ed_pattern_seen=255;ed_pattern_sync();pat_backup=pat[0];sq.gsync=(1u<<NTRACK)-1u;
    ed_patterns_pending=0;
    if(was_running)seq_start(1);
}
static void ed_delete_pattern(uint32_t index)
{
    uint32_t n,active=sq.active,pending=sq.pending;int replaced=index==active;
    if(index>=ed_pattern_count)return;
    if(ed_pattern_count==1) {
        seq_clear_pattern(&pat[0]);pat[0].shuffle=0;for(n=0;n<NTRACK;++n)pat[0].len[n]=16;
        sq.active=sq.pending=0;sq.load_pending=1;seq_pattern_activate();
    } else {
        for(n=index;n+1<ed_pattern_count;++n)pat[n]=pat[n+1];
        --ed_pattern_count;seq_clear_pattern(&pat[ed_pattern_count]);
        if(active>index)--active;else if(active==index && active>=ed_pattern_count)active=0;
        if(pending>index)--pending;else if(pending==index)pending=active;
        sq.active=(uint8_t)active;sq.pending=(uint8_t)pending;
        if(replaced) {
            /* Continue with the neighbour immediately, keeping the output and transport alive. */
            sq.pending=sq.active;sq.load_pending=1;seq_pattern_activate();
        } else {pat_backup=pat[active];sq.load_pending=sq.pending!=sq.active;}
    }
    ed_pattern_seen=255;ed_pattern_sync();
}
static void ed_commands(void)
{
    while(ed_qr!=ed_qw) {
        uint32_t event=ed_q[ed_qr%ED_QUEUE],cmd=event&255u,t=(event>>8)&255u,s=(event>>16)&63u;
        RING_PUBLISH();ed_qr++;
        if(cmd==ED_TRANSPORT) {
            if(sq.running)seq_stop_now();else seq_start(1);
        } else if(cmd==ED_PATTERN) {
            if(s<ed_pattern_count && s!=sq.active)seq_set_next_pattern(s);
            else if(s==sq.active) {sq.pending=sq.active;sq.load_pending=0;}
            ed_pattern_sync();
        } else if(cmd==ED_NEW_PATTERN) {
            if(ed_pattern_count<ED_PATTERNS) {
                uint32_t n=ed_pattern_count++,v;
                seq_clear_pattern(&pat[n]);pat[n].shuffle=ed_swing;
                for(v=0;v<NTRACK;++v)pat[n].len[v]=ed_length;
                /* track field holds source+1; zero means a new empty pattern. */
                if(t && t<=n)pat[n]=pat[t-1];
                seq_set_next_pattern(n);ed_pattern_sync();
            }
        } else if(cmd==ED_COPY_PATTERN) {
            if(t<ed_pattern_count && s<ed_pattern_count && t!=s) {
                pat[s]=pat[t];
                if(s==sq.active) {
                    pat_backup=pat[s];sq.gsync=(1u<<NTRACK)-1u;
                    ed_pattern_seen=255;ed_pattern_sync();seq_set_shuffle_from(sq.active);
                }
            }
        } else if(cmd==ED_DELETE_PATTERN) {ed_delete_pattern(s);
        } else if(cmd==ED_PATTERN_LENGTH) {
            if(s==sq.active)ed_resize_pattern((uint8_t)clamp32((int32_t)ed_length+16*((int32_t)t-4),16,64));
        } else if(cmd==ED_RECORD) sq.rec^=1;
        else if(t<ED_NVOICE) {
            if(cmd==ED_AUDITION) {if(!sq.running)ed_seq_trigger(t,100);seq_add_note(t,100,36);}
            else if(cmd==ED_MIX_MUTE) {
                if(sq.solo) {sq.solo=0;sq.muted=ED_HIDDEN_MASK|(1u<<t);}
                else sq.muted^=(uint8_t)(1u<<t);
            } else if(cmd==ED_MIX_SOLO) {
                if(sq.muted&(1u<<t)) {sq.muted=ED_HIDDEN_MASK;sq.solo=(uint8_t)(1u<<t);}
                else sq.solo^=(uint8_t)(1u<<t);
            }
            else if(cmd==ED_SOLO)sq.solo^=(uint8_t)(1u<<t);
            else if(cmd==ED_MUTE)sq.muted^=(uint8_t)(1u<<t);
            else if(cmd==ED_TRACK_LENGTH) {
                if(s!=sq.active)continue;
                int32_t length=(int32_t)track_len(&pat[s],t)+(int32_t)(event>>24)-64;
                pat[s].len[t]=(uint8_t)clamp32(length,1,pat[s].len[ED_PATTERN_CLOCK]);
            }
            else if(cmd==ED_CLEAR) {
                pattern_t *p=&pat[sq.active];
                uint32_t k;
                for(k=0;k<track_len(p,t);++k) {
                    step_reset(&p->step[t][k]);
                    p->timing[t][k]=7u<<4;
                    main_set(p,t,k,0);
                }
            }
            else if(cmd==ED_TOGGLE || cmd==ED_PATTERN_TOGGLE) {
                uint32_t n=cmd==ED_PATTERN_TOGGLE ? event>>24 : sq.active;
                if(n>=ed_pattern_count || s>=track_len(&pat[n],t))continue;
                int on=!main_on(&pat[n],t,s);
                pat[n].step[t][s].volume=STEP_ACTIVE_MASK|100u;
                main_set(&pat[n],t,s,on);
            }
        }
    }
}
static void ed_midi(uint32_t st,uint32_t note,uint32_t velocity)
{
    uint32_t t,ch=st&15u;
    if(st==0xFAu) {if(!out_hush)seq_start(1);return;}
    if(st==0xFCu) {seq_stop_now();return;}
    if((st&0xf0u)==0xb0u && (note==120u || note==123u)) {ed_silence();return;}
    if((st&0xf0u)!=0x90u || !velocity)return;
    for(t=0;t<ED_NVOICE;++t)if(ed_control[t][ED_MIDI_CHANNEL]==ch) {
        uint32_t v,shared=0;
        for(v=0;v<ED_NVOICE;++v)if(v!=t && ed_control[v][ED_MIDI_CHANNEL]==ch)shared=1;
        if(shared && (note<ED_NOTES[t] || note>=ED_NOTES[t]+12u))continue;
        ed_seq_trigger(t,velocity);seq_add_note(t,velocity,36);
    }
}
static inline __attribute__((always_inline)) int ed_block_idle(const ed_voice_t *v,const uint8_t *p)
{
    return !v->active && !v->osc[0].active && !v->osc[1].active &&
        v->drive_weight==(p[ED_DRIVE_TYPE] ? 32767 : 0) && ed_channel_idle(&v->channel[0]);
}
/* Keep the sample loop off the XIP bus while both cores stream oscillator tables. */
static void RAMHOT ed_render_group(uint32_t group)
{
    uint32_t i,t;
    for(t=group*ED_GROUP_VOICES;t<(group+1)*ED_GROUP_VOICES;++t) {
        uint32_t peak=0;
        if(ed_block_idle(&ed_voices[t],ed_snapshot[t])) {
            /* ed_next_stereo would return zero without advancing any state, for the whole block. */
            ed_voices[t].last=0;
            if(t==group*ED_GROUP_VOICES)memset(ed_mix[group],0,sizeof ed_mix[group]);
#if UAC_STEMS
            if(ed_usb_block)
                for(i=0;i<BLOCK;++i)ed_usb_block[i*UAC_NCH+2+t]=0;
#endif
        } else for(i=0;i<BLOCK;++i) {
            ed_sample_t sample=ed_next_stereo(&ed_voices[t],ed_snapshot[t]);
#if UAC_STEMS
            if(ed_usb_block)ed_usb_block[i*UAC_NCH+2+t]=(int16_t)ed_voices[t].last;
#endif
            if(ed_meter_block) {
                uint32_t l=sample.left<0 ? -sample.left : sample.left,r=sample.right<0 ? -sample.right : sample.right;
                if(l>peak)peak=l;if(r>peak)peak=r;
            }
            if(t!=group*ED_GROUP_VOICES) {ed_mix[group][i].left+=sample.left;ed_mix[group][i].right+=sample.right;}
            else ed_mix[group][i]=sample;
        }
        ed_voice_peak[t]=ed_meter_block ?
            (uint16_t)(peak>ed_voice_peak[t] ? peak : ed_voice_peak[t]-ed_voice_peak[t]/64u-(ed_voice_peak[t]!=0)) : 0;
    }
}
/* The RAM audio code is outside the target's flash-relative call range. */
static void (*volatile ed_render_group_job)(uint32_t)=ed_render_group;
static int32_t ed_mix_output(int32_t sum,uint32_t master)
{
    int32_t sample=sum/2,mag=sample<0 ? -sample : sample;
    /* 6 dB mix headroom; a unity-slope knee catches simultaneous peaks. */
    if(mag>24576) {
        int32_t excess=mag-24576;
        mag=24576+excess*8191/(8191+excess);
        sample=sample<0 ? -mag : mag;
    }
    return master==127u ? sample : sample*(int32_t)master/127;
}
static inline __attribute__((always_inline)) void ed_output_frame(int32_t *out,uint32_t i,uint32_t master,int32_t gain,int32_t hardware_master)
{
    int32_t left=ed_mix_output(ed_mix[0][i].left+ed_mix[1][i].left,master);
    int32_t right=ed_mix_output(ed_mix[0][i].right+ed_mix[1][i].right,master);
    if(gain!=4096) {
        left=left*gain/4096;
        right=right*gain/4096;
    }
#if UAC_STEMS
    if(ed_usb_block) {
        int16_t *frame=ed_usb_block+i*UAC_NCH;
        frame[0]=(int16_t)left;
        frame[1]=(int16_t)right;
        if(gain!=4096)
            for(uint32_t t=0;t<ED_NVOICE;++t)frame[2+t]=(int16_t)(frame[2+t]*gain/4096);
    }
#endif
    out[2*i]=left*hardware_master/4096;
    out[2*i+1]=right*hardware_master/4096;
}
static void ed_render(int32_t *out)
{
    uint32_t i,t;
    int loaded=0;
    int32_t hardware_master=master_q12;
    if(ed_load_pending && !out_gain) {
        for(t=0;t<ED_NVOICE;++t)for(i=0;i<ED_NPARAM;++i)ed_control[t][i]=ed_pending_kit.voice[t][i];
        ed_master=ed_pending_kit.master;
        memcpy(ed_current_kit_name,ed_pending_kit.name,ED_KIT_NAME);
        if(ed_patterns_pending)ed_patterns_apply();
        RING_PUBLISH();ed_load_pending=0;loaded=1;
    }
    for(t=0;t<ED_NVOICE;++t) {
        uint32_t changed=0;
        for(i=0;i<ED_NPARAM;++i) {
            uint8_t value=ed_control[t][i];
            changed|=(uint32_t)(ed_snapshot[t][i]^value);ed_snapshot[t][i]=value;
        }
        if(changed && !loaded)ed_configure(&ed_voices[t],ed_snapshot[t]);
    }
    if(loaded)ed_silence();
    if(par[PAR_BPM]!=ed_bpm) {par[PAR_BPM]=ed_bpm;seq_tempo_changed();}
    par[PAR_SHUFFLE]=pat[sq.active].shuffle=ed_swing;
    ed_commands();midi_service();seq_block();ed_pattern_sync();
    ed_meter_block=ed_meter_enabled;
    ed_two_cores=0;
    void (*render_group)(uint32_t)=ed_render_group_job;
#if UAC_STEMS
    ed_usb_block=uac_block();
#endif
#if FELUCCA_CPU2
    memcpy(ed_recovery,&ed_voices[ED_GROUP_VOICES],sizeof ed_recovery);
    if(fm1_cpu1_run(render_group,1)) {
        render_group(0);
        if(fm1_cpu1_wait()==0)ed_two_cores=1;
        else {
            memcpy(&ed_voices[ED_GROUP_VOICES],ed_recovery,sizeof ed_recovery);
            render_group(1);
        }
    } else
#endif
    {render_group(0);render_group(1);}
    uint32_t preview=ed_wt_preview_request;
    if(preview) {
        uint32_t index=preview-1;
        const ed_voice_t *voice=&ed_voices[index/2];
        const ed_source_t *osc=&voice->osc[index%2];
        uint16_t morph=voice->active ? ed_wavetable_morph(osc) : osc->table_position;
        ed_wt_preview_sample=(preview<<16)|morph;
    }
    {
    int32_t target=out_hush || ed_load_pending ? 0 : 4096,gain=out_gain;
    uint32_t master=ed_master;
    if(gain==4096 && target==4096) {
        for(i=0;i<BLOCK;++i)ed_output_frame(out,i,master,4096,hardware_master);
    } else if(!gain && !target) {
        memset(out,0,2u*BLOCK*sizeof *out);
#if UAC_STEMS
        if(ed_usb_block)memset(ed_usb_block,0,BLOCK*UAC_NCH*sizeof *ed_usb_block);
#endif
    }
    else for(i=0;i<BLOCK;++i) {
        if(gain<target)gain=gain+16>target ? target : gain+16;
        if(gain>target)gain=gain-16<target ? target : gain-16;
        ed_output_frame(out,i,master,gain,hardware_master);
    }
    out_gain=gain;
    }
#if UAC_STEMS
    /* The consumer may read the block as soon as it is published. */
    if(ed_usb_block)uac_block_done();
#endif
}
