#include "../integration/module_api.h"
#ifndef BTW_COMBAT_LEFT_RENDER_H
#define BTW_COMBAT_LEFT_RENDER_H
#include "combat_left_sheath_visibility.h"
/* One live render observer serves local and remote NPCs. Cache keys are
   numeric identities only; scene nodes are always resolved from this call's
   Animation. Structural rebuilds happen on gear/view/root changes or a
   missing native PartHolder, never continuously while an item is present. */
enum { COMBAT_LEFT_EMPTY,COMBAT_LEFT_MELEE,COMBAT_LEFT_THROWN,COMBAT_LEFT_ARMOR,COMBAT_LEFT_OTHER };
typedef struct {
 uintptr_t anim,root,insert,ref,cell,store,left;
 ULONGLONG stamp,meshAttempt;
 uintptr_t carrier;
 double carrierMatrix[16];
 unsigned view,used,kind,drawn,paired,shieldPresented,alive,carrierFixed,visible,shieldBound55;
 short type;
 unsigned phaseBefore;
} CombatLeftRenderState;
#define COMBAT_LEFT_RENDER_CAP BTW_ANIMATION_CACHE_CAP187
static CombatLeftRenderState gCombatLeftRender[COMBAT_LEFT_RENDER_CAP];
#ifndef COMBAT_RENDER_DISABLE
static void combat_render_disable(void *anim,const NativeString *group){((AnimDisableFn)(gHost+0x4d3f0u))(anim,group);}
#define COMBAT_RENDER_DISABLE combat_render_disable
#endif
static CombatLeftRenderState *combat_left_render_find187(void *anim,int create){
 unsigned bucket=btw_animation_hash187(anim);
 CombatLeftRenderState *oldest=0;
 for(unsigned i=0;i<BTW_ANIMATION_CACHE_PROBES187;i++){
  CombatLeftRenderState *s=&gCombatLeftRender[(bucket+i)&(COMBAT_LEFT_RENDER_CAP-1u)];
  if(!s->used)return create?s:0;
  if(s->anim==(uintptr_t)anim)return s;
  if(create&&(!oldest||s->stamp<oldest->stamp))oldest=s;
 }
 return create?oldest:0;
}
static CombatLeftRenderState *combat_left_render_slot(void *anim,const PtrABI *actor,int create){
 uintptr_t root=0,insert=0;unsigned view=0;
 if(!actor||!actor->mRef||!combat_left_native_context(anim,&root,&insert,&view))return 0;
 CombatLeftRenderState *s=combat_left_render_find187(anim,create);
 if(!s)return 0;
 if(s->used&&s->anim==(uintptr_t)anim&&s->root==root&&s->insert==insert&&s->view==view&&
    s->ref==(uintptr_t)actor->mRef&&s->cell==(uintptr_t)actor->mCell&&
    s->store==(uintptr_t)actor->mContainerStore)return s;
 /* A read-only graph mismatch keeps its occupied key, preserving probe chains.
  * BeforeRun performs the replacement while its live owner is available. */
 if(!create)return 0;
 memset(s,0,sizeof(*s));
 s->used=1;s->anim=(uintptr_t)anim;s->root=root;s->insert=insert;
 s->view=view;s->ref=(uintptr_t)actor->mRef;s->cell=(uintptr_t)actor->mCell;
 s->store=(uintptr_t)actor->mContainerStore;s->shieldPresented=~0u;return s;
}
static int combat_left_part_present(void *anim){
 void *part=*(void**)((char*)anim+0x298u);
 return readable(part,sizeof(void*))&&readable(*(void**)part,sizeof(void*));
}
/* Capture values only after the live placement transaction. Native KF matrix
   callbacks execute later than AfterRun, so the pose bridge reuses this exact
   policy at the actual setter without a second scene-graph traversal. */
static void combat_left_record_carrier_matrix(CombatLeftRenderState *s,void *bone,const double *matrix){
 if(!s||!bone||!matrix||!gThrowMatrixReady)return;
 memcpy(s->carrierMatrix,matrix,sizeof(s->carrierMatrix));s->carrier=(uintptr_t)bone;s->carrierFixed=1;
}
static void combat_left_record_carrier(CombatLeftRenderState *s,void *bone){
 if(!s||!bone||!gThrowMatrixReady||!gThrowGetMatrix)return;
 const double *m=gThrowGetMatrix(bone);if(m)combat_left_record_carrier_matrix(s,bone,m);
}
BTW_MODULE_API int BTWCombat_GetCarrierMatrixPolicy(void *anim,void **node,double *matrix){
 if(!gInstalled||!gEnableOffhand||!anim||!node||!matrix)return 0;
 uintptr_t root=0,insert=0;unsigned view=0;
 if(!combat_left_native_context(anim,&root,&insert,&view))return 0;
 PtrABI actor;memcpy(&actor,(char*)anim+0xe0,sizeof(actor));
 CombatLeftRenderState *s=combat_left_render_find187(anim,0);
 if(s&&s->alive&&s->carrierFixed&&s->root==root&&s->insert==insert&&s->view==view&&
    s->ref==(uintptr_t)actor.mRef&&s->cell==(uintptr_t)actor.mCell&&
    s->store==(uintptr_t)actor.mContainerStore){
  #ifdef BTW_COMBAT_SHIELD55_H
  if(s->kind==COMBAT_LEFT_ARMOR&&!combat_shield_context55(anim,&actor))return 0;
  #endif
  *node=(void*)s->carrier;memcpy(matrix,s->carrierMatrix,sizeof(s->carrierMatrix));return 1;
 }
 return 0;
}
#ifndef COMBAT_FP_GAIT_ACTIVE
#ifdef BTW_COMBAT_FP_LOCOMOTION_H
#define COMBAT_FP_GAIT_ACTIVE(anim) combat_fp_gait_active(anim)
#else
#define COMBAT_FP_GAIT_ACTIVE(anim) 0
#endif
#endif
#ifndef COMBAT_ASYNC_LEFT_HIDDEN
#define COMBAT_ASYNC_LEFT_HIDDEN(anim) 0
#endif
static int combat_left_authored_attack(void *anim,unsigned kind){
 /* Pair-specific locomotion carries the left item in the same hand-relative
    transform as the authored throws. Never replace it with the melee grip. */
#ifdef BTW_COMBAT_FP_LOCOMOTION_H
 if(kind==COMBAT_LEFT_THROWN&&combat_fp_gait_active(anim))return 1;
#endif
 static const char *const melee[]={"cbleftattack","cbdualattack"};
 if(!gAnimGetInfoOriginal)return 0;
 unsigned count=2u;
 for(unsigned i=0;i<count;i++){
  NativeString group;
  ns_make_sso(&group,kind==COMBAT_LEFT_THROWN?(i?"cbthrowvis":"cbthrowleft"):melee[i]);
  if(gAnimGetInfoOriginal(anim,&group,0,0))return 1;
 }
 /* Independent hands have separate neutral visual names; their authored
    carrier matrices belong to the sampled left clip, never the idle grip. */
 NativeString independent;ns_borrow_c(&independent,kind==COMBAT_LEFT_THROWN?"cbthrowl":"cbmeleel");
 if(gAnimGetInfoOriginal(anim,&independent,0,0))return 1;
 /* The FP ready KF also owns its Shield Bone transform. Replacing it with
    the third-person fallback after sampling moves the second knife out of
    its authored grip. Third-person ready behavior remains unchanged. */
 if(kind==COMBAT_LEFT_THROWN&&combat_throw_first_person(anim)){
  NativeString group;ns_borrow_c(&group,"cbthrowleftready");
  if(gAnimGetInfoOriginal(anim,&group,0,0))return 1;
 }
 return 0;
}
static void combat_remote_throw_present(void *anim,const PtrABI *actor){
 RemoteActionState *s=remote_action_slot(actor,0);if(!s)return;
 NativeString group;ns_make_sso(&group,"cbthrowvis");
 uintptr_t root=(uintptr_t)*(void**)((char*)anim+0x48u);
 unsigned view=*(unsigned*)((char*)anim+0x4c8u);
 int newGraph=s->throwAnim!=(uintptr_t)anim||s->throwRoot!=root||s->throwView!=view;
 s->throwAnim=(uintptr_t)anim;s->throwRoot=root;s->throwView=view;
 int valid=s->throwGeneration&&GetTickCount64()-s->throwStamp<=COMBAT_THROW_LEASE_MS&&
  s->throwCue.hand==2&&ptr_draws_weapon(actor)&&network_throw_matches(actor_inventory(actor),&s->throwCue);
 if(!valid){
  if(s->throwActive||newGraph)COMBAT_RENDER_DISABLE(anim,&group);
  if(s->throwHidden&&ptr_draws_weapon(actor)&&network_throw_matches(actor_inventory(actor),&s->throwCue)&&gShowLeftOriginal)gShowLeftOriginal(anim,1);
  s->throwActive=0;s->throwHidden=0;s->throwQueue.head=s->throwQueue.count=0;s->throwPendingPressed=0;
  s->throwPresented=s->throwGeneration;return;
 }
 CombatThrowEvent event;
 if(s->throwCue.throwPhase){
  if(!combat_throw_queue_pop(&s->throwQueue,&event)){
   if(!newGraph||!s->throwActive)return;
   event=s->throwCurrent;
  }
 }else{
  if(!newGraph&&s->throwPresented==s->throwGeneration)return;
  event=(CombatThrowEvent){0,s->throwCue.speedPercent,0,0};
 }
 s->throwCurrent=event;s->throwPresented=s->throwGeneration;
 if(event.phase>=COMBAT_THROW_CANCEL){
  COMBAT_RENDER_DISABLE(anim,&group);s->throwActive=0;
  if(s->throwHidden&&gShowLeftOriginal)gShowLeftOriginal(anim,1);
  s->throwHidden=0;return;
 }
 if(event.phase==COMBAT_THROW_START){
  if(s->throwHidden&&gShowLeftOriginal)gShowLeftOriginal(anim,1);s->throwHidden=0;
 }else if(event.phase==COMBAT_THROW_FOLLOW&&!s->throwHidden){
  if(gShowLeftOriginal)gShowLeftOriginal(anim,0);s->throwHidden=1;
 }
 const char *a="throw start",*b="throw follow stop";
 if(event.phase&&!combat_throw_visual_keys(event.phase,&a,&b))return;
 NativeString start,stop;ns_borrow_c(&start,a);ns_borrow_c(&stop,b);
 int priority[4]={0,7,8,0};
 unsigned char autodisable=event.phase==COMBAT_THROW_LEGACY||event.phase==COMBAT_THROW_FOLLOW;
 if(gAnimPlayOriginal){
  /* Neutral throw keys cannot invoke native releaseArrow. One received phase
     yields one native visual play, preserving speed and partial charge. */
  gAnimPlayOriginal(anim,&group,priority,combat_arm_mask(anim,1,1),autodisable,
   (float)event.speed*.01f,&start,&stop,(float)event.point*.001f,0,0);
  s->throwActive=1;
 }
}
static void combat_remote_throw_visibility(void *anim,const PtrABI *actor){
 RemoteActionState *s=remote_action_slot(actor,0);
 if(!s||!s->throwActive||!gAnimGetInfoOriginal||!gShowLeftOriginal)return;
 NativeString group;ns_make_sso(&group,"cbthrowvis");float complete=0.f;
 if(!gAnimGetInfoOriginal(anim,&group,&complete,0))return;
 unsigned hidden=s->throwHidden;
 if(s->throwCurrent.phase==COMBAT_THROW_RELEASE&&complete>=1.f)hidden=1;
 /* Authored follow attach is 1.1666666 within [0.8333333,1.2916666].
    Six source KFs share these text-key times; the asset test proves it. */
 if(s->throwCurrent.phase==COMBAT_THROW_FOLLOW&&complete>=.727273f)hidden=0;
 if(hidden!=s->throwHidden&&network_throw_matches(actor_inventory(actor),&s->throwCue)){
  gShowLeftOriginal(anim,hidden?0:1);s->throwHidden=(unsigned)hidden;
 }
}
static void combat_local_pair_visibility(void *anim){
 if(anim!=gControllerAnim||!gThrowPairActive||gThrowLeftVisible||
    gThrowPairVisualPhase!=COMBAT_THROW_FOLLOW||!gAnimGetInfoOriginal||!gShowLeftOriginal)return;
 NativeString group;ns_make_sso(&group,"cbthrowvis");float complete=0.f;
 if(gAnimGetInfoOriginal(anim,&group,&complete,0)&&complete>=.727273f&&throw_weapon_unchanged()){
  gThrowLeftVisible=1;gShowLeftOriginal(anim,1);
 }
}
BTW_MODULE_API int BTWCombat_ThrowPoseDirect(void *anim){
 if(!gInstalled||!gHost||!combat_throw_live_npc(anim)||!readable(anim,0x4ccu))return 0;
 PtrABI actor;memcpy(&actor,(char*)anim+0xe0,sizeof(actor));
 if(live_ref_is_player(actor.mRef))return 0;
 RemoteActionState *s=remote_action_slot(&actor,0);
 if(!s||!s->throwActive||GetTickCount64()-s->throwStamp>COMBAT_THROW_LEASE_MS||!gAnimGetInfoOriginal)return 0;
 NativeString group;ns_make_sso(&group,"cbthrowvis");
 return gAnimGetInfoOriginal(anim,&group,0,0)!=0;
}
#include "combat_ready_handover.h"
BTW_MODULE_API void BTWCombat_BeforeRun(void *anim){
 if(!gInstalled||!gHost||!combat_throw_live_npc(anim)||!readable(anim,0x4ccu))return;
 PtrABI actor;memcpy(&actor,(char*)anim+0xe0,sizeof(actor));if(!actor.mRef)return;
 #ifdef BTW_COMBAT_THROW_GAIT54_H
 combat_throw_gait_before54(anim);
 #endif
 CombatLeftRenderState *s=combat_left_render_slot(anim,&actor,1);if(!s)return;
 s->carrierFixed=0;s->phaseBefore=0;
 if(!BTWCombat_ActorAlive(&actor)){
  s->alive=0;
  if(s->shieldPresented!=0){shield_block_play(anim,0);s->shieldPresented=0;}
  if(s->drawn){NativeString group;ns_make_sso(&group,"cbthrowleft");COMBAT_RENDER_DISABLE(anim,&group);
   ns_make_sso(&group,"cbthrowvis");COMBAT_RENDER_DISABLE(anim,&group);}
  if(!live_ref_is_player(actor.mRef)){
   remote_shield_present(anim,&actor);
   remote_weapon_pose(anim,&actor,-1,0);
   RemoteActionState *action=remote_action_slot(&actor,0);
   if(action){action->throwActive=0;action->throwHidden=0;action->throwQueue.head=action->throwQueue.count=0;action->throwPendingPressed=0;action->throwGeneration=0;}
  }
  s->drawn=0;s->visible=0;
  if(live_ref_is_player(actor.mRef)){
   gShieldHeld=0;gPrimaryAttack=0;gSecondaryAttack=0;gMixedSpellHeld=0;gOffhandHeld=0;
   gInput.held=gInput.queued=0;combat_shield_network_update(&actor,0);
  }
  return;
 }
 s->alive=1;
 void *inv=actor_inventory(&actor);PtrABI left={0},right={0};short type=-1,rt=-1;
 unsigned kind=COMBAT_LEFT_EMPTY;int drawn=ptr_draws_weapon(&actor),paired=0;
 if(inv&&slot_ptr(inv,SLOT_LEFT,&left)){
  if(weapon_info(&left,&type,0))kind=eligible_thrown_ptr(&left)?COMBAT_LEFT_THROWN:eligible_offhand_ptr(&left)?COMBAT_LEFT_MELEE:COMBAT_LEFT_OTHER;
  else kind=left_armor_info(inv,0)?COMBAT_LEFT_ARMOR:COMBAT_LEFT_OTHER;
 }
 if(kind==COMBAT_LEFT_THROWN&&ptr_draw_state(&actor)==2)drawn=1;
 int changed=s->left!=(uintptr_t)left.mRef||s->kind!=kind||s->type!=type;
 /* Restore once when returning the compatibility carrier to native armor,
    empty/light or another unsupported item. Never overwrite ShieldRaise each
    frame, including after switching first/third-person skeletons. */
 if(changed&&kind!=COMBAT_LEFT_MELEE&&kind!=COMBAT_LEFT_THROWN&&
    (s->kind==COMBAT_LEFT_MELEE||s->kind==COMBAT_LEFT_THROWN||combat_left_native_saved(anim)))combat_left_native_restore(anim);
 #ifdef BTW_COMBAT_SHIELD55_H
 int shieldBound55=kind==COMBAT_LEFT_ARMOR&&drawn&&combat_shield_bind55(anim,&actor);
 /* The same ARMO may leave our FP profile without changing the left slot:
    holster or a right-hand weapon change must restore its native carrier. */
 if(!changed&&!shieldBound55&&s->shieldBound55&&kind!=COMBAT_LEFT_MELEE&&kind!=COMBAT_LEFT_THROWN)
  combat_left_native_restore(anim);
 s->shieldBound55=(unsigned)shieldBound55;
 #endif
 if(kind==COMBAT_LEFT_THROWN&&!drawn&&(changed||s->drawn))
  combat_throw_left_attachment_set(anim,0);
 int visible=(kind==COMBAT_LEFT_ARMOR&&drawn)||
  (gEnableOffhand&&kind==COMBAT_LEFT_MELEE&&(drawn||!s->view))||
  (gEnableOffhand&&kind==COMBAT_LEFT_THROWN&&drawn);
 /* Build and place under cover. showCarriedLeft may be called from native
    equip text keys before the hand-to-back motion has actually finished. */
 if(kind==COMBAT_LEFT_MELEE&&!drawn&&!s->view){
  combat_left_weapon_sheath_set(anim,type);
  if(combat_left_sheath_hidden(anim,&actor))visible=0;
 }
 if(kind==COMBAT_LEFT_THROWN&&COMBAT_ASYNC_LEFT_HIDDEN(anim))visible=0;
 if(kind==COMBAT_LEFT_THROWN&&anim==gControllerAnim&&gHandCycle.mode==2&&
    (gHandCycle.active==2||gHandCycle.active==3)&&!gThrowLeftVisible)visible=0;
 if(kind==COMBAT_LEFT_THROWN&&!live_ref_is_player(actor.mRef)){
  RemoteActionState *action=remote_action_slot(&actor,0);if(action&&action->throwHidden)visible=0;
 }
 int equipChanged=(kind==COMBAT_LEFT_MELEE||kind==COMBAT_LEFT_THROWN)&&
    !live_ref_is_player(actor.mRef)&&remote_equip_changed(anim,&actor);
 ULONGLONG now=GetTickCount64();
 /* A removed left weapon can reach this observer before native
    showCarriedLeft. Drop its actual PartHolder on that edge, as well as on
    holster; a stale raised carrier must never keep the old knife visible. */
 if(!visible&&s->visible&&gShowLeftOriginal&&
    (((kind==COMBAT_LEFT_MELEE||kind==COMBAT_LEFT_THROWN)&&!drawn)||
     (kind==COMBAT_LEFT_EMPTY&&(s->kind==COMBAT_LEFT_MELEE||s->kind==COMBAT_LEFT_THROWN))))gShowLeftOriginal(anim,0);
 if(visible&&gShowLeftOriginal){
  int weapon=kind==COMBAT_LEFT_MELEE||kind==COMBAT_LEFT_THROWN;
  int missing=!combat_left_part_present(anim);
  /* Native addOrReplaceIndividualPart refuses equal priority1 even for a
     stale/missing PRT_Shield holder. Reset its priority once on an equipment
     edge; a failed model insertion retries at most four times per second. */
  if(weapon&&(changed||equipChanged||(missing&&(!s->visible||!s->meshAttempt||now-s->meshAttempt>=250u)))){
   gShowLeftOriginal(anim,0);gShowLeftOriginal(anim,1);s->meshAttempt=now;
  }else if(!weapon&&((changed&&s->left)||missing))gShowLeftOriginal(anim,1);
 }
 if(gEnableOffhand&&kind==COMBAT_LEFT_MELEE){
  if(drawn){
   if(inv&&slot_ptr(inv,SLOT_RIGHT,&right)&&weapon_info(&right,&rt,0))paired=is_twohand(type)&&is_twohand(rt);
   combat_left_weapon_attachment_set_mode(anim,type,paired);
  } /* The sheath path was attempted before changing visibility. */
  remote_weapon_pose(anim,&actor,type,paired);
 }else if(gEnableOffhand&&kind==COMBAT_LEFT_THROWN&&drawn){
  combat_throw_left_attachment_set(anim,1);remote_weapon_pose(anim,&actor,11,0);
 }else remote_weapon_pose(anim,&actor,-1,0);
 s->left=(uintptr_t)left.mRef;s->kind=kind;s->type=type;s->drawn=drawn;s->paired=paired;s->visible=visible;s->stamp=now;
 if(live_ref_is_player(actor.mRef)){
  unsigned raised=kind==COMBAT_LEFT_ARMOR&&drawn&&gEnableShieldBlock&&gShieldHeld;
  if(s->shieldPresented!=raised){shield_block_play(anim,raised);s->shieldPresented=raised;}
 }else{
  remote_shield_present(anim,&actor);
  combat_remote_throw_present(anim,&actor);
 }
 combat_ready_capture_before_run(anim,s);
 combat_fp_throw_idle_repair(anim,&actor,s);
}
BTW_MODULE_API void BTWCombat_AfterRun(void *anim){
#ifdef BTW_DODGE_RUNTIME77_H
 dodge_after_run77(anim);
#endif
#ifdef BTW_REANIMATE_COMBAT73_H
 combat_reanimate_after73(anim);
#endif
#ifdef BTW_COMBAT_FORGE_RUNTIME49_H
 if(gInstalled)combat_forge_after_run(anim);
#endif
 if(!gInstalled||!gEnableOffhand||!gHost||!combat_throw_live_npc(anim)||!readable(anim,0x4ccu))return;
 PtrABI actor;memcpy(&actor,(char*)anim+0xe0,sizeof(actor));
 if(live_ref_is_player(actor.mRef))combat_local_pair_visibility(anim);
 else combat_remote_throw_visibility(anim,&actor);
 CombatLeftRenderState *s=combat_left_render_slot(anim,&actor,0);if(!s||!s->alive)return;
 combat_ready_handover_after_run(anim,&actor,s);
 s->carrierFixed=0;
 #ifdef BTW_COMBAT_SHIELD55_H
 if(s->drawn&&s->kind==COMBAT_LEFT_ARMOR){
  /* OSG samples KF matrices after this observer. The supplied shield carry
     and raise aliases share one hand-relative carrier; record that policy
     for the actual matrix setter while leaving all authored arm keys live. */
  if(s->shieldBound55&&combat_shield_bind55(anim,&actor)){
   void *bone=COMBAT_THROW_BONE(anim,"Shield Bone");
   /* The desired authored matrix is known, so a missing optional getter
      must not disable the late shield policy on a compatible OSG provider. */
   combat_left_record_carrier_matrix(s,bone,gCombatShieldCarrier55);
  }
  return;
 }
 #endif
 /* Native unequip KF can write forearm-relative carrier transforms during
    this very run. Reapply the actual sheath transaction before rendering. */
 if(!s->drawn){
  if(!s->view&&s->kind==COMBAT_LEFT_MELEE&&combat_left_weapon_sheath_set(anim,s->type)){
   void *carrier=0;combat_left_carrier_name(anim,&carrier);combat_left_record_carrier(s,carrier);
  }
  return;
 }
 if(s->kind!=COMBAT_LEFT_MELEE&&s->kind!=COMBAT_LEFT_THROWN)return;
 if(s->kind==COMBAT_LEFT_THROWN&&combat_left_authored_attack(anim,s->kind))return;
 /* The native Shield Bone track can carry an offset authored for the
    forearm. It must not overwrite a sword's hand-relative grip at the
    late OSG matrix setter, including during an active sword swing. */
 void *bone=COMBAT_THROW_BONE(anim,"Shield Bone"),*hand=COMBAT_THROW_BONE(anim,"Bip01 L Hand");
 if(!bone||!hand||!gThrowNumParents)return;
 if(gThrowNumParents(bone)!=1||gThrowParent(bone,0)!=hand){
  if(s->kind!=COMBAT_LEFT_MELEE||!combat_left_weapon_attachment_set_mode(anim,s->type,s->paired))return;
  if(gThrowNumParents(bone)!=1||gThrowParent(bone,0)!=hand)return;
 }
 /* Compare the current KF result. A cached value alone could miss a native
    write during this run. Older OSG builds can still apply the grip every time. */
 const double *live=gThrowGetMatrix?gThrowGetMatrix(bone):0;
 const double *grip=combat_left_grip_matrix(s->type);
 if(!combat_left_grip_matches(live,grip)){
  combat_left_set_grip_matrix_mode(bone,s->type,s->paired);
 }
 combat_left_record_carrier_matrix(s,bone,grip);
}
#ifdef BTW_COMBAT_FP_LOCOMOTION_H
#include "combat_fp_pose_policy.h"
#endif

#endif
