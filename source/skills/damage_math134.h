#ifndef BTW_DAMAGE_MATH134_H
#define BTW_DAMAGE_MATH134_H
/* Post-block guard percentage is also mirrored in WeaponMastery for server-owned damage. */
static float sf_guard_health216(float damage,int rank){
 return rank>0&&rank<=10&&damage>0.f&&damage<1.e30f?damage*(1.f-.04f*(float)rank):damage;
}
#include "arrow_policy87.h"
enum {SF_FIRE134=14,SF_SHOCK134=15,SF_FROST134=16,SF_DRAIN134=18,SF_DAMAGE134=23,SF_POISON134=27,SF_ABSORB134=86,SF_SUN134=135};
static unsigned sf_mage_bit134(short effect){
    return effect==SF_FIRE134?1u:effect==SF_FROST134?2u:effect==SF_SHOCK134?4u:0u;
}
static unsigned sf_mage_legacy_ranks224(unsigned mask){
    return (mask&1u)|((mask&2u)<<3)|((mask&4u)<<6);
}
static int sf_mage_ranks_valid224(int ranks){
    return ranks>=0&&ranks<=0xfff&&(ranks&15)<=10&&((ranks>>4)&15)<=10&&(ranks>>8)<=10;
}
static unsigned sf_mage_bonus224(unsigned ranks,short effect){
    const unsigned bit=sf_mage_bit134(effect);
    const unsigned rank=bit?((ranks>>(bit==1?0u:bit==2?4u:8u))&15u):0;
    return rank&&rank<=10?20u+5u*(rank-1u):0;
}
static float sf_mage_damage224(float base,unsigned ranks,short effect){
    return base*(1.f+.01f*(float)sf_mage_bonus224(ranks,effect));
}
static void sf_arrow_damage134(float base,const int levels[3],float out[4]){
    float shares[3];float converted=arrow_shares87(levels,shares);
    out[0]=base*(1.f-converted);
    for(unsigned i=0;i<3;i++)out[i+1]=base*shares[i]*(1.f+.2f*arrow_level87(levels[i]));
}
static float sf_smith_fire134(float base,int level){return level>0?.5f*base+30.f*level:0.f;}
static float sf_archer_damage205(float base,int level){return base*(1.f+.05f*arrow_level87(level));}
static float sf_smith_power205(float base,int level){return base*(1.f+.05f*arrow_level87(level));}
static float sf_thief_execute205(int rank){
    return rank>0?1.25f+2.f*(arrow_level87(rank)-1)/9.f:1.f;
}
static float sf_thief_trap205(float base,int level){return base*(1.f+.05f*arrow_level87(level));}
static float sf_thief_drain205(float damage,int level){return damage*.01f*arrow_level87(level);}
static float sf_smith_convert205(float physical,int flame,float *fire){
    if(flame<=0)return physical;
    float amount=physical*.05f*arrow_level87(flame);
    *fire=(*fire+amount)*1.10f;
    return physical-amount;
}
static void sf_smith_slam205(float base,int level,int hands,int flame,float *physical,float *fire){
    base=sf_smith_power205(base,hands);
    *fire=sf_smith_fire134(base,level);
    *physical=sf_smith_convert205(.5f*base,flame,fire);
}
static float sf_trap_damage134(float base,int level){
    return level>0?base*(1.f+5.f*(arrow_level87(level)-1)/9.f):0.f;
}
#endif
