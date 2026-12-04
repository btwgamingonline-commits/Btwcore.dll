#ifndef BTW_COMBAT_THROW_GAIT54_H
#define BTW_COMBAT_THROW_GAIT54_H
/* Mixed equipment never substitutes the native right/body gait. The native
   refresh hooks identify accepted gait states; BeforeRun samples their live
   completion. A silent left-only source is evaluated at that normalized
   phase with speed zero. No duplicate footsteps, timers or native state edits. */
typedef struct {char native[64],alias[32],start[24],stop[24];} CombatGaitSource54;
typedef struct {uintptr_t anim,root,insert,ref,left,right;unsigned shield55;CombatGaitSource54 source[3];char owned[32];} CombatMixedGait54;
static CombatMixedGait54 gCombatMixed54;
static void combat_gait_copy54(char *out,size_t n,const char *s){size_t len=s?strlen(s):0;if(len>=n)len=n-1;memcpy(out,s?s:"",len);out[len]=0;}
#ifndef COMBAT_GAIT_DISABLE54
#define COMBAT_GAIT_DISABLE54(a,g) ((AnimDisableFn)(gHost+0x04d3f0u))(a,g)
#endif
static void combat_gait_disable54(void *anim,const char *name){
 if(!anim||!name||!*name||!gAnimGetInfoOriginal)return;
 NativeString g;ns_borrow_c(&g,name);
 if(gAnimGetInfoOriginal(anim,&g,0,0))COMBAT_GAIT_DISABLE54(anim,&g);
}
static int combat_gait_same54(void *anim){
 return gCombatMixed54.anim==(uintptr_t)anim&&gCombatMixed54.root==gCombatFP.root&&
  gCombatMixed54.insert==gCombatFP.insert&&gCombatMixed54.ref==gCombatFP.ref&&
  gCombatMixed54.left==gCombatFP.left&&gCombatMixed54.right==gCombatFP.right&&gCombatMixed54.shield55==gCombatFP.fpShield55;
}
static void combat_gait_context54(void *anim){
 if(combat_gait_same54(anim))return;
 /* Only ever touch the Animation currently supplied live, even if an address
    has been reused after a skeleton/controller replacement. */
 static const char *const all[]={"idle","idlesneak","jump","walkforward","walkback","walkleft","walkright","runforward","runback","runleft","runright","sneakforward","sneakback","sneakleft","sneakright","swimforward","swimback","swimleft","swimright"};
 for(unsigned i=0;i<sizeof(all)/sizeof(all[0]);i++){char n[32]="l54";combat_gait_copy54(n+3,sizeof(n)-3,all[i]);combat_gait_disable54(anim,n);memcpy(n,"s55",3);combat_gait_disable54(anim,n);}
 memset(&gCombatMixed54,0,sizeof(gCombatMixed54));gCombatMixed54.anim=(uintptr_t)anim;
 gCombatMixed54.root=gCombatFP.root;gCombatMixed54.insert=gCombatFP.insert;gCombatMixed54.ref=gCombatFP.ref;
 gCombatMixed54.left=gCombatFP.left;gCombatMixed54.right=gCombatFP.right;gCombatMixed54.shield55=gCombatFP.fpShield55;
}
static int combat_mixed_gait_active54(void *anim){
 return (gCombatFP.mixedThrown54||gCombatFP.fpShield55)&&combat_fp_gait_active(anim)&&GetCurrentThreadId()==gGameplayThread;
}
static int combat_mixed_weapon_mask54(void *anim,const char *name,int mask){
 if(!combat_mixed_gait_active54(anim)||!name)return mask;
 static const char *const right[]={"weapononehand","shortbladeonehand","bluntonehand","weapontwohand","blunttwohand","weapontwowide","handtohand","spellcast"};
 for(unsigned i=0;i<sizeof(right)/sizeof(right[0]);i++)if(!strcmp(name,right[i]))return mask&~4;
 return mask;
}
static void combat_mixed_gait_capture54(void *anim,const NativeString *group,const NativeString *start,const NativeString *stop){
 if(!combat_mixed_gait_active54(anim)||!gCombatFPGaitScope54||gCombatFPGaitScope54>3u)return;
 combat_gait_context54(anim);
 const char *g=ns_data(group),*base=0;
 static const char *const bases[]={"sneakforward","sneakback","sneakleft","sneakright","swimforward","swimback","swimleft","swimright","walkforward","walkback","walkleft","walkright","runforward","runback","runleft","runright","jump","idle"};
 for(unsigned i=0;i<sizeof(bases)/sizeof(bases[0]);i++)if(strlen(g)>=strlen(bases[i])&&!memcmp(g,bases[i],strlen(bases[i]))){base=bases[i];break;}
 CombatGaitSource54 *s=&gCombatMixed54.source[gCombatFPGaitScope54-1u];memset(s,0,sizeof(*s));
 if(!base||strlen(g)>=sizeof(s->native))return;
 combat_gait_copy54(s->native,sizeof(s->native),g);
 if(gCombatFP.fpShield55){
  const char *alias=combat_shield_alias55(g,gCombatFP.idle==COMBAT_FP_IDLE_SNEAK);
  if(!alias){memset(s,0,sizeof(*s));return;}combat_gait_copy54(s->alias,sizeof(s->alias),alias);
 }else{memcpy(s->alias,"l54",3);combat_gait_copy54(s->alias+3,sizeof(s->alias)-3,!strcmp(base,"idle")&&(gCombatFP.idle==COMBAT_FP_IDLE_SNEAK||strstr(g,"sneak"))?"idlesneak":base);}
 combat_gait_copy54(s->start,sizeof(s->start),ns_data(start));combat_gait_copy54(s->stop,sizeof(s->stop),ns_data(stop));
}
static void combat_solo_holster_play54(void *anim,const char *g,const char *key,float speed){
 if(!g||!key||strcmp(g,"throwweapon")||strcmp(key,"unequip start")||!gCombatFP.soloThrown||
    !gCombatFP.soloStow54||gCombatFP.left||!combat_fp_identity(anim))return;
 NativeString group,start,stop;ns_borrow_c(&group,"cbthsoloout");
 if(!gCombatFPHasOriginal||!gCombatFPHasOriginal(anim,&group))return;
 ns_borrow_c(&start,"start");ns_borrow_c(&stop,"stop");int pri[4]={1,0,0,8};
 gAnimPlayOriginal(anim,&group,pri,8,1,speed,&start,&stop,0.f,0,0);
}
static void combat_throw_gait_before54(void *anim){
 /* runAnimation happens AFTER updateWeaponState, outside gLocalUpdateCC.
    Authorize the live exact actor/scene instead of the attack-only scope. */
 if((uintptr_t)anim!=gCombatFP.anim||GetCurrentThreadId()!=gGameplayThread)return;
 if(!combat_fp_identity(anim)){
  combat_gait_disable54(anim,gCombatMixed54.owned);combat_gait_disable54(anim,"cbthsoloout");combat_gait_disable54(anim,"cbshieldraise55");
  gCombatMixed54.owned[0]=0;return;
 }
 if(!gCombatFP.soloStow54)combat_gait_disable54(anim,"cbthsoloout");
 if(!gCombatFP.fpShield55)combat_gait_disable54(anim,"cbshieldraise55");
 if(!combat_mixed_gait_active54(anim)||gCombatFP.hit!=0){
  if(gCombatMixed54.anim==(uintptr_t)anim)combat_gait_disable54(anim,gCombatMixed54.owned);
  gCombatMixed54.owned[0]=0;return;
 }
 combat_gait_context54(anim);
 PtrABI actor;memcpy(&actor,(char*)anim+0xe0u,sizeof(actor));
 PtrABI left={0},right={0};void *iv=actor_inventory(&actor);
 if(!BTWCombat_ActorAlive(&actor)||!ptr_draw_state(&actor)||!iv||!slot_ptr(iv,SLOT_LEFT,&left)||
    (uintptr_t)left.mRef!=gCombatFP.left||!(gCombatFP.fpShield55?left_armor_info(iv,0):eligible_thrown_ptr(&left))||
    ((slot_ptr(iv,SLOT_RIGHT,&right)?(uintptr_t)right.mRef:0)!=gCombatFP.right)){
  combat_gait_disable54(anim,gCombatMixed54.owned);gCombatMixed54.owned[0]=0;return;
 }
 CombatGaitSource54 *chosen=0;float phase=0.f;
 for(unsigned i=0;i<3u;i++){
  if(i==0u&&!gCombatFP.jump)continue;
  CombatGaitSource54 *s=&gCombatMixed54.source[i];if(!s->native[0])continue;
  NativeString native;ns_borrow_c(&native,s->native);float f=0.f;
  if(gAnimGetInfoOriginal(anim,&native,&f,0)&&f>=0.f&&f<1.f){chosen=s;phase=f;break;}
 }
 if(!chosen){combat_gait_disable54(anim,gCombatMixed54.owned);gCombatMixed54.owned[0]=0;return;}
 NativeString group,start,stop;ns_borrow_c(&group,chosen->alias);
 if(!gCombatFPHasOriginal(anim,&group))return;
 if(strcmp(gCombatMixed54.owned,chosen->alias))combat_gait_disable54(anim,gCombatMixed54.owned);
 combat_gait_disable54(anim,"cbthrowleftready");
 ns_borrow_c(&start,chosen->start);ns_borrow_c(&stop,chosen->stop);int pri[4]={1,0,6,0};
 /* Same-priority replacement only affects our own single left overlay. */
 gAnimPlayOriginal(anim,&group,pri,4,0,0.f,&start,&stop,phase,0,1);
 combat_gait_copy54(gCombatMixed54.owned,sizeof(gCombatMixed54.owned),chosen->alias);
}
#endif
