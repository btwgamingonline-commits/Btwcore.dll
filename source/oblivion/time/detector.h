#ifndef OBLIVION_TIME_DETECTOR_H
#define OBLIVION_TIME_DETECTOR_H
/* Pure deterministic policy. Wall/calendar time is deliberately not an input.
   QPC/tick sample jumps are rejected by a five-sample median; stalls and sleep
   boundaries start a fresh evidence epoch. None of this is remote attestation. */
typedef struct {
 double ref,lastFast,lastTick,ratios[5],eligible,filtered,streak,lead;
 unsigned count,position,epoch,primed;
} OtDetector;
static int ot_finite(double x){return x==x&&x>=0&&x<1.0e15;}
static void ot_break(OtDetector*d){d->epoch++;d->count=d->position=0;d->eligible=d->filtered=d->streak=d->lead=0;}
static double ot_median(const double*v){double a[5];for(unsigned i=0;i<5;i++)a[i]=v[i];for(unsigned i=1;i<5;i++){double x=a[i];unsigned j=i;while(j&&a[j-1]>x){a[j]=a[j-1];j--;}a[j]=x;}return a[2];}
/* Time unit: milliseconds. Return 1 only when a qualified sample was added. */
static int ot_sample(OtDetector*d,double ref,double fast,double tick){
 if(!ot_finite(ref)||!ot_finite(fast)||!ot_finite(tick)){ot_break(d);d->primed=0;return 0;}
 if(!d->primed){d->ref=ref;d->lastFast=fast;d->lastTick=tick;d->primed=1;return 0;}
 double r=ref-d->ref;if(r>=0&&r<100)return 0;
 double f=fast-d->lastFast,t=tick-d->lastTick;d->ref=ref;d->lastFast=fast;d->lastTick=tick;
 if(r<0||r>1000||f<0||t<0){ot_break(d);return 0;}
 double ratio=(f>t?f:t)/r;if(ratio<0)ratio=0;if(ratio>32)ratio=32;
 d->ratios[d->position++%5]=ratio;if(d->count<5)d->count++;if(d->count<5)return 0;
 ratio=ot_median(d->ratios);d->eligible+=r;d->filtered+=r*ratio;
 if(ratio>1.15){d->streak+=r;d->lead+=r*(ratio-1);}else d->streak=d->lead=0;
 return 1;
}
#endif
