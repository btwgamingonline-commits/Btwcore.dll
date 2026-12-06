#ifndef BTW_BRUTAL_44_H
#define BTW_BRUTAL_44_H

/* Behaviour reference: incident201/brutal-morrowind v0.4.4.
 * These rules are shared by the native TES3MP engine and ClassicGrid. */
#include <stdint.h>
#ifdef __cplusplus
#include <cmath>
#else
double sqrt(double);
#endif

static inline float btw_jump_fatigue_cost44(float current,float maximum,float acrobatics,float encumbrance)
{
    if(!(current>0.f&&current<1.e9f&&maximum>0.f&&maximum<1.e9f&&
        acrobatics>=0.f&&acrobatics<=100.f&&encumbrance>=0.f&&encumbrance<=1.f))return 0.f;
    const float fraction=(.5f/9.f)*(1.25f-.005f*acrobatics)*(1.f+.5f*encumbrance);
    const float cost=maximum*fraction;
    return cost<current?cost:current;
}

/* ClassicGrid observes the verified controller's movement and position. Only
 * a jump requested on the ground and followed by a physical ascent costs fatigue. */
typedef struct {float groundZ,remaining;unsigned pending;} BtwJumpStart44;
static inline int btw_jump_started44(BtwJumpStart44 *jump,int onGround,int requested,
    float z,float dt)
{
    if(!(onGround>=0&&z>=-1.e7f&&z<=1.e7f&&dt>0.f&&dt<=.25f)){
        jump->pending=0;
        return 0;
    }
    if(onGround){
        jump->pending=requested!=0;
        jump->groundZ=z;
        jump->remaining=.20f;
        return 0;
    }
    if(!jump->pending)return 0;
    const float ascent=z-jump->groundZ;
    jump->remaining-=dt;
    if(ascent<=.5f&&ascent>=-2.f&&jump->remaining>0.f)return 0;
    jump->pending=0;
    return ascent>.5f&&ascent<=128.f;
}

/* Own movement is sampled at wind-up. The result uses the stock attack IDs
 * (chop, slash, thrust) that both old peers and the native damage code read. */
static inline int btw_brutal_direction44(float side,float forward)
{
    if(!(side>=-1.01f&&side<=1.01f&&forward>=-1.01f&&forward<=1.01f))return -1;
    const float horizontal=side<0.f?-side:side;
    const float longitudinal=forward<0.f?-forward:forward;
    if(longitudinal>=.35f&&longitudinal>horizontal+.20f)return 2;
    if(horizontal>=.35f&&horizontal>longitudinal+.20f)return 1;
    return -1; /* Let neutral or diagonal input keep the player's existing choice. */
}

typedef struct {
    uint64_t updateAt,exchangeAt;
    float points,tempo;
    unsigned exchanged;
} BtwAdrenaline44;

static inline float btw_brutal_min44(float a,float b){return a<b?a:b;}

static inline void btw_adrenaline_step44(BtwAdrenaline44 *meter,uint64_t now,int inCombat,int action)
{
    if(!meter->exchanged||now<meter->updateAt)return;
    const uint64_t sinceExchange=now-meter->exchangeAt;
    const float elapsed=btw_brutal_min44((float)(now-meter->updateAt)*.001f,.25f);
    meter->updateAt=now;
    if(sinceExchange>3200u){
        meter->tempo-=elapsed*.25f;
        if(meter->tempo<.72f)meter->tempo=.72f;
    }
    if(inCombat&&(meter->points>=100.f||(action&&sinceExchange<20000u)))return;
    if(sinceExchange>(inCombat?4000u:5000u)){
        meter->points-=elapsed*(inCombat?4.5f:5.f);
        if(meter->points<0.f)meter->points=0.f;
    }
}

/* Record actual bounded health loss once per authenticated physical contact.
 * Calibrate from Brutal's aggressive meter and keep the fight-local economy. */
static inline void btw_adrenaline_hit44(BtwAdrenaline44 *meter,uint64_t now,
    float loss,float targetMaximum,float ownHealth,float ownMaximum,float strength)
{
    if(!(loss>0.f&&loss<1.e7f&&targetMaximum>0.f&&targetMaximum<1.e9f&&
         ownMaximum>0.f&&ownMaximum<1.e9f&&ownHealth>0.f&&ownHealth<1.e9f&&
         strength>=0.f&&strength<=1.01f))return;
    if(!meter->exchanged)meter->tempo=.72f;
    const float charge=.85f*targetMaximum>120.f?.85f*targetMaximum:120.f;
    const float light=strength<.35f;
    const float style=light?.55f:strength>=.80f?1.05f:.85f;
    const float weak=targetMaximum>=80.f?1.f:.25f+.75f*targetMaximum/80.f;
    const float strong=targetMaximum>ownMaximum*1.25f?.12f:0.f;
    const float low=ownHealth<ownMaximum*.40f?.12f:0.f;
    const float gained=100.f*btw_brutal_min44(loss,targetMaximum)/charge*
        weak*btw_brutal_min44(1.40f,style*meter->tempo+strong+low);
    meter->points=btw_brutal_min44(100.f,meter->points+btw_brutal_min44(gained,45.f));
    meter->tempo=btw_brutal_min44(1.15f,meter->tempo+(light?.03f:.10f));
    meter->exchanged=1;
    meter->exchangeAt=meter->updateAt=now;
}

static inline void btw_adrenaline_damage44(BtwAdrenaline44 *meter,uint64_t now,float loss,float maximum)
{
    if(!meter->exchanged||!(loss>0.f&&loss<1.e7f&&maximum>0.f&&maximum<1.e9f))return;
    meter->exchangeAt=meter->updateAt=now;
    if(meter->points>=100.f)return; /* A full charge survives a real exchange. */
    meter->points-=btw_brutal_min44(16.f,35.f*loss/maximum);
    if(meter->points<0.f)meter->points=0.f;
    meter->tempo=meter->tempo>.87f?meter->tempo-.15f:.72f;
}

/* Use the pre-existing damage path once. The caller admits living NPCs with
 * shared TES3MP ownership after native defence. The bonus is bounded by
 * both the resolved strike and the target's maximum health. */
static inline float btw_adrenaline_damage_bonus44(float damage,float health,float maximum)
{
    if(!(damage>0.f&&damage<1.e7f&&maximum>0.f&&maximum<1.e9f&&
         health>0.f&&health<=maximum&&damage<health))return damage;
    return damage+btw_brutal_min44(damage*.50f,maximum*.20f);
}

typedef struct {
    float runUp,age,entrySpeed;
    unsigned sneak,active;
} BtwSlide44;
typedef struct {float speed,cost;} BtwSlideStep44;

/* The controller's input and the last post-physics displacement both need
 * to agree. Holding forward against a wall cannot build a running start. */
static inline BtwSlideStep44 btw_slide_step44(BtwSlide44 *slide,float dt,int allowed,
    int sprinting,int sneak,float actual,float runningSpeed,float fatigue,float maximum)
{
    const BtwSlideStep44 none={0.f,0.f};
    const unsigned edge=sneak&&!slide->sneak;
    slide->sneak=sneak!=0;
    if(!allowed||!(dt>0.f&&dt<=.25f&&runningSpeed>0.f&&runningSpeed<1.e5f)){
        slide->active=0;slide->runUp=0.f;return none;
    }
    if(slide->active){
        slide->age+=dt;
        if(!sneak||slide->age>=.62f||(slide->age>.15f&&!(actual>=slide->entrySpeed*.20f))){
            slide->active=0;return none;
        }
        const BtwSlideStep44 result={slide->entrySpeed*(1.f-.75f*slide->age/.62f),0.f};
        return result;
    }
    if(edge&&slide->runUp>=.35f&&actual>=runningSpeed*.80f&&
       maximum>0.f&&maximum<1.e9f&&fatigue<1.e9f&&fatigue>=maximum*(4.f/9.f+.12f)){
        slide->entrySpeed=btw_brutal_min44(actual,runningSpeed*1.30f);
        slide->age=slide->runUp=0.f;slide->active=1;
        const BtwSlideStep44 result={slide->entrySpeed,maximum*(4.f/9.f)};
        return result;
    }
    slide->runUp=sprinting&&!sneak&&actual>=runningSpeed*.80f?
        btw_brutal_min44(slide->runUp+dt,.60f):0.f;
    return none;
}

/* ClassicGrid's physical missiles retain the TES3MP 0.8.1 acceleration
 * (0.1 * 8.96 * 69.99125109 game units/s²). Aim over a bounded flight
 * distance with half of that drop added as launch lift. Compose a world
 * rotation with the source quaternion, preserving the weapon's roll. */
static inline int btw_throw_orientation44(const double in[4],float speed,float strength,double out[4])
{
    if(!(speed>=180.f&&speed<100000.f&&strength>=0.f&&strength<=4.f))return 0;
    const double x=in[0],y=in[1],z=in[2],w=in[3];
    const double norm=x*x+y*y+z*z+w*w;
    if(!(norm>.9998&&norm<1.0002))return 0;
    const double forwardX=2.0*(x*y-w*z),forwardY=1.0-2.0*(x*x+z*z),forwardZ=2.0*(y*z+w*x);
    if(!(forwardZ>-.94&&forwardZ<.94))return 0;
    const double horizontal=sqrt(forwardX*forwardX+forwardY*forwardY);
    if(!(horizontal>.3))return 0;
    const float distance=650.f+330.f*btw_brutal_min44(strength,1.f);
    const double flight=btw_brutal_min44(distance/(speed*(float)horizontal),1.8f);
    const double lift=btw_brutal_min44((float)(31.35608*flight/speed),.105f);
    const double length=sqrt(1.0+2.0*forwardZ*lift+lift*lift);
    const double turnW=sqrt(.5+.5*(1.0+forwardZ*lift)/length);
    const double turnX=forwardY*lift/(2.0*turnW*length);
    const double turnY=-forwardX*lift/(2.0*turnW*length);
    out[0]=turnW*x+turnX*w+turnY*z;
    out[1]=turnW*y-turnX*z+turnY*w;
    out[2]=turnW*z+turnX*y-turnY*x;
    out[3]=turnW*w-turnX*x-turnY*y;
    return 1;
}

#endif
