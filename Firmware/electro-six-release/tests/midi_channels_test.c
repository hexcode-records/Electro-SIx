#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../../elixir-six-release-upstream/web/emu/elixir_web.c"
static void advance(unsigned ms) {while(ms--)web_render(45);}
static void button(unsigned b) {web_buttons(1u<<b);advance(20);web_buttons(0);advance(20);}
int main(void)
{
    unsigned config,t,v,ch,n,before[4],code,counts[16],i,writes;uint8_t channels[4],volume;
    static const uint8_t choices[6]={0,1,2,3,9,15};
    web_nor_erase();web_boot();advance(ED_BOOT_HOLD_MS+100);
    for(t=0;t<4;++t)assert(ed_control[t][ED_MIDI_CHANNEL]==9);
    volume=ed_control[0][ED_VOLUME];button(B_GLO);web_enc(EN_K1,1);advance(20);
    assert(ed_control[0][ED_MIDI_CHANNEL]==10 && ed_control[0][ED_VOLUME]==volume);
    web_enc(EN_K1,100);advance(20);assert(ed_control[0][ED_MIDI_CHANNEL]==15);
    web_enc(EN_K1,-100);advance(20);assert(!ed_control[0][ED_MIDI_CHANNEL]);
    /* Exhaust every note/channel for 1296 routing configurations, including 2+2, 3+1 and four unique. */
    for(config=0;config<1296;++config) {
        memset(counts,0,sizeof counts);code=config;
        for(t=0;t<4;++t) {channels[t]=choices[code%6];code/=6;counts[channels[t]]++;ed_control[t][ED_MIDI_CHANNEL]=channels[t];}
        for(ch=0;ch<16;++ch)for(n=0;n<128;++n) {
            for(t=0;t<4;++t)before[t]=ed_trigger_count[t];
            ed_midi(0x90|ch,n,100);
            for(t=0;t<4;++t) {
                unsigned match=channels[t]==ch && (counts[ch]==1 || (n>=36+12*t && n<48+12*t));
                assert(ed_trigger_count[t]==before[t]+match);
            }
        }
    }
    for(t=0;t<4;++t)before[t]=ed_trigger_count[t];
    ed_midi(0x9f,72,0);ed_midi(0x8f,72,127);
    for(t=0;t<4;++t)assert(before[t]==ed_trigger_count[t]);
    /* Every user slot keeps its own complete channel assignment through scan/load. */
    for(i=0;i<16;++i) {
        for(t=0;t<4;++t)ed_control[t][ED_MIDI_CHANNEL]=(uint8_t)((i+t*3)%16);
        assert(!ed_kit_save(i));
    }
    for(i=0;i<16;++i) {
        ed_store_scanned=0;assert(!ed_kit_load(ED_FACTORY_COUNT+i));advance(30);
        for(t=0;t<4;++t)assert(ed_control[t][ED_MIDI_CHANNEL]==(i+t*3)%16);
    }
    /* Turn the current bank into an authentic v4 fixture with reserved channel bytes zero. */
    {
        ed_bank_head_t h;unsigned off=ed_store_base+ed_copy_offset((unsigned)ed_store_active);
        memcpy(&h,nor+off+32,sizeof h);h.version=4;
        for(i=0;i<16;++i)for(t=0;t<4;++t)
            nor[off+256+2+i*sizeof(ed_kit_t)+ED_KIT_NAME+t*ED_NPARAM+ED_MIDI_CHANNEL]=0;
        h.crc=st_crc32(nor+off+256,h.len);h.hcrc=st_crc32(&h,sizeof h-4);memcpy(nor+off+32,&h,sizeof h);
        writes=web_flash_writes;ed_store_scanned=0;ed_store_scan();assert(ed_store_version==4 && web_flash_writes==writes);
        for(i=0;i<16;++i)for(t=0;t<4;++t)assert(ed_user_bank.kit[i].voice[t][ED_MIDI_CHANNEL]==9);
        assert(!ed_kit_load(ED_FACTORY_COUNT));advance(30);assert(ed_pattern_count==8);
        for(t=0;t<4;++t)assert(ed_control[t][ED_MIDI_CHANNEL]==9);
        for(v=0;v<4;++v)ed_control[v][ED_MIDI_CHANNEL]=(uint8_t)v;
        assert(!ed_kit_save(0));assert(ed_store_version==ED_BANK_VERSION);
        ed_store_scanned=0;ed_store_scan();assert(ed_user_bank.kit[0].voice[3][ED_MIDI_CHANNEL]==3);
        off=ed_store_base+ed_copy_offset((unsigned)ed_store_active);
        nor[off+256+2+ED_KIT_NAME+ED_MIDI_CHANNEL]^=1;ed_store_scanned=0;ed_store_scan();
        assert(ed_store_version==4 && ed_user_bank.kit[0].voice[0][ED_MIDI_CHANNEL]==9);
    }
    puts("PASS: default channel 10, GLO selector 1..16, exhaustive 1296 channel configurations x all 128 notes x 16 channels, shared-only octave splits, all-slot persistence, v4 read-only migration to channel 10, current-version save and CRC fallback");
}
