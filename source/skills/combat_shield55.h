#ifndef BTW_COMBAT_SHIELD55_H
#define BTW_COMBAT_SHIELD55_H
#include "shield55_assets.h"
/* Real carried-left ARMO only. No use of a weapon's numeric subtype as a
   shield test: Armor iterator bit 4 and BluntTwoClose type 4 are unrelated. */
static int combat_shield_resources55(void *anim){
 if(!anim||!gCombatFPHasOriginal)return 0;
 static const char *const names[]={"s55idle","s55walkforward","s55runforward","s55sneakforward","s55jump","s55idlesneak","cbshieldraise55"};
 for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);i++){
  NativeString group;ns_borrow_c(&group,names[i]);if(!gCombatFPHasOriginal(anim,&group))return 0;
 }
 return 1;
}
static const char *combat_shield_alias55(const char *native,int sneak){
 if(!native)return 0;
 static const char *const base[]={"sneakforward","sneakback","sneakleft","sneakright","swimforward","swimback","swimleft","swimright","walkforward","walkback","walkleft","walkright","runforward","runback","runleft","runright","jump","idle"};
 static const char *const alias[]={"s55sneakforward","s55sneakback","s55sneakleft","s55sneakright","s55swimforward","s55swimback","s55swimleft","s55swimright","s55walkforward","s55walkback","s55walkleft","s55walkright","s55runforward","s55runback","s55runleft","s55runright","s55jump","s55idle"};
 for(unsigned i=0;i<sizeof(base)/sizeof(base[0]);i++){
  size_t n=strlen(base[i]);if(strlen(native)>=n&&!memcmp(native,base[i],n))return i==17u&&(sneak||strstr(native,"sneak"))?"s55idlesneak":alias[i];
 }
 return 0;
}
static int combat_shield_context55(void *anim,const PtrABI *actor){
 if(!gCombatFP.fpShield55||!combat_fp_gait_active(anim)||!actor||!actor->mRef||
    GetCurrentThreadId()!=gGameplayThread)return 0;
 void *inventory=actor_inventory(actor);PtrABI left={0};
 return inventory&&left_armor_info(inventory,0)&&slot_ptr(inventory,SLOT_LEFT,&left)&&
  left.mRef&&(uintptr_t)left.mRef==gCombatFP.left&&(uintptr_t)actor->mRef==gCombatFP.ref;
}
static int combat_shield_bind55(void *anim,const PtrABI *actor){
 if(!combat_shield_context55(anim,actor)||!gThrowAttachmentReady||!gThrowMatrixReady||!gThrowSetMatrix)return 0;
 void *bone=COMBAT_THROW_BONE(anim,"Shield Bone"),*hand=COMBAT_THROW_BONE(anim,"Bip01 L Hand");
 if(!bone||!hand||bone==hand)return 0;
 /* Snapshot native values before changing an allowed live left-arm parent.
    Re-resolve all nodes from this current actor/root; no retained pointer. */
 if(!combat_left_native_capture(anim,bone,hand)||!combat_left_reparent_to(anim,bone,hand))return 0;
 gThrowSetMatrix(bone,gCombatShieldCarrier55);return 1;
}
static const char *combat_shield_raise_group55(void *anim){
 if(anim&&readable((char*)anim+0xe0u,sizeof(PtrABI))){
  PtrABI actor;memcpy(&actor,(char*)anim+0xe0u,sizeof(actor));
  if(combat_shield_context55(anim,&actor)&&combat_shield_resources55(anim))return "cbshieldraise55";
 }
 return "shieldraise";
}
#endif
