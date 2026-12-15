#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ed_voice.h"
int main(void)
{
    unsigned i,f,g;
    for(f=0;f<3;++f)for(g=0;g<5;++g) {
        const uint8_t frequencies[]={0,64,128},gains[]={0,28,40,52,80};
        ed_voice_t v={0};uint8_t p[ED_NPARAM];uint32_t rng=123;
        double ic1=0,ic2=0,error=0,energy=0,db=gains[g]-40,A=pow(10,db/40);
        double frequency=20*pow(1000,frequencies[f]/128.0),G=tan(3.141592653589793*fmin(frequency,44100*.45)/44100),k=1/A;
        double a1=1/(1+G*(G+k)),a2=G*a1,a3=G*a2,mix=k*(A*A-1),trim=pow(10,-fmax(0,db-12)/20);
        memcpy(p,ed_defaults,sizeof p);p[ED_EQ_FREQ]=frequencies[f];p[ED_EQ_GAIN]=gains[g];ed_configure(&v,p);
        for(i=0;i<16000;++i) {
            int32_t input;double v3,v1,v2,reference,actual;
            rng=rng*1664525u+1013904223u;input=(int32_t)(rng>>21)-1024;
            v3=input-ic2;v1=a1*ic1+a2*v3;v2=ic2+a2*ic1+a3*v3;ic1=2*v1-ic1;ic2=2*v2-ic2;
            reference=(input+mix*v1)*trim;actual=ed_eq_process(&v,&v.channel[0],input);
            error+=(actual-reference)*(actual-reference);energy+=reference*reference;
            if(gains[g]==40)assert(actual==input);
        }
        assert(sqrt(error/(energy+1))<.025);
    }
    for(i=0;i<=128;++i) {
        const double pi=3.141592653589793,pan=((double)i-64)/64,angle=fabs(pan)*pi/2;
        double cross=sin(angle),remain=cos(angle),norm=1/sqrt(1+cross),l=10000,r=-8000;
        ed_sample_t actual=ed_pan_sample((ed_sample_t){10000,-8000},(uint8_t)i);
        double left=pan>=0 ? l*remain*norm : (l+r*cross)*norm;
        double right=pan>=0 ? (r+l*cross)*norm : r*remain*norm;
        assert(fabs(actual.left-left)<3 && fabs(actual.right-right)<3);
        actual=ed_pan_sample((ed_sample_t){10000,10000},(uint8_t)i);
        assert(fabs(((double)actual.left*actual.left+(double)actual.right*actual.right)/200000000-1)<.001);
    }
    {
        ed_sample_t s=ed_pan_sample((ed_sample_t){0,10000},0);
        assert(s.left>7000 && !s.right); /* opposite-side stereo source is moved, not dropped */
    }
    for(g=0;g<6;++g) {
        ed_voice_t v={0};uint8_t p[ED_NPARAM];
        memcpy(p,ed_defaults,sizeof p);p[ED_EQ_GAIN]=(uint8_t)((g&1) ? 80 : 0);
        p[ED_EQ_FREQ]=(uint8_t)((g/2)*64);p[ED_PAN]=(uint8_t)((g%3)*64);
        p[ED_STEREO2]=1;p[ED_WAVE2]=ED_NOISE;p[ED_LEVEL2]=80;p[ED_FILTER_TYPE]=ED_BANDPASS;p[ED_RESONANCE]=127;p[ED_CUTOFF]=40;
        ed_configure(&v,p);ed_trigger(&v,127);
        for(i=0;i<200000;++i) {ed_sample_t s=ed_next_stereo(&v,p);assert(abs(s.left)<=46340 && abs(s.right)<=46340);}
        assert(!v.active && !ed_next(&v,p));
    }
    puts("PASS: plugin PeakEQ double reference, exact bypass, plugin stereo pan/power/fold, EQ/filter tails and bounds");
    return 0;
}
