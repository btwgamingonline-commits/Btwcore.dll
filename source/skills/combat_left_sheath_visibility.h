#ifndef BTW_COMBAT_LEFT_SHEATH_VISIBILITY_H
#define BTW_COMBAT_LEFT_SHEATH_VISIBILITY_H
#include "../integration/animation_cache187.h"
/* A live CharacterController supplies only its copied upper-body enum. Never
   retain the controller or dereference a scene node from an earlier frame.
   TES3MP 0.8.1: Unequipping=2 (EXE RVA 0x463b69), Equipping=1. */
static int ptr_draws_weapon(const PtrABI *actor);
typedef struct {
 uintptr_t anim,root,insert,ref,cell,store;
 unsigned view,used,drawn,pending,age;
} CombatLeftSheathState;
#define COMBAT_LEFT_SHEATH_CAP BTW_ANIMATION_CACHE_CAP187
static CombatLeftSheathState gCombatLeftSheath[COMBAT_LEFT_SHEATH_CAP];
static unsigned gCombatLeftSheathAge;
static CombatLeftSheathState *combat_left_sheath_state(void *anim,const PtrABI *actor,int create){
 uintptr_t root=0,insert=0;unsigned view=0;
 if(!actor||!actor->mRef||!combat_left_native_context(anim,&root,&insert,&view))return 0;
 unsigned bucket=btw_animation_hash187(anim);
 CombatLeftSheathState *chosen=0,*oldest=0;
 for(unsigned i=0;i<BTW_ANIMATION_CACHE_PROBES187;i++){
  CombatLeftSheathState *s=&gCombatLeftSheath[(bucket+i)&(COMBAT_LEFT_SHEATH_CAP-1u)];
  if(!s->used){chosen=s;break;}
  if(s->anim==(uintptr_t)anim){
   if(s->root==root&&s->insert==insert&&s->view==view&&s->ref==(uintptr_t)actor->mRef&&
      s->cell==(uintptr_t)actor->mCell&&s->store==(uintptr_t)actor->mContainerStore)return s;
   if(!create)return 0;
   chosen=s;break;
  }
  if(create&&(!oldest||(int32_t)(s->age-oldest->age)<0))oldest=s;
 }
 if(!create)return 0;
 if(!chosen)chosen=oldest;
 if(!chosen)return 0;
 memset(chosen,0,sizeof(*chosen));
 chosen->used=1;chosen->anim=(uintptr_t)anim;chosen->root=root;chosen->insert=insert;
 chosen->view=view;chosen->ref=(uintptr_t)actor->mRef;chosen->cell=(uintptr_t)actor->mCell;
 chosen->store=(uintptr_t)actor->mContainerStore;return chosen;
}
static void combat_left_sheath_observe(void *anim,const PtrABI *actor,int upper){
 CombatLeftSheathState *s=combat_left_sheath_state(anim,actor,1);if(!s)return;
 unsigned drawn=ptr_draws_weapon(actor)!=0;
 /* Close the visibility gate on the draw edge, before native play/show calls.
    Reopen only after its real unequip phase has completed, not on a timer.
    A late-joining already sheathed actor has no edge and is shown at once. */
 if(drawn)s->pending=0;
 else if(upper==2||(s->drawn&&!drawn))s->pending=1;
 else if(upper==0||upper==1||upper==9)s->pending=0;
 s->drawn=drawn;s->age=++gCombatLeftSheathAge;
}
static int combat_left_sheath_hidden(void *anim,const PtrABI *actor){
 CombatLeftSheathState *s=combat_left_sheath_state(anim,actor,0);
 return s&&s->pending&&!ptr_draws_weapon(actor);
}
#endif
