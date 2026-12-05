#ifndef BTW_BEST_ATTACK_RUNTIME82_H
#define BTW_BEST_ATTACK_RUNTIME82_H
#include "best_attack_policy82.h"
int BTWSkills_BestAttackLevel82(void);
#ifndef BEST82_NATIVE
#define BEST82_NATIVE(T,R) ((T)(gHost+(R)))
#endif
/* Native authority is still local_attack(). Dedicated players are never AI. */
static int combat_npc82(const PtrABI*a){
 return readable(a,sizeof(*a))&&a->mRef&&!a->mContainerStore&&
  !live_ref_is_player(a->mRef)&&!BEST82_NATIVE(unsigned char(*)(const PtrABI*),0x3df000u)(a);
}
static const void*combat_weapon_base82(const PtrABI*w){
 short type=-1;if(!weapon_info(w,&type,0)||type<0||type>8||!readable((char*)w->mRef+0x230u,8))return 0;
 const void*b=*(const void**)((char*)w->mRef+0x230u);return readable(b,0x1cu)?b:0;
}
static const char*combat_best_name82(const void*base){
 unsigned type=btw_best_attack82((const unsigned char*)base+0x16u);
 return type==1?"slash":type==2?"thrust":"chop";
}
static int combat_best_item82(const PtrABI*item){
 const void*b=combat_weapon_base82(item);if(!b)return -1;
 return (int)btw_best_attack82((const unsigned char*)b+0x16u);
}
/* The supported EXE unconditionally calls movement selection at 4661ce.
 * Replace that exact call, never a Settings::getBool hook or a config flag.
 * Hit type is selected BEFORE animation and native LocalPlayerAttack copy. */
static void combat_player_type82(void*cc){
#ifdef BTW_CORE_PRIVATE
 int directional=brutal_direction_type44((const PtrABI*)((char*)cc+CC_PTR_OFF));
 if(directional>=0){
  ns_assign((NativeString*)((char*)cc+0x1b0u),directional==2?"thrust":"slash");return;
 }
#endif
 if(cc_is_local_player(cc)&&btw_best_unlocked82(BTWSkills_BestAttackLevel82())){
  PtrABI item;const PtrABI*a=(const PtrABI*)((char*)cc+CC_PTR_OFF);
  void*inv=actor_inventory(a);int hand=gInput.active==2?SLOT_LEFT:SLOT_RIGHT;
  if(inv&&slot_ptr(inv,hand,&item)){
   const void*b=combat_weapon_base82(&item);
   if(b){ns_assign((NativeString*)((char*)cc+0x1b0u),combat_best_name82(b));return;}
  }
 }
 BEST82_NATIVE(void(*)(void*),0x45bfa0u)(cc);
}
/* Native sret string ABI: RCX is an uninitialized 32-byte result. Null weapon
 * keeps native hand-to-hand selection. The caller is AI melee only. */
static NativeString*combat_ai_type82(NativeString*out,const void*weapon){
 if(!weapon||!readable(weapon,0x1cu))
  return BEST82_NATIVE(NativeString*(*)(NativeString*,const void*),0x388cb0u)(out,weapon);
 ns_make_sso(out,combat_best_name82(weapon));return out;
}
static int combat_best_install82(void){
 struct Site{unsigned rva;unsigned char original[5];void*replacement;}sites[]={
  {0x4661ceu,{0xe8,0xcd,0x5d,0xff,0xff},(void*)combat_player_type82},
  {0x389c7cu,{0xe8,0x2f,0xf0,0xff,0xff},(void*)combat_ai_type82}
 };
 unsigned char patch[2][5];
 for(unsigned i=0;i<2;i++){
  unsigned char*t=gHost+sites[i].rva;if(!readable(t,5)||memcmp(t,sites[i].original,5))return 0;
  unsigned char*relay=alloc_relay_near(t,sites[i].replacement);if(!relay)return 0;
  intptr_t rel=(intptr_t)relay-(intptr_t)(t+5);if(rel<(-2147483647LL-1LL)||rel>2147483647LL)return 0;
  patch[i][0]=0xe8;int32_t d=(int32_t)rel;memcpy(patch[i]+1,&d,4);
 }
 for(unsigned i=0;i<2;i++)if(!patch_bytes(gHost+sites[i].rva,patch[i],5)){
  for(unsigned j=0;j<=i;j++)patch_bytes(gHost+sites[j].rva,sites[j].original,5);return 0;
 }
 return 1;
}
#endif
