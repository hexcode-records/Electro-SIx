/* Fixed-point adaptation of the ElectroDrum DaisySP ladder.
 * Huovilainen New Moog (HNM) model, Richard van Hoesel v1.03 (2021),
 * with multimode output and linear interpolation from Infrasonic/Daisy.
 * See assets/DaisySP-Ladder-LICENSE.txt for the copyright and permission notice. */
#ifndef ED_LADDER_H
#define ED_LADDER_H
#include "ed_ladder_tables.h"

typedef struct {
    int32_t output[4]; /* Q15 audio with eight extra bits for the integrators. */
    int16_t previous[4];
    int32_t previous_input;
} ed_ladder_t;

typedef struct {
    int32_t alpha, feedback, input_gain, output_gain;
} ed_ladder_config_t;

static ed_ladder_config_t ed_ladder_config(uint8_t cutoff,uint8_t resonance,uint8_t drive,
                                             uint8_t mode,uint8_t steep,uint8_t eco)
{
    const uint16_t *row=eco ? ed_ladder_eco_calibration[cutoff] : ed_ladder_calibration[cutoff];
    const uint32_t damping=32768u-resonance*31457u/127u; /* 2 - 1.92 R, Q14 */
    /* With gain = 2 / damping, match (gain - 1) / (.4 + gain * loop).
     * The table stores the round-trip magnitude and the corrected DaisySP cap. */
    uint32_t feedback=((32768u-damping)*2048u)/(6554u*damping/16384u+row[1]);
    if(feedback>row[2])feedback=row[2];
    const uint32_t drive_gain=2048u+2458u*drive/127u; /* 1 + 1.2 drive, Q11 */
    const uint32_t input_gain=drive_gain*(2048u+819u*feedback/2048u)/2048u;
    /* Q8 wet output trims for LP, BP and HP at 12 and 24 dB/oct. The bandpass
     * taps already have gain; the steeper LP and HP need more makeup. */
    static const uint16_t output_trim[4][2]={{256,256},{268,332},{181,215},{295,309}};
    uint32_t output_gain=output_trim[mode][steep];
    if(mode==ED_LOWPASS) {
        /* Recover half the linear DC loss from feedback. Full compensation
         * would also raise the resonant peak and use up headroom. */
        output_gain+=77u*feedback/(2048u+819u*feedback/2048u);
    }
    if(mode==ED_HIGHPASS && cutoff>70)
        output_gain+=(cutoff-70u)*(steep ? 2u : 1u);
    return (ed_ladder_config_t){row[0],(int32_t)feedback,(int32_t)input_gain,(int32_t)output_gain};
}

static inline __attribute__((always_inline)) int32_t ed_ladder_sat(int32_t x)
{
    const uint32_t magnitude=(uint32_t)(x<0 ? -x : x);
    if(magnitude>=3u*32768u)return x<0 ? -32767 : 32767;
    const uint32_t index=magnitude>>9;
    const uint32_t delta=(uint32_t)(ed_ladder_saturation[index+1]-ed_ladder_saturation[index]);
    const int32_t y=ed_ladder_saturation[index]+(int32_t)((delta*(magnitude&511u)+256u)>>9);
    return x<0 ? -y : y;
}

static inline __attribute__((always_inline)) int32_t ed_ladder_pole(ed_ladder_t *state,uint32_t pole,
                                                                   int32_t input,int32_t alpha)
{
    /* Rounded arithmetic shifts keep divisions out of the JieLi sample loop. */
    const int32_t mixed=input+(((state->previous[pole]-input)*7562+16384)>>15);
    const int32_t output=(state->output[pole]+128)>>8;
    state->previous[pole]=(int16_t)input;
    state->output[pole]+=((mixed-output)*alpha+64)>>7;
    return (state->output[pole]+128)>>8;
}

static int32_t ED_DSP_HOT ed_ladder_step(ed_ladder_t *state,const ed_ladder_config_t *config,
                                        int32_t input,uint8_t mode,uint8_t steep)
{
    /* Feedback and gain are Q11. The two Q15 sources can sum to ±65534;
     * the bounded gain and fourth pole keep the combined product in int32. */
    const int32_t feedback=((state->output[3]+128)>>8)*config->feedback;
    const int32_t u=ed_ladder_sat((input*config->input_gain-feedback+1024)>>11);
    const int32_t alpha=config->alpha;
    const int32_t a=ed_ladder_pole(state,0,u,alpha);
    const int32_t b=ed_ladder_pole(state,1,a,alpha);
    const int32_t c=ed_ladder_pole(state,2,b,alpha);
    const int32_t d=ed_ladder_pole(state,3,c,alpha);
    if(mode==ED_LOWPASS)return steep ? d : b;
    if(mode==ED_BANDPASS)return steep ? 4*(b+d-2*c) : 2*(a-b);
    return steep ? u+d-4*(a+c)+6*b : u+b-2*a;
}

static inline __attribute__((always_inline)) int32_t ed_ladder_process(ed_ladder_t *state,const ed_ladder_config_t *config,
                                                                       int32_t input,uint8_t mode,uint8_t steep)
{
    const int32_t middle=(state->previous_input+input)>>1;
    state->previous_input=input;
    const int32_t first=ed_ladder_step(state,config,middle,mode,steep);
    const int32_t second=ed_ladder_step(state,config,input,mode,steep);
    /* Apply makeup after the poles, before mixing any unfiltered oscillator. */
    return ((first+second)*config->output_gain)>>9;
}

static inline __attribute__((always_inline)) int32_t ed_ladder_process_eco(ed_ladder_t *state,const ed_ladder_config_t *config,
                                                                           int32_t input,uint8_t mode,uint8_t steep)
{
    state->previous_input=input;
    return (ed_ladder_step(state,config,input,mode,steep)*config->output_gain)>>8;
}
#endif
