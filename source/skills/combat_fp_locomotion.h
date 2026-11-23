#ifndef BTW_COMBAT_FP_LOCOMOTION_H
#define BTW_COMBAT_FP_LOCOMOTION_H
#ifndef COMBAT_FP_SHIELD_RESOURCES55
#define COMBAT_FP_SHIELD_RESOURCES55(anim) 0
#endif
#define COMBAT_FP_GAIT_ACTIVE(anim) combat_fp_gait_active(anim)
/* Pair-only first-person locomotion. The native controller still owns the
   selected group strings, gait speed, loop/landing state and sound keys.
   No animation clocks are copied and no cached controller is dereferenced. */
#define COMBAT_FP_REFRESH_JUMP_RVA 0x45a6f0u
#define COMBAT_FP_REFRESH_MOVEMENT_RVA 0x45acf0u
#define COMBAT_FP_REFRESH_IDLE_RVA 0x459de0u
#define COMBAT_FP_HAS_ANIMATION_RVA 0x04eb10u
#define COMBAT_FP_MOVE_OFF 0x90u
#define COMBAT_FP_JUMP_OFF 0x130u
#define COMBAT_FP_IDLE_OFF 0x68u
#define COMBAT_FP_HIT_OFF 0xecu
#define COMBAT_FP_IDLE_SNEAK 12

typedef void (*CombatFPRefreshFn)(void*,const NativeString*,int,int*,unsigned char);
typedef void (*CombatFPIdleFn)(void*,const NativeString*,int,unsigned char);
typedef unsigned char (*CombatFPHasFn)(void*,const NativeString*);
static CombatFPRefreshFn gCombatFPJumpOriginal,gCombatFPMovementOriginal;
static CombatFPIdleFn gCombatFPIdleOriginal;
static CombatFPHasFn gCombatFPHasOriginal;
static unsigned gCombatFPHooksReady;
static unsigned char (*gCombatFPFlying215)(void*,const PtrABI*);
typedef struct {
 uintptr_t cc,anim,root,insert,ref,cell,store,left,right;
 unsigned profile,candidate,forceMask,alive,drawn,soloThrown,mixedThrown54,soloStow54,fpShield55;
 int upper,hit,movement,jump,idle,bowFlight;
} CombatFPLocomotion;
static CombatFPLocomotion gCombatFP;
/* Native gait play scope: 1 jump, 2 movement, 3 idle. Right/body stay native. */
static unsigned gCombatFPGaitScope54;
static void *gCombatFPIdleScopeAnim;
static unsigned gCombatFPIdleScopeDepth;
static const char *combat_fp_suffix(unsigned profile,int sneak){
 static const char *const normal[]={"","btw1h","btw2h","btwt","btwtr"};
 static const char *const crouch[]={"","btw1hs","btw2hs","btwts","btwtrs"};
 return profile<=4u?(sneak?crouch:normal)[profile]:"";
}
/* All six minimum groups must exist in the engine's loaded VFS sources.
   Missing optional directions keep native fallback behavior. Probed only on
   equipment/scene/profile edges; group names longer than 15 use a const view. */
static int combat_fp_resources(void *anim,unsigned profile){
 static const char *const bases[]={"idle","walkforward","runforward","sneakforward","jump","idle"};
 if(!profile||!gCombatFPHasOriginal)return 0;
 if(profile==6u)return COMBAT_FP_SHIELD_RESOURCES55(anim);
 if(profile==5u){
  static const char *const names[]={"l54idle","l54walkforward","l54runforward","l54sneakforward","l54jump","l54idlesneak"};
  for(unsigned i=0;i<6u;i++){NativeString g;ns_borrow_c(&g,names[i]);if(!gCombatFPHasOriginal(anim,&g))return 0;}return 1;
 }
 for(unsigned i=0;i<6u;i++){
  char name[40];const char *base=bases[i],*suffix=combat_fp_suffix(profile,i==5u);
  size_t a=strlen(base),b=strlen(suffix);if(a+b>=sizeof(name))return 0;
  memcpy(name,base,a);memcpy(name+a,suffix,b+1u);
  NativeString group;ns_borrow_c(&group,name);
  if(!gCombatFPHasOriginal(anim,&group))return 0;
 }
 return 1;
}
static int combat_fp_identity(void *anim){
 uintptr_t root=0,insert=0;unsigned view=0;
 if(!anim||gCombatFP.anim!=(uintptr_t)anim||!combat_left_native_context(anim,&root,&insert,&view)||view!=1u||
    root!=gCombatFP.root||insert!=gCombatFP.insert)return 0;
 PtrABI actor;memcpy(&actor,(char*)anim+0xe0u,sizeof(actor));
 return (uintptr_t)actor.mRef==gCombatFP.ref&&(uintptr_t)actor.mCell==gCombatFP.cell&&
  (uintptr_t)actor.mContainerStore==gCombatFP.store;
}
static int combat_fp_gait_active(void *anim){
 return gCombatFPHooksReady&&(gCombatFP.profile||gCombatFP.mixedThrown54||gCombatFP.fpShield55)&&gCombatFP.alive&&gCombatFP.drawn&&combat_fp_identity(anim);
}
static unsigned combat_fp_refresh_profile(void *anim){
 if(!gCombatFPHooksReady||!gCombatFP.alive||(!gCombatFP.drawn&&!gCombatFP.soloStow54)||!combat_fp_identity(anim))return 0u;
 return gCombatFP.profile?gCombatFP.profile:gCombatFP.soloThrown?4u:0u;
}
/* Called only with the controller supplied live by a native hook. */
static void combat_fp_observe_live(void *cc,void *anim){
 if((uintptr_t)cc!=gCombatFP.cc||(uintptr_t)anim!=gCombatFP.anim)return;
 gCombatFP.upper=*(int*)((char*)cc+CC_UPPER_STATE_OFF);
 gCombatFP.hit=*(int*)((char*)cc+COMBAT_FP_HIT_OFF);
 gCombatFP.movement=*(int*)((char*)cc+COMBAT_FP_MOVE_OFF);
 gCombatFP.jump=*(int*)((char*)cc+COMBAT_FP_JUMP_OFF);
 gCombatFP.idle=*(int*)((char*)cc+COMBAT_FP_IDLE_OFF);
 if(gCombatFP.soloStow54&&gCombatFP.upper!=2&&gCombatFP.upper!=3){gCombatFP.soloStow54=0;gCombatFP.forceMask=7u;}
}
static int combat_bow_flying215(const PtrABI *actor){
 if(!gCombatFPFlying215)return 0;
 void *env=*(void**)(gHost+0x98a010u);
 if(!readable(env,sizeof(void*)))return 0;
 void *world=*(void**)env;
 if(!readable(world,sizeof(void*))||*(void**)world!=gHost+0x7b7268u)return 0;
 return gCombatFPFlying215(world,actor)!=0;
}
static void combat_fp_publish(void *cc,void *anim,int dual,int leftThrown,void *inventory,const PtrABI *left){
 const PtrABI *actor=(const PtrABI*)((char*)cc+CC_PTR_OFF);
 uintptr_t root=0,insert=0;unsigned view=0,profile=0;PtrABI right={0};short lt=-1,rt=-1;
 int valid=gEnableOffhand&&gCombatFPHooksReady&&cc==gPlayerController&&anim==gControllerAnim&&
  actor->mRef==gControllerRef&&live_ref_is_player(actor->mRef)&&
  combat_left_native_context(anim,&root,&insert,&view)&&view==1u;
 int alive=valid&&BTWCombat_ActorAlive(actor),drawn=valid&&ptr_draws_weapon(actor);
 /* Read live equipment even during native Unequipping. Never retain an old
    right source after an item, actor, cell or skeleton replacement. */
 int rightWeapon=inventory&&slot_ptr(inventory,SLOT_RIGHT,&right)&&weapon_info(&right,&rt,0);
 int upper=*(int*)((char*)cc+CC_UPPER_STATE_OFF);
 int soloStow=alive&&!drawn&&rightWeapon&&(!left||!left->mRef)&&eligible_thrown_ptr(&right)&&
  gCombatFP.soloThrown&&gCombatFP.cc==(uintptr_t)cc&&combat_fp_identity(anim)&&
  gCombatFP.right==(uintptr_t)right.mRef&&(upper==3||upper==2);
 if(alive&&(drawn||soloStow)&&rightWeapon){
  if(left&&left->mRef&&dual&&weapon_info(left,&lt,0)&&eligible_offhand_ptr(left)&&(is_onehand(rt)||is_twohand(rt)))
   profile=is_twohand(lt)&&is_twohand(rt)?2u:1u;
  else if(left&&left->mRef&&leftThrown&&eligible_thrown_ptr(left)&&eligible_thrown_ptr(&right))profile=3u;
  else if((!left||!left->mRef)&&eligible_thrown_ptr(&right))profile=4u;
 }
 /* Physical left throw also remains visible with the native right spell
    stance. This selects only a cosmetic left gait, never a new input mode. */
 int mixedDraw=drawn||ptr_draw_state(actor)==2;
 if(alive&&mixedDraw&&left&&left->mRef&&leftThrown&&eligible_thrown_ptr(left)&&
    (!rightWeapon||is_onehand(rt)||is_twohand(rt)))profile=5u;
 if(alive&&drawn&&left&&left->mRef&&inventory&&left_armor_info(inventory,0)&&
    (!rightWeapon||is_onehand(rt)))profile=6u;
 int bowFlight=alive&&drawn&&rightWeapon&&(rt==9||rt==10)&&combat_bow_flying215(actor);
 if(gCombatFP.bowFlight!=bowFlight)gCombatFP.forceMask=7u;
 gCombatFP.bowFlight=bowFlight;
 uintptr_t lr=left?(uintptr_t)left->mRef:0,rr=(uintptr_t)right.mRef;
 int edge=gCombatFP.cc!=(uintptr_t)cc||gCombatFP.anim!=(uintptr_t)anim||gCombatFP.root!=root||gCombatFP.insert!=insert||
  gCombatFP.ref!=(uintptr_t)actor->mRef||gCombatFP.cell!=(uintptr_t)actor->mCell||gCombatFP.store!=(uintptr_t)actor->mContainerStore||
  gCombatFP.left!=lr||gCombatFP.right!=rr||gCombatFP.candidate!=profile;
 if(edge){
  gCombatFP.cc=(uintptr_t)cc;gCombatFP.anim=(uintptr_t)anim;gCombatFP.root=root;gCombatFP.insert=insert;
  gCombatFP.ref=(uintptr_t)actor->mRef;gCombatFP.cell=(uintptr_t)actor->mCell;gCombatFP.store=(uintptr_t)actor->mContainerStore;
  gCombatFP.left=lr;gCombatFP.right=rr;gCombatFP.candidate=profile;
  unsigned loaded=profile&&combat_fp_resources(anim,profile)?profile:0u;
  gCombatFP.profile=loaded<4u?loaded:0u;gCombatFP.soloThrown=loaded==4u;gCombatFP.mixedThrown54=loaded==5u;gCombatFP.fpShield55=loaded==6u;
  /* Native methods early-return on unchanged state: each must rebuild its
     own current group once on enter, exit or skeleton/equipment replacement. */
  gCombatFP.forceMask=7u;
 }
 gCombatFP.alive=(unsigned)alive;gCombatFP.drawn=(unsigned)(drawn||(profile==5u&&mixedDraw));gCombatFP.soloStow54=(unsigned)soloStow;
 combat_fp_observe_live(cc,anim);
}
static int combat_fp_local_refresh(void *cc,void **anim){
 if(!cc||cc!=gPlayerController||!readable((char*)cc+CC_ANIM_OFF,sizeof(void*)))return 0;
 *anim=*(void**)((char*)cc+CC_ANIM_OFF);
 const PtrABI *actor=(const PtrABI*)((char*)cc+CC_PTR_OFF);
 return gCombatFP.cc==(uintptr_t)cc&&gCombatFP.anim==(uintptr_t)*anim&&
  gCombatFP.ref==(uintptr_t)actor->mRef&&gCombatFP.cell==(uintptr_t)actor->mCell&&gCombatFP.store==(uintptr_t)actor->mContainerStore;
}
static void combat_fp_refresh_jump(void *cc,const NativeString *weapon,int jump,int *idle,unsigned char force){
 void *anim=0;int local=combat_fp_local_refresh(cc,&anim);NativeString group;
 if(local){if(gCombatFP.forceMask&1u)force=1;gCombatFP.forceMask&=~1u;
  unsigned profile=combat_fp_refresh_profile(anim);
  if(profile){ns_borrow_c(&group,combat_fp_suffix(profile,0));weapon=&group;}}
 unsigned oldScope54=gCombatFPGaitScope54;gCombatFPGaitScope54=local?1u:0u;
 gCombatFPJumpOriginal(cc,weapon,jump,idle,force);
 gCombatFPGaitScope54=oldScope54;
 if(local)combat_fp_observe_live(cc,anim);
}
static void combat_fp_refresh_movement(void *cc,const NativeString *weapon,int movement,int *idle,unsigned char force){
 void *anim=0;int local=combat_fp_local_refresh(cc,&anim);NativeString group;
 if(local){if(gCombatFP.forceMask&2u)force=1;gCombatFP.forceMask&=~2u;
  unsigned profile=combat_fp_refresh_profile(anim);
  if(profile){ns_borrow_c(&group,combat_fp_suffix(profile,0));weapon=&group;}}
 unsigned oldScope54=gCombatFPGaitScope54;gCombatFPGaitScope54=local?2u:0u;
 gCombatFPMovementOriginal(cc,weapon,movement,idle,force);
 gCombatFPGaitScope54=oldScope54;
 if(local)combat_fp_observe_live(cc,anim);
}
static unsigned char combat_fp_has_animation(void *anim,const NativeString *group){
 /* Preserve CharState_IdleSneak (12). Only this scoped native idle lookup
    falls back from literal idlesneak to idle + the pair's crouch suffix. */
 if(gCombatFPIdleScopeDepth&&anim==gCombatFPIdleScopeAnim&&GetCurrentThreadId()==gGameplayThread&&ns_equal_c(group,"idlesneak"))return 0;
 return gCombatFPHasOriginal(anim,group);
}
static void combat_fp_refresh_idle(void *cc,const NativeString *weapon,int idle,unsigned char force){
 void *anim=0;int local=combat_fp_local_refresh(cc,&anim);unsigned profile=local?combat_fp_refresh_profile(anim):0u;int custom=profile!=0u;NativeString group;
 if(local){if(gCombatFP.forceMask&4u)force=1;gCombatFP.forceMask&=~4u;}
 void *oldAnim=gCombatFPIdleScopeAnim;unsigned oldDepth=gCombatFPIdleScopeDepth;
 if(custom){ns_borrow_c(&group,combat_fp_suffix(profile,idle==COMBAT_FP_IDLE_SNEAK));weapon=&group;
  if(idle==COMBAT_FP_IDLE_SNEAK){gCombatFPIdleScopeAnim=anim;gCombatFPIdleScopeDepth=oldDepth+1u;}}
 unsigned oldScope54=gCombatFPGaitScope54;gCombatFPGaitScope54=local?3u:0u;
 if(local)gCombatFP.idle=idle;
 gCombatFPIdleOriginal(cc,weapon,idle,force);
 gCombatFPGaitScope54=oldScope54;
 gCombatFPIdleScopeAnim=oldAnim;gCombatFPIdleScopeDepth=oldDepth;
 if(local)combat_fp_observe_live(cc,anim);
}
static int combat_fp_install_locomotion(void){
 gCombatFPHooksReady=0u;gCombatFPFlying215=0;memset(&gCombatFP,0,sizeof(gCombatFP));
 static const unsigned char jumpSig[]={0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0x6c,0x24,0xe9};
 static const unsigned char refreshSig[]={0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
 static const unsigned char hasSig[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18};
 const unsigned rvas[]={COMBAT_FP_REFRESH_JUMP_RVA,COMBAT_FP_REFRESH_MOVEMENT_RVA,COMBAT_FP_REFRESH_IDLE_RVA,COMBAT_FP_HAS_ANIMATION_RVA};
 const unsigned char *sigs[]={jumpSig,refreshSig,refreshSig,hasSig};
 const size_t sizes[]={sizeof(jumpSig),sizeof(refreshSig),sizeof(refreshSig),sizeof(hasSig)};
 void *tr[4];void *hooks[]={(void*)combat_fp_refresh_jump,(void*)combat_fp_refresh_movement,(void*)combat_fp_refresh_idle,(void*)combat_fp_has_animation};
 /* Check all sites before any write. Fail closed to the old ready behavior. */
 for(unsigned i=0;i<4u;i++)if(!readable(gHost+rvas[i],sizes[i])||memcmp(gHost+rvas[i],sigs[i],sizes[i]))return 0;
 for(unsigned i=0;i<4u;i++){tr[i]=make_trampoline(gHost+rvas[i],sizes[i]);if(!tr[i])return 0;}
 gCombatFPJumpOriginal=(CombatFPRefreshFn)tr[0];gCombatFPMovementOriginal=(CombatFPRefreshFn)tr[1];
 gCombatFPIdleOriginal=(CombatFPIdleFn)tr[2];gCombatFPHasOriginal=(CombatFPHasFn)tr[3];
 for(unsigned i=0;i<4u;i++)if(!patch_abs_jump(gHost+rvas[i],sizes[i],hooks[i])){
  /* Restore every completed write from its unchanged stolen-byte copy. Even
     if OS protection restoration is refused, remaining hooks only forward:
     readiness and published context stay zero throughout this transaction. */
  for(unsigned j=0;j<i;j++)patch_bytes(gHost+rvas[j],tr[j],sizes[j]);
  return 0;
 }
 static const unsigned char flightSig[]={0x48,0x89,0x5c,0x24,0x20,0x57,0x48,0x83,0xec,0x60,0x48,0x8b,0xf9};
 if(readable(gHost+0x7b7660u,sizeof(void*))&&*(void**)(gHost+0x7b7660u)==gHost+0x26bc80u&&
    readable(gHost+0x26bc80u,sizeof(flightSig))&&!memcmp(gHost+0x26bc80u,flightSig,sizeof(flightSig)))
  gCombatFPFlying215=(unsigned char(*)(void*,const PtrABI*))(gHost+0x26bc80u);
 gCombatFPHooksReady=1u;return 1;
}
#endif
