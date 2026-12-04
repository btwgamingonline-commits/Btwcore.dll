#ifndef BTW_COMBAT_READY_HANDOVER_H
#define BTW_COMBAT_READY_HANDOVER_H
#ifndef COMBAT_FP_GAIT_ACTIVE
#define COMBAT_FP_GAIT_ACTIVE(anim) 0
#endif
/* The native clock can auto-disable Follow inside runAnimation. Restore only
   a just-completed owned action, before OSG samples the next bone matrices.
   This is a render transition, not another input cycle or network event. */
static unsigned combat_render_phase_mask(void *anim,unsigned kind){
 if(!gAnimGetInfoOriginal)return 0;
 static const char *const melee[]={"cbrightattack","cbleftattack","cbdualattack","cbmeleer","cbmeleel"};
 static const char *const thrown[]={"cbthrowleft","cbthrowvis","cbthrowr","cbthrowl"};
 const char *const *names=kind==COMBAT_LEFT_MELEE?melee:thrown;
 unsigned count=kind==COMBAT_LEFT_MELEE?5u:kind==COMBAT_LEFT_THROWN?4u:0u,mask=0;
 for(unsigned i=0;i<count;i++){
  NativeString group;ns_borrow_c(&group,names[i]);
  if(gAnimGetInfoOriginal(anim,&group,0,0))mask|=1u<<i;
 }
 return mask;
}
static void combat_ready_capture_before_run(void *anim,CombatLeftRenderState *s){
 s->phaseBefore=s->drawn?combat_render_phase_mask(anim,s->kind):0;
}
static int combat_ready_handover_blocked(void *anim){
 /* Consumption releases ready at equal arm priority. Never reintroduce it
    after that dispatch; independently active casts/blocks keep their arms. */
 static const char *const names[]={"potionl","potionr","eatingr","eating1",
  "cbcastleft","cbcastright","spellcast","shieldraise","shield"};
 for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);i++){
  NativeString group;ns_borrow_c(&group,names[i]);
  if(gAnimGetInfoOriginal(anim,&group,0,0))return 1;
 }
 return 0;
}
static void combat_ready_handover_after_run(void *anim,const PtrABI *actor,CombatLeftRenderState *s){
 unsigned before=s->phaseBefore;s->phaseBefore=0;
 if(COMBAT_FP_GAIT_ACTIVE(anim))return;
 if(!before||!s->drawn||!gAnimGetInfoOriginal)return;
 unsigned now=combat_render_phase_mask(anim,s->kind);
 if(!(before&~now)||!ptr_draws_weapon(actor)||!BTWCombat_ActorAlive(actor)||combat_ready_handover_blocked(anim))return;
 /* Resolve live inventory only on a completion edge. Never reuse an old
    controller/node pointer, and never revive a removed/depleted left item. */
 void *inv=actor_inventory(actor);PtrABI left,right;short rt=-1;const NativeString *id=0;
 if(!inv||!slot_ptr(inv,SLOT_LEFT,&left)||(uintptr_t)left.mRef!=s->left)return;
 if(s->kind==COMBAT_LEFT_MELEE){
  if(!eligible_offhand_ptr(&left)||!slot_ptr(inv,SLOT_RIGHT,&right)||!weapon_info(&right,&rt,&id)||
     (!is_onehand(rt)&&!is_twohand(rt))||ns_prefix(id,"dwr_"))return;
  unsigned right=now&((1u<<0)|(1u<<3)),left=now&((1u<<1)|(1u<<4));
  ready_pose(anim,(now&4u)||(right&&left)?0:right?2:left?3:1);
 }else if(s->kind==COMBAT_LEFT_THROWN&&!(now&((1u<<0)|(1u<<1)|(1u<<3)))&&eligible_thrown_ptr(&left)){
  throw_ready_pose(anim,1);
 }
}
/* Only the two own-state decisions are recomputed on each controller update.
   Native lookups/plays are repeated only when the decision changed. */
static void combat_ready_after_controller(void *cc,void *anim,int dual,int beforeMelee,int beforeThrow,int leftThrown){
 if(COMBAT_FP_GAIT_ACTIVE(anim))return;
 int st=*(int*)((char*)cc+CC_UPPER_STATE_OFF);
 int ready=dual&&st>=3&&st<=8&&!gDualStrike?(gInput.active==1?2:gInput.active==2?3:1):0;
 if(ready!=beforeMelee)ready_pose(anim,ready);
 const PtrABI *actor=(const PtrABI*)((char*)cc+CC_PTR_OFF);
 mark_ready_transition(actor,ready);
 int hit=*(int*)((char*)cc+0xec);
 /* A true edge may have consumed the last left item in releaseArrow. Resolve
    the actual current slot here; never revive the stale pre-update Ptr. */
 int candidate=leftThrown&&combat_throw_ready_enabled(anim,1,ptr_draws_weapon(actor),st,hit,gInput.active,gHandCycle.mode,gHandCycle.active);
 if(candidate!=beforeThrow){
  PtrABI left;void *iv=actor_inventory(actor);
  throw_ready_pose(anim,candidate&&iv&&slot_ptr(iv,SLOT_LEFT,&left)&&eligible_thrown_ptr(&left));
 }
}
/* Repair a missing local FP left ready after a native idle/source replacement.
   Existing ready is one lookup and no replay. Native action/equip/cast/hit
   states and explicit left/pair input prevent this recovery. No CC is cached. */
static void combat_fp_throw_idle_repair(void *anim,const PtrABI *actor,CombatLeftRenderState *s){
 if(COMBAT_FP_GAIT_ACTIVE(anim))return;
 if(!gEnableOffhand||s->kind!=COMBAT_LEFT_THROWN||!s->drawn||!combat_throw_first_person(anim)||
    !live_ref_is_player(actor->mRef)||gInput.active||gHandCycle.active>=2||!gAnimGetInfoOriginal)return;
 NativeString group;ns_borrow_c(&group,"cbthrowleftready");
 if(gAnimGetInfoOriginal(anim,&group,0,0)||s->phaseBefore||combat_ready_handover_blocked(anim))return;
 static const char *const busy[]={"throwweapon","weapononehand","shortbladeonehand","bluntonehand",
  "weapontwohand","blunttwohand","weapontwowide","bowandarrow","crossbow","handtohand",
  "hit1","hit2","hit3","hit4","hit5","swimhit1","swimhit2","swimhit3",
  "knockdown","knockdown1","knockdown2","knockdown3","knockout","swimknockdown","swimknockout"};
 for(unsigned i=0;i<sizeof(busy)/sizeof(busy[0]);i++){
  if(i<10&&gHandCycle.mode==2&&gHandCycle.active==1)continue;
  ns_borrow_c(&group,busy[i]);float complete=0.f;
  if(gAnimGetInfoOriginal(anim,&group,&complete,0)&&complete<1.f)return;
 }
 PtrABI left;void *iv=actor_inventory(actor);
 if(iv&&slot_ptr(iv,SLOT_LEFT,&left)&&(uintptr_t)left.mRef==s->left&&eligible_thrown_ptr(&left))throw_ready_pose(anim,1);
}
#endif
