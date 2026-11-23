#ifndef BTW_COMBAT_THROW_NATIVE_BRIDGE_H
#define BTW_COMBAT_THROW_NATIVE_BRIDGE_H
/* RC12.18: include after hook_show_left. Exact shipped EXE ABI only.
 * This bridge reuses the native left rendered part and native throw pipeline.
 * No copied projectile, inventory decrement, mesh reparent or cached node. */
static int throw_slot_override(void *inv,uintptr_t caller);
static int throw_weapon_unchanged(void);
typedef void *(*ThrowConstSlotFn)(void*,void*,int);
typedef void *(*ThrowWeaponNodeFn)(void*);
typedef void (*ThrowShowWeaponFn)(void*,unsigned char);
static ThrowConstSlotFn gThrowConstSlotOriginal;
static ThrowWeaponNodeFn gThrowWeaponNodeOriginal;
static ThrowShowWeaponFn gThrowShowWeaponOriginal;
static int gThrowBridgeReady;
static int combat_throw_bridge_ready(void){return gThrowBridgeReady;}
static int combat_throw_left_mesh_ready(void *anim){
 if(!gThrowBridgeReady||!combat_throw_live_npc(anim)||!readable((char*)anim+0x298u,sizeof(void*)))return 0;
 void *part=*(void**)((char*)anim+0x298u);
 return readable(part,sizeof(void*))&&readable(*(void**)part,sizeof(void*));
}

/* Own the context even if the item vanished: failure must never launch/hide
 * the right weapon. Snapshot validity is a separate, fail-closed decision. */
static int combat_throw_bridge_context(void *weaponAnimation){
 void *anim=(char*)weaponAnimation-0x1c0u;
 return gThrowBridgeReady&&GetCurrentThreadId()==gGameplayThread&&
  gHandCycle.mode==2&&((gHandCycle.active==2)||
   (gHandCycle.active==3&&gThrowPairActive&&gThrowPairSide==1))&&gThrowWeaponRef&&
  anim==gControllerAnim&&combat_throw_live_npc(anim);
}
static void *combat_throw_native_node(void *weaponAnimation){
 void *remoteAnim=(char*)weaponAnimation-0x1c0u;
 if(gAsyncRemoteReleaseHand==2&&gAsyncRemoteReleaseAnim==remoteAnim&&GetCurrentThreadId()==gGameplayThread){
  if(!readable((char*)remoteAnim+0x298u,sizeof(void*)))return 0;
  void *part=*(void**)((char*)remoteAnim+0x298u);
  if(!readable(part,sizeof(void*)))return 0;
  void *node=*(void**)part;return readable(node,sizeof(void*))?node:0;
 }
 if(!combat_throw_bridge_context(weaponAnimation))return gThrowWeaponNodeOriginal(weaponAnimation);
 void *anim=(char*)weaponAnimation-0x1c0u;
 if(!throw_weapon_unchanged()||!readable((char*)anim+0x298u,sizeof(void*)))return 0;
 void *part=*(void**)((char*)anim+0x298u);
 if(!readable(part,sizeof(void*)))return 0;
 void *node=*(void**)part;
 return readable(node,sizeof(void*))?node:0;
}
static void combat_throw_native_show(void *weaponAnimation,unsigned char show){
 void *remoteAnim=(char*)weaponAnimation-0x1c0u;
 if(gAsyncRemoteReleaseHand==2&&gAsyncRemoteReleaseAnim==remoteAnim&&GetCurrentThreadId()==gGameplayThread){gShowLeftOriginal(remoteAnim,show);return;}
 if(!combat_throw_bridge_context(weaponAnimation)){gThrowShowWeaponOriginal(weaponAnimation,show);return;}
 void *anim=(char*)weaponAnimation-0x1c0u;
 if(!throw_weapon_unchanged())show=0;
 gThrowLeftVisible=show?1:0;
 /* Bypass our normal forced-visible left hook on native release. */
 gShowLeftOriginal(anim,show);
}
static void *combat_throw_native_const_slot(void *inv,void *out,int slot){
 uintptr_t caller=(uintptr_t)__builtin_return_address(0)-(uintptr_t)gHost;
 int override=0;
 if(gThrowBridgeReady&&slot==SLOT_RIGHT&&caller==0x71f66u)
  override=throw_slot_override(inv,caller);
 if(override==2){
  /* Match native const getSlot: obtain mutable iterator, zero destination,
   * invoke native mutable->const conversion (0x283cc0). End is 0x88 bytes. */
  unsigned long long end[17];
  ((InvEndFn)(gHost+RVA_INV_END))(inv,end);
  memset(out,0,0x88u);
  ((void(*)(void*,const void*))(gHost+0x283cc0u))(out,end);
  return out;
 }
 return gThrowConstSlotOriginal(inv,out,override==1?SLOT_LEFT:slot);
}
static int combat_throw_bridge_sig(unsigned rva,const unsigned char *sig,size_t n){
 return readable(gHost+rva,n)&&!memcmp(gHost+rva,sig,n);
}
static int combat_throw_bridge_init(void){
 /* Validate every dependency before the first write. Stolen 17 bytes contain
  * whole instructions, no relative branch/RIP operand; the CALL is untouched. */
 static const unsigned char constSig[]={0x40,0x53,0x48,0x81,0xec,0xb0,0,0,0,0x48,0x8b,0xda,0x48,0x8d,0x54,0x24,0x20};
 static const unsigned char nodeSig[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x83,0xec,0x30};
 static const unsigned char showSig[]={0x48,0x81,0xc1,0x40,0xfe,0xff,0xff,0x48,0x8b,0x01,0x48,0xff,0x60,0x38};
 static const unsigned char partSig[]={0x48,0x8b,0x86,0x98,0x02,0,0,0x48,0x8b,0x18};
 static const unsigned char convertSig[]={0x8b,0x02,0x4c,0x8b,0xd1,0x89,0x01,0x8b,0x42,0x04,0x89,0x41,0x04,0x48,0x8b,0x42,0x08,0x48,0x89,0x41,0x08};
 static const unsigned char endSig[]={0x33,0xc0,0xc7,0x02,0xff,0xff,0xff,0xff,0x89,0x42,0x04};
 if(gThrowBridgeReady)return 1;
 if(!gHost||!gShowLeftOriginal||
  !combat_throw_bridge_sig(0x2a9ed0u,constSig,sizeof(constSig))||
  !combat_throw_bridge_sig(0x69af0u,nodeSig,sizeof(nodeSig))||
  !combat_throw_bridge_sig(0x6b630u,showSig,sizeof(showSig))||
  !combat_throw_bridge_sig(0x6b4a1u,partSig,sizeof(partSig))||
  !combat_throw_bridge_sig(0x283cc0u,convertSig,sizeof(convertSig))||
  !combat_throw_bridge_sig(0x28eb20u,endSig,sizeof(endSig)))return 0;
 void **vt=(void**)(gHost+0x799e88u);
 if(!readable(vt,5*sizeof(void*))||vt[2]!=(void*)(gHost+0x69af0u)||vt[4]!=(void*)(gHost+0x6b630u))return 0;
 gThrowConstSlotOriginal=(ThrowConstSlotFn)make_trampoline(gHost+0x2a9ed0u,sizeof(constSig));
 if(!gThrowConstSlotOriginal)return 0;
 gThrowWeaponNodeOriginal=(ThrowWeaponNodeFn)vt[2];
 gThrowShowWeaponOriginal=(ThrowShowWeaponFn)vt[4];
 void *nodeHook=(void*)combat_throw_native_node,*showHook=(void*)combat_throw_native_show;
 if(!patch_bytes(vt+2,&nodeHook,sizeof(nodeHook)))return 0;
 if(!patch_bytes(vt+4,&showHook,sizeof(showHook))){
  patch_bytes(vt+2,&gThrowWeaponNodeOriginal,sizeof(void*));return 0;
 }
 if(!patch_abs_jump(gHost+0x2a9ed0u,sizeof(constSig),(void*)combat_throw_native_const_slot)){
  patch_bytes(vt+4,&gThrowShowWeaponOriginal,sizeof(void*));
  patch_bytes(vt+2,&gThrowWeaponNodeOriginal,sizeof(void*));return 0;
 }
 gThrowBridgeReady=1;return 1;
}
#endif
