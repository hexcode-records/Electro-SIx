#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#define FELUCCA_UAC 1
#define FELUCCA_UAC_CH 8
#define FELUCCA_CPU2 1
static unsigned core_mode;
static uint32_t ld_acc[32];
static uint32_t fm1_cpu1_stack_used(void) {return 0;}
static int fm1_cpu1_run(void (*job)(uint32_t),uint32_t arg)
{
    if(!core_mode)return 0;
    job(arg);
    return 1;
}
static int fm1_cpu1_wait(void) {return core_mode==2 ? -1 : 0;}
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"

static void check_descriptors(void)
{
    const uint8_t *descriptor;
    uint16_t size;
    unsigned midi=0,format=0,endpoint=0;
    assert(get_desc(0x0302,&descriptor,&size) && size==24);
    const char name[]="Electro Six";
    for(unsigned i=0;i<sizeof name-1;++i)
        assert(descriptor[2+i*2]==name[i] && descriptor[3+i*2]==0);
    assert(get_desc(0x0200,&descriptor,&size));
    assert(size==(descriptor[2]|descriptor[3]<<8) && descriptor[4]==3);
    for(unsigned i=0;i<size;i+=descriptor[i]) {
        const uint8_t *d=descriptor+i;
        assert(d[0]>=2 && i+d[0]<=size);
        if(d[0]==9 && d[1]==4 && d[5]==1 && d[6]==3)++midi;
        if(d[0]==11 && d[1]==0x24 && d[2]==2) {
            assert(d[3]==1 && d[4]==8 && d[5]==2 && d[6]==16 && d[7]==1);
            assert((d[8]|d[9]<<8|d[10]<<16)==44100);
            ++format;
        }
        if(d[1]==5 && d[2]==0x84) {
            assert(d[3]==5 && (d[4]|d[5]<<8)==736 && d[6]==1);
            ++endpoint;
        }
    }
    assert(midi==1 && format==1 && endpoint==1);
}

static void check_tracks(void)
{
    int32_t out[2*BLOCK];
    for(core_mode=0;core_mode<3;++core_mode)for(unsigned track=0;track<ED_NVOICE;++track) {
        ed_control[track][ED_PAN]=0; /* hard left: stem remains mono at its original level */
        ed_snapshot[track][ED_PAN]=0;
        ed_silence();
        ed_seq_trigger(track,127);
        ed_voice_t reference=ed_voices[track];
        uac_stream(1);
        uac.flowing=1;
        uac_render_start();
        int16_t *block=uac_block();
        assert(block && ua_w==UA_PRIME);
        memset(block,0x55,BLOCK*UAC_NCH*sizeof *block);
        master_q12=track&1u ? 0 : 4096;
        engine_block(out);
        assert(ua_w==UA_PRIME+BLOCK && ed_two_cores==(core_mode==1));
        unsigned audible=0;
        for(unsigned i=0;i<BLOCK;++i) {
            ed_sample_t panned=ed_next_stereo(&reference,ed_snapshot[track]);
            const int16_t *frame=block+i*UAC_NCH;
            assert(frame[0]==ed_mix_output(panned.left,ed_master) && frame[1]==0);
            assert(out[2*i]==frame[0]*master_q12/4096 && out[2*i+1]==0);
            for(unsigned t=0;t<ED_NVOICE;++t)
                assert(frame[2+t]==(t==track ? reference.last : 0));
            audible+=(reference.last!=0);
        }
        assert(audible>0);
    }
}

static void check_stream(void)
{
    uint32_t packet[UAC_MAXP/sizeof(uint32_t)];
    uint32_t rendered=0,frames=0,wraps=0;
    master_q12=4096;
    core_mode=1;
    uac_stream(1);
    uac.flowing=1;
    for(unsigned ms=0;ms<1000;++ms) {
        if(ms%40==0)
            for(unsigned track=0;track<ED_NVOICE;++track)ed_seq_trigger(track,127);
        if(rendered*1000u <= ms*44118u) {
            uint32_t start=ua_w;
            fm1_alnk0_irq();
            rendered+=HALF_FRAMES;
            if(start%UA_N+HALF_FRAMES>=UA_N)++wraps;
        }
        uint32_t start=ua_r;
        uint32_t n=uac_packet(packet);
        assert(n>=43 && n<=46 && ua_r==ua_add(start,n));
        for(unsigned i=0;i<n;++i)
            assert(!memcmp((uint8_t *)packet+i*UAC_NCH*sizeof(int16_t),
                           ua_ring[(start+i)%UA_N],UAC_NCH*sizeof(int16_t)));
        frames+=n;
    }
    assert(wraps>100 && frames>44000 && frames<44300);
    assert(uac.overruns==0 && uac.underruns==0);

    uac_stream(0);
    uint32_t stopped=ua_w;
    fm1_alnk0_irq();
    assert(!uac_block() && ua_w==stopped);
    uac_stream(1);
    uac.flowing=1;
    out_hush=1;
    out_gain=0;
    fm1_alnk0_irq();
    assert(ua_w==UA_PRIME+HALF_FRAMES);
    for(unsigned i=0;i<ua_w;++i)
        for(unsigned ch=0;ch<UAC_NCH;++ch)assert(ua_ring[i][ch]==0);
}

int main(void)
{
    web_nor_erase();
    web_boot();
    sq.running=0;
    usb.config=1;
    out_gain=4096;
    out_hush=0;
    check_descriptors();
    check_tracks();
    check_stream();
    puts("PASS: Electro Six USB descriptors / MIDI, eight-channel 44.1 kHz PCM, all six pre-pan stems, DAC gain, core fallback, packet wrap, stop/restart and hush");
}
