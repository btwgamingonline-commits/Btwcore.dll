#ifndef BTW_COMBAT_RIGHT_SHEATH54_H
#define BTW_COMBAT_RIGHT_SHEATH54_H
/* TES3MP 0.8.1 exact EXE only.  The native missing-detach fallback removes
   PRT_Weapon immediately and builds the back mesh.  A dual left carrier may
   disappear immediately; the RIGHT native unequip must keep its own clock.
   No bone, controller or inventory pointer survives a live update call. */
#define COMBAT_RIGHT_SHEATH54_VT_SLOT 0x799d68u
#define COMBAT_RIGHT_SHEATH54_NATIVE 0x6b640u
#define COMBAT_RIGHT_SHEATH54_FALLBACK 0x463bd2u
#define COMBAT_RIGHT_SHEATH54_CAP 128u
typedef void (*CombatRightShow54Fn)(void*,unsigned char);
typedef struct {
 uintptr_t anim,root,insert,ref,cell,store,right;
 unsigned view,used,pending,age;
 char group[20];
} CombatRightSheath54;
static CombatRightSheath54 gCombatRightSheath54[COMBAT_RIGHT_SHEATH54_CAP];
static unsigned gCombatRightSheathAge54,gCombatRightSheathReady54;
static void *gCombatRightSheathScope54;
static CombatRightShow54Fn gCombatRightShow54Original;
#ifndef COMBAT_RIGHT_CALLER54
#define COMBAT_RIGHT_CALLER54() ((uintptr_t)__builtin_return_address(0)-(uintptr_t)gHost)
#endif
#ifndef COMBAT_RIGHT_DISABLE54
#define COMBAT_RIGHT_DISABLE54(anim,group) ((AnimDisableFn)(gHost+0x4d3f0u))(anim,group)
#endif
static int combat_right_pair54(const PtrABI *actor,PtrABI *right){
 void *inv=actor_inventory(actor);PtrABI left;short lt=-1,rt=-1;const NativeString *id=0;
 return gEnableOffhand&&inv&&slot_ptr(inv,SLOT_LEFT,&left)&&(eligible_offhand_ptr(&left)||eligible_thrown_ptr(&left))&&
  weapon_info(&left,&lt,0)&&slot_ptr(inv,SLOT_RIGHT,right)&&weapon_info(right,&rt,&id)&&
  is_twohand(rt)&&!ns_prefix(id,"dwr_");
}
static int combat_right_group54(const char *g){
 return g&&(!strcmp(g,"weapontwohand")||!strcmp(g,"blunttwohand")||!strcmp(g,"weapontwowide"));
}
static CombatRightSheath54 *combat_right_state54(void *anim,const PtrABI *actor,int create){
 uintptr_t root=0,insert=0;unsigned view=0;
 if(!actor||!actor->mRef||!combat_left_native_context(anim,&root,&insert,&view))return 0;
 CombatRightSheath54 *empty=0,*oldest=0;
 for(unsigned i=0;i<COMBAT_RIGHT_SHEATH54_CAP;i++){
  CombatRightSheath54 *s=&gCombatRightSheath54[i];
  if(s->used&&s->anim==(uintptr_t)anim){
   if(s->root==root&&s->insert==insert&&s->view==view&&s->ref==(uintptr_t)actor->mRef&&
      s->cell==(uintptr_t)actor->mCell&&s->store==(uintptr_t)actor->mContainerStore)return s;
   memset(s,0,sizeof(*s));empty=s;break;
  }
  if(!s->used&&!empty)empty=s;
  /* Never evict an outstanding native hide for an unrelated live actor. */
  if(!s->pending&&(!oldest||s->age<oldest->age))oldest=s;
 }
 if(!create)return 0;if(!empty)empty=oldest;if(!empty)return 0;
 memset(empty,0,sizeof(*empty));empty->used=1;empty->anim=(uintptr_t)anim;empty->root=root;empty->insert=insert;
 empty->view=view;empty->ref=(uintptr_t)actor->mRef;empty->cell=(uintptr_t)actor->mCell;empty->store=(uintptr_t)actor->mContainerStore;
 return empty;
}
static void combat_right_show54(void *anim,unsigned char show){
 uintptr_t caller=COMBAT_RIGHT_CALLER54();
 if(!gCombatRightShow54Original)return;
 if(gCombatRightSheathReady54&&combat_throw_live_npc(anim)&&readable((char*)anim+0xe0u,sizeof(PtrABI))){
  const PtrABI *actor=(const PtrABI*)((char*)anim+0xe0u);
  CombatRightSheath54 *s=combat_right_state54(anim,actor,0);
  /* Every ordinary show/hide, especially the real detach text key, wins.
     The single exception below is the known synchronous fallback callsite. */
  void *cc=gCombatRightSheathScope54;
  if(!show&&caller==COMBAT_RIGHT_SHEATH54_FALLBACK&&cc&&GetCurrentThreadId()==gGameplayThread&&
     *(void**)((char*)cc+CC_ANIM_OFF)==anim&&*(int*)((char*)cc+CC_UPPER_STATE_OFF)==2&&
     !ptr_draws_weapon(actor)&&BTWCombat_ActorAlive(actor)){
   const PtrABI *live=(const PtrABI*)((char*)cc+CC_PTR_OFF);PtrABI right;
   const char *group=ns_data((const NativeString*)((char*)cc+CC_CURRENT_WEAPON_OFF));float complete=1.f;
   if(live->mRef==actor->mRef&&live->mCell==actor->mCell&&live->mContainerStore==actor->mContainerStore&&
      combat_right_group54(group)&&combat_right_pair54(actor,&right)&&gAnimGetInfoOriginal){
    NativeString name;ns_borrow_c(&name,group);
    if(gAnimGetInfoOriginal(anim,&name,&complete,0)&&complete>=0.f&&complete<1.f){
     if(!s)s=combat_right_state54(anim,actor,1);
     if(s){s->pending=1;s->right=(uintptr_t)right.mRef;s->age=++gCombatRightSheathAge54;
      memcpy(s->group,group,strlen(group)+1u);return;}
    }
   }
  }
  if(s){s->pending=0;s->age=++gCombatRightSheathAge54;}
 }
 gCombatRightShow54Original(anim,show);
}
/* Drop only our right-arm owners before the native lowering play.  Remote
   ready cleanup previously happened AFTER native updateWeaponState.  These
   priority-8 states outrank native Weapon(7), so they must release the arm
   before it is sampled.  Left-specific placement/visibility stays separate. */
static void combat_right_prepare54(void *cc,void *anim,const PtrABI *actor){
 PtrABI right;if(!BTWCombat_ActorAlive(actor)||ptr_draws_weapon(actor)||!combat_right_pair54(actor,&right)||!gAnimGetInfoOriginal)return;
 static const char *const names[]={"cbdualready","cbrightready","cbrightattack","cbdualattack","cbmeleer"};
 (void)cc;
 for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);i++){
  NativeString group;ns_borrow_c(&group,names[i]);
  if(gAnimGetInfoOriginal(anim,&group,0,0))COMBAT_RIGHT_DISABLE54(anim,&group);
 }
}
static void combat_right_finish54(void *cc,void *anim,const PtrABI *actor){
 CombatRightSheath54 *s=combat_right_state54(anim,actor,0);if(!s||!s->pending)return;
 s->age=++gCombatRightSheathAge54;
 void *inv=actor_inventory(actor);PtrABI right;
 /* A new draw, right item, root/view, cell or actor owns its native mesh.
    Never apply the old deferred hide to that new owner. */
 if(ptr_draws_weapon(actor)||!inv||!slot_ptr(inv,SLOT_RIGHT,&right)||(uintptr_t)right.mRef!=s->right){s->pending=0;return;}
 NativeString group;ns_borrow_c(&group,s->group);float complete=1.f;
 if(BTWCombat_ActorAlive(actor)&&*(int*)((char*)cc+CC_UPPER_STATE_OFF)==2&&gAnimGetInfoOriginal&&
    gAnimGetInfoOriginal(anim,&group,&complete,0)&&complete>=0.f&&complete<1.f)return;
 s->pending=0;
 /* Missing detach only: finish the deferred original hide once on the real
    native completion/interruption, never with an invented millisecond timer. */
 gCombatRightShow54Original(anim,0);
}
static unsigned char combat_right_sheath_update54(void *cc,void *idle){
 void *anim=*(void**)((char*)cc+CC_ANIM_OFF);
 const PtrABI *actor=(const PtrABI*)((char*)cc+CC_PTR_OFF);
 int valid=gCombatRightSheathReady54&&GetCurrentThreadId()==gGameplayThread&&combat_throw_live_npc(anim)&&
  readable((char*)anim+0xe0u,sizeof(PtrABI));
 if(valid){const PtrABI *a=(const PtrABI*)((char*)anim+0xe0u);
  valid=a->mRef==actor->mRef&&a->mCell==actor->mCell&&a->mContainerStore==actor->mContainerStore;}
 if(valid)combat_right_prepare54(cc,anim,actor);
 void *previous=gCombatRightSheathScope54;gCombatRightSheathScope54=valid?cc:0;
 unsigned char result=gWeaponUpdateOriginal(cc,idle);
 gCombatRightSheathScope54=previous;
 if(valid&&*(void**)((char*)cc+CC_ANIM_OFF)==anim)combat_right_finish54(cc,anim,actor);
 return result;
}
static int combat_right_sheath_install54(void){
 if(gCombatRightSheathReady54)return 1;
 static const unsigned char showSig[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20};
 static const unsigned char fallbackSig[]={0x84,0xdb,0x74,0x10,0x49,0x8b,0x4e,0x38,0x48,0x8b,0x01,0x4c,0x8b,0x40,0x38,0x33,0xd2,0x41,0xff,0xd0};
 void **slot=(void**)(gHost+COMBAT_RIGHT_SHEATH54_VT_SLOT);
 if(!gHost||!gAnimGetInfoOriginal||!gWeaponUpdateOriginal||!readable(slot,sizeof(void*))||
    *slot!=(void*)(gHost+COMBAT_RIGHT_SHEATH54_NATIVE)||
    !readable(gHost+COMBAT_RIGHT_SHEATH54_NATIVE,sizeof(showSig))||memcmp(gHost+COMBAT_RIGHT_SHEATH54_NATIVE,showSig,sizeof(showSig))||
    !readable(gHost+0x463bbeu,sizeof(fallbackSig))||memcmp(gHost+0x463bbeu,fallbackSig,sizeof(fallbackSig)))return 0;
 gCombatRightShow54Original=(CombatRightShow54Fn)*slot;void *hook=(void*)combat_right_show54;
 if(!patch_bytes(slot,&hook,sizeof(hook))){gCombatRightShow54Original=0;return 0;}
 memset(gCombatRightSheath54,0,sizeof(gCombatRightSheath54));gCombatRightSheathReady54=1;return 1;
}
#endif
