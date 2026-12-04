#ifndef BTW_LOCAL_FLOCK_POLICY55_H
#define BTW_LOCAL_FLOCK_POLICY55_H
/* Client visual birds. No actors, collision, scripts, server references or
 * packets. Production and OSG renderer tests use this exact bounded policy. */
#define FLOCK_CAP55 2u
/* Scheduler state is stable for a sky owner. Hidden periods do not allocate. */
typedef struct {
 float phase; unsigned long long tick; int clockValid;
 unsigned random,serial; unsigned long long nextFlight,start;
 unsigned duration,count; float heading,lateral,bend,elevation;
} FlockMotion55;
typedef struct { double position[3],attitude[4],scale; unsigned visible; float opacity; } FlockPose55;
static unsigned gFlockGapMin63=180u,gFlockGapMax63=420u;
static unsigned flock_random63(FlockMotion55 *m){
 m->random=m->random*1664525u+1013904223u;return m->random;
}
static float flock_clamp55(float x,float a,float b){return x<a?a:(x>b?b:x);}
static float flock_wrap55(float x){
    const float tau=6.28318530718f;
    while(x>3.14159265359f)x-=tau;
    while(x< -3.14159265359f)x+=tau;
    return x;
}
static float flock_sin55(float x){
    x=flock_wrap55(x);float q=x*x;
    return x*(1.f+q*(-1.f/6.f+q*(1.f/120.f+q*(-1.f/5040.f+q*(1.f/362880.f-q/39916800.f)))));
}
static float flock_cos55(float x){return flock_sin55(x+1.57079632679f);}
static float flock_visibility55(const VolumeNative53 *n,int exterior,int underwater){
    /* WeatherType order: clear/cloudy/foggy/overcast/rain/thunder/ash/blight/
     * snow/blizzard. Storms have no local birds; transitions shrink them away. */
    static const float amount[10]={1.f,1.f,.45f,.70f,.22f,0.f,0.f,0.f,.35f,0.f};
    if(!exterior||underwater||n->current<0||n->current>9||n->next< -1||n->next>9)return 0.f;
    int next=n->next<0?n->current:n->next;
    float t=n->next<0?0.f:flock_clamp55(n->blend,0.f,1.f);
    float light=n->sun[0];if(n->sun[1]>light)light=n->sun[1];if(n->sun[2]>light)light=n->sun[2];
    float day=flock_clamp55((light-.015f)/.075f,0.f,1.f);
    return (amount[n->current]+(amount[next]-amount[n->current])*t)*day;
}
static void flock_poses55(const VolumeNative53 *n,FlockMotion55 *m,
                          unsigned long long now,unsigned count,float elevation,
                          int exterior,int underwater,FlockPose55 out[FLOCK_CAP55]){
    for(unsigned i=0;i<FLOCK_CAP55;i++)out[i]=(FlockPose55){0};
    if(count>FLOCK_CAP55)count=FLOCK_CAP55;
    if(!m->clockValid){
        if(!m->random)m->random=(unsigned)(now^(now>>32))|1u;
        m->clockValid=1;m->tick=now;
        m->nextFlight=now+(45000u+flock_random63(m)%75001u);
    }
    /* A clock rewind or a long paused/background session never replays a
     * queue of birds. End the old flight and schedule a new quiet interval. */
    if(now<m->tick||now-m->tick>10000u){m->start=0;m->nextFlight=now+60000u;}
    m->tick=now;
    float visibility=flock_visibility55(n,exterior,underwater);
    if(visibility<=.001f){
        if(m->start){m->start=0;m->nextFlight=now+60000u;}
        if(now>=m->nextFlight)m->nextFlight=now+60000u;
        return;
    }
    if(m->start&&now-m->start>=(unsigned long long)m->duration){
        m->start=0;
        unsigned span=gFlockGapMax63>gFlockGapMin63?gFlockGapMax63-gFlockGapMin63:0u;
        m->nextFlight=now+1000u*(gFlockGapMin63+(span?flock_random63(m)%(span+1u):0u));
    }
    if(!m->start&&now>=m->nextFlight){
        m->start=now;m->duration=40000u+flock_random63(m)%25001u;
        m->count=count>1u&&flock_random63(m)%5u==0u?2u:1u;
        m->heading=(float)(flock_random63(m)%6284u)*.001f-3.14159265f;
        m->lateral=(float)((int)(flock_random63(m)%2001u)-1000);
        m->bend=(float)((int)(flock_random63(m)%1401u)-700);
        m->elevation=(float)((int)(flock_random63(m)%401u)-200);
        ++m->serial;
    }
    if(!m->start)return;
    float u=flock_clamp55((float)(now-m->start)/(float)m->duration,0.f,1.f);
    m->phase=u;
    float fade=flock_clamp55(u/.12f,0.f,1.f)*flock_clamp55((1.f-u)/.18f,0.f,1.f);
    fade=fade*fade*(3.f-2.f*fade)*visibility;
    elevation=flock_clamp55(elevation,500.f,12000.f);
    float c=flock_cos55(m->heading),s=flock_sin55(m->heading);
    for(unsigned i=0;i<m->count&&i<count;i++){
        FlockPose55 *p=out+i;
        /* Single open, gently curved transit. The second bird, when present,
         * has its own offset/height and does not trace a closed orbit. */
        float x=-4200.f+8400.f*u-(float)i*600.f;
        float y=m->lateral+4.f*m->bend*u*(1.f-u)+(i?420.f:0.f);
        p->position[0]=c*x-s*y;p->position[1]=s*x+c*y;
        p->position[2]=elevation+m->elevation+(i?125.f:0.f)+80.f*u;
        /* Models face +Y. Approximate the small curve tangent without atan
         * or any extra CRT/Windows import. */
        float yaw=m->heading-1.57079632679f+(4.f*m->bend*(1.f-2.f*u))/8400.f;
        p->attitude[2]=flock_sin55(yaw*.5f);p->attitude[3]=flock_cos55(yaw*.5f);
        p->scale=1.;p->opacity=fade;p->visible=fade>.001f;
    }
}
#endif
