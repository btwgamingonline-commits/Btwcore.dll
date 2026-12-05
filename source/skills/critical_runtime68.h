#ifndef BTW_CRITICAL_RUNTIME68_H
#define BTW_CRITICAL_RUNTIME68_H
#ifndef CRITICAL_FX101
#define CRITICAL_FX101(a,v,p,critical) ((void)(critical))
#endif
#ifndef CRITICAL_SMITH_ACTIVE102
#define CRITICAL_SMITH_ACTIVE102() 0
#define CRITICAL_SMITH_MAGIC102(e,t,c,n) (n)
#define CRITICAL_SMITH_RECEIPT102(d,s) ((void)0)
#endif
#ifndef CRITICAL_MAGE_MULT134
#define CRITICAL_MAGE_MULT134(e,t,c,s,n) (n)
#endif
#ifndef CRITICAL_CREATURE_SMITH178
#define CRITICAL_CREATURE_SMITH178(a,v,s,p) ((void)0)
#endif
#ifndef CRITICAL_WEAPON_ELEMENTS205
#define CRITICAL_WEAPON_ELEMENTS205(a,v,p,f,r) ((void)0)
#endif
#ifndef CRITICAL_BRUTAL_UNARMED225
#define CRITICAL_BRUTAL_UNARMED225(a,w,d,h,ok) (d)
#endif
/* The real Npc/Creature onHit entries own the native damage/packet path.
 * Only an attack authority rolls a physical critical; dedicated playback
 * retains the damage already serialized by that authority. No live scene
 * pointer survives a synchronous magic scope. */
int BTWSkills_CriticalProfile68(const void*,int*,int*,int*);
int BTWSkills_LocalRank205(const void*,int,int);
int BTWSkills_SummonCrit215(const void*);
int BTWSkills_SummonBlood216(const void*);
int BTWCombat_ArrowMagicActive87(void);
int BTWSkills_Spirit205(const void*,int*);
unsigned BTWSkills_Offense205(const void*);
int BTWCombat_DodgeHit77(const void*,float);
float BTWCombat_DefendHit68(const void*,const void*,float,const void*);
__declspec(dllimport) LONG WINAPI BCryptGenRandom(void*,BYTE*,ULONG,ULONG);

typedef void (*CriticalOnHit68)(void*,const PtrABI*,float,unsigned char,const PtrABI*,const PtrABI*,const float*,unsigned char);
static CriticalOnHit68 criticalNpcOriginal68,criticalCreatureOriginal68;
static unsigned criticalReady68;

static int critical_level68(int value){return value<0?0:value>10?10:value;}
static unsigned critical_chance68(int level){
 level=critical_level68(level);
 return level?200u+(unsigned)((level-1)*2300+4)/9u:0u;
}
static float critical_power68(int level){return 2.f+.25f*(float)critical_level68(level);}
static int critical_random68(unsigned*value){
 if(!value)return 0;
 /* 4294960000 is the largest multiple of 10000 below 2^32. A failed RNG
    passes through; no clock or address is used as substitute entropy. */
 for(unsigned n=0;n<8u;n++){
  uint32_t random=0;
  if(BCryptGenRandom(0,(BYTE*)&random,sizeof(random),2u)<0)return 0;
  if(random<4294960000u){*value=random%10000u;return 1;}
 }
 return 0;
}
static float critical_roll_actor215(const PtrABI*actor,int chance,int power){
 unsigned doubled=chance>0&&actor&&BTWSkills_SummonCrit215(actor);
 unsigned threshold=critical_chance68(chance)*(1u+doubled),roll=0;
 if(!threshold||!critical_random68(&roll)||roll>=threshold)return 1.f;
 return 1.f+(critical_power68(power)-1.f)*(1u+doubled);
}
static float critical_roll_levels68(int chance,int power){return critical_roll_actor215(0,chance,power);}
static float combat_attribute_damage215(const PtrABI *actor){
 int rank=BTWSkills_LocalRank205(actor,6,2);
 if(!rank)rank=BTWSkills_LocalRank205(actor,4,27);
 float attribute=0.f;
 if(rank>0&&combat_attribute215(actor,0,&attribute)){
  int percent=(rank+1)/2;
  return 1.f+.01f*percent*(int)(attribute/100.f);
 }
 rank=BTWSkills_LocalRank205(actor,8,4);
 if(rank>0&&combat_attribute215(actor,3,&attribute))
  return 1.f+.01f*rank*(int)(attribute/100.f);
 return 1.f;
}
static int skill_roll205(unsigned percent){
 unsigned roll=0;
 return percent&&critical_random68(&roll)&&roll<percent*100u;
}
static int critical_same68(const PtrABI*a,const PtrABI*b){
 return a&&b&&a->mRef==b->mRef&&a->mCell==b->mCell&&a->mContainerStore==b->mContainerStore;
}
typedef struct{PtrABI target,attacker,weapon;float raw,adjusted;ULONGLONG at;unsigned rend;}CriticalWeapon205;
static CriticalWeapon205 pendingWeapon205,applyingWeapon205;
static unsigned hitDepth205,weaponElementDepth205;
static int weaponPrepared205(const CriticalWeapon205 *hit,const PtrABI *target,const PtrABI *attacker){
 return hit->raw>0.f&&GetTickCount64()-hit->at<250&&
        critical_same68(attacker,&hit->attacker)&&critical_same68(target,&hit->target);
}
typedef void (*CriticalNormal205)(const PtrABI*,const PtrABI*,const PtrABI*,float*);
static void critical_normal205(const PtrABI*v,const PtrABI*a,const PtrABI*w,float*d){
 CriticalNormal205 original=(CriticalNormal205)(gHost+0x39e6a0u);
 if(GetCurrentThreadId()!=gGameplayThread||!readable(v,sizeof(*v))||!readable(a,sizeof(*a))||
    !readable(w,sizeof(*w))||!a->mRef||!w->mRef||!d||!(*d>0.f&&*d<1.e30f)){original(v,a,w,d);return;}
 if(hitDepth205){
  if(!applyingWeapon205.rend||!weaponPrepared205(&applyingWeapon205,v,a))original(v,a,w,d);
  return;
 }
 if(!local_attack(a)){original(v,a,w,d);return;}
 unsigned profile=BTWSkills_Offense205(a),rank=(profile>>12)&15u;
 if(!(profile&0xf0f0u)){original(v,a,w,d);return;}
 unsigned rend=skill_roll205(rank);
 pendingWeapon205=(CriticalWeapon205){*v,*a,*w,*d,*d,GetTickCount64(),rend};
 if(!rend)original(v,a,w,d);
 pendingWeapon205.adjusted=*d;
}
static int critical_resistance_install205(void){
 /* TES3MP 0.8.1: Creature::hit, Npc::hit, Npc::onHit, projectileHit.
    Preserve the original function for callers outside a weapon hit. */
 const unsigned pro=0x39e6a0u;
 static const unsigned char sig[]={0x40,0x53,0x56,0x57,0x48,0x81,0xec,0x90,0,0,0};
 static const unsigned sites[]={0x333ceeu,0x33dcb6u,0x33ecb3u,0x39ddf1u};
 static const unsigned char before[][5]={{0xe8,0xad,0xa9,0x06,0},{0xe8,0xe5,0x09,0x06,0},
  {0xe8,0xe8,0xf9,0x05,0},{0xe8,0xaa,0x08,0,0}};
 unsigned char after[4][5],*relay=0;
 if(!readable(gHost+pro,sizeof(sig))||memcmp(gHost+pro,sig,sizeof(sig)))return 0;
 for(unsigned i=0;i<4;i++)
  if(!readable(gHost+sites[i],5)||memcmp(gHost+sites[i],before[i],5))return 0;
 relay=alloc_relay_near(gHost+sites[0],(void*)critical_normal205);if(!relay)return 0;
 for(unsigned i=0;i<4;i++){
  intptr_t diff=(intptr_t)relay-(intptr_t)(gHost+sites[i]+5);
  if(diff<(-2147483647LL-1LL)||diff>2147483647LL){VirtualFree(relay,0,0x8000u);return 0;}
  int32_t rel=(int32_t)diff;after[i][0]=0xe8;memcpy(after[i]+1,&rel,4);
 }
 for(unsigned i=0;i<4;i++)if(!patch_bytes(gHost+sites[i],after[i],5)){
  int restored=1;
  while(i){--i;restored=patch_bytes(gHost+sites[i],before[i],5)&&restored;}
  if(restored)VirtualFree(relay,0,0x8000u);
  return 0;
 }
 return 1;
}

/* PartyRules owns inflict and brackets its native call with authenticated
 * caster levels. This one exact CALL executes after native reflection and
 * dedicated-target authority checks. Scale the float resistance multiplier,
 * not shared integer ENAM bounds; native RNG, duration and resistance remain. */
typedef float (*CriticalEffectMultiplier68)(short,const PtrABI*,const PtrABI*,const void*,const void*);
static CriticalEffectMultiplier68 criticalEffectOriginal68;
#define CRITICAL_MAGIC_CAP68 8u
typedef struct{PtrABI target,caster;int chance,power;float multiplier;unsigned valid,rolled,reflected134,rend205;}CriticalMagicScope68;
static CriticalMagicScope68 criticalMagicScopes68[CRITICAL_MAGIC_CAP68];
static unsigned criticalMagicDepth68;
unsigned BTWCombat_CriticalMagicEnter68(const void*target,const void*caster,int chance,int power){
 if(!criticalReady68||!gGameplayThread||GetCurrentThreadId()!=gGameplayThread)return 0;
 unsigned token=++criticalMagicDepth68;
 if(token>CRITICAL_MAGIC_CAP68)return token;
 CriticalMagicScope68*s=criticalMagicScopes68+token-1u;memset(s,0,sizeof(*s));
 s->chance=critical_level68(chance);s->power=critical_level68(power);s->multiplier=1.f;
 if(readable(target,sizeof(s->target))&&readable(caster,sizeof(s->caster))){
  memcpy(&s->target,target,sizeof(s->target));memcpy(&s->caster,caster,sizeof(s->caster));
  s->valid=s->target.mRef&&s->caster.mRef;
  if(s->valid&&s->target.mRef!=s->caster.mRef){
   if(hitDepth205&&weaponPrepared205(&applyingWeapon205,&s->target,&s->caster))s->rend205=applyingWeapon205.rend;
   else if(weaponPrepared205(&pendingWeapon205,&s->target,&s->caster))s->rend205=pendingWeapon205.rend;
   else s->rend205=skill_roll205((BTWSkills_Offense205(&s->caster)>>12)&15u);
  }
 }
 return token;
}
void BTWCombat_MageMagicReflected134(unsigned token){
 if(token&&token==criticalMagicDepth68&&token<=CRITICAL_MAGIC_CAP68)criticalMagicScopes68[token-1].reflected134=1;
}
void BTWCombat_CriticalMagicLeave68(unsigned token){
 if(!token||GetCurrentThreadId()!=gGameplayThread)return;
 if(token==criticalMagicDepth68){
  if(token<=CRITICAL_MAGIC_CAP68)memset(criticalMagicScopes68+token-1u,0,sizeof(CriticalMagicScope68));
  --criticalMagicDepth68;
 }else{criticalMagicDepth68=0;memset(criticalMagicScopes68,0,sizeof(criticalMagicScopes68));}
}
static int critical_health_effect68(short id){
 switch(id){case 14:case 15:case 16:case 18:case 23:case 27:case 86:case 135:return 1;default:return 0;}
}
#ifndef CRITICAL_ARROW_MULT87
#define CRITICAL_ARROW_MULT87(e,t,c,n) (n)
#endif
#ifndef CRITICAL_ARROW_HANDLE87
#define CRITICAL_ARROW_HANDLE87(o,s,v,d,h,p,a,x,ok) 0
#endif
static float critical_effect_multiplier68(short effect,const PtrABI*target,const PtrABI*caster,const void*spell,const void*effects){
 if(!criticalEffectOriginal68)return 0.f;
 float native=criticalEffectOriginal68(effect,target,caster,spell,effects);
 CriticalMagicScope68*s=criticalMagicDepth68&&criticalMagicDepth68<=CRITICAL_MAGIC_CAP68&&GetCurrentThreadId()==gGameplayThread
  ?criticalMagicScopes68+criticalMagicDepth68-1u:0;
 int same=s&&s->valid&&!s->reflected134&&critical_same68(target,&s->target)&&critical_same68(caster,&s->caster);
 int hostileScope=same&&s->target.mRef!=s->caster.mRef;
 int harmful=effect==7||(effect>=14&&effect<=38)||(effect>=45&&effect<=48)||effect==58||
             (effect>=85&&effect<=89)||effect==101;
 if(hostileScope&&s->rend205&&harmful)native=1.f;
 native=CRITICAL_ARROW_MULT87(effect,target,caster,native);
 if(CRITICAL_SMITH_ACTIVE102())return CRITICAL_SMITH_MAGIC102(effect,target,caster,native);
 if(hostileScope){
  native=CRITICAL_MAGE_MULT134(effect,target,caster,spell,native);
  if(critical_health_effect68(effect)&&native>0.f&&native<1.e29f){
   if(!weaponElementDepth205 && !BTWCombat_ArrowMagicActive87())
    native*=combat_attribute_damage215(caster);
   /* A melee conversion already includes the group's weapon multiplier. */
   if(!(weaponElementDepth205&&effect==14))
    native*=1.f+.01f*BTWSkills_Spirit205(caster,0);
   if(effect==27&&readable(spell,0x30u)&&*(const int*)spell==0&&
      ns_prefix((const NativeString*)((const char*)spell+0x10u),"btw_cast_9_17_"))
    native*=1.f+.10f*((BTWSkills_Offense205(caster)>>8)&15u);
  }
 }
 int healCrit=effect==75&&BTWSkills_LocalRank205(caster,1,24)>0;
 if(!(native>0.f&&native<1.e30f)||(!healCrit&&!critical_health_effect68(effect))||!same||!s->chance||
    (!healCrit&&s->target.mRef==s->caster.mRef))return native;
 if(!s->rolled){s->multiplier=critical_roll_actor215(caster,s->chance,s->power);s->rolled=1;if(s->multiplier>1.f)CRITICAL_FX101(caster,target,0,1);}
 float result=native*s->multiplier;return result>0.f&&result<1.e30f?result:native;
}
static float critical_outgoing68(const PtrABI*attacker,float damage){
 if(CRITICAL_SMITH_ACTIVE102())return damage;
 if(!(damage>0.f&&damage<1.e30f)||!attacker||!attacker->mRef||
    !gGameplayThread||GetCurrentThreadId()!=gGameplayThread||!local_attack(attacker))return damage;
 int chance=0,power=0,speed=0;
 if(!BTWSkills_CriticalProfile68(attacker,&chance,&power,&speed))return damage;
 float result=damage*critical_roll_actor215(attacker,chance,power);
 return result>0.f&&result<1.e30f?result:damage;
}
static int below_half205(const PtrABI *actor){
 const char *stats=forge_stats49(actor);
 const float *hp=readable(stats,0x74u)?(const float*)(stats+0x64u):0;
 if(!hp)return 0;
 /* Stat<float>::mCurrentModified is the full cap with Fortify/Drain. */
 float maximum=hp[2];
 return maximum>0.f&&maximum<1.e30f&&hp[3]>0.f&&hp[3]<.5f*maximum;
}
static float critical_guard_health216(const PtrABI *victim,float damage){
 if(!(damage>0.f&&damage<1.e30f)||GetCurrentThreadId()!=gGameplayThread||
    !readable(victim,sizeof(*victim))||!live_ref_is_player(victim->mRef))return damage;
 return sf_guard_health216(damage,BTWSkills_LocalRank205(victim,5,5));
}
static void critical_on_hit68(CriticalOnHit68 original,void*self,const PtrABI*victim,float damage,unsigned char isHealth,
 const PtrABI*source,const PtrABI*attacker,const float*position,unsigned char successful){
 if(!original)return;
 if(CRITICAL_ARROW_HANDLE87(original,self,victim,damage,isHealth,source,attacker,position,successful))return;
 damage=CRITICAL_BRUTAL_UNARMED225(attacker,source,damage,isHealth,successful);
 int onThread=GetCurrentThreadId()==gGameplayThread;
 int authority=onThread&&isHealth&&!CRITICAL_SMITH_ACTIVE102()&&readable(attacker,sizeof(*attacker))&&
    attacker->mRef&&local_attack(attacker)&&readable(victim,sizeof(*victim))&&victim->mRef;
 CriticalWeapon205 hit={0},previous={0};
 if(authority&&weaponPrepared205(&pendingWeapon205,victim,attacker)&&
    readable(source,sizeof(*source))&&critical_same68(source,&pendingWeapon205.weapon)){
  hit=pendingWeapon205;memset(&pendingWeapon205,0,sizeof(pendingWeapon205));
 }
 short subtype=-1;
 unsigned offense=0;
 if(authority&&weapon_info(source,&subtype,0))offense=BTWSkills_Offense205(attacker);
 int flame=subtype>=0?(int)((offense>>4)&15u):0;
 float contact=damage>0.f?damage:(flame?hit.raw:0.f);
 float fire=0.f;
 int poison=0;
 if(successful&&contact>0.f&&contact<1.e30f&&BTWCombat_DodgeHit77(victim,contact)){damage=0.f;successful=0;}
 if(successful&&contact>0.f&&contact<1.e30f){
  float defended=isHealth?BTWCombat_DefendHit68(victim,attacker,contact,source):contact;
  if(!(defended>0.f))damage=0.f;
  else {
   float physical=damage>0.f?defended:0.f,raw=physical;
   if(hit.raw>0.f){
    raw=hit.adjusted>0.f?hit.raw*damage/hit.adjusted:hit.raw;
    if(!(raw>0.f&&raw<1.e30f))raw=damage;
   }
   float factor=1.f,fireSpirit=1.f;
   if(authority){
    factor*=combat_attribute_damage215(attacker);
    int summon=0,spirit=BTWSkills_Spirit205(attacker,&summon);
    if(subtype<=8||summon)factor*=1.f+.01f*spirit;
    else fireSpirit+=.01f*spirit;
    if(!live_ref_is_player(attacker->mRef))factor*=1.f+.01f*BTWSkills_SummonBlood216(attacker);
    if(subtype>=9)factor=sf_archer_damage205(factor,BTWSkills_LocalRank205(attacker,7,18));
    factor=sf_smith_power205(factor,(int)(offense&15u));
    int execute=BTWSkills_LocalRank205(attacker,8,9);
    if(execute&&below_half205(victim))factor*=sf_thief_execute205(execute);
    if(subtype==0||subtype==11){
     int rank=BTWSkills_LocalRank205(attacker,8,3);
     if(skill_roll205((unsigned)(rank*10)))poison=rank;
    }
   }
   float before=contact*factor;
   float after=critical_outgoing68(attacker,before);
   if(before>0.f&&after>0.f)factor*=after/before;
   damage=physical*factor;
   if(flame&&raw>0.f){
    float converted=sf_smith_convert205(raw*factor,flame,&fire);
    damage=converted*(physical/raw);
    fire*=fireSpirit;
   }
   if(damage>0.f||fire>0.f)CRITICAL_FX101(attacker,victim,source,after>before);
  }
 }
 if(onThread){previous=applyingWeapon205;applyingWeapon205=hit;++hitDepth205;}
 if(isHealth)damage=critical_guard_health216(victim,damage);
 CRITICAL_SMITH_RECEIPT102(damage,successful);
#ifdef CRITICAL_COMMIT44
 CRITICAL_COMMIT44(original,self,victim,damage,isHealth,source,attacker,position,successful);
#else
 original(self,victim,damage,isHealth,source,attacker,position,successful);
#endif
 if((fire>0.f||poison>0)&&BTWCombat_ActorAlive(victim)){
  ++weaponElementDepth205;
  CRITICAL_WEAPON_ELEMENTS205(attacker,victim,position,fire,poison);
  --weaponElementDepth205;
 }
 if(onThread){--hitDepth205;applyingWeapon205=previous;}
 if(successful&&isHealth&&damage>0.f&&damage<1.e30f&&!CRITICAL_SMITH_ACTIVE102())
  CRITICAL_CREATURE_SMITH178(attacker,victim,source,position);
}
static void critical_npc_hit68(void*self,const PtrABI*victim,float damage,unsigned char health,
 const PtrABI*source,const PtrABI*attacker,const float*position,unsigned char success){
#ifdef CRITICAL_NPC_HIT231
 CRITICAL_NPC_HIT231(criticalNpcOriginal68,self,victim,damage,health,source,attacker,position,success);
#else
 critical_on_hit68(criticalNpcOriginal68,self,victim,damage,health,source,attacker,position,success);
#endif
}
static void critical_creature_hit68(void*self,const PtrABI*victim,float damage,unsigned char health,
 const PtrABI*source,const PtrABI*attacker,const float*position,unsigned char success){
 critical_on_hit68(criticalCreatureOriginal68,self,victim,damage,health,source,attacker,position,success);
}
static int critical_install68(void){
 if(criticalReady68)return 1;
 /* Full prologue instructions, no RIP-relative operands. The independent
    knocked-down branches stay native; only the unaware multiplier and its
    old critical message/sound are bypassed for melee and ranged attacks. */
 static const unsigned char onHit[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x20,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
 static const unsigned char meleeBefore[]={0x0f,0x85,0x6b,0x02,0,0};
 static const unsigned char meleeAfter[]={0xe9,0x6c,0x02,0,0,0x90};
 static const unsigned char rangedBefore[]={0x75,0x0b},rangedAfter[]={0x90,0x90};
 static const unsigned char effectCall[]={0xe8,0xd8,0x26,0,0};
 static const unsigned char effectPro[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x83,0xec,0x50};
 const unsigned rvas[]={0x33e6d0u,0x334080u,0x33dd99u,0x39dee2u,0x395783u};
 const unsigned char*before[]={onHit,onHit,meleeBefore,rangedBefore,effectCall};
 const size_t sizes[]={sizeof(onHit),sizeof(onHit),sizeof(meleeBefore),sizeof(rangedBefore),sizeof(effectCall)};
 if(!gHost)return 0;
 for(unsigned i=0;i<5u;i++)if(!readable(gHost+rvas[i],sizes[i])||memcmp(gHost+rvas[i],before[i],sizes[i]))return 0;
 if(!readable(gHost+0x397e60u,sizeof(effectPro))||memcmp(gHost+0x397e60u,effectPro,sizeof(effectPro)))return 0;
 void*npc=make_trampoline(gHost+rvas[0],sizeof(onHit));
 void*creature=make_trampoline(gHost+rvas[1],sizeof(onHit));
 unsigned char*relay=alloc_relay_near(gHost+rvas[4],(void*)critical_effect_multiplier68);
 if(!npc||!creature||!relay)return 0;
 intptr_t displacement=(intptr_t)relay-(intptr_t)(gHost+rvas[4]+5);
 if(displacement<(-2147483647LL-1LL)||displacement>2147483647LL)return 0;
 unsigned char effectAfter[]={0xe8,0,0,0,0};int32_t rel=(int32_t)displacement;memcpy(effectAfter+1,&rel,sizeof(rel));
 criticalEffectOriginal68=(CriticalEffectMultiplier68)(gHost+0x397e60u);
 memcpy(&criticalNpcOriginal68,&npc,sizeof(npc));memcpy(&criticalCreatureOriginal68,&creature,sizeof(creature));
 unsigned done=0;
 if(!patch_abs_jump(gHost+rvas[0],sizeof(onHit),(void*)critical_npc_hit68))goto rollback;
 done=1;
 if(!patch_abs_jump(gHost+rvas[1],sizeof(onHit),(void*)critical_creature_hit68))goto rollback;
 done=2;
 if(!patch_bytes(gHost+rvas[2],meleeAfter,sizeof(meleeAfter)))goto rollback;
 done=3;
 if(!patch_bytes(gHost+rvas[3],rangedAfter,sizeof(rangedAfter)))goto rollback;
 done=4;
 if(!patch_bytes(gHost+rvas[4],effectAfter,sizeof(effectAfter)))goto rollback;
 criticalReady68=1;return 1;
rollback:
 while(done){--done;patch_bytes(gHost+rvas[done],before[done],sizes[done]);}
 return 0;
}
#endif
