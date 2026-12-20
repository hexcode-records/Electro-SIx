#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ed_kit.h"
#include "ed_random_patch.h"
#include "ed_random_levels.h"

static uint32_t render(uint32_t hash, uint8_t *p, unsigned samples, int automate, uint8_t eco)
{
    ed_voice_t voice={.ladder_eco=eco};
    ed_configure(&voice,p);
    ed_trigger(&voice,127);
    for(unsigned i=0;i<samples;++i) {
        if(automate && i==2048) {
            p[ED_EQ_GAIN]=80;
            p[ED_DRIVE_TYPE]^=1;
            p[ED_CRUSH_MIX]=0;
            ed_configure(&voice,p);
        }
        if(automate && i==4096) {
            p[ED_CRUSH_MIX]=127;
            p[ED_CRUSH_RATE]=127;
            ed_configure(&voice,p);
            ed_trigger(&voice,96);
        }
        ed_sample_t sample=ed_next_stereo(&voice,p);
        hash=(hash^(uint32_t)sample.left)*16777619u;
        hash=(hash^(uint32_t)sample.right)*16777619u;
    }
    return hash;
}

static uint32_t release_render(uint8_t eco)
{
    uint32_t hash=2166136261u;
    uint8_t p[ED_NPARAM];
    for(unsigned kit=0;kit<ED_RANDOM_SEED_COUNT;++kit)for(unsigned track=0;track<ED_NVOICE;++track) {
        memcpy(p,ed_random_seeds[kit].voice[track],sizeof p);
        hash=render(hash,p,16384,0,eco);
    }
    for(unsigned wide=0;wide<2;++wide)for(unsigned track=0;track<ED_NVOICE;++track) {
        /* Random Snare has a dedicated calibration test. Authored seed snares are covered above. */
        if(track==2)continue;
        for(unsigned variant=0;variant<ED_RANDOM_VARIANTS;++variant) {
            ed_random_patch(p,track,wide,variant);
            p[ED_LEVEL]=ed_random_levels[wide][track][variant][0];
            p[ED_LEVEL2]=ed_random_levels[wide][track][variant][1];
            hash=render(hash,p,4096,0,eco);
        }
    }
    for(unsigned model=ED_CLASSIC;model<=ED_LADDER;++model)for(unsigned mode=ED_BYPASS;mode<=ED_HIGHPASS;++mode) {
        for(unsigned slope=0;slope<2;++slope)for(unsigned track=0;track<ED_NVOICE;++track) {
            memcpy(p,ed_random_seeds[0].voice[track],sizeof p);
            p[ED_FILTER_MODEL]=model;
            p[ED_FILTER_TYPE]=mode;
            p[ED_FILTER_SLOPE]=slope;
            p[ED_FILTER_SOURCE]=track%3;
            p[ED_FILTER_DRIVE]=127;
            p[ED_CUTOFF]=(track*23+slope*12)%128;
            p[ED_RESONANCE]=127;
            p[ED_DRIVE]=127;
            p[ED_DRIVE_TYPE]=track%2;
            p[ED_MIX]=127;
            p[ED_CRUSH_BITS]=track;
            p[ED_CRUSH_RATE]=97;
            p[ED_CRUSH_MIX]=79;
            p[ED_EQ_GAIN]=track*10+12;
            hash=render(hash,p,8192,1,eco);
        }
    }
    return hash;
}

#ifndef ED_FX_REFERENCE
static void check_signed_division(void)
{
    uint32_t rng=0x9e3779b9u;
    for(unsigned i=0;i<1000000;++i) {
        ed_random_word(&rng);
        int32_t input=(int32_t)rng;
        int32_t multiple=input/127*127;
        assert(ed_div127(input)==input/127 && ed_div127(multiple)==multiple/127);
        multiple=input/32767*32767;
        assert(ed_mul(input,1)==input/32767 && ed_mul(multiple,1)==multiple/32767);
    }
    assert(ed_div127(INT32_MIN)==INT32_MIN/127 && ed_div127(INT32_MAX)==INT32_MAX/127);
    assert(ed_mul(INT32_MIN,1)==INT32_MIN/32767 && ed_mul(INT32_MAX,1)==INT32_MAX/32767);
    puts("PASS: fixed-point gain divisions match C truncation and signed endpoints");
}

static uint64_t eco_energy(uint8_t mode, uint8_t slope, uint32_t increment)
{
    ed_ladder_config_t config=ed_ladder_config(92,30,0,mode,slope,1);
    ed_ladder_t state={0};
    uint64_t energy=0;
    uint32_t phase=0;
    for(unsigned i=0;i<4096;++i) {
        int32_t input=ed_sine[phase>>22]/4;
        int32_t sample=ed_ladder_process_eco(&state,&config,input,mode,slope);
        if(i>=1024)energy+=(int64_t)sample*sample;
        phase+=increment;
    }
    return energy;
}

static void check_eco(void)
{
    for(unsigned slope=0;slope<2;++slope) {
        static const uint32_t low=UINT32_C(19478310); /* 200 Hz */
        static const uint32_t mid=UINT32_C(194783097); /* 2 kHz */
        static const uint32_t high=UINT32_C(1168698589); /* 12 kHz */
        assert(eco_energy(ED_LOWPASS,slope,low)>4*eco_energy(ED_LOWPASS,slope,high));
        assert(eco_energy(ED_HIGHPASS,slope,high)>4*eco_energy(ED_HIGHPASS,slope,low));
        assert(eco_energy(ED_BANDPASS,slope,mid)>eco_energy(ED_BANDPASS,slope,low));
        assert(eco_energy(ED_BANDPASS,slope,mid)>eco_energy(ED_BANDPASS,slope,high));
    }
    for(unsigned cut=0;cut<128;++cut)for(unsigned resonance=0;resonance<=127;resonance+=127) {
        for(unsigned mode=ED_LOWPASS;mode<=ED_HIGHPASS;++mode)for(unsigned slope=0;slope<2;++slope) {
            ed_ladder_config_t config=ed_ladder_config(cut,resonance,127,mode,slope,1);
            ed_ladder_t state={0};
            uint32_t rng=0x9e3779b9u;
            for(unsigned i=0;i<2048;++i) {
                int32_t input=i<512 ? (i<256 ? 65534 : -65534) : 0;
                if(i>=512 && i<1024)input=2*ed_random_word(&rng);
                int32_t output=ed_ladder_process_eco(&state,&config,input,mode,slope);
                assert(output>=-400000 && output<=400000);
                for(unsigned pole=0;pole<4;++pole)
                    assert(state.output[pole]>=-8388608 && state.output[pole]<=8388608);
            }
        }
    }
}
#endif

int main(void)
{
    uint32_t full=release_render(0),eco=release_render(1);
#ifndef ED_FX_REFERENCE
    /* Reference rendered with the 0.20.7 headers on all unchanged patches. */
    assert(full==UINT32_C(0xbd5673b9));
    assert(eco==UINT32_C(0x5e72f00c));
    printf("PASS: 2X stereo render matches 0.20.7 on unchanged patches (%08x)\n",full);
    printf("PASS: ECO stereo render matches 0.20.7 on unchanged patches (%08x)\n",eco);
    check_signed_division();
    check_eco();
    puts("PASS: Ladder ECO lowpass, bandpass and highpass at both slopes, all 128 cutoff settings under stress");
#else
    printf("2X stereo render checksum: %08x\n",full);
    printf("ECO stereo render checksum: %08x\n",eco);
#endif
    return 0;
}
