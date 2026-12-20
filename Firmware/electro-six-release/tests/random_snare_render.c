/* Audition the reference and three Random Snares against the same Kick. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ed_kit.h"
#include "ed_factory.h"
#include "ed_random_patch.h"
#include "ed_random_levels.h"

enum { BEAT_SAMPLES=22050, BEATS_PER_SNARE=4 };

static void random_patch(uint8_t *p,unsigned track,unsigned wide,unsigned variant)
{
    ed_random_patch(p,track,wide,variant);
    p[ED_LEVEL]=ed_random_levels[wide][track][variant][0];
    p[ED_LEVEL2]=ed_random_levels[wide][track][variant][1];
}

static void setup(ed_voice_t *voice,const uint8_t *p,unsigned track)
{
    memset(voice,0,sizeof *voice);
    ed_configure(voice,p);
    voice->osc[0].rng^=track*0x45d9f3bu;
    voice->osc[1].rng^=track*0x27d4eb2du;
}

int main(void)
{
    /* Reference, near its tuning (TIGHT), then ~60 and ~106 Hz (WIDE). */
    static const unsigned snare_variants[]={37,18,69};
    ed_voice_t kick,snare;
    uint8_t k[ED_NPARAM],s[ED_NPARAM],reference[ED_NPARAM];
    ed_snare_reference(reference);
    random_patch(k,0,1,0);
    k[ED_VOLUME]=ed_factory[0].voice[0][ED_VOLUME];
    setup(&kick,k,0);
    for(unsigned example=0;example<=sizeof snare_variants/sizeof snare_variants[0];++example) {
        if(example) {
            random_patch(s,ED_RANDOM_SNARE_TRACK,example>1,snare_variants[example-1]);
            s[ED_VOLUME]=reference[ED_VOLUME];
        } else memcpy(s,reference,sizeof s);
        setup(&snare,s,ED_RANDOM_SNARE_TRACK);
        for(unsigned beat=0;beat<BEATS_PER_SNARE;++beat) {
            ed_trigger(beat%2 ? &snare : &kick,127);
            for(unsigned i=0;i<BEAT_SAMPLES;++i) {
                ed_sample_t a=ed_next_stereo(&kick,k),b=ed_next_stereo(&snare,s);
                int32_t left=a.left+b.left,right=a.right+b.right;
                assert(left>=-32767 && left<=32767 && right>=-32767 && right<=32767);
                int16_t pcm[2]={(int16_t)left,(int16_t)right};
                if(fwrite(pcm,sizeof pcm,1,stdout)!=1)return 1;
            }
        }
    }
}
