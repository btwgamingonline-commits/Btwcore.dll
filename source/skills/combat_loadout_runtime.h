#ifndef BTW_COMBAT_LOADOUT_RUNTIME_H
#define BTW_COMBAT_LOADOUT_RUNTIME_H
#include "combat_loadout_policy.h"
typedef void (*CombatInventoryEquipFn)(void*,int,const void*,const PtrABI*);
static CombatInventoryEquipFn gInventoryEquipOriginal;
#define RVA_INV_EQUIP_SLOTS_RETURN 0x2a979fu
#define RVA_LOCAL_EQUIP_ADDED_RETURN 0x3d622eu
#define RVA_LOCAL_EQUIP_EXISTING_RETURN 0x3d62aeu
static int combat_item_kind(const PtrABI *item,int leftContainerType){
 /* MWWorld::ContainerStore::Type_Light and Type_Armor. */
 if(leftContainerType==0x0040)return BTW_ITEM_LIGHT;
 if(leftContainerType==0x0004)return BTW_ITEM_SHIELD;
 short type=-1;
 if(weapon_info(item,&type,0))return btw_weapon_kind(type);
 return BTW_ITEM_OTHER;
}
static int combat_slot_kind(void *inv,int slot){
 PtrABI item;int type=0;
 if(!slot_ptr_and_type(inv,slot,&item,&type))return BTW_ITEM_EMPTY;
 return combat_item_kind(&item,slot==SLOT_LEFT?type:0);
}
/* ActionEquip cycles all returned slots if they are occupied. For a paired
   weapon choose one slot up front so the native cycle neither promotes a
   shield to the right hand nor triggers a primary weapon switch. */
static int combat_action_weapon_slot(const PtrABI *item,int mode,int thrown){
 void *inv=item->mContainerStore;
 PtrABI right,left;
 if(!inv)return SLOT_RIGHT;
 int haveRight=slot_ptr(inv,SLOT_RIGHT,&right);
 if(haveRight&&right.mRef==item->mRef)return SLOT_RIGHT;
 if(slot_ptr(inv,SLOT_LEFT,&left)&&left.mRef==item->mRef)return SLOT_LEFT;
 if(haveRight){
  int kind=combat_item_kind(&right,0);
  if((btw_loadout_melee(kind)||kind==BTW_ITEM_THROWN)&&
     btw_pair_weapon_allowed(mode,thrown,kind,combat_item_kind(item,0)))return SLOT_LEFT;
 }
 return SLOT_RIGHT;
}
static int ptr_draw_state(const PtrABI *actor);
int BTWSkills_HeavyShield216(void);
static int combat_reject_heavy_shield216(const PtrABI *shield){
 const char *ref=shield?(const char*)shield->mRef:0;
 return readable(ref,0x48u)&&btw_heavy_shield_id216(ns_data((const NativeString*)(ref+0x28u)))
    &&BTWSkills_HeavyShield216()==0;
}
#ifndef COMBAT_LOADOUT74_NATIVE
#define COMBAT_LOADOUT74_NATIVE(T,R) ((T)(gHost+(R)))
#endif
static void combat_unequip_left(void*inv,const PtrABI*actor,unsigned char updates){
 unsigned char result[0x100] __attribute__((aligned(16)));memset(result,0,sizeof(result));
 /* InventoryStore::unequipSlot returns ContainerStoreIterator through sret.
    applyUpdates=true fires ordinary equipment/magic changes and TES3MP sync. */
 COMBAT_LOADOUT74_NATIVE(void*(*)(void*,void*,int,const PtrABI*,unsigned char),0x2abba0u)(inv,result,SLOT_LEFT,actor,updates);
}
/* Move the actual stack iterator returned after unequip/restack. */
static void combat_promote_left125(void*inv,const PtrABI*actor){
 if(!inv||!gInventoryEquipOriginal||!readable(actor,sizeof(*actor))||!live_ref_is_player(actor->mRef))return;
 if(combat_slot_kind(inv,SLOT_RIGHT)!=BTW_ITEM_EMPTY)return;
 int left=combat_slot_kind(inv,SLOT_LEFT);
 if(left!=BTW_ITEM_ONEHAND&&left!=BTW_ITEM_TWOHAND&&left!=BTW_ITEM_THROWN&&left!=BTW_ITEM_LAUNCHER)return;
 unsigned char item[0x100] __attribute__((aligned(16)))={0},end[0x100] __attribute__((aligned(16)))={0};
 COMBAT_LOADOUT74_NATIVE(void*(*)(void*,void*,int,const PtrABI*,unsigned char),0x2abba0u)(inv,item,SLOT_LEFT,actor,0);
 COMBAT_LOADOUT74_NATIVE(InvEndFn,RVA_INV_END)(inv,end);
 if(COMBAT_LOADOUT74_NATIVE(IterNeFn,RVA_ITER_NE)(item,end))
  gInventoryEquipOriginal(inv,SLOT_RIGHT,item,actor);
}
static void combat_enforce_shield74(void*inv,const PtrABI*actor){
 if(!inv||!gInventoryEquipOriginal||!readable(actor,sizeof(*actor))||!live_ref_is_player(actor->mRef))return;
 int left=combat_slot_kind(inv,SLOT_LEFT);
 if(left==BTW_ITEM_EMPTY||left==BTW_ITEM_OTHER)return;
 int right=combat_slot_kind(inv,SLOT_RIGHT);
 if(left==BTW_ITEM_SHIELD){
  PtrABI shield={0};
  if(btw_shield_conflict74(right,right==BTW_ITEM_EMPTY?ptr_draw_state(actor):0)||
     (slot_ptr(inv,SLOT_LEFT,&shield)&&combat_reject_heavy_shield216(&shield)))combat_unequip_left(inv,actor,1);
  return;
 }
 int mode=spellforge_weapon_unlock();
 if(!btw_loadout_allowed(right,left)||
    (mode>=0&&!btw_pair_weapon_allowed(mode,
       (left==BTW_ITEM_THROWN||right==BTW_ITEM_THROWN)&&spellforge_thrown_unlock(),right,left)))
  combat_unequip_left(inv,actor,1);
}
static const void *combat_received_hand_iter(void *inv,int slot,const void *input,void *alternate){
 if(slot!=SLOT_RIGHT&&slot!=SLOT_LEFT)return input;
 _Alignas(16) unsigned char end[0x100]={0};
 COMBAT_LOADOUT74_NATIVE(InvEndFn,RVA_INV_END)(inv,end);
 if(!COMBAT_LOADOUT74_NATIVE(IterNeFn,RVA_ITER_NE)(input,end))return input;
 PtrABI item={0},other={0},currently={0};
 COMBAT_LOADOUT74_NATIVE(IterDerefFn,RVA_ITER_DEREF)(input,&item);
 const void *expected=combat_received_hand_item(slot,&item);
 if(!expected)return input;
 slot_ptr(inv,slot==SLOT_LEFT?SLOT_RIGHT:SLOT_LEFT,&other);
 slot_ptr(inv,slot,&currently);
 if(currently.mRef&&currently.mRef!=other.mRef&&combat_hand_item_matches(&currently,expected))return 0;
 if(item.mRef!=other.mRef&&combat_hand_item_matches(&item,expected))return input;
 COMBAT_LOADOUT74_NATIVE(void*(*)(void*,void*,int),0x28eac0u)(inv,alternate,0x0800);
 while(COMBAT_LOADOUT74_NATIVE(IterNeFn,RVA_ITER_NE)(alternate,end)){
  PtrABI candidate={0};
  COMBAT_LOADOUT74_NATIVE(IterDerefFn,RVA_ITER_DEREF)(alternate,&candidate);
  if(candidate.mRef!=other.mRef&&combat_hand_item_matches(&candidate,expected))return alternate;
  COMBAT_LOADOUT74_NATIVE(void*(*)(void*),0x28bdc0u)(alternate);
 }
 /* Charge values may lag behind the inventory packet. Preserve the
    already equipped copy of this record instead of moving it between slots. */
 if(currently.mRef&&currently.mRef!=other.mRef&&combat_hand_same_record(&currently,expected))return 0;
 return item.mRef==other.mRef?0:input;
}
static void combat_inventory_equip(void *inv,int slot,const void *iter,const PtrABI *actor,int received){
 /* Validate the resulting pair BEFORE native equip can unstack, unequip or
    fire events. Received remote actors keep the native server-owned path. */
 _Alignas(16) unsigned char alternate[0x100];
 if(received&&gInventoryEquipOriginal&&readable(iter,0x80)){
  iter=combat_received_hand_iter(inv,slot,iter,alternate);
  if(!iter)return;
 }
 if(!received&&gInventoryEquipOriginal&&(slot==SLOT_RIGHT||slot==SLOT_LEFT)&&
    readable(actor,sizeof(*actor))&&live_ref_is_player(actor->mRef)&&readable(iter,0x80)){
  unsigned char end[0x100]={0};COMBAT_LOADOUT74_NATIVE(InvEndFn,RVA_INV_END)(inv,end);
  if(COMBAT_LOADOUT74_NATIVE(IterNeFn,RVA_ITER_NE)(iter,end)){
   PtrABI item={0};COMBAT_LOADOUT74_NATIVE(IterDerefFn,RVA_ITER_DEREF)(iter,&item);
   int kind=combat_item_kind(&item,slot==SLOT_LEFT?*(const int*)iter:0);
   int right=slot==SLOT_RIGHT?kind:combat_slot_kind(inv,SLOT_RIGHT);
   int left=slot==SLOT_LEFT?kind:combat_slot_kind(inv,SLOT_LEFT);
   if(slot==SLOT_LEFT&&left==BTW_ITEM_SHIELD&&combat_reject_heavy_shield216(&item))return;
   if(left==BTW_ITEM_SHIELD&&btw_shield_conflict74(right,right==BTW_ITEM_EMPTY?ptr_draw_state(actor):0)){
    if(slot==SLOT_LEFT)return; /* shield stays in inventory */
    combat_unequip_left(inv,actor,1);
    left=BTW_ITEM_EMPTY;
   }
   if(left==BTW_ITEM_LIGHT&&!btw_loadout_allowed(right,left)){
    if(slot==SLOT_LEFT)return;
    /* Native equip publishes both changed slots together. */
    combat_unequip_left(inv,actor,0);
    left=BTW_ITEM_EMPTY;
   }
   int mode=spellforge_weapon_unlock();
   if(btw_loadout_weapon(left)&&(!btw_loadout_allowed(right,left)||
      ((slot==SLOT_LEFT||mode>=0)&&!btw_pair_weapon_allowed(mode,
        (left==BTW_ITEM_THROWN||right==BTW_ITEM_THROWN)&&spellforge_thrown_unlock(),right,left)))){
    if(slot==SLOT_LEFT)return;
    combat_unequip_left(inv,actor,1);
   }
   if(!btw_loadout_allowed(right,left)&&!btw_loadout_weapon(left))return;
  }
 }
#ifdef BTW_SUMMON_AI81
 void*previous81=necroEquipInventory81;
 if(readable(actor,sizeof(*actor))&&combat_npc82(actor))necroEquipInventory81=inv;
#endif
 if(gInventoryEquipOriginal)gInventoryEquipOriginal(inv,slot,iter,actor);
#ifdef BTW_SUMMON_AI81
 necroEquipInventory81=previous81;
#endif
}
static void combat_inventory_equip_hook(void *inv,int slot,const void *iter,const PtrABI *actor){
 uintptr_t call=(uintptr_t)__builtin_return_address(0)-(uintptr_t)gHost;
 /* LocalPlayer::setEquipment restores authoritative slots, even before the
    login spellbook/globals. Server validators still enforce the class rules. */
 combat_inventory_equip(inv,slot,iter,actor,
    call==RVA_LOCAL_EQUIP_ADDED_RETURN||call==RVA_LOCAL_EQUIP_EXISTING_RETURN);
}
static int combat_install_loadout_hook(void){
 static const unsigned char pro[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x48,0x89,0x7c,0x24,0x18};
 static const unsigned char unequip[]={0x40,0x55,0x53,0x56,0x57,0x41,0x56,0x41,0x57,0x48,0x8d,0xac,0x24,0x88,0xfe,0xff,0xff,0x48,0x81,0xec,0x78,0x02,0,0};
 static const unsigned char added[]={0xe8,0x72,0x34,0xed,0xff};
 static const unsigned char existing[]={0xe8,0xf2,0x33,0xed,0xff};
 static const unsigned char packetItems[]={0x48,0x8d,0x99,0xd8,0x0c,0,0};
 static const unsigned char iterBegin[]={0x40,0x53,0x48,0x83,0xec,0x20,0x41,0x8b,0xc0};
 static const unsigned char iterNext[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10};
 const unsigned char *a=gHost+RVA_LOCAL_EQUIP_ADDED_RETURN-sizeof(added);
 const unsigned char *e=gHost+RVA_LOCAL_EQUIP_EXISTING_RETURN-sizeof(existing);
 if(!readable(a,sizeof(added))||memcmp(a,added,sizeof(added))||
    !readable(e,sizeof(existing))||memcmp(e,existing,sizeof(existing)))return 0;
 if(!readable(gHost+0x3d5d04u,sizeof(packetItems))||memcmp(gHost+0x3d5d04u,packetItems,sizeof(packetItems))||
    !readable(gHost+0x28eac0u,sizeof(iterBegin))||memcmp(gHost+0x28eac0u,iterBegin,sizeof(iterBegin))||
    !readable(gHost+0x28bdc0u,sizeof(iterNext))||memcmp(gHost+0x28bdc0u,iterNext,sizeof(iterNext)))return 0;
 if(!readable(gHost+0x2abba0u,sizeof(unequip))||memcmp(gHost+0x2abba0u,unequip,sizeof(unequip)))return 0;
 unsigned char *target=gHost+0x2a96a0u;
 if(!readable(target,sizeof(pro))||memcmp(target,pro,sizeof(pro)))return 0;
 void *tr=make_trampoline(target,sizeof(pro));if(!tr)return 0;
 memcpy(&gInventoryEquipOriginal,&tr,sizeof(tr));
 return patch_abs_jump(target,sizeof(pro),(void*)combat_inventory_equip_hook);
}
/* Internal Core bridge, deliberately not a new DLL export. ItemWidget accepts
   the actual Ptr; health uses Class vslots from TES3MP, including the native
   full-health fallback for CellRef charge=-1. Never cast armor to Weapon. */
static int ptr_draw_state(const PtrABI*);
#ifndef COMBAT_HUD71_ENTRY
#define COMBAT_HUD71_ENTRY(R) ((void*)(gHost+(R)))
#endif
/* -1 unavailable,0 empty,1 weapon,2 other left item. DrawState is native0/1/2. */
int BTWCombat_GetOffhandState71(const void*actor,void*out,int*health,int*maximum,int*draw,void**record){
 PtrABI*item=(PtrABI*)out;if(!item||!health||!maximum||!draw||!record)return -1;
 memset(item,0,sizeof(*item));*health=*maximum=*draw=0;*record=0;
 if(!gInstalled||!gHost||!readable(actor,sizeof(PtrABI))||(gGameplayThread&&gGameplayThread!=GetCurrentThreadId()))return -1;
 void*inv=actor_inventory((const PtrABI*)actor);if(!inv)return -1;
 *draw=ptr_draw_state((const PtrABI*)actor);
 if(!slot_ptr(inv,SLOT_LEFT,item))return 0;
 if(!weapon_info(item,0,0)){memset(item,0,sizeof(*item));return 2;}
 void*cls=*(void**)((char*)item->mRef+8);void**vt=*(void***)cls;
 if(!readable(vt,15*sizeof(void*))||vt[11]!=COMBAT_HUD71_ENTRY(0x342ba0u)||vt[12]!=COMBAT_HUD71_ENTRY(0x447e10u)||vt[14]!=COMBAT_HUD71_ENTRY(0x341290u))return -1;
 *record=*(void**)((char*)item->mRef+0x230);
 if(((unsigned char(*)(void*,const PtrABI*))vt[11])(cls,item)){
  *maximum=((int(*)(void*,const PtrABI*))vt[14])(cls,item);
  *health=((int(*)(void*,const PtrABI*))vt[12])(cls,item);
  if(*maximum<0)*maximum=0;if(*health<0)*health=0;if(*health>*maximum)*health=*maximum;
 }return 1;
}
int BTWCombat_GetOffhandHUD(const void*actor,void*out,int*health,int*maximum){
 int draw;void*record;return BTWCombat_GetOffhandState71(actor,out,health,maximum,&draw,&record)==1;
}
#endif
