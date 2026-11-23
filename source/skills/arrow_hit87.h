#ifndef BTW_ARROW_HIT87_H
#define BTW_ARROW_HIT87_H
#include "damage_math134.h"
#ifndef CRITICAL_FX101
#define CRITICAL_FX101(a,v,p,critical) ((void)(critical))
#endif
/* Runs in the original onHit scope, before its armour and packet machinery. */
static int arrow_handle_hit87(CriticalOnHit68 original,void*self,const PtrABI*v,float damage,unsigned char health,const PtrABI*p,const PtrABI*a,const float*pos,unsigned char success){
 if(!original||!health||!success||!arrowDepth87||arrowDepth87>ARROW_DEPTH87||GetCurrentThreadId()!=gGameplayThread)return 0;
 ArrowScope87*s=arrowScopes87+arrowDepth87-1;
 if(!s->valid||s->consumed||!(s->raw>0.f&&s->raw<1.e30f)||!critical_same68(a,&s->attacker)||!critical_same68(v,&s->victim)||!critical_same68(p,&s->projectile))return 0;
 s->consumed=1;float amounts[4];sf_arrow_damage134(1.f,s->levels,amounts);if(!(amounts[0]<1.f))return 0;
 if(BTWCombat_DodgeHit77(v,s->raw)){original(self,v,0.f,health,p,a,pos,0);return 1;}
 if(!(BTWCombat_DefendHit68(v,a,s->raw,p)>0.f)){original(self,v,0.f,health,p,a,pos,success);return 1;}
 int chance=0,power=0,speed=0;BTWSkills_CriticalProfile68(a,&chance,&power,&speed);float crit=critical_roll_levels68(chance,power);
 CRITICAL_FX101(a,v,p,crit>1.f);
 float multiplier=sf_archer_damage205(crit,BTWSkills_LocalRank205(a,7,18));
 float elements[3];for(unsigned i=0;i<3;i++)elements[i]=s->raw*amounts[i+1]*multiplier;
 original(self,v,critical_guard_health216(v,damage*amounts[0]*multiplier),health,p,a,pos,success);
 /* One instant native CastSpell for the converted components. Resistances,
    reflection, absorption, friendly-fire and TES3MP spell sync stay native. */
 float old[3];memcpy(old,arrowMagicValues87,sizeof(old));memcpy(arrowMagicValues87,elements,sizeof(elements));++arrowMagicDepth87;
 BTWSkills_ArrowInflict87(a,v,pos,elements);
 --arrowMagicDepth87;memcpy(arrowMagicValues87,old,sizeof(old));return 1;
}
#endif
