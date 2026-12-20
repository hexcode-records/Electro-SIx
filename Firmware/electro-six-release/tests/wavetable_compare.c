#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"

static void advance(unsigned ms)
{
    while(ms--)web_render(45);
}

static void write_frame(int32_t left,int32_t right)
{
    assert(left>=-32767 && left<=32767 && right>=-32767 && right<=32767);
    uint8_t bytes[]={
        (uint8_t)left,(uint8_t)((uint32_t)left>>8),
        (uint8_t)right,(uint8_t)((uint32_t)right>>8)
    };
    fwrite(bytes,1,sizeof bytes,stdout);
}

static void audition_voice(const uint8_t *patch,unsigned track)
{
    uint8_t steady[ED_NPARAM];
    memcpy(steady,patch,sizeof steady);
    steady[ED_WT_DEPTH]=steady[ED_WT_DEPTH2]=64;

    ed_voice_t dry={0},wet={0};
    ed_configure(&dry,steady);ed_trigger(&dry,120);
    for(unsigned i=0;i<FS;++i) {
        ed_sample_t sample=ed_next_stereo(&dry,steady);
        write_frame(sample.left,sample.right);
    }

    dry=(ed_voice_t){0};
    ed_configure(&dry,steady);ed_trigger(&dry,120);
    ed_configure(&wet,patch);ed_trigger(&wet,120);
    if(track==0)assert(patch[ED_WAVE]==ED_WAVETABLE && patch[ED_LEVEL2]==0 &&
                      ed_wavetable_morph(&wet.osc[0])==ED_WT_END);
    double difference=0,energy=0,tail=0;
    for(unsigned i=0;i<FS;++i) {
        ed_sample_t a=ed_next_stereo(&dry,steady),b=ed_next_stereo(&wet,patch);
        double delta=(double)b.left-a.left;
        difference+=delta*delta;
        energy+=(double)b.left*b.left;
        if(track==0 && i>=FS/5 && i<FS/3) {
            assert(ed_wavetable_morph(&wet.osc[0])==0);
            tail+=(double)b.left*b.left;
        }
        write_frame(b.left,b.right);
    }
    fprintf(stderr,"V%u WT-envelope difference %.0f%% of modulated signal energy\n",track+1,
            difference*100/energy);
    assert(energy>1e7 && difference>energy/10);
    if(track==0)assert(tail>1e7);
}

int main(void)
{
    web_master(1023);web_nor_erase();web_boot();advance(ED_BOOT_HOLD_MS+100);
    uint32_t writes=web_flash_writes;
    const ed_kit_t *kit=&ed_factory[0];
    assert(ed_kit_valid(kit) && !strcmp(kit->name,"Relay Grid"));

    /* Load Relay Grid using the device's preset browser. */
    web_enc(EN_PRESET,1);advance(30);assert(ed_menu_mode==ED_MENU_LOAD);
    assert(ed_load_index==0);
    web_buttons(1u<<B_OCTUP);advance(30);web_buttons(0);advance(30);
    assert(!ed_menu_mode && !ed_load_pending && !memcmp(kit->name,ed_current_kit_name,ED_KIT_NAME));
    assert(web_flash_writes==writes && ed_pattern_count==ED_FACTORY_PATTERN_COUNT);
    for(unsigned t=0;t<ED_NVOICE;++t) {
        assert(!memcmp((const void *)ed_control[t],kit->voice[t],ED_NPARAM));
        if(t!=ED_RANDOM_SNARE_TRACK)audition_voice(kit->voice[t],t);
    }

    /* End the preview with the first groove at the factory startup tempo. */
    seq_start(1);
    for(unsigned remaining=8*FS;remaining;) {
        unsigned count=remaining>512 ? 512 : remaining;
        web_render(count);
        for(unsigned i=0;i<count;++i)
            write_frame((int32_t)(web_out_l()[i]*32767),(int32_t)(web_out_r()[i]*32767));
        remaining-=count;
    }
    for(unsigned t=0;t<ED_NVOICE;++t)assert(ed_trigger_count[t]>0);
    assert(web_flash_writes==writes);
}
