#include "../integration/module_api.h"
/* Combat 2.2.18 RC12.45; independent physical hand cycles.
   Native controller/releaseArrow still owns actual hits, resource use and
   projectiles. Cosmetic CB5 state preserves the native send/receive buffers.
   Shield: ARMO + RMB block / LMB attack; left model: real Shield Bone holder;
   hand casts: H30 bridge in Skills/NetSync. Broken kick input/KF removed.
   RC12.33 adds phased visual throws, a neutral paired overlay and a scoped
   exact-once release guard. Current module/transport description: BTW_MODULES_RU.md.
   SOURCE/BUILT candidate; T2/T3/T4 not run. */
#include "win_min.h"
#include <stdint.h>
#include "combat_input.h"
#include "combat_hand_cycle.h"
#include "boss_api83.h"
#include "../netsync/BTWNetSyncBridge.h"
#ifndef BTW_COMBAT_EMBEDDED
int _fltused=0;
#endif


typedef struct { union { char small[16]; char *heap; } data; uint64_t size,capacity; } NativeString;
typedef struct { void *mRef; void *mCell; void *mContainerStore; } PtrABI;
typedef struct { int *begin; int *end; int *cap; unsigned char stack; unsigned char pad[7]; } EquipmentSlotsOut;
typedef struct { int result; int pad; NativeString message; } CanEquipOut;
_Static_assert(sizeof(NativeString)==32,"MSVC string ABI");
_Static_assert(sizeof(PtrABI)==24,"MWWorld::Ptr ABI");

#define VERSION 0x00020100u /* Stable module ABI 2.1; build is reported separately. */
#define EXE_IMAGE_BASE 0x140000000ull

/* Exact RVAs for BTWmp-Skills-Native.exe SHA256 84ba0243...1a133. */
#define RVA_CLASSIFY_BROAD       0x3be8f0u
#define RVA_CLASSIFY_FIREMODE    0x3be9f0u
#define RVA_FOV_BRANCH           0x27503au
#define RVA_FOV_GENERIC_FACTOR   0x7a250cu
#define RVA_ANIM_PLAY            0x04fb90u
#define RVA_ANIM_GETINFO         0x04d590u
#define RVA_WEAPON_SLOTS         0x340fe0u
#define RVA_WEAPON_CANEQUIP      0x340a90u
#define RVA_ACTION_EQUIP_SLOTS_RETURN 0x2af8bdu
#define RVA_INV_GETSLOT          0x2a9eb0u
#define RVA_INV_GETSLOT_IMPL     0x2a99e0u
#define RVA_INV_END              0x28eb20u
#define RVA_ITER_NE              0x283160u
#define RVA_ITER_DEREF           0x28baa0u
#define RVA_PTR_GETBASE          0x063dd0u
#define RVA_PLAYER_GETPTR        0x29ef50u
#define RVA_PLAYER_SET_AIM       0x29fae0u
#define RVA_PLAYER_SET_ATTACK    0x29faf0u
#define RVA_GAME_NEW             0x0359f0u
#define RVA_GAME_DELETE          0x736950u
#define RVA_WEAPON_VTABLE        0x7bd968u
#define RVA_CC_SET_ATTACK         0x45c0f0u

#define SLOT_RIGHT 16
#define SLOT_LEFT  17
#define SLOT_AMMO  18
#define PLAYER_ATTACKING_OFF 0x4c8u
#define PLAYER_AIM_OFF       0x4cau
#define CC_PTR_OFF            0x08u
#define CC_ANIM_OFF           0x38u
#define CC_ATTACKING_OFF      0x1d0u
#define CC_ACTIVE_BLOCK_OFF   0x114u
#define CC_CURRENT_WEAPON_OFF 0x160u
#define CC_UPPER_STATE_OFF    0x110u
#define LIVEREF_REFID_OFF      0x28u

#define STATUS_HASH_OK          0x00000001u
#define STATUS_DWR_CLASSIFIER   0x00000002u
#define STATUS_FOV              0x00000004u
#define STATUS_OFFHAND_EQUIP    0x00000008u
#define STATUS_OFFHAND_RUNTIME  0x00000010u
#define STATUS_ANIM_OBSERVER    0x00000020u
#define STATUS_ANIM_CHAINED     0x00000040u
#define STATUS_SHIELD_BLOCK     0x00000080u
#define STATUS_SKILL_SPEED      0x00000100u
#define STATUS_THROW_PAIR       0x00000200u

static unsigned char *gHost;
static wchar_t gLogPath[MAX_PATH],gIniPath[MAX_PATH];
static volatile LONG gInstalled=0;
static volatile LONG gStatus=0;
static volatile LONG gOffhandHeld=0; /* physical RMB */
static volatile LONG gOffhandStrikeActive=0; /* latched through Hit + Follow */
static volatile LONG gPrimaryAttack=0;
static volatile LONG gShieldHeld=0;
static ULONGLONG gShieldNetAt;
static int gShieldNetHeld;
static char gShieldNetId[256];
static void *gOffhandPlayer=0;
static void *gLocalPlayer=0;
static void *gPlayerController=0;
static void *gControllerRef;
static void *gControllerAnim;
static DWORD gGameplayThread=0;
static ULONGLONG gOffhandReleasedAt=0;
static int gOffhandAnimSeen=0;
static int gLastReadyNetwork=-1; /* diagnostics only; ready derives from equipment */
static int gVerbose=0;
static int gEnableAnimationObserver=1;
static int gEnableOffhand=1;
static int gEnableAimZoom=1;
static int gAimFovPercent=55;
static int gEnableShieldBlock=1;
static int gEnableMixedSpell=1;
static int gEnableMixedTwoHand=1;
static void log_line(const char *s);

/* Optional bridge to the current unified skill tree. Combat.dll remains standalone:
   no import-library dependency on BTWCore.dll is introduced. When current BTWCore
   exports the two getters, class node 2 can scale local attack animation speed. */
typedef int (*SkillsGetClassFn)(void);
typedef int (*SkillsGetNodeFn)(int,int);
typedef int (*SkillsGetArcherThrownScaleFn)(int*);
typedef int (*SkillsGetThrownProfileFn)(int*,int*,int*,int*,int*,int*);
static SkillsGetClassFn gSkillsGetClass=0;
static SkillsGetNodeFn gSkillsGetNode=0;
static SkillsGetArcherThrownScaleFn gSkillsGetArcherThrownScale=0;
static SkillsGetThrownProfileFn gSkillsGetThrownProfile=0;
static int(*gSkillsForgeProfile49)(int*,int*);
static int gSkillBridgeResolved=0;
static void resolve_skill_bridge(void){
 if(gSkillBridgeResolved)return;gSkillBridgeResolved=1;
 HMODULE core=GetModuleHandleW(L"BTWCore.dll");
 if(!core){log_line("SKILL SPEED: BTWCore.dll not loaded; class speed bridge disabled.");return;}
 gSkillsGetClass=(SkillsGetClassFn)GetProcAddress(core,"BTWSkills_GetCurrentClassId");
 gSkillsGetNode=(SkillsGetNodeFn)GetProcAddress(core,"BTWSkills_GetNodeLevel");
 gSkillsForgeProfile49=(int(*)(int*,int*))GetProcAddress(core,"BTWSkills_GetForgeProfile");
 gSkillsGetArcherThrownScale=(SkillsGetArcherThrownScaleFn)GetProcAddress(core,"BTWSkills_GetArcherThrownScale");
 gSkillsGetThrownProfile=(SkillsGetThrownProfileFn)GetProcAddress(core,"BTWSkills_GetThrownSpellforgeProfile");
 if(gSkillsGetClass&&gSkillsGetNode){gStatus|=STATUS_SKILL_SPEED;log_line("READY SKILL SPEED: optional BTWCore skill bridge active (Warrior/Archer/Assassin node 2).");}
 else {gSkillsGetClass=0;gSkillsGetNode=0;log_line("SKILL SPEED: BTWCore skill exports unavailable; Combat continues without class speed bonus.");}
}

static void log_line(const char *s){ (void)s; /* RC92: non-auction diagnostics disabled. */ }
static void log_hex_status(const char *prefix,unsigned long v){char b[160];_snprintf(b,sizeof(b),"%s0x%08lx",prefix,v);b[sizeof(b)-1]=0;log_line(b);}
static int readable(const void *p,size_t n){MEMORY_BASIC_INFORMATION m;if(!p||!n||!VirtualQuery(p,&m,sizeof(m))||m.State!=MEM_COMMIT||(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return 0;uintptr_t a=(uintptr_t)p,end=(uintptr_t)m.BaseAddress+m.RegionSize;return a<=end&&n<=end-a;}
static const char *ns_data(const NativeString *s){if(!s||!readable(s,sizeof(*s)))return 0;if(s->size>0x10000||s->capacity>0x100000||s->capacity<s->size)return 0;const char *p=s->capacity<=15?s->data.small:s->data.heap;if(!p||!readable(p,s->size+1)||p[s->size]!=0)return 0;return p;}
static int prefix(const char *s,const char *p){if(!s||!p)return 0;while(*p){if(*s++!=*p++)return 0;}return 1;}
static int ns_prefix(const NativeString *s,const char *p){return prefix(ns_data(s),p);}

BOOL VirtualFree(LPVOID,SIZE_T,DWORD);
static int patch_bytes(void *target,const void *bytes,size_t n){DWORD old=0,tmp=0;if(!readable(target,n)||!VirtualProtect(target,n,PAGE_EXECUTE_READWRITE,&old))return 0;memcpy(target,bytes,n);VirtualProtect(target,n,old,&tmp);FlushInstructionCache(GetCurrentProcess(),target,n);return 1;}
static void *make_trampoline(unsigned char *target,size_t stolen){
 unsigned char *t=(unsigned char*)VirtualAlloc(0,stolen+14,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(!t)return 0;memcpy(t,target,stolen);unsigned char *j=t+stolen;j[0]=0xff;j[1]=0x25;j[2]=j[3]=j[4]=j[5]=0;*(uintptr_t*)(j+6)=(uintptr_t)(target+stolen);FlushInstructionCache(GetCurrentProcess(),t,stolen+14);return t;
}
static int patch_abs_jump(unsigned char *target,size_t stolen,void *hook){
 if(stolen<14)return 0;DWORD old=0,tmp=0;if(!VirtualProtect(target,stolen,PAGE_EXECUTE_READWRITE,&old))return 0;memset(target,0x90,stolen);target[0]=0xff;target[1]=0x25;target[2]=target[3]=target[4]=target[5]=0;*(uintptr_t*)(target+6)=(uintptr_t)hook;VirtualProtect(target,stolen,old,&tmp);FlushInstructionCache(GetCurrentProcess(),target,stolen);return 1;
}
static unsigned char *alloc_relay_near(unsigned char *target,void *hook){
 uintptr_t base=(uintptr_t)target&~(uintptr_t)0xffff;
 for(uintptr_t d=0x10000;d<0x70000000ull;d+=0x10000){
  for(int dir=0;dir<2;dir++){
   if(dir&&base<=d)continue;
   uintptr_t a=dir?base-d:base+d;
   unsigned char *p=(unsigned char*)VirtualAlloc((void*)a,0x1000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);
   if(!p)continue;
   intptr_t rel=(intptr_t)p-(intptr_t)(target+5);
   if(rel>=INT32_MIN&&rel<=INT32_MAX){
    const unsigned char jump[6]={0xff,0x25,0,0,0,0};
    memcpy(p,jump,sizeof(jump));memcpy(p+sizeof(jump),&hook,sizeof(hook));
    if(FlushInstructionCache(GetCurrentProcess(),p,14))return p;
    VirtualFree(p,0,0x8000u);
    return 0;
   }
   VirtualFree(p,0,0x8000u);
  }
 }
 return 0;
}
static int patch_small_to_relay(unsigned char *target,size_t stolen,void *hook){
 unsigned char buf[16];
 if(stolen<5||stolen>sizeof(buf))return 0;
 unsigned char *relay=alloc_relay_near(target,hook);if(!relay)return 0;
 int32_t rel=(int32_t)((intptr_t)relay-(intptr_t)(target+5));
 memset(buf,0x90,stolen);buf[0]=0xe9;memcpy(buf+1,&rel,sizeof(rel));
 if(patch_bytes(target,buf,stolen))return 1;
 VirtualFree(relay,0,0x8000u);
 return 0;
}

/* Engine ABI helpers. */
typedef void *(*PtrGetBaseFn)(const PtrABI*);
typedef void *(*PlayerGetPtrFn)(void*,PtrABI*);
typedef void *(*GetInventoryFn)(void*,const PtrABI*);
typedef void *(*GetSlotFn)(void*,void*,int);
typedef void *(*InvEndFn)(void*,void*);
typedef unsigned char (*IterNeFn)(const void*,const void*);
typedef void *(*IterDerefFn)(const void*,PtrABI*);
typedef void *(*GameNewFn)(size_t);
typedef void (*GameDeleteFn)(void*);

static void *gWeaponSlotsOriginalRaw;
static void *gWeaponCanEquipOriginalRaw;
static void *gBroadOriginalRaw;

typedef unsigned char (*ClassifierFn)(const NativeString*);
typedef EquipmentSlotsOut *(*WeaponSlotsFn)(void*,EquipmentSlotsOut*,const PtrABI*);
typedef CanEquipOut *(*WeaponCanEquipFn)(void*,CanEquipOut*,const PtrABI*,const PtrABI*);
typedef void (*AnimPlayFn)(void*,const NativeString*,const void*,int,unsigned char,float,const NativeString*,const NativeString*,float,size_t,unsigned char);
typedef unsigned char (*AnimGetInfoFn)(void*,const NativeString*,float*,float*);
typedef void (*NpcHitFn)(void*,const PtrABI*,float,int);
typedef void (*ThrowReleaseFn)(void*,void*,float);
static AnimPlayFn gAnimPlayOriginal;
static AnimGetInfoFn gAnimGetInfoOriginal;
static NpcHitFn gNpcHitOriginal;
static ThrowReleaseFn gThrowReleaseOriginal;
static NativeString gSavedCurrentWeapon;
static int gCurrentWeaponSwapped=0;
static int gReadyPose=0;
static void *gReadyLeftRef,*gReadyRightRef;
static int gReadyDualState=-1;
static CombatInput gInput;
static int gBothButtonsMode=1,gDualStrike=0,gDualDamageHand=0;
static int gSecondaryAttack=0;
/* Set only by the mixed weapon+spell RMB path.  It is consumed by the
   independent left Spellforge animation and never reaches native melee. */
static int gMixedSpellHeld=0;
/* RC12.23: spell/thrown hands have their own sequential native cycle. This
   never enters the paired melee-hit path and never synthesizes damage. */
static CombatHandCycle gHandCycle;
static int gAsyncOwned,gAsyncNativeHand;static unsigned gAsyncQueued,gAsyncPhysicalHeld;
static void *gAsyncRemoteReleaseAnim,*gAsyncRemoteReleaseInventory;static int gAsyncRemoteReleaseHand;
static int combat_async_active_mask(void);
static int combat_async_action_mode(void);
static int combat_async_left_hidden(void *anim);
static int player_hand_mode(void *player); /* 1 spell, 2 thrown, 0 stock */
static void *gLocalUpdateCC; /* engine call scope distinguishes cast reset from release */
static ULONGLONG gNextSpellAttempt=0;
static int (*gRelativeMouseMode)(void);
static void *(*gKeyboardFocus)(void);
static int (*gShowCursor)(int);
static void *(*gMouseFocus)(void);
static int combat_gameplay_input(void){
 /* Guarded WindowManager ABI, shared with BTWSkills. EXE getMode at 0xe01b0
    verifies begin/end at 0x258/0x260; empty returns 0, not -1. */
 if(!readable(gHost+0x98a010,8))return 0;
 void *env=*(void**)(gHost+0x98a010);if(!readable(env,32))return 0;
 void *wm=*(void**)((char*)env+0x18);
 if(!readable(wm,0x268)||*(void**)wm!=gHost+0x7a44a0)return 0;
 if(*(void**)((char*)wm+0x258)!=*(void**)((char*)wm+0x260))return 0;
 if(!gRelativeMouseMode||!gKeyboardFocus||!gShowCursor||!gMouseFocus){
  HMODULE sdl=GetModuleHandleW(L"SDL2.dll");if(!sdl)return 0;
  FARPROC p=GetProcAddress(sdl,"SDL_GetRelativeMouseMode");memcpy(&gRelativeMouseMode,&p,sizeof(p));
  p=GetProcAddress(sdl,"SDL_GetKeyboardFocus");memcpy(&gKeyboardFocus,&p,sizeof(p));
  p=GetProcAddress(sdl,"SDL_ShowCursor");memcpy(&gShowCursor,&p,sizeof(p));
  p=GetProcAddress(sdl,"SDL_GetMouseFocus");memcpy(&gMouseFocus,&p,sizeof(p));
 }
 if(!gKeyboardFocus||!gKeyboardFocus())return 0;
 if(gRelativeMouseMode&&gRelativeMouseMode())return 1;
 /* SDL wrapper intentionally uses pointer wrapping with --no-grab or when
    native relative mode fails. Its gameplay cursor remains hidden. Query only
    (-1); never change cursor state from Combat. Require the same focused window. */
 return gShowCursor&&gMouseFocus&&gShowCursor(-1)==0&&gMouseFocus()==gKeyboardFocus();
}
static PtrABI gStrikeLeftWeapon;
static int combat_attack_pressed(void){
 return gDualStrike?(!gInput.started||gInput.held==3):combat_pressed(&gInput);
}
static PtrABI gStrikeWeapon;
static ULONGLONG gStrikeAt;
static int gStrikeFault;
static int gStrikeHitConsumed;
static float gLeftSpeedRatio=1.f;
typedef void (*StringAssignFn)(NativeString*,const char*,size_t);
typedef void (*StringDestroyFn)(NativeString*);
typedef void (*AnimDisableFn)(void*,const NativeString*);
static void ns_assign(NativeString *s,const char *v){((StringAssignFn)(gHost+0x03da10u))(s,v,strlen(v));}
static void ns_destroy(NativeString *s){((StringDestroyFn)(gHost+0x03d670u))(s);}


/* RC6: RVA 0x063dd0 is Ptr::get<ESM::Weapon>(), NOT getBase().
   Its RTTI target at 0x952990 is LiveCellRef<Weapon>; a shield throws before
   the former post-cast class check. Inspect LiveCellRefBase::mClass first. */
static void *ptr_live(const PtrABI *p){
 if(!p||!readable(p,sizeof(*p))||!p->mRef||!readable(p->mRef,16))return 0;
 void *cls=*(void**)((char*)p->mRef+8);
 if(!cls||!readable(cls,8)||*(void**)cls!=(void*)(gHost+RVA_WEAPON_VTABLE))return 0;
 return ((PtrGetBaseFn)(gHost+RVA_PTR_GETBASE))(p);
}
static int weapon_info(const PtrABI *p,short *type,const NativeString **id){
 void *live=ptr_live(p);if(!live||!readable((char*)live+0x238,8))return 0;void *cls=*(void**)((char*)live+8);if(!cls||!readable(cls,8))return 0;void *vt=*(void**)cls;if(vt!=(void*)(gHost+RVA_WEAPON_VTABLE))return 0;void *base=*(void**)((char*)live+0x230);if(!base||!readable(base,0x40))return 0;if(type)*type=*(short*)((char*)base+8);if(id)*id=(const NativeString*)((char*)base+0x20);return 1;
}
#include "combat_loadout_policy.h"
static int is_onehand(short t){return btw_weapon_kind(t)==BTW_ITEM_ONEHAND;}
static int is_twohand(short t){return btw_weapon_kind(t)==BTW_ITEM_TWOHAND;}
static int spellforge_weapon_unlock(void);
static int spellforge_thrown_unlock(void);
int BTWSkills_MeleePairMode(void);
int BTWNetSync_IsPoseInstalled(void);
/* The two_ prefix is only an asset naming convention. A learned dual-wield
   node must also authorize ordinary Morrowind two-handed weapon IDs. */
static int eligible_offhand_ptr(const PtrABI *p){
 short t=0;const NativeString *id=0;if(!weapon_info(p,&t,&id))return 0;
 if(ns_prefix(id,"dwr_"))return 0;
 /* Classification is intentionally independent of the observer's class. The
    local player gate is applied by player_has_offhand; remote equipment is
    accepted only when NetSync supplies a server-authorized slot. */
 return is_onehand(t)||is_twohand(t);
}
static int eligible_thrown_ptr(const PtrABI *p){short t=-1;const NativeString *id=0;return weapon_info(p,&t,&id)&&t==11&&!ns_prefix(id,"dwr_");}
/* Spellforge owns the permission to place a second melee weapon in CarriedLeft.
   The mapping keeps Combat standalone: if the bridge is unavailable we do not
   silently change existing saves or invent a second progression system. */
static int spellforge_weapon_unlock(void){
 return BTWSkills_MeleePairMode();
}
/* A type-11 item is still classified for native right-hand throws, but a
   second thrown slot is a Spellforge entitlement. The server-derived profile
   is the only authority for Archer/Assassin dual knives/stars. */
static int spellforge_thrown_unlock(void){
 int count=0,speed=0,homing=0,ric=0,split=0,chain=0;
 return gSkillsGetThrownProfile&&gSkillsGetThrownProfile(&count,&speed,&homing,&ric,&split,&chain)&&count>=1;
}

static void *call_getslot_real(void *inv,void *out,int slot){((GetSlotFn)(gHost+RVA_INV_GETSLOT_IMPL))(inv,out,slot);return out;}
static int slot_ptr_and_type(void *inv,int slot,PtrABI *out,int *type){
 unsigned char it[0x100],end[0x100];memset(it,0,sizeof(it));memset(end,0,sizeof(end));memset(out,0,sizeof(*out));
 if(!inv)return 0;
 call_getslot_real(inv,it,slot);((InvEndFn)(gHost+RVA_INV_END))(inv,end);
 if(!((IterNeFn)(gHost+RVA_ITER_NE))(it,end))return 0;
 if(type)memcpy(type,it,sizeof(*type));
 ((IterDerefFn)(gHost+RVA_ITER_DEREF))(it,out);
 return out->mRef!=0;
}
static int slot_ptr(void *inv,int slot,PtrABI *out){
 return slot_ptr_and_type(inv,slot,out,0);
}
static void *player_inventory(void *player,PtrABI *playerPtr){
 if(!player||!readable(player,0x4cb))return 0;memset(playerPtr,0,sizeof(*playerPtr));((PlayerGetPtrFn)(gHost+RVA_PLAYER_GETPTR))(player,playerPtr);if(!playerPtr->mRef||!readable((char*)playerPtr->mRef+16,8))return 0;void *cls=*(void**)((char*)playerPtr->mRef+8);if(!cls||!readable(cls,8))return 0;void **vt=*(void***)cls;if(!vt||!readable(vt+21,8))return 0;return ((GetInventoryFn)vt[21])(cls,playerPtr);
}
static int player_has_offhand(void *player);
static int player_left_slot_type(void *player,int *typeOut){
 PtrABI pp;void *inv=player_inventory(player,&pp);unsigned char it[0x100],end[0x100];
 if(typeOut)*typeOut=-1;if(!inv)return 0;memset(it,0,sizeof(it));memset(end,0,sizeof(end));call_getslot_real(inv,it,SLOT_LEFT);((InvEndFn)(gHost+RVA_INV_END))(inv,end);
 if(!((IterNeFn)(gHost+RVA_ITER_NE))(it,end))return 0;if(typeOut)*typeOut=*(int*)it;return 1;
}
static int player_has_shield(void *player){int t=-1;return player_left_slot_type(player,&t)&&t==0x0004;}
/* CarriedLeft shields are ARMO records.  Iterator type 0x0004 is the
   container's Armor bit, not ESM::Weapon::BluntTwoClose (also numeric 4). */
static int left_armor_info(void *inv,const NativeString **id){
 unsigned char it[0x100],end[0x100];PtrABI item={0};if(id)*id=0;if(!inv)return 0;
 memset(it,0,sizeof(it));memset(end,0,sizeof(end));call_getslot_real(inv,it,SLOT_LEFT);
 ((InvEndFn)(gHost+RVA_INV_END))(inv,end);
 if(!((IterNeFn)(gHost+RVA_ITER_NE))(it,end)||*(int*)it!=0x0004)return 0;
 ((IterDerefFn)(gHost+RVA_ITER_DEREF))(it,&item);
 if(!item.mRef||!readable((char*)item.mRef+LIVEREF_REFID_OFF,sizeof(NativeString)))return 0;
 const NativeString *key=(const NativeString*)((char*)item.mRef+LIVEREF_REFID_OFF);
 if(!key->size||key->size>255||!ns_data(key))return 0;if(id)*id=key;return 1;
}
static int live_ref_is_player(void *ref){
 if(!ref||!readable((char*)ref+LIVEREF_REFID_OFF,sizeof(NativeString)))return 0;
 const char *id=ns_data((const NativeString*)((char*)ref+LIVEREF_REFID_OFF));
 return id&&strcmp(id,"player")==0;
}
static int cc_is_local_player(void *cc){
 if(!cc||!readable((char*)cc+CC_PTR_OFF,sizeof(PtrABI)))return 0;
 PtrABI *ccptr=(PtrABI*)((char*)cc+CC_PTR_OFF);if(!ccptr->mRef)return 0;
 /* Supplied live CC only: do not call Player::getPtr through a cached Player from a previous world. */
 return live_ref_is_player(ccptr->mRef);
}
static void ns_make_sso(NativeString *s,const char *src){size_t n=src?strlen(src):0;if(n>15)n=15;memset(s,0,sizeof(*s));if(n)memcpy(s->data.small,src,n);s->data.small[n]=0;s->size=n;s->capacity=15;}
/* Borrowed const view for native lookups whose names exceed the SSO buffer.
   The callee copies what it needs; this view is never destroyed or mutated. */
static void ns_borrow_c(NativeString *s,const char *src){
 size_t n=src?strlen(src):0;
 if(n<=15){ns_make_sso(s,src);return;}
 memset(s,0,sizeof(*s));s->data.heap=(char*)src;s->size=s->capacity=n;
}
#define COMBAT_THROW_NAME ns_borrow_c
static int ns_equal_c(const NativeString *s,const char *c){const char *p=ns_data(s);return p&&c&&!strcmp(p,c);}
#include "combat_throw_attachment.h"
static NativeString gThrowSavedGroup;
static int gThrowSwapped,gThrowFault,gThrowBlocked,gThrowRestorePending;
static const char *gThrowFaultReason;
static void *gThrowWeaponRef,*gThrowInventory;
/* Pair-thrown state keeps two live inventory identities.  The native release
   function is called once for the right snapshot and once for the left; no
   item is copied between slots and each call owns its own projectile packet. */
static void *gThrowPairLeftRef,*gThrowPairRightRef,*gThrowPairInventory;
static int gThrowPairActive=0,gThrowPairSide=0,gThrowPairRelease=0,gThrowPairLaunched=0;
static unsigned gThrowPairVisualPhase;
static int gThrowLeftVisible=1;
static int combat_throw_bridge_ready(void);
static int combat_throw_left_mesh_ready(void *anim);
static int throw_slot_override(void *inv,uintptr_t caller);
static void (*gShowLeftOriginal)(void*,unsigned char);

/* Authored left-handed WL motion, adapted text keys. No experimental btw* KF.
   two_ weapons use the same one-handed offhand motion; no separate 2H clip is claimed. */
static const char *left_group_for_type(short t){
 return is_onehand(t)||is_twohand(t)?"cbleftattack":0;
}
static int player_left_weapon_type(void *player,short *typeOut){PtrABI pp,left;void *inv=player_inventory(player,&pp);const NativeString *id=0;if(typeOut)*typeOut=-1;if(!inv||!slot_ptr(inv,SLOT_LEFT,&left))return 0;return weapon_info(&left,typeOut,&id);}
/* Resolve each physical thrown slot independently. This is deliberately
   slot-based: two different WEAP type-11 records may be held and consumed
   without ever copying one stack into the other. */
static int player_has_thrown_hand(void *player,int hand){
 PtrABI pp,item;void *inv=player_inventory(player,&pp);if(!inv)return 0;
 if(hand==COMBAT_HAND_LEFT&&!spellforge_thrown_unlock())return 0;
 return slot_ptr(inv,hand==COMBAT_HAND_LEFT?SLOT_LEFT:SLOT_RIGHT,&item)&&eligible_thrown_ptr(&item);
}
static int is_left_group_name(const char *g){return g&&(!strcmp(g,"cbleftattack")||!strcmp(g,"cbdualattack")||!strcmp(g,"cbrightattack"));}
static void restore_current_weapon(void){
 if(gCurrentWeaponSwapped){
  /* Only restore our own group. An equipment change may have assigned another one. */
  NativeString *cur=(NativeString*)((char*)gPlayerController+CC_CURRENT_WEAPON_OFF);
  const char *cg=ns_data(cur),*saved=ns_data(&gSavedCurrentWeapon);
  if(cg&&is_left_group_name(cg)&&saved)ns_assign(cur,saved);
  ns_destroy(&gSavedCurrentWeapon);
 }
 gCurrentWeaponSwapped=0;gOffhandStrikeActive=0;gOffhandAnimSeen=0;gOffhandReleasedAt=0;gDualStrike=0;gDualDamageHand=0;
 gOffhandPlayer=0;memset(&gStrikeWeapon,0,sizeof(gStrikeWeapon));combat_finish(&gInput);
}
static int swap_current_weapon_to_left(void){
 if(gCurrentWeaponSwapped)return 1;
 if(!gPlayerController||!gLocalPlayer)return 0;
 short t=-1;if(!player_left_weapon_type(gLocalPlayer,&t))return 0;
 const char *left=gDualStrike?"cbdualattack":gInput.active==1?"cbrightattack":left_group_for_type(t);if(!left)return 0;
 NativeString *cur=(NativeString*)((char*)gPlayerController+CC_CURRENT_WEAPON_OFF);
 const char *cg=ns_data(cur);if(!cg)return 0;
 ns_make_sso(&gSavedCurrentWeapon,"");ns_assign(&gSavedCurrentWeapon,cg);
 ns_assign(cur,left);gCurrentWeaponSwapped=1;
 return 1;
}
/* Network is installed from Tick AFTER BTWCore/PartyRules initialization.
   Never claim processAttack's prologue before PartyRules gets its own hook. */
#include "combat_protocol.h"
static void combat_async_remote_record(const PtrABI*,const CombatTag*);
static int combat_async_remote_ranged_record(const PtrABI*,const void*);
#define ATTACK_SIZE 0x110u
#define ATTACK_ANIM 0x68u
#define ATTACK_TYPE 0x60u
#define ATTACK_HIT 0x104u
#define ATTACK_PRESSED 0x107u
#define ATTACK_ENCHANT 0x10au
#define ATTACK_SEND 0x10cu
static int gNetEnabled=1,gNetReady=0;
static void *gRemoteRenderCC;
static int gRemoteRenderHand,gRemoteRenderPaired;
static void *gRemoteHitInventory;
static DWORD gRemoteHitThread;
static int gRemoteHitHand;
static int combat_anim_first_person(void *anim);
static int ptr_draws_weapon(const PtrABI *actor);
static const char *combat_shield_raise_group55(void *anim);
static void shield_block_play(void *anim,int active);
static int npc_shield_prepare85(const PtrABI*,const PtrABI*);
static unsigned npc_shield_begin85(int);
static void npc_shield_end85(unsigned);
static void npc_shield_note85(const PtrABI*,const PtrABI*,unsigned);
static int npc_shield_defend85(const PtrABI*,const PtrABI*,float,const PtrABI*,float*);
static int npc_shield_item85(const PtrABI*,PtrABI*);
static int npc_shield_present85(void*,const PtrABI*);
static int npc_shield_equipped85(const PtrABI*,PtrABI*,void**);
static int npc_shield_magic_ready85(const PtrABI*);
static int npc_shield_magic85(const PtrABI*,const PtrABI*,const void*,float,int,float*);
static int npc_shield_level85(const PtrABI*);
int BTWSkills_NPCGuardLevel85(const void*);
static int combat_send_visual(const PtrABI*,int,int,const char*,const char*);
typedef struct { void *actorRef,*cell,*store,*anim; uintptr_t root; ULONGLONG stamp; unsigned active,presented; char shieldId[256]; } RemoteShieldState;
#define REMOTE_SHIELD_CAP 128u
static RemoteShieldState gRemoteShields[REMOTE_SHIELD_CAP];
/* CB5 is rewritten to a native group before the remote controller samples it.
   Keep a bounded actor-scoped copy so the next update still knows the hand,
   paired state and visual-only throw/ready transition. */
#define REMOTE_ACTION_CAP 128u
#define REMOTE_ACTION_EXPIRE_MS 900u
typedef struct {
 void *actorRef,*cell,*store;CombatTag tag,throwCue;ULONGLONG stamp,throwStamp,throwPressedAt;
 unsigned generation,used,throwGeneration,throwPresented,throwPendingPressed;
 CombatThrowQueue throwQueue;CombatThrowEvent throwCurrent;
 uintptr_t throwAnim,throwRoot;unsigned throwView,throwActive,throwHidden;
} RemoteActionState;
static RemoteActionState gRemoteActions[REMOTE_ACTION_CAP];
static unsigned gRemoteActionGeneration;
static RemoteActionState *remote_action_slot(const PtrABI *actor,int create){
 if(!actor||!actor->mRef)return 0;RemoteActionState *freeSlot=0,*oldest=&gRemoteActions[0];
 for(unsigned i=0;i<REMOTE_ACTION_CAP;i++){RemoteActionState *s=&gRemoteActions[i];
  if(s->used&&s->actorRef==actor->mRef&&s->cell==actor->mCell&&s->store==actor->mContainerStore)return s;
  if(!s->used&&!freeSlot)freeSlot=s;
  ULONGLONG last=s->stamp>s->throwStamp?s->stamp:s->throwStamp;
  ULONGLONG oldestLast=oldest->stamp>oldest->throwStamp?oldest->stamp:oldest->throwStamp;
  if(last<oldestLast)oldest=s;
 }
 if(!create)return 0;if(!freeSlot)freeSlot=oldest;memset(freeSlot,0,sizeof(*freeSlot));
 freeSlot->used=1;freeSlot->actorRef=actor->mRef;freeSlot->cell=actor->mCell;freeSlot->store=actor->mContainerStore;return freeSlot;
}
static void remote_action_record(const PtrABI *actor,const CombatTag *tag){
 RemoteActionState *s=remote_action_slot(actor,1);if(!s||!tag)return;
 s->tag=*tag;s->stamp=GetTickCount64();s->generation=++gRemoteActionGeneration;
}
static int remote_action_read(const PtrABI *actor,CombatTag *tag){
 RemoteActionState *s=remote_action_slot(actor,0);if(!s||!tag||!s->generation)return 0;
 if(GetTickCount64()-s->stamp>REMOTE_ACTION_EXPIRE_MS){s->generation=0;return 0;}
 *tag=s->tag;return 1;
}
static void remote_throw_record(const PtrABI *actor,const CombatTag *tag){
 RemoteActionState *s=remote_action_slot(actor,1);if(!s||!tag)return;
 if(tag->throwPhase){
  CombatThrowEvent event={tag->throwPhase,tag->speedPercent,tag->throwPoint,tag->throwSequence};
  if(strcmp(s->throwCue.weapon,tag->weapon)&&tag->throwPhase!=COMBAT_THROW_START)return;
  if(!combat_throw_queue_push(&s->throwQueue,&event,GetTickCount64()))return;
  if(tag->throwPhase==COMBAT_THROW_START){s->throwPendingPressed=tag->hand==2&&!tag->paired;s->throwPressedAt=GetTickCount64();}
  else if(tag->throwPhase>=COMBAT_THROW_CANCEL)s->throwPendingPressed=0;
 }else{
  memset(&s->throwQueue,0,sizeof(s->throwQueue));
  s->throwPendingPressed=tag->hand==2&&!tag->paired;s->throwPressedAt=GetTickCount64();
 }
 s->throwCue=*tag;s->throwStamp=GetTickCount64();s->throwGeneration=++gRemoteActionGeneration;
}
static int remote_throw_read(const PtrABI *actor,CombatTag *tag){
 RemoteActionState *s=remote_action_slot(actor,0);if(!s||!tag||!s->throwGeneration)return 0;
 if(GetTickCount64()-s->throwStamp>COMBAT_THROW_LEASE_MS)return 0;
 *tag=s->throwCue;return 1;
}
static int remote_action_visual_only(const CombatTag *tag){
 return tag&&(!strcmp(tag->kind,"throw")||!strcmp(tag->kind,"ready")||!strcmp(tag->kind,"action"));
}
typedef void (*ProcessAttackFn)(void*,const PtrABI*);
static ProcessAttackFn gProcessAttackOriginal;
#define BTW_SUMMON_AI81 1
int BTWSkills_SummonDual81(const void*);
static void*necroEquipInventory81,*necroHitInventory81;
static int necroHitHand81;
static int combat_summon_hit81(const PtrABI*,void**);
static int combat_npc82(const PtrABI*);
static void *actor_inventory(const PtrABI *p){
 if(!p||!p->mRef||!readable(p->mRef,16))return 0;
 void *cls=*(void**)((char*)p->mRef+8);if(!readable(cls,8))return 0;
 void **vt=*(void***)cls;if(!readable(vt,24*sizeof(void*)))return 0;
 if(!((unsigned char(*)(void*,const PtrABI*))vt[23])(cls,p))return 0;
 return ((GetInventoryFn)vt[21])(cls,p);
}
static int equip_id_same(const char *a,const char *b){
 if(!a||!b)return 0;
 for(;*a&&*b;a++,b++){
  unsigned x=(unsigned char)*a,y=(unsigned char)*b;
  if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;
  if(x!=y)return 0;
 }
 return *a==*b;
}
static const void *combat_received_hand_item(int slot,const PtrABI *item){
 /* Same mwmp::Item layout as DedicatedPlayer and LocalPlayer::updateEquipment.
    Called only from the two signature-checked LocalPlayer::setEquipment sites. */
 void *main=((void*(*)(void))(gHost+0x46e760u))();
 if(!readable(main,0x18))return 0;
 const char *player=((void*(*)(void*))(gHost+0x2ad480u))(main);
 if(!readable(player,0xcd8u+18u*80u))return 0;
 const char *expected=player+0xcd8u+(unsigned)slot*80u;
 short type=-1;const NativeString *id=0;
 if(!weapon_info(item,&type,&id)||(!is_onehand(type)&&!is_twohand(type)))return 0;
 return equip_id_same(ns_data((const NativeString*)expected),ns_data(id))?expected:0;
}
static int combat_hand_same_record(const PtrABI *item,const void *expected){
 const NativeString *id=0;
 return weapon_info(item,0,&id)&&equip_id_same(ns_data(id),ns_data(expected));
}
static int combat_hand_item_matches(const PtrABI *item,const void *expected){
 const char *want=expected;
 if(!combat_hand_same_record(item,expected))return 0;
 /* Use the variant already present in inventory. Never copy the other hand's
    item or synthesize one here. CellRef stores charge and float32 enchantment. */
 const char *ref=item->mRef;
 return readable(ref,0xe0u)&&*(const int*)(ref+0xd4u)==*(const int*)(want+0x24u)&&
    *(const float*)(ref+0xdcu)==*(const float*)(want+0x28u);
}
#include "combat_loadout_runtime.h"
static int player_has_offhand(void *player){
 PtrABI ptr,left,right;
 void *inv=player_inventory(player,&ptr);
 if(!inv||!slot_ptr(inv,SLOT_LEFT,&left)||!eligible_offhand_ptr(&left)||
    !slot_ptr(inv,SLOT_RIGHT,&right)||!eligible_offhand_ptr(&right))return 0;
 return btw_pair_weapon_allowed(spellforge_weapon_unlock(),0,combat_item_kind(&right,0),combat_item_kind(&left,0));
}
#include "weapon_preview134.h"
/* Same supported CreatureStats health field as BetterCombat::hook_set_health.
   A dead actor's native death clip must own its arms; never rebuild its held
   mesh or keep a cosmetic cast/block over that clip. No health is changed. */
BTW_MODULE_API int BTWCombat_ActorAlive(const void *actor){
 if(!gInstalled||!gHost)return 1;
 const PtrABI *p=(const PtrABI*)actor;if(!readable(p,sizeof(*p))||!p->mRef||!readable(p->mRef,16))return 0;
 void *cls=*(void**)((char*)p->mRef+8);if(!readable(cls,8))return 0;
 void **vt=*(void***)cls;if(!readable(vt,7*sizeof(void*))||!readable(vt[6],1))return 0;
 void *stats=((void*(*)(void*,const PtrABI*))vt[6])(cls,p);
 return readable(stats,0x74u)&&*(float*)((char*)stats+0x70u)>0.f;
}
/* Type-11 knives/stars use the native releaseArrow path. Spellforge only
   supplies a bounded speed scalar for an authenticated Archer; inventory and
   hit authority stay on the native/server path. */
static float archer_thrown_strength(const void *actor,float strength){
 if(!gSkillsGetArcherThrownScale||!actor)return strength;
 const PtrABI *p=(const PtrABI *)actor;void *inv=actor_inventory(p);if(!inv)return strength;
 PtrABI item;short type=-1;int thrown=0;
 if(slot_ptr(inv,SLOT_RIGHT,&item)&&weapon_info(&item,&type,0)&&type==11)thrown=1;
 if(!thrown&&slot_ptr(inv,SLOT_LEFT,&item)&&weapon_info(&item,&type,0)&&type==11)thrown=1;
 if(!thrown)return strength;
 int speed=100;if(!gSkillsGetArcherThrownScale(&speed))return strength;
 if(speed<100)speed=100;if(speed>300)speed=300;return strength*((float)speed/100.f);
}
static void *local_attack(const PtrABI *actor){
 void *a=((void*(*)(const PtrABI*))(gHost+0x40fa70u))(actor);
 return readable(a,ATTACK_SIZE)?a:0;
}
static int network_weapon_matches(void *inv,const CombatTag *tag){
 PtrABI p;const NativeString *id=0;short t;
 return inv&&slot_ptr(inv,tag->hand==2?SLOT_LEFT:SLOT_RIGHT,&p)&&weapon_info(&p,&t,&id)&&
        t>=0&&t<=11&&ns_equal_c(id,tag->weapon);
}
static int network_shield_matches(void *inv,const CombatTag *tag){
 const NativeString *id=0;
 return tag&&tag->hand==2&&!tag->paired&&left_armor_info(inv,&id)&&ns_equal_c(id,tag->weapon);
}
static int network_throw_matches(void *inv,const CombatTag *tag){
 PtrABI item;return network_weapon_matches(inv,tag)&&
  slot_ptr(inv,tag->hand==2?SLOT_LEFT:SLOT_RIGHT,&item)&&eligible_thrown_ptr(&item);
}
static RemoteShieldState *remote_shield_slot(const PtrABI *actor,int create){
 if(!actor||!actor->mRef)return 0;RemoteShieldState *freeSlot=0,*oldest=&gRemoteShields[0];
 for(unsigned i=0;i<REMOTE_SHIELD_CAP;i++){RemoteShieldState *s=&gRemoteShields[i];
  if(s->actorRef==actor->mRef&&s->cell==actor->mCell&&s->store==actor->mContainerStore)return s;
  if(!s->actorRef&&!freeSlot)freeSlot=s;if(s->stamp<oldest->stamp)oldest=s;
 }
 if(!create)return 0;if(!freeSlot)freeSlot=oldest;memset(freeSlot,0,sizeof(*freeSlot));
 freeSlot->actorRef=actor->mRef;freeSlot->cell=actor->mCell;freeSlot->store=actor->mContainerStore;freeSlot->presented=~0u;return freeSlot;
}
static void remote_shield_set(const PtrABI *actor,const CombatTag *tag,int active){
 if(!actor||!actor->mRef||!tag)return;RemoteShieldState *s=remote_shield_slot(actor,1);if(!s)return;
 /* A lease renewal never restarts ShieldRaise. A different item is a new pose. */
 if(strcmp(s->shieldId,tag->weapon))s->presented=~0u;
 memcpy(s->shieldId,tag->weapon,strlen(tag->weapon)+1);
 s->active=active?1u:0u;s->stamp=GetTickCount64();
}
static int remote_shield_active(const PtrABI *actor,RemoteShieldState *s){
 const NativeString *id=0;
 if(GetTickCount64()-s->stamp>5000u||!ptr_draws_weapon(actor)||
    !left_armor_info(actor_inventory(actor),&id)||!ns_equal_c(id,s->shieldId))s->active=0;
 return s->active?1:0;
}
static void remote_shield_present(void *anim,const PtrABI *actor){
 if(npc_shield_present85(anim,actor))return;
 if(!anim||!actor||!gAnimPlayOriginal)return;RemoteShieldState *s=remote_shield_slot(actor,0);if(!s)return;
 uintptr_t root=(uintptr_t)*(void**)((char*)anim+0x48u);int active=remote_shield_active(actor,s);
 if(s->presented==(unsigned)active&&s->anim==anim&&s->root==root)return;
 s->anim=anim;s->root=root;s->presented=(unsigned)active;
 shield_block_play(anim,active);
}
static void mark_attack(const PtrABI *actor,int hand,int paired,const char *kind){
 if(!gNetReady||!kind)return;
 void *a=local_attack(actor);if(!a||*((unsigned char*)a+ATTACK_TYPE)!=0)return;
 char k[8];size_t n=0;while(kind[n]&&kind[n]!=' '&&n<7){k[n]=kind[n];n++;}k[n]=0;
 if(strcmp(k,"chop")&&strcmp(k,"slash")&&strcmp(k,"thrust"))return;
 PtrABI w;const NativeString *id=0;void *inv=actor_inventory(actor);
 if(!inv||!slot_ptr(inv,hand==2?SLOT_LEFT:SLOT_RIGHT,&w)||!weapon_info(&w,0,&id))return;
 const char *wid=ns_data(id);if(!wid||!id->size||id->size>255)return;
 char tag[288];_snprintf(tag,sizeof(tag),"cb5:%c:%s:%s",paired?(hand==2?'l':'r'):(hand==2?'L':'R'),k,wid);tag[sizeof(tag)-1]=0;
 ns_assign((NativeString*)((char*)a+ATTACK_ANIM),tag);
}
static unsigned gThrowSyncSequence,gThrowSyncOpen,gThrowSyncPaired;
static char gThrowSyncWeapon[256];
static PtrABI gThrowSyncActor;
static CombatThrowEvent gThrowSyncLast;
static void mark_throw_transition(const PtrABI *actor,int hand,int paired,float speed,
 const char *start,const char *stop,float startpoint){
 if(!gNetReady||!actor||hand!=2)return;
 int phase=combat_throw_phase(start,stop,speed);if(!phase)return;
 void *inv=actor_inventory(actor);PtrABI item;const NativeString *id=0;
 if(!inv||!slot_ptr(inv,hand==2?SLOT_LEFT:SLOT_RIGHT,&item)||!eligible_thrown_ptr(&item)||!weapon_info(&item,0,&id))return;
 const char *wid=ns_data(id);if(!wid||!wid[0]||strlen(wid)>255)return;
 unsigned pct=100u;if(phase==COMBAT_THROW_HOLD)pct=0;
 else if(speed>0.f){float value=speed*100.f+.5f;pct=value>10000.f?10000u:(unsigned)value;if(!pct)pct=1u;}
 unsigned point=0;if(startpoint>0.f){float value=startpoint*1000.f+.5f;point=value>1000.f?1000u:(unsigned)value;}
 if(gThrowSyncOpen&&phase!=COMBAT_THROW_START&&gThrowSyncPaired==(unsigned)paired&&
    !strcmp(gThrowSyncWeapon,wid)&&gThrowSyncLast.phase==(unsigned)phase&&gThrowSyncLast.speed==pct&&gThrowSyncLast.point==point)return;
 unsigned seq=(++gThrowSyncSequence)&65535u;if(!seq)seq=(++gThrowSyncSequence)&65535u;
 char kind[32];_snprintf(kind,sizeof(kind),"tp%u@%u@%u@%u",phase,pct,point,seq);
 if(combat_send_visual(actor,hand,paired,kind,wid)){
  gThrowSyncOpen=1;gThrowSyncPaired=paired;gThrowSyncActor=*actor;
  memcpy(gThrowSyncWeapon,wid,strlen(wid)+1);
  gThrowSyncLast=(CombatThrowEvent){(unsigned)phase,pct,point,seq};
 }
}
static void mark_throw_finish(void *cc,int cancel){
 if(gThrowSyncOpen&&cc){
  const PtrABI *actor=(const PtrABI*)((char*)cc+CC_PTR_OFF);
  if(actor->mRef==gThrowSyncActor.mRef&&actor->mCell==gThrowSyncActor.mCell&&actor->mContainerStore==gThrowSyncActor.mContainerStore){
   unsigned seq=(++gThrowSyncSequence)&65535u;if(!seq)seq=(++gThrowSyncSequence)&65535u;
   char kind[32];_snprintf(kind,sizeof(kind),"tp%u@100@0@%u",cancel?COMBAT_THROW_CANCEL:COMBAT_THROW_END,seq);
   (void)combat_send_visual(actor,2,gThrowSyncPaired,kind,gThrowSyncWeapon);
  }
 }
 gThrowSyncOpen=0;gThrowSyncWeapon[0]=0;
}
static void mark_ready_transition(const PtrABI *actor,int ready){
 /* Ready poses already follow the synchronized equipment/draw state. Do not
    overwrite a pending native hit just to annotate this cosmetic stance. */
 (void)actor;gLastReadyNetwork=ready;
}
static int flush_attack_packet(const PtrABI *actor){
 void *a=local_attack(actor);if(!a||!*((unsigned char*)a+ATTACK_SEND))return 1;
 void *main=((void*(*)(void))(gHost+0x46e760u))();if(!readable(main,8))return 0;
 void *lp=((void*(*)(void*))(gHost+0x2ad480u))(main),*net=*(void**)main;
 if(!lp||a!=(char*)lp+0x12c8u||!readable(net,8))return 0;
 void *packet=((void*(*)(void*,unsigned char))(gHost+0x3ca0a0u))(net,0x94);
 if(!readable(packet,8)||!readable(*(void**)packet,32))return 0;
 ((void(*)(void*,void*))(gHost+0x59c6e0u))(packet,(char*)lp+8);
 ((void(*)(void*,unsigned char))(*(void***)packet)[3])(packet,1);
 *((unsigned char*)a+ATTACK_SEND)=0;return 1;
}
#include "combat_visual_packet.h"
static int forge_kind49(const char*);
static void combat_forge_receive(const PtrABI*,const CombatTag*);
static int combat_forge_start53(const PtrABI*,int,int);
static void combat_forge_cancel53(const PtrABI*,int);
static int mark_block(const PtrABI *actor,int active){
 if(!actor)return 0;const NativeString *id=0;
 if(active){if(!left_armor_info(actor_inventory(actor),&id))return 0;
  const char *key=ns_data(id);memcpy(gShieldNetId,key,id->size+1);}
 if(!gShieldNetId[0])return 0;
 return combat_send_visual(actor,2,0,active?"blockstart":"blockend",gShieldNetId);
}
static void combat_shield_network_update(const PtrABI *actor,int active){
 if(!gNetReady||!actor||!actor->mRef)return;ULONGLONG now=GetTickCount64();
 if(active==gShieldNetHeld&&(!active||now-gShieldNetAt<1000u))return;
 gShieldNetHeld=active;gShieldNetAt=now;(void)mark_block(actor,active);
}
static void clear_second_hit_packet(const PtrABI *actor){
 unsigned char *a=local_attack(actor);if(!a)return;
 a[0x104]=a[0x105]=a[0x106]=a[0x109]=a[0x10a]=a[0x10b]=a[0x10c]=0;
 *(float*)(a+0xfcu)=0;
}
static int throw_pair_unchanged(const PtrABI *actor){
 if(!actor||!actor->mRef||!gThrowPairInventory||!gThrowPairLeftRef||!gThrowPairRightRef)return 0;
 void *inv=actor_inventory(actor);if(!inv||inv!=gThrowPairInventory)return 0;
 PtrABI left,right;
 if(!slot_ptr(inv,SLOT_LEFT,&left)||!slot_ptr(inv,SLOT_RIGHT,&right))return 0;
 return left.mRef==gThrowPairLeftRef&&right.mRef==gThrowPairRightRef&&
        eligible_thrown_ptr(&left)&&eligible_thrown_ptr(&right)&&left.mRef!=right.mRef;
}
/* Native WeaponAnimation::releaseArrow (RVA 0x726f0) already owns projectile
   origin, fatigue, enchantment and stack consumption.  A paired throw calls
   that same routine twice: first with the untouched right slot, then with the
   left-slot override.  The first packet is flushed before the second call so
   one shared TES3MP attack buffer cannot overwrite the other projectile. */
static int boss_throw_release83(void*,const PtrABI*,float);
static void boss_guard_tick83(const PtrABI*);
static int boss_throw_accept83(const PtrABI*,const CombatTag*);
static void boss_throw_receive83(const PtrABI*,const void*);
static void hook_throw_release(void *weaponAnimation,void *actor,float strength){
 float scaledStrength=archer_thrown_strength(actor,strength);
 if(boss_throw_release83(weaponAnimation,(const PtrABI*)actor,scaledStrength))return;
 const PtrABI *liveActor=(const PtrABI*)actor;
 int owned=readable(liveActor,sizeof(*liveActor))&&liveActor->mRef==gControllerRef&&
  weaponAnimation==(char*)gControllerAnim+0x1c0u&&GetCurrentThreadId()==gGameplayThread;
 if(owned&&gHandCycle.mode==2&&gHandCycle.active==3&&gThrowPairLaunched)return;
 if(!gThrowReleaseOriginal||!gThrowPairActive||gThrowPairRelease||gHandCycle.mode!=2||
    !gThrowPairLeftRef||!gThrowPairRightRef||!owned){
  if(gThrowReleaseOriginal){
   gThrowReleaseOriginal(weaponAnimation,actor,scaledStrength);
  }
  return;
 }
 /* A cycle has exactly one paired launch, including repeated text keys. The
    left visual KF has no native release key; this is an additional guard. */
 gThrowPairLaunched=1;
 PtrABI fallback;const PtrABI *p=(const PtrABI*)actor;
 if(!p||!readable(p,sizeof(*p))||!p->mRef){memset(&fallback,0,sizeof(fallback));if(gLocalPlayer)((void(*)(void*,PtrABI*))(gHost+RVA_PLAYER_GETPTR))(gLocalPlayer,&fallback);p=&fallback;}
 if(!throw_pair_unchanged(p)){
  log_line("THROW BOTH: right/left snapshot changed before native release; pair cancelled.");
  gThrowPairActive=0;gThrowPairSide=0;gThrowPairRelease=0;
  gThrowPairLeftRef=gThrowPairRightRef=gThrowPairInventory=0;
  gThrowWeaponRef=gThrowInventory=0;
  gThrowReleaseOriginal(weaponAnimation,actor,scaledStrength);
  return;
 }
 gThrowPairRelease=1;
 gThrowPairSide=0;gHandCycle.active=3;gThrowWeaponRef=gThrowPairLeftRef;gThrowInventory=gThrowPairInventory;
 gThrowReleaseOriginal(weaponAnimation,actor,scaledStrength);
 if(!p->mRef||!flush_attack_packet(p))log_line("THROW BOTH: right packet flush failed; left release suppressed.");
 else {
  gThrowPairSide=1;gHandCycle.active=2;gThrowWeaponRef=gThrowPairLeftRef;gThrowInventory=gThrowPairInventory;gThrowLeftVisible=1;
  gThrowReleaseOriginal(weaponAnimation,actor,scaledStrength);
  if(!flush_attack_packet(p))log_line("THROW BOTH: left packet flush failed after native launch.");
 }
 gHandCycle.active=3;gThrowPairSide=0;gThrowPairRelease=0;
}
static void shield_packet_begin68(void);
static void shield_packet_end68(void);
static void hook_process_attack(void *attack,const PtrABI *actor){
 boss_throw_receive83(actor,attack);
 CombatTag tag;int parsed=0;
 if(readable(attack,ATTACK_SIZE)&&*((unsigned char*)attack+ATTACK_TYPE)==0)
  parsed=combat_parse_tag(ns_data((NativeString*)((char*)attack+ATTACK_ANIM)),&tag);
 void *oldInv=gRemoteHitInventory;int oldHand=gRemoteHitHand;DWORD oldThread=gRemoteHitThread;
 if(parsed==1){
  void *inv=actor_inventory(actor);int block=!strcmp(tag.kind,"blockstart")||!strcmp(tag.kind,"blockend")||!strcmp(tag.kind,"fxg")||!strcmp(tag.kind,"fxend");
  int matches=block?network_shield_matches(inv,&tag):!strcmp(tag.kind,"throw")?network_throw_matches(inv,&tag):network_weapon_matches(inv,&tag);
  if(!strcmp(tag.kind,"b83throw")){
   if(combat_visual_attack_clean(attack))boss_throw_accept83(actor,&tag);
   combat_attack_shadow_restore(actor,attack);combat_destroy_attack_copy(attack);return;
  }
  if(forge_kind49(tag.kind)){
   if((matches||(!strcmp(tag.kind,"fxm")&&!strcmp(tag.weapon,"__critical101__")))&&combat_visual_attack_clean(attack))combat_forge_receive(actor,&tag);
   combat_attack_shadow_restore(actor,attack);combat_destroy_attack_copy(attack);return;
  }
  if(block||remote_action_visual_only(&tag)){
   /* Native processAttack would clear the other hand's attack even for an
      isHit=false packet. Own cosmetic packets completely, including their
      five by-value strings; never run native damage or setAttackingOrSpell. */
   if(combat_visual_attack_clean(attack)){
    if(block&&matches)remote_shield_set(actor,&tag,!strcmp(tag.kind,"blockstart"));
    else if(!strcmp(tag.kind,"action")){if(matches||tag.asyncPhase>=7||(tag.asyncType==3&&tag.asyncPhase==5))combat_async_remote_record(actor,&tag);}
    else if(!strcmp(tag.kind,"throw")){
     RemoteActionState *previous=remote_action_slot(actor,0);
     int terminal=tag.throwPhase>=COMBAT_THROW_CANCEL&&previous&&
      !strcmp(previous->throwCue.weapon,tag.weapon)&&previous->throwCue.paired==tag.paired;
     if(matches||terminal)remote_throw_record(actor,&tag);
    }
   }
   combat_attack_shadow_restore(actor,attack);combat_destroy_attack_copy(attack);return;
  }
  combat_attack_shadow_capture(actor,attack);
  if(matches&&!tag.asyncDamage)remote_action_record(actor,&tag);
  gRemoteHitInventory=inv;gRemoteHitHand=tag.hand;gRemoteHitThread=GetCurrentThreadId();
  if(!matches){*((unsigned char*)attack+ATTACK_HIT)=0;*((unsigned char*)attack+ATTACK_ENCHANT)=0;gRemoteHitHand=0;
   /* Empty iterator instead of silently selecting another weapon. */
   log_line("COMBAT NET: weapon snapshot mismatch; hit/enchantment suppressed, no weapon substitution.");}
  ns_assign((NativeString*)((char*)attack+ATTACK_ANIM),tag.kind);
  if(gVerbose)log_line(tag.hand==2?"COMBAT NET RX: LEFT; native damage/enchantment path.":"COMBAT NET RX: RIGHT; native damage/enchantment path.");
 }else if(parsed<0){
  /* An invalid owned descriptor cannot enter the native hit/animation path. */
  log_line("COMBAT NET: malformed CB5 marker rejected.");
  combat_attack_shadow_restore(actor,attack);combat_destroy_attack_copy(attack);return;
 }else if(readable(attack,ATTACK_SIZE)){
  if(*((unsigned char*)attack+ATTACK_TYPE)==1&&!*((unsigned char*)attack+ATTACK_HIT))(void)combat_async_remote_ranged_record(actor,attack);
  combat_attack_shadow_capture(actor,attack);
  if(*((unsigned char*)attack+ATTACK_TYPE)==1&&*((unsigned char*)attack+ATTACK_PRESSED)&&
           !*((unsigned char*)attack+ATTACK_HIT)){
  RemoteActionState *cue=remote_action_slot(actor,0);
  if(cue&&cue->throwPendingPressed&&GetTickCount64()-cue->throwPressedAt<=500u&&
     network_throw_matches(actor_inventory(actor),&cue->throwCue)){
   /* A left-only throw already has an authored cosmetic clip. The stock
      pressed packet must not start an additional right-hand gesture. Native
      ranged hit/release packets still pass through unchanged below. */
   cue->throwPendingPressed=0;combat_destroy_attack_copy(attack);return;
  }
  }
 }
 /* processAttack owns/destroys its by-value strings. Never touch attack after this call. */
 shield_packet_begin68();
 gProcessAttackOriginal(attack,actor);
 shield_packet_end68();
 gRemoteHitInventory=oldInv;gRemoteHitHand=oldHand;gRemoteHitThread=oldThread;
}
static void network_tick(void){
 if(!gNetEnabled||gNetReady||!gInstalled)return;
 HMODULE core=GetModuleHandleW(L"BTWCore.dll");if(!core)return;
 int (*ready)(void)=(int(*)(void))GetProcAddress(core,"BTWCore_IsReady");if(!ready||!ready())return;
 unsigned char *t=gHost+0x4104f0u;
 static const unsigned char sig[14]={0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56};
 if(!readable(t,14)){gNetEnabled=0;return;}
 if(!memcmp(t,"\xff\x25\x00\x00\x00\x00",6)){
  void *prev=*(void**)(t+6);if(!readable(prev,1)){gNetEnabled=0;return;}
  gProcessAttackOriginal=(ProcessAttackFn)prev;
 }else if(!memcmp(t,sig,14))gProcessAttackOriginal=(ProcessAttackFn)make_trampoline(t,14);
 else {gNetEnabled=0;log_line("COMBAT NET REFUSED: processAttack hook is not compatible.");return;}
 if(!gProcessAttackOriginal||!patch_abs_jump(t,14,(void*)hook_process_attack)){gNetEnabled=0;return;}
 gNetReady=1;gStatus|=0x200u;
 log_line("COMBAT NET READY CB5: chained AFTER BTWCore/PartyRules; all peers require RC5.");
}

typedef struct { int p[4]; } AnimPriorityABI;
/* dwr_: old Riflemod fire modes now belong strictly to dwr_ weapons. */
static unsigned char hook_firemode_classifier(const NativeString *id){return (unsigned char)(ns_prefix(id,"dwr_")?1:0);}
static unsigned char hook_broad_classifier(const NativeString *id){ClassifierFn old=(ClassifierFn)gBroadOriginalRaw;if(ns_prefix(id,"dwr_"))return 1;return old?old(id):0;}

/* Equipment packets are already server-relayed. NetSync preserves their exact
   slot during DedicatedPlayer::equipItem, avoiding observer-local skill gates
   and ActionEquip choosing CarriedRight for the received left weapon. */
typedef int (*RemoteEquipSlotFn)(const void*,const void*);
static RemoteEquipSlotFn gRemoteEquipSlotFn;
typedef unsigned (*RemoteEquipRevisionFn)(const void*);
static RemoteEquipRevisionFn gRemoteEquipRevisionFn;
typedef void (*RemoteWeaponPoseFn)(void*,void*,unsigned,short);
static RemoteWeaponPoseFn gRemoteWeaponPoseFn;
static int remote_equip_slot(const PtrABI *item,const PtrABI *npc){
 if(!gRemoteEquipSlotFn){HMODULE core=GetModuleHandleW(L"BTWCore.dll");if(core)gRemoteEquipSlotFn=(RemoteEquipSlotFn)GetProcAddress(core,"BTWNetSync_GetRemoteEquipSlot");}
 const NativeString *id=0;
 return gRemoteEquipSlotFn&&weapon_info(item,0,&id)?gRemoteEquipSlotFn(id,npc):-1;
}
/* One live remote controller can keep the same carrier node while the
   equipment packet replaces its item.  NetSync increments this generation at
   the exact equipItem call; consume it once per animation and rebuild the
   native left mesh before the typed placement transaction. */
typedef struct { void *anim; unsigned revision; } RemoteEquipSeen;
#define REMOTE_EQUIP_SEEN_CAP 128u
static RemoteEquipSeen gRemoteEquipSeen[REMOTE_EQUIP_SEEN_CAP];
static int remote_equip_changed(void *anim,const PtrABI *actor){
 if(!anim||!actor)return 0;
 if(!gRemoteEquipRevisionFn){HMODULE core=GetModuleHandleW(L"BTWCore.dll");if(core)gRemoteEquipRevisionFn=(RemoteEquipRevisionFn)GetProcAddress(core,"BTWNetSync_GetRemoteEquipRevision");}
 if(!gRemoteEquipRevisionFn)return 0;
 unsigned revision=gRemoteEquipRevisionFn(actor);if(!revision)return 0;
 RemoteEquipSeen *freeSlot=0,*oldest=&gRemoteEquipSeen[0];
 for(unsigned i=0;i<REMOTE_EQUIP_SEEN_CAP;i++){
  RemoteEquipSeen *s=&gRemoteEquipSeen[i];
  if(s->anim==anim){int changed=s->revision!=revision;s->revision=revision;return changed;}
  if(!s->anim&&!freeSlot)freeSlot=s;
  if(s->revision<oldest->revision)oldest=s;
 }
 RemoteEquipSeen *s=freeSlot?freeSlot:oldest;s->anim=anim;s->revision=revision;return 1;
}
static void remote_weapon_pose(void *anim,const PtrABI *actor,short type,int paired){
 if(!anim||!actor)return;
 if(!gRemoteWeaponPoseFn){HMODULE core=GetModuleHandleW(L"BTWCore.dll");if(core)gRemoteWeaponPoseFn=(RemoteWeaponPoseFn)GetProcAddress(core,"BTWNetSync_SetRemoteWeaponPose");}
 unsigned flags=type<0?0:BTWNETSYNC_WEAPON_LEFT|(paired?BTWNETSYNC_WEAPON_PAIRED:0);
 if(gRemoteWeaponPoseFn)gRemoteWeaponPoseFn(anim,(void*)actor,flags,type);
}
/* Local mastery remains local; a received player's equipment must never depend
   on the viewing player's class. Only eligible WEAP records enter this path. */
static EquipmentSlotsOut *hook_weapon_slots(void *self,EquipmentSlotsOut *out,const PtrABI *item){
 WeaponSlotsFn old=(WeaponSlotsFn)gWeaponSlotsOriginalRaw;EquipmentSlotsOut *r=old?old(self,out,item):out;
 int thrown=eligible_thrown_ptr(item)&&combat_throw_bridge_ready();if(!r||(!eligible_offhand_ptr(item)&&!thrown))return r;
 int remote=remote_equip_slot(item,0);
 const NativeString*cloneId81=0;
 int clone81=eligible_offhand_ptr(item)&&weapon_info(item,0,&cloneId81)&&cloneId81&&ns_data(cloneId81)&&strstr(ns_data(cloneId81),"_btw_necro_left81");
 /* A server-received slot is independent of the OBSERVER's class. The local
    mastery check applies only outside the validated remote equip scope. */
 int remoteSlot=remote==SLOT_RIGHT||remote==SLOT_LEFT;
 int summon=necroEquipInventory81&&item&&item->mContainerStore==necroEquipInventory81&&gGameplayThread==GetCurrentThreadId();
 uintptr_t caller=(uintptr_t)__builtin_return_address(0)-(uintptr_t)gHost;
 /* InventoryStore::equip is already given a slot. Accept the weapon's native
    structure here after the equip hook checked the local policy. This also
    lets server equipment packets restore the left slot before skill globals. */
 int chosenByEngine=caller==RVA_INV_EQUIP_SLOTS_RETURN;
 int mode=0,throwAllowed=0;
 if(!remoteSlot&&!summon&&!clone81&&!chosenByEngine){
  if(thrown){
   throwAllowed=spellforge_thrown_unlock();
   if(!throwAllowed)return r;
   mode=spellforge_weapon_unlock();
  }else{
   mode=spellforge_weapon_unlock();
   if(!btw_pair_weapon_allowed(mode,0,BTW_ITEM_EMPTY,combat_item_kind(item,0)))return r;
  }
 }
 int actionSlot=-1;
 /* Restrict the slot choice at ActionEquip's virtual call. Native slot
    validation and received equipment still use the full slot policy. */
 if(!remoteSlot&&!summon&&!clone81&&(!gGameplayThread||gGameplayThread==GetCurrentThreadId())&&
    caller==RVA_ACTION_EQUIP_SLOTS_RETURN)
  actionSlot=combat_action_weapon_slot(item,mode,throwAllowed||(mode==1&&spellforge_thrown_unlock()));
 if(actionSlot==SLOT_RIGHT&&thrown)return r;
 int n=clone81||remoteSlot||actionSlot>=0?1:2;
 int *v=(int*)((GameNewFn)(gHost+RVA_GAME_NEW))(sizeof(int)*n);if(!v)return r;
 v[0]=clone81?SLOT_LEFT:remoteSlot?remote:actionSlot>=0?actionSlot:SLOT_RIGHT;
 if(n==2)v[1]=SLOT_LEFT;
 if(r->begin)((GameDeleteFn)(gHost+RVA_GAME_DELETE))(r->begin);
 r->begin=v;r->end=v+n;r->cap=v+n;if(!thrown)r->stack=0;return r;
}
static CanEquipOut *hook_weapon_canequip(void *self,CanEquipOut *out,const PtrABI *item,const PtrABI *npc){
 WeaponCanEquipFn old=(WeaponCanEquipFn)gWeaponCanEquipOriginalRaw;CanEquipOut *r=old?old(self,out,item,npc):out;
 /* Result 2 means native two-handed restriction. No shield/armour/light record
    or unrelated actor's equip action is authorized by the remote context. */
 int remote=remote_equip_slot(item,npc);
 if(r&&((eligible_thrown_ptr(item)&&(remote>=0||combat_npc82(npc)||spellforge_thrown_unlock()))||
        (eligible_offhand_ptr(item)&&(remote>=0||combat_npc82(npc)||spellforge_weapon_unlock()==2)))&&r->result==2)r->result=1;
 return r;
}

static int strike_weapon_unchanged(void);

/* During an RMB off-hand attack, stock code asks for CarriedRight. Remap to CarriedLeft. */
static void *hook_getslot(void *inv,void *out,int slot){
 /* Only native Npc/Creature melee-hit call sites; never render/equipment queries.
    Call RVAs verified against the shipped EXE. Also require the local inventory. */
 uintptr_t caller=(uintptr_t)__builtin_return_address(0)-(uintptr_t)gHost;
 if(slot==SLOT_RIGHT&&necroHitHand81==2&&inv==necroHitInventory81&&gGameplayThread==GetCurrentThreadId()&&(caller==0x33d4eeu||caller==0x33344eu))return call_getslot_real(inv,out,SLOT_LEFT);
 if(slot==SLOT_RIGHT){int t=throw_slot_override(inv,caller);if(t==2){((InvEndFn)(gHost+RVA_INV_END))(inv,out);return out;}if(t==1)return call_getslot_real(inv,out,SLOT_LEFT);}
 if(caller==0x4108d0u&&slot==SLOT_RIGHT&&inv==gRemoteHitInventory&&gRemoteHitThread==GetCurrentThreadId()){
  if(gRemoteHitHand==0){((InvEndFn)(gHost+RVA_INV_END))(inv,out);return out;}
  if(gRemoteHitHand==2)return call_getslot_real(inv,out,SLOT_LEFT);
 }
 if(gEnableOffhand&&(gDualDamageHand==2||(!gDualStrike&&gOffhandStrikeActive))&&gGameplayThread==GetCurrentThreadId()&&slot==SLOT_RIGHT&&
    (caller==0x33d4eeu||caller==0x33344eu)){
  PtrABI pp;void *localInv=player_inventory(gOffhandPlayer,&pp);
  if(localInv&&localInv==inv&&strike_weapon_unchanged()){slot=SLOT_LEFT;if(gVerbose&&caller==0x33d4eeu)log_line("COMBAT HIT: native Npc::hit uses CarriedLeft.");}
 }
 return call_getslot_real(inv,out,slot);
}

/* Use bound engine actions; no raw mouse polling (menus/rebinding remain native). */
static int gDualInput=0;
#ifdef BTW_COMBAT_EMBEDDED
int BTWNecromancer_Input(unsigned button,int down);
#endif
static int combat_necromancer_input(void *player,unsigned button,int down){
#ifdef BTW_COMBAT_EMBEDDED
 if(BTWNecromancer_Input(button,down)){
  /* A summon order owns the bound buttons only for the eligible class.
     Do not leak its chord into native casting, paired attacks or shield Aim. */
  gPrimaryAttack=gSecondaryAttack=gMixedSpellHeld=gOffhandHeld=gShieldHeld=gDualInput=0;
  combat_cancel(&gInput);gInput.held=0;
  gAsyncQueued=gAsyncPhysicalHeld=0;
  *(unsigned char*)((char*)player+PLAYER_ATTACKING_OFF)=0;
  *(unsigned char*)((char*)player+PLAYER_AIM_OFF)=0;
  return 1;
 }
#else
 (void)player;(void)button;(void)down;
#endif
 return 0;
}
static int combat_async_pair_ready(void *player);
static void combat_async_button(unsigned hand,int down){unsigned bit=1u<<(hand-1u);if(down){if(!(gAsyncPhysicalHeld&bit))gAsyncQueued|=bit;gAsyncPhysicalHeld|=bit;}else gAsyncPhysicalHeld&=~bit;}
static int player_dual_ready(void *player);
static int player_secondary_attack_ready(void *player);
static int player_draws_spell(void *player);
static int combat_spell_left_ready(void *player);
static int player_shield_block_ready(void *player);
static void brutal_guard_input225(void *player,int down);
static void shield_block_play(void *anim,int active){
 if(!anim||!gAnimPlayOriginal)return;NativeString group,start,stop;ns_borrow_c(&group,combat_shield_raise_group55(anim));ns_make_sso(&start,"start");ns_make_sso(&stop,"stop");int pri[4]={0,0,8,0};
 if(active)gAnimPlayOriginal(anim,&group,pri,4,0,1.f,&start,&stop,0.f,0,0);
 else {
  ns_borrow_c(&group,"cbshieldraise55");((AnimDisableFn)(gHost+0x4d3f0u))(anim,&group);
  ns_borrow_c(&group,"shieldraise");((AnimDisableFn)(gHost+0x4d3f0u))(anim,&group);
 }
}
static void sync_player_attack(void *player){
 if(player)*(unsigned char*)((char*)player+PLAYER_ATTACKING_OFF)=
  (unsigned char)(gAsyncOwned?0:gDualInput?combat_attack_pressed():(gPrimaryAttack||(gSecondaryAttack&&!gMixedSpellHeld)));
}
#ifdef BTW_CORE_PRIVATE
static int parry_edge228(unsigned char down);
static int parry_aim228(void *player,int edge);
static void parry_cancel228(void);
static int parry_contact228(const PtrABI *,const PtrABI *,const PtrABI *,float,uintptr_t);
#endif
static void hook_player_set_aim(void *player,unsigned char state){
 if(!player||!readable((char*)player+PLAYER_AIM_OFF,1))return;
 gLocalPlayer=player;
#ifdef BTW_CORE_PRIVATE
 const int parryEdge=parry_edge228(state);
#endif
 if(state&&!combat_gameplay_input())state=0;
 if(!state)brutal_guard_input225(player,0);
 if(combat_necromancer_input(player,2,state))return;
 if(!state||combat_async_pair_ready(player))combat_async_button(2,state);
 if((state&&gEnableShieldBlock&&player_shield_block_ready(player))||(!state&&gShieldHeld)){
  int wasShield225=gShieldHeld;
  gShieldHeld=state?1:0;gSecondaryAttack=0;gMixedSpellHeld=0;gOffhandHeld=0;gDualInput=0;
  if(state&&!wasShield225)brutal_guard_input225(player,1);
  combat_button(&gInput,COMBAT_BUTTON_RMB,0);gInput.queued&=~(1u<<(COMBAT_BUTTON_RMB-1));
  *(unsigned char*)((char*)player+PLAYER_AIM_OFF)=(unsigned char)gShieldHeld;sync_player_attack(player);return;
 }
 if(!state){gSecondaryAttack=0;gMixedSpellHeld=0;}
 /* With a right-hand weapon drawn, RMB belongs to the left Spellforge spell.
    Do this before the native Aim/attack branch: setting mAiming or
    mAttackingOrSpell here would make the next weapon hit cast the spell. */
 if(state&&combat_spell_left_ready(player)){
  gMixedSpellHeld=1;gSecondaryAttack=0;gOffhandHeld=0;gShieldHeld=0;gDualInput=0;
  combat_button(&gInput,COMBAT_BUTTON_RMB,0);gInput.queued&=~(1u<<(COMBAT_BUTTON_RMB-1));
  *(unsigned char*)((char*)player+PLAYER_AIM_OFF)=0;sync_player_attack(player);return;
 }
 if(state&&player_dual_ready(player)){
  gSecondaryAttack=0;
  gDualInput=1;gOffhandHeld=1;combat_button(&gInput,COMBAT_BUTTON_RMB,1);
  *(unsigned char*)((char*)player+PLAYER_AIM_OFF)=0;sync_player_attack(player);return;
 }
 if(!state&&gOffhandHeld){gOffhandHeld=0;combat_button(&gInput,COMBAT_BUTTON_RMB,0);
  *(unsigned char*)((char*)player+PLAYER_AIM_OFF)=0;sync_player_attack(player);return;}
#ifdef BTW_CORE_PRIVATE
 if(state&&parry_aim228(player,parryEdge)){
  gSecondaryAttack=0;gOffhandHeld=0;gDualInput=0;gShieldHeld=0;
  combat_button(&gInput,COMBAT_BUTTON_RMB,0);gInput.queued&=~(1u<<(COMBAT_BUTTON_RMB-1));
  *(unsigned char*)((char*)player+PLAYER_AIM_OFF)=0;sync_player_attack(player);return;
 }
#endif
 /* Native Aim binding doubles as attack for ranged/magic/single melee. Shield
    keeps its existing block action. Engine-bound setters retain rebinding/UI gating. */
 if(state&&player_secondary_attack_ready(player)){
  gSecondaryAttack=1;gOffhandHeld=0;gDualInput=0;gShieldHeld=0;
  combat_button(&gInput,COMBAT_BUTTON_RMB,0);gInput.queued&=~(1u<<(COMBAT_BUTTON_RMB-1));
  *(unsigned char*)((char*)player+PLAYER_AIM_OFF)=0;sync_player_attack(player);return;
 }
 gSecondaryAttack=0;sync_player_attack(player);
 /* Track physical release even when Aim belongs to a bow, shield or spell mode.
    Suppressed RMB cannot leak into Player::mAttackingOrSpell. */
 combat_button(&gInput,COMBAT_BUTTON_RMB,state);gInput.queued&=~(1u<<(COMBAT_BUTTON_RMB-1));
 if(gOffhandHeld){gOffhandHeld=0;gDualInput=0;sync_player_attack(player);}
 *(unsigned char*)((char*)player+PLAYER_AIM_OFF)=state?1:0;
}
static void hook_player_set_attack(void *player,unsigned char state){
 if(!player||!readable((char*)player+PLAYER_ATTACKING_OFF,1))return;
 gLocalPlayer=player;
 /* Native thrown release hides the mesh, which clears Player attack from
    showWeapons(false) outside updateWeaponState. Preserve held input ONLY at
    this verified engine callsite; ordinary bound-button release still clears it. */
 uintptr_t caller=(uintptr_t)__builtin_return_address(0)-(uintptr_t)gHost;
 if(!state&&(gAsyncNativeHand||(gHandCycle.mode==2&&gHandCycle.active))&&caller==0x6b9e5u){
  *(unsigned char*)((char*)player+PLAYER_ATTACKING_OFF)=0;return;
 }
 /* CharacterController clears Player::mAttackingOrSpell at cast start, even
    while the bound button remains down. Do not mistake it for a release. */
 if(!state&&gLocalUpdateCC&&player_draws_spell(player)){
  *(unsigned char*)((char*)player+PLAYER_ATTACKING_OFF)=0;
  gNextSpellAttempt=GetTickCount64()+500;return;
 }
 if(state&&!combat_gameplay_input())state=0;
 if(combat_necromancer_input(player,1,state))return;
 if(!state||combat_async_pair_ready(player))combat_async_button(1,state);
 gPrimaryAttack=state?1:0;
 if(player_dual_ready(player)){gDualInput=1;combat_button(&gInput,COMBAT_BUTTON_LMB,state);}
 else {combat_button(&gInput,COMBAT_BUTTON_LMB,state);gInput.queued&=~(1u<<(COMBAT_BUTTON_LMB-1));
  /* A previous RMB must never become a native primary attack when draw/equipment changes. */
  gDualInput=0;
 }
 sync_player_attack(player);
}
static void hook_cc_set_attack(void *cc,unsigned char state){
 if(!cc||!readable((char*)cc+CC_ATTACKING_OFF,1))return;
 /* Actual setter is 45c0f0 / +1d0. The obsolete 449b63 / +1b8 corrupts mAttackType. */
 *(unsigned char*)((char*)cc+CC_ATTACKING_OFF)=state?1:0;
 if(cc_is_local_player(cc))gGameplayThread=GetCurrentThreadId();
}
static int is_local_animation(void *anim){return gLocalUpdateCC&&gLocalUpdateCC==gPlayerController&&anim==gControllerAnim;}
/* Kept for the core API. Cleanup runs inside the live controller update, never on a stale Ptr. */
BTW_MODULE_API void BTWCombat_Tick(void){network_tick();}
int BTWCombat_GameplayInputAllowed(void){return combat_gameplay_input();}
static unsigned char (*gWeaponUpdateOriginal)(void*,void*);
static int ptr_draw_state(const PtrABI *ptr){
 if(!ptr->mRef)return 0;
 void *cls=*(void**)((char*)ptr->mRef+8);if(!cls||!readable(cls,8))return 0;
 void **vt=*(void***)cls;if(!readable(vt+6,8))return 0;
 void *stats=((void*(*)(void*,const PtrABI*))vt[6])(cls,ptr);
 return stats?((int(*)(void*))(gHost+0x28f4d0u))(stats):0;
}
static int ptr_draws_weapon(const PtrABI *ptr){return ptr_draw_state(ptr)==1;}
static int player_shield_block_ready(void *player){
 if(!player||!player_has_shield(player))return 0;PtrABI pp,right;void *inv=player_inventory(player,&pp);short rt=-1;
 return inv&&ptr_draws_weapon(&pp)&&(!slot_ptr(inv,SLOT_RIGHT,&right)||(weapon_info(&right,&rt,0)&&is_onehand(rt)));
}
static int player_secondary_attack_ready(void *player){
 PtrABI pp;void *inv=player_inventory(player,&pp);if(!inv)return 0;
 /* Hybrid state: RMB is the left Spellforge hand while a right-hand weapon
    remains native. A physical left item always wins and blocks the hybrid. */
 if(combat_spell_left_ready(player))return 1;
 int draw=ptr_draw_state(&pp);
 if(draw==2)return 1;
 if(draw!=1||player_has_shield(player))return 0;
 PtrABI left;if(combat_throw_bridge_ready()&&slot_ptr(inv,SLOT_LEFT,&left)&&eligible_thrown_ptr(&left))return 1;
 PtrABI weapon;short type=-1;
 if(slot_ptr(inv,SLOT_RIGHT,&weapon)&&weapon_info(&weapon,&type,0))
  return type>=0&&type<=8; /* thrown RMB needs an actual left stack; bows retain Aim */
 return 0;
}
static int player_draws_spell(void *player){
 PtrABI pp;return player_inventory(player,&pp)&&ptr_draw_state(&pp)==2;
}
static int player_hand_mode(void *player){
 if(!gEnableOffhand||!player)return 0;
 PtrABI pp;void *inv=player_inventory(player,&pp);if(!inv)return 0;
 int draw=ptr_draw_state(&pp);if(draw==2)return 1;
 if(draw!=1)return 0;
 return (player_has_thrown_hand(player,COMBAT_HAND_LEFT)||player_has_thrown_hand(player,COMBAT_HAND_RIGHT))?2:0;
}
/* Capability bits: input=1, animation=2, native left launch path=4.
   Runtime attachment availability is not a claim of live/visual validation. */
static int combat_spell_active_mask(void);
static int combat_spell_available(void);
BTW_MODULE_API int BTWCombat_GetActionHand(void){int m=combat_spell_active_mask(),a=combat_async_active_mask();return m?m:a?a:gHandCycle.active;}
BTW_MODULE_API int BTWCombat_GetActionMode(void){return combat_spell_active_mask()?1:combat_async_active_mask()?combat_async_action_mode():gHandCycle.mode;}
BTW_MODULE_API unsigned BTWCombat_GetHandCapabilities(int mode){return mode==1?(combat_spell_available()?27u:3u):mode==2?((gThrowAttachmentReady&&combat_throw_bridge_ready())?7u:1u):0u;}
static int throw_weapon_unchanged(void){
 PtrABI pp,weapon;void *inv=player_inventory(gLocalPlayer,&pp);
 return spellforge_thrown_unlock()&&inv&&inv==gThrowInventory&&slot_ptr(inv,SLOT_LEFT,&weapon)&&weapon.mRef==gThrowWeaponRef&&eligible_thrown_ptr(&weapon);
}
/* Return end, never the right weapon, when a selected left stack disappeared.
   Only exact engine queries participate. No inventory mutation or slot swapping. */
static int throw_slot_override(void *inv,uintptr_t caller){
 if(gAsyncRemoteReleaseHand==2&&gAsyncRemoteReleaseAnim&&inv==gAsyncRemoteReleaseInventory&&gGameplayThread==GetCurrentThreadId()&&(caller==0x7276bu||caller==0x71f66u)){
  PtrABI left;return slot_ptr(inv,SLOT_LEFT,&left)&&eligible_thrown_ptr(&left)?1:2;
 }
 if(!combat_throw_bridge_ready()||!gEnableOffhand||gHandCycle.mode!=2||!gThrowWeaponRef||
    inv!=gThrowInventory||gGameplayThread!=GetCurrentThreadId())return 0;
 /* In the paired release, side 0 deliberately forwards the native right slot;
    side 1 redirects only the second call to the snapshotted left stack. */
 if(gHandCycle.active==3){
  if(!gThrowPairActive||!gThrowPairRelease||gThrowPairSide!=1)return 0;
 }else if(gHandCycle.active!=2)return 0;
 if(caller==0x3be58au){if(!gLocalUpdateCC||gLocalUpdateCC!=gPlayerController)return 0;}
 else if(caller!=0x7276bu&&caller!=0x71f66u)return 0;
 PtrABI left;return slot_ptr(inv,SLOT_LEFT,&left)&&left.mRef==gThrowWeaponRef&&eligible_thrown_ptr(&left)?1:2;
}
static void finish_hand_cycle(void *cc,int cancel){
 mark_throw_finish(cc,cancel);
 if(gThrowPairActive&&cc){
  void *anim=*(void**)((char*)cc+CC_ANIM_OFF);
  NativeString group;ns_make_sso(&group,"cbthrowvis");
  if(gAnimGetInfoOriginal&&gAnimGetInfoOriginal(anim,&group,0,0))((AnimDisableFn)(gHost+0x04d3f0u))(anim,&group);
  const PtrABI *actor=(const PtrABI*)((char*)cc+CC_PTR_OFF);PtrABI left;void *iv=actor_inventory(actor);
  if(gShowLeftOriginal&&iv&&slot_ptr(iv,SLOT_LEFT,&left)&&left.mRef==gThrowPairLeftRef&&eligible_thrown_ptr(&left)&&ptr_draws_weapon(actor))gShowLeftOriginal(anim,1);
 }
 if(gThrowSwapped){
  if(cc){
   void *anim=*(void**)((char*)cc+CC_ANIM_OFF);
   NativeString group;ns_make_sso(&group,"cbthrowleft");
   ((AnimDisableFn)(gHost+0x04d3f0u))(anim,&group);
   NativeString *current=(NativeString*)((char*)cc+CC_CURRENT_WEAPON_OFF);
   if(ns_equal_c(current,"cbthrowleft")){
    ns_assign(current,ns_data(&gThrowSavedGroup));
    int *state=(int*)((char*)cc+CC_UPPER_STATE_OFF);
    if(cancel&&*state>=4&&*state<=8){*state=3;*(unsigned char*)((char*)cc+CC_ATTACKING_OFF)=0;}
   }
   /* Restore only the actually equipped left item; right visibility is untouched. */
   const PtrABI *actor=(const PtrABI*)((char*)cc+CC_PTR_OFF);PtrABI left;void *iv=actor_inventory(actor);
   if(gShowLeftOriginal&&iv&&slot_ptr(iv,SLOT_LEFT,&left)&&eligible_thrown_ptr(&left)&&ptr_draws_weapon(actor))gShowLeftOriginal(anim,1);
  }
  ns_destroy(&gThrowSavedGroup);
 }
 gThrowSwapped=0;gThrowPairActive=0;gThrowPairSide=0;gThrowPairRelease=0;gThrowPairLaunched=0;gThrowPairVisualPhase=0;gThrowPairLeftRef=gThrowPairRightRef=gThrowPairInventory=0;gThrowWeaponRef=gThrowInventory=0;gThrowFault=0;gThrowLeftVisible=1;gThrowRestorePending=0;
 if(cancel)combat_hand_reset(&gHandCycle);else combat_hand_finish(&gHandCycle);
}
static int begin_left_throw(void *anim){
 gThrowFaultReason="selected left thrown stack changed";
 if(!gLocalUpdateCC||!throw_weapon_unchanged())return 0;
 if(gThrowSwapped)return combat_throw_left_attachment_set(anim,1);
 NativeString *current=(NativeString*)((char*)gLocalUpdateCC+CC_CURRENT_WEAPON_OFF);
 const char *name=ns_data(current);gThrowFaultReason="native current group is not throwweapon";if(!name||strcmp(name,"throwweapon"))return 0;
 if(!combat_throw_left_attachment_set(anim,1)){gThrowFaultReason=combat_throw_attachment_reason();return 0;}
 ns_make_sso(&gThrowSavedGroup,"");ns_assign(&gThrowSavedGroup,name);
 ns_assign(current,"cbthrowleft");gThrowSwapped=1;gThrowLeftVisible=1;
 if(gShowLeftOriginal)gShowLeftOriginal(anim,1);
 if(!combat_throw_left_mesh_ready(anim)){gThrowFaultReason="left thrown mesh was not created";return 0;}
 return 1;
}
static int actor_draws_weapon(void *cc){return ptr_draws_weapon((PtrABI*)((char*)cc+CC_PTR_OFF));}
/* NpcAnimation::mViewMode is at +0x4c8 in the verified TES3MP 0.8.1
   layout.  A first-person controller must never receive the torso mask: the
   camera is attached below the neck and inherited Spine roll becomes a full
   screen Z rotation. */
static int combat_anim_first_person(void *anim){
#ifdef BTW_SUMMON_AI81
 if(anim&&readable(anim,8)&&*(void**)anim==(void*)(gHost+0x79a9b0u))return 0;
#endif
 return anim&&readable((char*)anim+0x4cc,4)&&*(unsigned*)((char*)anim+0x4c8)!=0;
}
static int combat_arm_mask(void *anim,int hand,int torso){
 if(combat_anim_first_person(anim))return hand?4:8;
 return torso?(hand?6:10):(hand?4:8);
}
static int combat_dual_mask(void *anim){return combat_anim_first_person(anim)?12:14;}
/* First-person right throws leave the separately posed left arm alone. Keep
   native third-person masks and the existing left/pair clip paths intact. */
static int combat_throw_first_person(void *anim){
#ifdef BTW_SUMMON_AI81
 if(anim&&readable(anim,8)&&*(void**)anim==(void*)(gHost+0x79a9b0u))return 0;
#endif
 return anim&&readable((char*)anim+0x4c8u,4)&&*(unsigned*)((char*)anim+0x4c8u)==1u;
}
static int combat_throw_native_right_mask(void *anim,int nativeMask){
 return combat_throw_first_person(anim)?8:nativeMask;
}
/* Native throwweapon contains only the right arm and a carrier track.
   TES3MP chooses ONE source per complete blend group; an All-mask equip or
   unequip therefore removes the idle torso/left callbacks even though this
   KF contains none of them. Scope every local FP native phase to R Arm, not
   just an already active attack. Left/pair branches below keep their own
   masks; TP and remote controllers retain the original native contract. */
static int combat_throw_phase_mask(void *anim,const char *group,int local,int nativeMask){
 return local&&group&&!strcmp(group,"throwweapon")?combat_throw_native_right_mask(anim,nativeMask):nativeMask;
}
static int combat_throw_ready_enabled(void *anim,int leftThrown,int drawn,int state,int hit,
                                     unsigned meleeActive,int handMode,unsigned handActive){
 if(!leftThrown||!drawn||meleeActive||(hit!=0&&hit!=0x36))return 0;
 if(state==3&&handActive==0)return 1;
 /* Equip, hit, death and an authored left/pair throw must release this
    overlay. Only the other arm's native FP shoot phases retain the grip. */
 return state>=3&&state<=8&&handMode==2&&handActive==1&&combat_throw_first_person(anim);
}
static int combat_left_sheathed(void *anim,const PtrABI *actor){
 if(!anim||!actor||combat_anim_first_person(anim)||ptr_draws_weapon(actor))return 0;
 void *inv=actor_inventory(actor);PtrABI left;short type=-1;
 return inv&&slot_ptr(inv,SLOT_LEFT,&left)&&eligible_offhand_ptr(&left)&&weapon_info(&left,&type,0)&&
   combat_left_weapon_sheath_set(anim,type);
}
/* Apply exactly the same typed carrier transaction to local and remote
   actors.  Remote equipment packets can arrive before a native showWeapons
   callback, so relying on hook_show_left alone leaves the left mesh at its
   previous (often right-belt) coordinates. */
static int combat_left_melee_placement(void *anim,const PtrABI *actor){
 if(!anim||!actor||combat_anim_first_person(anim))return 0;
 void *inv=actor_inventory(actor);PtrABI left,right;short lt=-1,rt=-1;const NativeString *rid=0;
 if(!inv||!slot_ptr(inv,SLOT_LEFT,&left)||!eligible_offhand_ptr(&left)||!weapon_info(&left,&lt,0)){
  remote_weapon_pose(anim,actor,-1,0);return 0;
 }
 int rightMelee=slot_ptr(inv,SLOT_RIGHT,&right)&&weapon_info(&right,&rt,&rid)&&
    (is_onehand(rt)||is_twohand(rt))&&!ns_prefix(rid,"dwr_");
 if(ptr_draws_weapon(actor)&&rightMelee){
#ifdef BTW_SUMMON_AI81
  if(combat_live_creature81(anim)&&BTWSkills_SummonDual81(actor)){
   /* CreatureWeaponAnimation has a separate, verified showCarriedLeft;
      do not call the NPC body-part routine on its smaller object layout. */
   ((void(*)(void*,unsigned char))(gHost+0x6f470u))(anim,1);
  }
#endif
  int paired=is_twohand(lt)&&is_twohand(rt);
  int ok=combat_left_weapon_attachment_set_mode(anim,lt,paired);
  if(ok)remote_weapon_pose(anim,actor,lt,paired);
  return ok;
 }
 if(!ptr_draws_weapon(actor)){
  int ok=combat_left_weapon_sheath_set(anim,lt);
  remote_weapon_pose(anim,actor,lt,0);
  return ok;
 }
 remote_weapon_pose(anim,actor,-1,0);
 return 0;
}
static int controller_melee(void *cc){int t=*(int*)((char*)cc+0x158);return t>=0&&t<=8&&actor_draws_weapon(cc);}
static int player_has_melee_right(void *player){PtrABI pp,item;short t=-1;const NativeString *id=0;
 void *inv=player_inventory(player,&pp);return inv&&slot_ptr(inv,SLOT_RIGHT,&item)&&weapon_info(&item,&t,&id)&&t>=0&&t<=8&&!ns_prefix(id,"dwr_");}
static int player_dual_ready(void *player){
 if(!gEnableOffhand||!player||!player_has_offhand(player)||!player_has_melee_right(player))return 0;
 PtrABI pp;memset(&pp,0,sizeof(pp));((PlayerGetPtrFn)(gHost+RVA_PLAYER_GETPTR))(player,&pp);
 return ptr_draws_weapon(&pp);
}

#include "combat_spell_runtime.h"
#include "combat_left_sheath_visibility.h"

/* RC6: preserve the native shield/light path. Only a drawn, explicitly
   eligible left WEAP overrides the native two-handed visibility suppression. */
static void hook_show_left(void*anim,unsigned char show){
 /* A left melee carrier uses Shield Bone as a temporary L Hand carrier. The
    native FP shield action must restore the live native parent/matrix before
    it renders the shield again. */
 if(gEnableOffhand&&readable(anim,0xf8)){
  const PtrABI*actor=(const PtrABI*)((char*)anim+0xe0);
  PtrABI left,right;short lt=-1,rt=-1;const NativeString*id=0;void*inv=actor_inventory(actor);
  if(inv&&slot_ptr(inv,SLOT_LEFT,&left)&&eligible_offhand_ptr(&left)&&weapon_info(&left,&lt,0)){
   int rightMelee=slot_ptr(inv,SLOT_RIGHT,&right)&&weapon_info(&right,&rt,&id)&&
      (is_onehand(rt)||is_twohand(rt))&&!ns_prefix(id,"dwr_");
   if(ptr_draws_weapon(actor)&&rightMelee){
    show=1;combat_left_weapon_attachment_set_mode(anim,lt,is_twohand(lt)&&is_twohand(rt));
   }else if(!ptr_draws_weapon(actor)){
    /* First-person has no holstered render tree.  In third-person keep the
       equipped left weapon visible and attach it to the type-specific sheath
       node from xbase_anim_sh.nif. */
    if(combat_anim_first_person(anim))show=0;
    else{
     combat_left_weapon_sheath_set(anim,lt);
     show=1;
    }
   }
  }
  if(inv&&slot_ptr(inv,SLOT_LEFT,&left)&&eligible_thrown_ptr(&left)&&(ptr_draws_weapon(actor)||ptr_draw_state(actor)==2)){
   show=1;
   if(anim==gControllerAnim&&gHandCycle.mode==2&&
      (gHandCycle.active==2||(gHandCycle.active==3&&gThrowPairActive&&gThrowPairSide==1))&&
      !gThrowLeftVisible)show=0;
   if(show&&!combat_throw_left_attachment_set(anim,1))show=0;
  }
  /* The native two-handed path suppresses CarriedLeft even while a shield is
     raised. Keep the local shield branch visible during RMB block; this is a
     render-only decision and creates no network traffic. */
  if(inv&&combat_slot_kind(inv,SLOT_LEFT)==BTW_ITEM_LIGHT){
   if(combat_left_native_saved(anim))combat_left_native_restore(anim);
   gShowLeftOriginal(anim,show);
   return;
  }
  if(gShieldHeld&&is_local_animation(anim))show=1;
  if(inv&&slot_ptr(inv,SLOT_LEFT,&left)&&eligible_offhand_ptr(&left)&&combat_left_sheath_hidden(anim,actor))show=0;
  if(combat_async_left_hidden(anim))show=0;
 }
 gShowLeftOriginal(anim,show);
}
#include "combat_throw_native_bridge.h"
#define COMBAT_FP_SHIELD_RESOURCES55(anim) combat_shield_resources55(anim)
static int combat_shield_resources55(void *anim);
#include "combat_fp_locomotion.h"
#include "combat_shield55.h"
#include "combat_throw_gait54.h"
#include "combat_fp_masks67.h"
static int combat_fp_live_mask_context67(void *anim,unsigned *mode){
 if(!gCombatFPHooksReady||GetCurrentThreadId()!=gGameplayThread||!combat_fp_identity(anim)||!gCombatFP.alive)return 0;
 PtrABI actor,left={0},right={0};memcpy(&actor,(char*)anim+0xe0u,sizeof(actor));
 void *iv=actor_inventory(&actor);if(!iv)return 0;
 uintptr_t lr=slot_ptr(iv,SLOT_LEFT,&left)?(uintptr_t)left.mRef:0u;
 uintptr_t rr=slot_ptr(iv,SLOT_RIGHT,&right)?(uintptr_t)right.mRef:0u;
 if(lr!=gCombatFP.left||rr!=gCombatFP.right)return 0;
 *mode=gCombatFP.fpShield55?6u:gCombatFP.mixedThrown54?5u:gCombatFP.soloThrown?4u:gCombatFP.profile;
 if(!*mode&&gCombatFP.drawn&&!lr&&!rr)*mode=7u;
 return 1;
}
/* Left stance owns only torso/left arm; the supplied source includes its full
   authored parent chain. Drop it before either attack or native equip/hit. */
static void throw_ready_pose(void *anim,int enabled){
#ifdef BTW_COMBAT_FP_LOCOMOTION_H
 if(combat_fp_gait_active(anim))enabled=0;
#endif
 NativeString group,start,stop;ns_borrow_c(&group,"cbthrowleftready");
 if(!enabled){if(gAnimGetInfoOriginal(anim,&group,0,0))((AnimDisableFn)(gHost+0x4d3f0u))(anim,&group);return;}
 if(!combat_throw_left_attachment_set(anim,1))return;
 if(gAnimGetInfoOriginal(anim,&group,0,0))return;
 ns_make_sso(&start,"start");ns_make_sso(&stop,"stop");int pri[4]={0,6,8,0};
 gAnimPlayOriginal(anim,&group,pri,combat_arm_mask(anim,1,1),0,1.f,&start,&stop,0.f,(size_t)-1,1);
}
static int gReadyRightYield184=-1;
static void ready_pose_priority184(void *anim,int pose,int rightDraw){
#ifdef BTW_COMBAT_FP_LOCOMOTION_H
 if(combat_fp_gait_active(anim))pose=0;
#endif
 /* Own a distinct priority vector, never erase a native equal-priority state.
    Called only while this animation/controller is supplied live by the engine. */
 static const char*names[]={"","cbdualready","cbleftready","cbrightready"};
 int local=anim==gControllerAnim;
 int yieldRight=local&&rightDraw&&(pose==1||pose==3);
 /* Let native Weapon(7) drive the right arm through equip start/stop. Keep
    the current ready clip and leave its left arm mask and priority intact. */
 NativeString group,start,stop;int priority[4]={0,0,8,yieldRight?6:8};
 /* Query the live animation, not a process-wide cached pose. This also cleans
    overlays after equipment changes and is safe for multiple remote actors. */
 for(int i=1;i<=3;i++)if(i!=pose){
  ns_make_sso(&group,names[i]);
  if(gAnimGetInfoOriginal(anim,&group,0,0))((AnimDisableFn)(gHost+0x04d3f0u))(anim,&group);
 }
 if(!pose){if(local)gReadyRightYield184=-1;return;}
 ns_make_sso(&group,names[pose]);ns_make_sso(&start,"start");ns_make_sso(&stop,"stop");
 if(gAnimGetInfoOriginal(anim,&group,0,0)&&(!local||gReadyRightYield184==yieldRight))return;
 gAnimPlayOriginal(anim,&group,priority,pose==1?12:pose==2?4:8,0,1.f,&start,&stop,0.f,(size_t)-1,1);
 if(local)gReadyRightYield184=yieldRight;
}
static void ready_pose(void *anim,int pose){
 ready_pose_priority184(anim,pose,0);
}
static void combat_async_ready_pose184(void *anim,int melee,int active,int upper){
 int pose=melee?(active==3?0:active==1?2:active==2?3:1):0;
 ready_pose_priority184(anim,pose,upper>=0&&upper<3);
}

static float weapon_speed(const PtrABI *p){
 if(!weapon_info(p,0,0))return 1.f;
 void *live=ptr_live(p);void *base=*(void**)((char*)live+0x230);
 float f=*(float*)((char*)base+0x0c);return f>0.01f&&f<100.f?f:1.f;
}
static int strike_weapon_unchanged(void){
 PtrABI pp,item;void *inv=player_inventory(gLocalPlayer,&pp);
 if(!inv||!slot_ptr(inv,gInput.active==2?SLOT_LEFT:SLOT_RIGHT,&item)||item.mRef!=gStrikeWeapon.mRef)return 0;
 if(gDualStrike)return slot_ptr(inv,SLOT_LEFT,&item)&&item.mRef==gStrikeLeftWeapon.mRef;
 return 1;
}
static void abort_strike(void *cc,const char *reason){
 if(cc){const PtrABI*a=(const PtrABI*)((char*)cc+CC_PTR_OFF);if(gDualStrike){combat_forge_cancel53(a,1);combat_forge_cancel53(a,2);}else if(gInput.active)combat_forge_cancel53(a,gInput.active);}
 if(gInput.active&&gVerbose)log_line(reason);
 if(gCurrentWeaponSwapped){NativeString *cur=(NativeString*)((char*)cc+CC_CURRENT_WEAPON_OFF);
  if(is_left_group_name(ns_data(cur)))((AnimDisableFn)(gHost+0x04d3f0u))(*(void**)((char*)cc+CC_ANIM_OFF),cur);}
 int st=*(int*)((char*)cc+CC_UPPER_STATE_OFF);
 if(gInput.active&&st>=4&&st<=8)*(int*)((char*)cc+CC_UPPER_STATE_OFF)=3;
 restore_current_weapon();combat_cancel(&gInput);gStrikeFault=0;
}
static void apply_class_attack_speed(void *anim,const char *start,float *speedmult);
/* Independent melee impacts share the same native Forge scope as stock hits. */
static void combat_forge_hit(void*,const PtrABI*,float,int);
static void combat_forge_invoke83(NpcHitFn,void*,const PtrABI*,float,int);
#ifdef BTW_CORE_PRIVATE
static int brutal_direction_type44(const PtrABI *);
#endif
#include "best_attack_runtime82.h"
#include "combat_async_runtime.h"
#include "combat_right_sheath54.h"
typedef struct {uintptr_t anim,root,actor,cell;unsigned flags;} RemoteReady;
static RemoteReady remoteReady[128];
static unsigned char remoteReadyOverflow[32];
static void combat_remote_ready(void *anim,const PtrABI *actor,int pose,int throwing){
 unsigned bucket=(((uintptr_t)anim>>4)^((uintptr_t)anim>>15))&31u;
 RemoteReady *slot=&remoteReady[bucket*4],*freeSlot=0;
 unsigned flags=(pose?1u:0u)|(throwing?2u:0u);
 for(unsigned i=0;i<4;i++){
  RemoteReady *r=slot+i;
  if(r->anim==(uintptr_t)anim){slot=r;goto found;}
  if(!r->anim&&!freeSlot)freeSlot=r;
 }
 if(!freeSlot&&flags)remoteReadyOverflow[bucket]=1;
 /* If a bucket overflowed an untracked actor can still own a clip. */
 if(remoteReadyOverflow[bucket]){
  ready_pose(anim,pose);throw_ready_pose(anim,throwing);
  if(flags&&freeSlot)*freeSlot=(RemoteReady){(uintptr_t)anim,*(uintptr_t*)((char*)anim+0x48u),
     (uintptr_t)actor->mRef,(uintptr_t)actor->mCell,flags};
  return;
 }
 if(!flags||!freeSlot)return;
 slot=freeSlot;
 found:;
 uintptr_t root=*(uintptr_t*)((char*)anim+0x48u);
 unsigned old=slot->flags;
 if(slot->anim&&(slot->root!=root||slot->actor!=(uintptr_t)actor->mRef||slot->cell!=(uintptr_t)actor->mCell))old|=3u;
 if((old|flags)&1u)ready_pose(anim,pose);
 if((old|flags)&2u)throw_ready_pose(anim,throwing);
 if(!flags){memset(slot,0,sizeof(*slot));return;}
 *slot=(RemoteReady){(uintptr_t)anim,root,(uintptr_t)actor->mRef,(uintptr_t)actor->mCell,flags};
}
/* Remote CC is supplied live by the engine. No actor/controller pointers are
   cached between frames, so disconnect/reload cannot leave a remote Ptr behind. */
static unsigned char remote_native_update(void *cc,void *idle){
 const PtrABI *actor=(const PtrABI*)((char*)cc+CC_PTR_OFF);
 void *before=*(void**)((char*)cc+CC_ANIM_OFF);
 int npcRender=combat_throw_live_npc(before);PtrABI left;
 void *inv=npcRender?actor_inventory(actor):0;
 int beforeMelee=npcRender&&slot_ptr(inv,SLOT_LEFT,&left)&&eligible_offhand_ptr(&left);
 if(beforeMelee)combat_left_sheath_observe(before,actor,*(int*)((char*)cc+CC_UPPER_STATE_OFF));
 unsigned char result=combat_right_sheath_update54(cc,idle);
 if(!readable(cc,CC_ATTACKING_OFF+1))return result;
 void *anim=*(void**)((char*)cc+CC_ANIM_OFF);if(!anim)return result;
 int st=*(int*)((char*)cc+CC_UPPER_STATE_OFF),hit=*(int*)((char*)cc+0xecu);
 /* BeforeRun owns NPC-model equipment/shield presentation. Creature actors
    use their separate placement here, since that observer accepts NPC models. */
 npcRender=anim==before?npcRender:combat_throw_live_npc(anim);
 int useObserver=npcRender&&BTWNetSync_IsPoseInstalled();
 inv=actor_inventory(actor);
 int haveLeft=slot_ptr(inv,SLOT_LEFT,&left);
 int melee=haveLeft&&eligible_offhand_ptr(&left),thrown=haveLeft&&eligible_thrown_ptr(&left);
 if(npcRender&&melee)combat_left_sheath_observe(anim,actor,st);
 if(!useObserver)remote_shield_present(anim,actor);
 int mask=combat_async_remote_present(anim,actor,st,hit);
 int pose=0;
 /* Equipment and draw state already travel through TES3MP. Derive the ready
    pose immediately, including late joins; never wait for a CB5 attack packet.
    Drop our overlay during native attacks/casts/equip. No extra wire traffic. */
 if(gEnableOffhand&&melee&&st==3&&controller_melee(cc)){
  PtrABI right;
  if(slot_ptr(inv,SLOT_RIGHT,&right)&&eligible_offhand_ptr(&right))pose=1;
 }
 if(mask)pose=mask==3?0:mask==1?2:3;
 int thrownDrawn=thrown&&ptr_draws_weapon(actor);
 if(thrown&&!thrownDrawn&&!useObserver)combat_throw_left_attachment_set(anim,0);
 /* Unarmed NPCs never start custom ready clips. Clean up those of an actor
    which previously owned one, including removal of its last left item. */
 combat_remote_ready(anim,actor,pose,thrownDrawn&&st==3&&(hit==0||hit==0x36)&&!(mask&2));
 if(!useObserver){
  if(melee&&!combat_left_melee_placement(anim,actor))combat_left_sheathed(anim,actor);
  if(thrownDrawn){combat_throw_left_attachment_set(anim,1);remote_weapon_pose(anim,actor,11,0);}
  else if(!melee)remote_weapon_pose(anim,actor,-1,0);
 }
 return result;
}
#include "necro_equipment_native81.h"
#include "necro_ai81.h"
#include "boss_combat83.h"
/* Display-only query for the single HUD target; uses the actual equipped slots. */
int BTWCombat_TierEquipment181(const void *actor){
 const PtrABI *a=actor;
 if(!gInstalled||GetCurrentThreadId()!=gGameplayThread)return 0;
 void *inv=actor_inventory(a);
 if(!inv)return 0;
 PtrABI item;short type=-1;int mask=0;
 if(slot_ptr(inv,SLOT_RIGHT,&item)&&weapon_info(&item,&type,0)&&(is_onehand(type)||is_twohand(type)))mask|=1;
 if(left_armor_info(inv,0))mask|=2;
 if(type==11&&boss_throw_pair83(a))mask|=4;
 if(type>=9&&type<=11)mask|=8;
 return mask;
}

#include "boss_resources_combat84.h"
static unsigned char remote_weapon_update_body83(void *cc,void *idle){
 unsigned char summonResult81;if(combat_summon_update81(cc,idle,&summonResult81))return summonResult81;
 if(!gNetReady||!readable((char*)cc+CC_ATTACKING_OFF,1)||!controller_melee(cc))return remote_native_update(cc,idle);
 int st=*(int*)((char*)cc+CC_UPPER_STATE_OFF);
 if(st<3||st>8)return remote_native_update(cc,idle);
 PtrABI *actor=(PtrABI*)((char*)cc+CC_PTR_OFF);
 void *attack=((void*(*)(const PtrABI*))(gHost+0x40f260u))(actor);
 if(!readable(attack,ATTACK_SIZE)||*((unsigned char*)attack+ATTACK_TYPE)!=0)return remote_native_update(cc,idle);
 NativeString *wire=(NativeString*)((char*)attack+ATTACK_ANIM);CombatTag tag;
 int parsed=combat_parse_tag(ns_data(wire),&tag);
 /* hook_process_attack replaces CB5 with a native lookup group. Recover the
    bounded transition by actor identity for this same live controller. */
 if(parsed!=1&&!remote_action_read(actor,&tag))return remote_native_update(cc,idle);
 NativeString savedWire,savedGroup;ns_make_sso(&savedWire,"");ns_make_sso(&savedGroup,"");
 ns_assign(&savedWire,ns_data(wire));
 ns_assign(wire,remote_action_visual_only(&tag)?(!strcmp(tag.kind,"throw")?"shoot":"idle"):tag.kind);
 NativeString *cur=(NativeString*)((char*)cc+CC_CURRENT_WEAPON_OFF);
 int mapped=(tag.hand==1||tag.hand==2||tag.paired)&&network_weapon_matches(actor_inventory(actor),&tag)&&ns_data(cur);
 if(mapped){
  ns_assign(&savedGroup,ns_data(cur));
  if(!strcmp(tag.kind,"throw"))ns_assign(cur,tag.hand==2?"cbthrowleft":"cbrightattack");
  else if(!strcmp(tag.kind,"ready"))ns_assign(cur,tag.paired?"cbdualready":tag.hand==1?"cbrightready":"cbleftready");
  else ns_assign(cur,tag.paired?"cbdualattack":tag.hand==1?"cbrightattack":"cbleftattack");
 }
 void *oldCC=gRemoteRenderCC;int oldHand=gRemoteRenderHand,oldPair=gRemoteRenderPaired;
 gRemoteRenderCC=mapped?cc:0;gRemoteRenderHand=tag.hand;gRemoteRenderPaired=tag.paired;
 unsigned char result=remote_native_update(cc,idle);
 gRemoteRenderCC=oldCC;gRemoteRenderHand=oldHand;gRemoteRenderPaired=oldPair;
 if(mapped&&is_left_group_name(ns_data(cur)))ns_assign(cur,ns_data(&savedGroup));
 ns_assign(wire,ns_data(&savedWire));ns_destroy(&savedGroup);ns_destroy(&savedWire);
 return result;
}

static unsigned char remote_weapon_update(void*cc,void*idle){return boss_remote_update83(cc,idle,remote_weapon_update_body83);}

#define COMBAT_ASYNC_LEFT_HIDDEN(anim) combat_async_left_hidden(anim)
#include "forge_material55.h"
static void arrow_surface_clear91(void);
void BTWCombat_ClearMaterialCache61(void){if(fxReady55){arrow_surface_clear91();fx_program_cache_clear61();}}
#define FORGE_MATERIAL_TICK55(anim) forge_material_tick55(anim)
static void shield_note_native_block68(const PtrABI*a,const PtrABI*b,const PtrABI*weapon,float damage,unsigned blocked);
#define FORGE_NPC_PREPARE85(a,b) npc_shield_prepare85(a,b)
#define FORGE_NPC_BEGIN85(force) npc_shield_begin85(force)
#define FORGE_NPC_END85(token) npc_shield_end85(token)
#define FORGE_NPC_NOTE85(a,b,blocked) npc_shield_note85(a,b,blocked)
#define FORGE_NPC_LEVEL85(a) npc_shield_level85(a)
#define SKILLFX_ENABLED101 1
#define SMITH_ENABLED102 1
void BTWSkills_SmithSwing102(const void*,int);
void BTWCombat_SmithVisual102(const void*,unsigned,const float*,int);
#include "combat_forge_runtime49.h"
#define SHIELD_NPC_DEFEND85(v,a,d,w,out) npc_shield_defend85(v,a,d,w,out)
#define SHIELD_NPC_EQUIPPED85(v,w,inv) npc_shield_equipped85(v,w,inv)
#define SHIELD_NPC_READY85(v) npc_shield_magic_ready85(v)
#define SHIELD_NPC_MAGIC85(v,a,e,m,l,out) npc_shield_magic85(v,a,e,m,l,out)
#include "shield_damage68.h"
#include "npc_shield85.h"
static float critical_guard_health216(const PtrABI*,float);
typedef void (*ArrowOnHitDecl87)(void*,const PtrABI*,float,unsigned char,const PtrABI*,const PtrABI*,const float*,unsigned char);
static int arrow_handle_hit87(ArrowOnHitDecl87,void*,const PtrABI*,float,unsigned char,const PtrABI*,const PtrABI*,const float*,unsigned char);
static float arrow_magic_multiplier87(short,const PtrABI*,const PtrABI*,float);
#define CRITICAL_ARROW_HANDLE87(o,s,v,d,h,p,a,x,ok) arrow_handle_hit87(o,s,v,d,h,p,a,x,ok)
#define CRITICAL_ARROW_MULT87(e,t,c,n) arrow_magic_multiplier87(e,t,c,n)
static void skill_impact101(const PtrABI*,const PtrABI*,const PtrABI*,int);
#define CRITICAL_FX101(a,v,p,c) skill_impact101(a,v,p,c)
static int smith_active102(void);
static float smith_magic102(short,const PtrABI*,const PtrABI*,float);
static void smith_receipt102(float,unsigned);
#define CRITICAL_SMITH_ACTIVE102() smith_active102()
#define CRITICAL_SMITH_MAGIC102(e,t,c,n) smith_magic102(e,t,c,n)
#define CRITICAL_SMITH_RECEIPT102(d,s) smith_receipt102(d,s)
/* Equipped creatures reach the native onHit path through Creature::hit,
 * outside the legacy Npc::hit hook. Reuse the same smith delivery. */
static void smith_creature_hit178(const PtrABI *actor,const PtrABI *target,const PtrABI *source,const float *contact){
 if(!gInstalled||!gGameplayThread||GetCurrentThreadId()!=gGameplayThread||!readable(source,sizeof(*source))||
    !source->mRef||!readable(actor,sizeof(*actor))||actor->mContainerStore||!readable(actor->mRef,16))return;
 void *klass=*(void**)((char*)actor->mRef+8);
 if(!readable(klass,8)||*(void**)klass!=(void*)(gHost+0x7bcd40u))return;
 short type=-1;
 if(weapon_info(source,&type,0)&&type>=0&&type<=8&&local_attack(actor))BTWSkills_SmithBossHit116(actor,target,contact);
}
#define CRITICAL_CREATURE_SMITH178(a,v,s,p) smith_creature_hit178(a,v,s,p)
#include "damage_math134.h"
unsigned BTWSkills_MageRanks224(const void*);
static float mage_magic134(short e,const PtrABI*t,const PtrABI*c,const void*s,float n){
 if(!sf_mage_bit134(e)||!gGameplayThread||GetCurrentThreadId()!=gGameplayThread||
    !readable(t,sizeof(*t))||!readable(c,sizeof(*c))||!t->mRef||!c->mRef||t->mRef==c->mRef||
    !readable(s,sizeof(int))||*(const int*)s!=0||!(n>0.f&&n<1.e29f))return n;
 return sf_mage_damage224(n,BTWSkills_MageRanks224(c),e);
}
#define CRITICAL_MAGE_MULT134(e,t,c,s,n) mage_magic134(e,t,c,s,n)
static void weapon_elements205(const PtrABI*,const PtrABI*,const float*,float,int);
#define CRITICAL_WEAPON_ELEMENTS205(a,v,p,f,r) weapon_elements205(a,v,p,f,r)
#define CRITICAL_BRUTAL_UNARMED225(a,w,d,h,ok) brutal_unarmed225(a,w,d,h,ok)
#ifdef BTW_CORE_PRIVATE
static float brutal_scale44(float,const PtrABI *,const PtrABI *);
#define FINISHER_SCALE44(a,b,d) brutal_scale44(d,a,b)
#include "finisher_runtime231.h"
#include "parry_runtime228.h"
static float brutal_slide44(const void *,const PtrABI *,const float *,float,int);
static void brutal_jump44(const void *,const PtrABI *,const float *,float,int);
#define BRUTAL_SLIDE44(s,a,i,d,ok) brutal_slide44(s,a,i,d,ok)
#define BRUTAL_JUMP44(s,a,i,d,ok) brutal_jump44(s,a,i,d,ok)
#include "movement_runtime228.h"
#include "combat_brutal44.h"
#define CRITICAL_NPC_HIT231(original,...) \
 finisher_invoke231(critical_on_hit68,original,(uintptr_t)__builtin_return_address(0),__VA_ARGS__)
#define CRITICAL_COMMIT44(original,...) brutal_commit44(original,__VA_ARGS__)
#endif
#include "critical_runtime68.h"
#define ARROW_SMITH_ACTIVE102() smith_active102()
#include "arrow_damage87.h"
#include "arrow_hit87.h"
#include "arrow_surface91.h"
#include "arrow_model92.h"
#include "trap_render96.h"
#include "smith_combat102.h"
void BTWCombat_ArrowPrepare87(void*scene,void*node,unsigned kind){arrow_surface_apply91(scene,node,kind);}
void BTWCombat_ArrowPrepare92(void*scene,void*node,unsigned kind,const void*projectile){
 short type=-1;const NativeString*id=0;if(!weapon_info((const PtrABI*)projectile,&type,&id))return;
 if(type==11)arrow_surface_apply91(scene,node,kind);
 else if(type==12||type==13)arrow_model_apply92(scene,node,type,kind);
}
void BTWCombat_ArrowTime91(float dt){arrow_surface_time91(dt);}


#include "dodge_runtime77.h"
#include "container_policy78.h"
#include "potion_runtime120.h"
#include "reanimate_combat73.h"
#include "combat_left_render.h"
static void boss_guard_tick83(const PtrABI*a){
 ForgeActor49*s=forge_actor49(a,0);if(s&&s->guard&&(!BTWCombat_ActorAlive(a)||GetTickCount64()-s->stamp>1334u))s->guard=0;
}


/* Camera/skeleton replacement cancels the old cycle, then reclassifies the
   still-held bound buttons against the live equipment. Never carry input to
   another controller/player or through a menu/death. No old Anim is read. */
static void combat_controller_changed(void *cc,void *anim){
 const PtrABI *actor=(const PtrABI*)((char*)cc+CC_PTR_OFF);void *ref=actor->mRef;
 if(gPlayerController==cc&&gControllerRef==ref&&gControllerAnim==anim)return;
 brutal_guard_cancel225();
#ifdef BTW_CORE_PRIVATE
 parry_cancel228();
#endif
 int replaced=gPlayerController!=0;
 int same=gPlayerController==cc&&gControllerRef==ref;
 int keep=same&&gLocalPlayer==ref&&combat_gameplay_input()&&BTWCombat_ActorAlive(actor);
 unsigned primary=keep&&gPrimaryAttack;
 unsigned secondary=keep&&(gSecondaryAttack||gMixedSpellHeld||gOffhandHeld||gShieldHeld||(gInput.held&2u));
 combat_spell_cancel(same?cc:0,gControllerRef&&gControllerRef!=ref);
 combat_async_cancel(same?cc:0);
 gThrowRestorePending=0;finish_hand_cycle(same?cc:0,1);gThrowBlocked=0;
 if(replaced&&same)abort_strike(cc,"COMBAT CANCEL: animation instance changed.");
 else if(gCurrentWeaponSwapped)ns_destroy(&gSavedCurrentWeapon);
 gCurrentWeaponSwapped=0;gOffhandStrikeActive=0;gOffhandAnimSeen=0;gDualStrike=0;
 if(replaced){
  combat_cancel(&gInput);gInput.held=0;gLocalPlayer=0;gOffhandPlayer=0;gDualInput=0;
  gPrimaryAttack=0;gSecondaryAttack=0;gMixedSpellHeld=0;gOffhandHeld=0;gShieldHeld=0;
 }
 gReadyPose=0;gReadyLeftRef=gReadyRightRef=0;gReadyDualState=-1;
 gReadyRightYield184=-1;
 gPlayerController=cc;gControllerRef=ref;gControllerAnim=anim;
 if(keep){brutalGuardReplay225=1;hook_player_set_attack(ref,(unsigned char)primary);hook_player_set_aim(ref,(unsigned char)secondary);brutalGuardReplay225=0;}
 log_line("COMBAT CONTROLLER READY: live updateWeaponState; attack offset=0x1d0.");
}

static unsigned char hook_weapon_update(void *cc,void *idle){
 if(!cc_is_local_player(cc))return remote_weapon_update(cc,idle);
 const PtrABI*loadoutActor74=(const PtrABI*)((char*)cc+CC_PTR_OFF);
 void *loadoutInv125=actor_inventory(loadoutActor74);
 combat_enforce_shield74(loadoutInv125,loadoutActor74);
 int upper125=*(int*)((char*)cc+CC_UPPER_STATE_OFF);
 if((upper125==0||upper125==3)&&!gPrimaryAttack&&!gSecondaryAttack&&!gInput.active&&!gCurrentWeaponSwapped&&!gOffhandStrikeActive)
  combat_promote_left125(loadoutInv125,loadoutActor74);
 void *anim=*(void**)((char*)cc+CC_ANIM_OFF);
 combat_controller_changed(cc,anim);
 combat_left_sheath_observe(anim,(const PtrABI*)((char*)cc+CC_PTR_OFF),*(int*)((char*)cc+CC_UPPER_STATE_OFF));
 gGameplayThread=GetCurrentThreadId();
 if(gShieldHeld&&(!gEnableShieldBlock||!gLocalPlayer||!player_shield_block_ready(gLocalPlayer))){gShieldHeld=0;if(gLocalPlayer&&readable((char*)gLocalPlayer+PLAYER_AIM_OFF,1))*(unsigned char*)((char*)gLocalPlayer+PLAYER_AIM_OFF)=0;}
 combat_shield_network_update((const PtrABI*)((char*)cc+CC_PTR_OFF),gShieldHeld!=0);
 combat_forge_tick((const PtrABI*)((char*)cc+CC_PTR_OFF));
 int parallelSpell=combat_spell_mode();
 int mixedSpell=parallelSpell&&gSpellMixedMode;
 int st=*(int*)((char*)cc+CC_UPPER_STATE_OFF);
 /* The native controller already knows the real wind-up/release/recovery.
    Do not extend the light series from a raw held button or ranged casting. */
 int brutalActivity225=0;
 if(brutalState225.session.epoch){
  int brutalType225=*(int*)((char*)cc+0x158);
  brutalActivity225=(st>=4&&st<=8&&actor_draws_weapon(cc)&&
      ((brutalType225>=0&&brutalType225<=8)||brutalType225==-3))||
      (gAsyncHands[0].phase&&gAsyncHands[0].type<3)||
      (gAsyncHands[1].phase&&gAsyncHands[1].type<3);
 }
#ifdef BTW_CORE_PRIVATE
 adrenaline_frame44(loadoutActor74,brutalActivity225||gShieldHeld||parry228.deadline);
#endif
 brutal_frame225(loadoutActor74,brutalActivity225);
 if(gEnableOffhand&&gLocalPlayer){
  if(player_dual_ready(gLocalPlayer)){
   PtrABI pp,left,right;short lt=-1,rt=-1;const NativeString *rid=0;void *iv=player_inventory(gLocalPlayer,&pp);
   if(iv&&slot_ptr(iv,SLOT_LEFT,&left)&&slot_ptr(iv,SLOT_RIGHT,&right)&&weapon_info(&left,&lt,0)&&weapon_info(&right,&rt,&rid))
    combat_left_weapon_attachment_set_mode(anim,lt,is_twohand(lt)&&is_twohand(rt));
   else combat_left_weapon_attachment_set(anim);
  }
  else {const PtrABI *actor=(const PtrABI*)((char*)cc+CC_PTR_OFF);combat_left_sheathed(anim,actor);}
 }
 if(gThrowSwapped&&st>=4&&st<=7){
  NativeString group;ns_make_sso(&group,"cbthrowleft");
  if(!gAnimGetInfoOriginal(anim,&group,0,0)||!combat_throw_left_attachment_set(anim,1)){
   finish_hand_cycle(cc,1);gThrowBlocked=1;
   st=*(int*)((char*)cc+CC_UPPER_STATE_OFF);
  }
 }
 if(!combat_gameplay_input()){
  gPrimaryAttack=0;gSecondaryAttack=0;gMixedSpellHeld=0;gOffhandHeld=0;gShieldHeld=0;
  brutal_guard_cancel225();
#ifdef BTW_CORE_PRIVATE
  parry_cancel228();
#endif
  gInput.held=0;gInput.queued=0;
  finish_hand_cycle(cc,1);
 }
 int dual=gEnableOffhand&&gLocalPlayer&&controller_melee(cc)&&player_has_offhand(gLocalPlayer)&&player_has_melee_right(gLocalPlayer);
 int asyncMode=combat_async_mode(cc);
 if(asyncMode||gAsyncOwned||combat_async_active_mask()){
  if(gInput.active)abort_strike(cc,"COMBAT: independent hand ownership.");if(gHandCycle.active)finish_hand_cycle(cc,1);
  gAsyncQueued|=gInput.queued;combat_cancel(&gInput);gDualInput=0;gAsyncOwned=asyncMode||combat_async_active_mask();
  *(unsigned char*)((char*)cc+CC_ATTACKING_OFF)=0;sync_player_attack(gLocalPlayer);
  PtrABI p={0},l={0};void *iv=player_inventory(gLocalPlayer,&p);int present=iv&&slot_ptr(iv,SLOT_LEFT,&l),thrown=present&&eligible_thrown_ptr(&l);
  int melee=asyncMode&&present&&eligible_offhand_ptr(&l)&&player_has_melee_right(gLocalPlayer);
  combat_fp_publish(cc,anim,melee,thrown,iv,present?&l:0);int active=combat_async_active_mask();
  combat_async_ready_pose184(anim,melee,active,st);throw_ready_pose(anim,asyncMode&&thrown&&!(active&2));
  void *oldScope=gLocalUpdateCC;gLocalUpdateCC=cc;unsigned char result=combat_right_sheath_update54(cc,idle);gLocalUpdateCC=oldScope;
  combat_left_sheath_observe(anim,(const PtrABI*)((char*)cc+CC_PTR_OFF),*(int*)((char*)cc+CC_UPPER_STATE_OFF));
  combat_async_update(cc,asyncMode);combat_spell_update(cc,parallelSpell);active=combat_async_active_mask();
  combat_async_ready_pose184(anim,melee,active,*(int*)((char*)cc+CC_UPPER_STATE_OFF));
  throw_ready_pose(anim,asyncMode&&thrown&&!(active&2));
  combat_fp_observe_live(cc,anim);sync_player_attack(gLocalPlayer);return result;
 }
 gAsyncQueued=gAsyncPhysicalHeld=0; /* no deferred attack survives holstering/stock mode */
 /* Equipment can change while idle. Invalidate the ready overlay immediately
    so the next live controller update selects the new two-handed/paired grip,
    instead of waiting for a hit to force a state transition. */
 if(gReadyDualState!=dual){gReadyDualState=dual;gReadyPose=0;gReadyLeftRef=gReadyRightRef=0;}
 if(gLocalPlayer){PtrABI pp,l,r;void *iv=player_inventory(gLocalPlayer,&pp);void *lr=0,*rr=0;if(iv&&slot_ptr(iv,SLOT_LEFT,&l))lr=l.mRef;if(iv&&slot_ptr(iv,SLOT_RIGHT,&r))rr=r.mRef;if(lr!=gReadyLeftRef||rr!=gReadyRightRef){gReadyLeftRef=lr;gReadyRightRef=rr;gReadyPose=0;}}
 if(gInput.active&&(!dual||!strike_weapon_unchanged()||st==9||st<3))abort_strike(cc,"COMBAT CANCEL: equipment/draw/controller changed.");
 st=*(int*)((char*)cc+CC_UPPER_STATE_OFF); /* cancellation can reset the native state */
 if(!dual){
  int owned=gDualInput||gInput.active||gInput.queued||gOffhandHeld;
  combat_cancel(&gInput);gDualInput=0;
  if(owned){*(unsigned char*)((char*)cc+CC_ATTACKING_OFF)=(unsigned char)gPrimaryAttack;sync_player_attack(gLocalPlayer);}
 }
 else {
  gDualInput=1;
  /* AI NAV: a chord may arrive on the next input frame. Promote only during
     wind-up/charge, before any hit; restart the native phase with BOTH arms. */
  if(gBothButtonsMode==1&&!gDualStrike&&gInput.active&&gInput.held==3&&
     (st==4||st==5)&&!gStrikeHitConsumed){
   PtrABI pp,l,r;short lt=-1,rt=-1;void *inv=player_inventory(gLocalPlayer,&pp);
   if(slot_ptr(inv,SLOT_LEFT,&l)&&slot_ptr(inv,SLOT_RIGHT,&r)&&weapon_info(&l,&lt,0)&&weapon_info(&r,&rt,0)&&eligible_offhand_ptr(&l)&&(is_onehand(rt)||is_twohand(rt))){
    abort_strike(cc,"COMBAT CHORD: charge restarted for both hands.");
    gInput.queued=3;gInput.first=1;st=3;
   }
  }
  if(st==3)combat_repeat_ready(&gInput);
  if(!gInput.active&&st==3&&gInput.queued){
   int hand=combat_begin(&gInput);PtrABI pp;void *inv=player_inventory(gLocalPlayer,&pp);
   gDualStrike=0;
   if(gBothButtonsMode==1&&gInput.held==3){PtrABI right;short lt=-1,rt=-1;
    if(slot_ptr(inv,SLOT_LEFT,&gStrikeLeftWeapon)&&slot_ptr(inv,SLOT_RIGHT,&right)&&weapon_info(&gStrikeLeftWeapon,&lt,0)&&weapon_info(&right,&rt,0)&&eligible_offhand_ptr(&gStrikeLeftWeapon)&&(is_onehand(rt)||is_twohand(rt))){
     gDualStrike=1;hand=gInput.active=1;gInput.queued=0;
    }
   }
   if(!slot_ptr(inv,hand==2?SLOT_LEFT:SLOT_RIGHT,&gStrikeWeapon))combat_cancel(&gInput);
   else {gLeftSpeedRatio=1.f;if(hand==2){PtrABI right;if(slot_ptr(inv,SLOT_RIGHT,&right))gLeftSpeedRatio=weapon_speed(&gStrikeWeapon)/weapon_speed(&right);}
    if(gDualStrike){float ratio=weapon_speed(&gStrikeLeftWeapon)/weapon_speed(&gStrikeWeapon);gLeftSpeedRatio=ratio<1.f?ratio:1.f;}
    gStrikeAt=GetTickCount64();gStrikeFault=0;gStrikeHitConsumed=0;gOffhandStrikeActive=hand==2||gDualStrike;gOffhandPlayer=(hand==2||gDualStrike)?gLocalPlayer:0;
    if(gVerbose)log_line(gDualStrike?"COMBAT BEGIN: BOTH / paired native hits":hand==2?"COMBAT BEGIN: LEFT / RMB":"COMBAT BEGIN: RIGHT / LMB");}
  }
  if(gInput.active||st==3)*(unsigned char*)((char*)cc+CC_ATTACKING_OFF)=(unsigned char)combat_attack_pressed();
 }
 /* Release only after the real native charge segment reaches its end. Native
    updateWeaponState retains hit keys, ammo/magicka checks and Follow recovery.
    A failed getInfo never guesses timing or forces damage. */
 if(gLocalPlayer){
  if(gSecondaryAttack&&!player_secondary_attack_ready(gLocalPlayer))gSecondaryAttack=0;
  int handMode=parallelSpell?0:player_hand_mode(gLocalPlayer);
  int preparingLeft=gHandCycle.mode==2&&(gHandCycle.active==2||gHandCycle.active==3)&&gThrowWeaponRef&&(st==1||st==2);
  if(gHandCycle.mode!=handMode||(st<3&&!preparingLeft)||(gThrowWeaponRef&&!throw_weapon_unchanged()))finish_hand_cycle(cc,1);
  st=*(int*)((char*)cc+CC_UPPER_STATE_OFF);
  gHandCycle.mode=handMode;
  if(gHandCycle.active&&gHandCycle.started&&st==3)finish_hand_cycle(cc,0);
  unsigned handHeld=(gPrimaryAttack?1u:0u)|(gSecondaryAttack?2u:0u);
  if(!(handHeld&2))gThrowBlocked=0;
  if(handMode==2){PtrABI pp,left,right;void *iv=player_inventory(gLocalPlayer,&pp);
   if(!combat_throw_bridge_ready()||gThrowBlocked||!iv||!slot_ptr(iv,SLOT_LEFT,&left)||!eligible_thrown_ptr(&left))handHeld&=1;
   /* Pair mode is reserved for two actual type-11 stacks.  A melee right hand
      plus a left thrown item keeps the established single-left path. */
   if((handHeld&3u)==3u&&(!slot_ptr(iv,SLOT_RIGHT,&right)||!eligible_thrown_ptr(&right)))handHeld=2u;
  }
  if(handMode&&st==3&&GetTickCount64()>=gNextSpellAttempt){
   int wasActive=gHandCycle.active;combat_hand_choose(&gHandCycle,handHeld);
   if(!wasActive&&gHandCycle.mode==2&&(gHandCycle.active==2||gHandCycle.active==3)){PtrABI pp,left,right;void *iv=player_inventory(gLocalPlayer,&pp);
    if(iv&&slot_ptr(iv,SLOT_LEFT,&left)&&eligible_thrown_ptr(&left)){
     gThrowWeaponRef=left.mRef;gThrowInventory=iv;gThrowLeftVisible=1;
     if(gHandCycle.active==3&&slot_ptr(iv,SLOT_RIGHT,&right)&&eligible_thrown_ptr(&right)){
      gThrowPairActive=1;gThrowPairLaunched=0;gThrowPairLeftRef=left.mRef;gThrowPairRightRef=right.mRef;gThrowPairInventory=iv;
     }else if(gHandCycle.active==3)combat_hand_finish(&gHandCycle);
    }else combat_hand_finish(&gHandCycle);
   }
  }
  int requested=handMode?combat_hand_pressed(&gHandCycle,handHeld):
  dual?combat_attack_pressed():(gPrimaryAttack||gSecondaryAttack);
  float completion=0.f;int full=0;
  NativeString *current=(NativeString*)((char*)cc+CC_CURRENT_WEAPON_OFF);
  if(st==5&&gAnimGetInfoOriginal&&ns_data(current))
   full=gAnimGetInfoOriginal(anim,current,&completion,0)&&completion>=1.f;
  if(player_draws_spell(gLocalPlayer)&&GetTickCount64()<gNextSpellAttempt)requested=0;
  *(unsigned char*)((char*)cc+CC_ATTACKING_OFF)=(unsigned char)combat_repeat_pressed(requested,st,full);
 }
 if(gThrowRestorePending||(parallelSpell&&!mixedSpell))*(unsigned char*)((char*)cc+CC_ATTACKING_OFF)=0;
 /* Idle has two independent grips. During an attack only the non-striking
    hand keeps its ready pose; shield/spell/draw/death paths drop the overlay. */
 int ready=dual&&st>=3&&st<=8&&!gDualStrike?(gInput.active==1?2:gInput.active==2?3:1):0;
 PtrABI readyActor={0},readyLeft={0};void *readyInventory=player_inventory(gLocalPlayer,&readyActor);
 int leftPresent=readyInventory&&slot_ptr(readyInventory,SLOT_LEFT,&readyLeft);
 int leftThrown=leftPresent&&eligible_thrown_ptr(&readyLeft);
 combat_fp_publish(cc,anim,dual,leftThrown,readyInventory,leftPresent?&readyLeft:0);
 ready_pose(anim,ready);
 int hit=*(int*)((char*)cc+0xec);
 int throwReady=combat_throw_ready_enabled(anim,leftThrown,actor_draws_weapon(cc),st,hit,gInput.active,gHandCycle.mode,gHandCycle.active);
 throw_ready_pose(anim,throwReady);
 void *previousUpdateCC=gLocalUpdateCC;gLocalUpdateCC=cc;
 unsigned char result=combat_right_sheath_update54(cc,idle);
 gLocalUpdateCC=previousUpdateCC;
 combat_left_sheath_observe(anim,(const PtrABI*)((char*)cc+CC_PTR_OFF),*(int*)((char*)cc+CC_UPPER_STATE_OFF));
 if(gEnableOffhand&&gLocalPlayer){const PtrABI *actor=(const PtrABI*)((char*)cc+CC_PTR_OFF);combat_left_sheathed(anim,actor);}
 combat_spell_update(cc,parallelSpell);
 st=*(int*)((char*)cc+CC_UPPER_STATE_OFF);
 /* A failed spell attempt (no magicka/selection) does not lock the scheduler.
    Native Player reset sets the retry deadline; there is no extra cast event. */
 if(gThrowFault){
  log_line(gThrowFaultReason?gThrowFaultReason:"THROW: unknown stage");
  finish_hand_cycle(cc,1);gThrowBlocked=1;
  *(unsigned char*)((char*)cc+CC_ATTACKING_OFF)=0;
  if(st>=4&&st<=8)*(int*)((char*)cc+CC_UPPER_STATE_OFF)=3;
  log_line("THROW LEFT REFUSED: live bone hierarchy or cbthrowleft animation unavailable; release RMB to retry.");
 }else if(gHandCycle.active&&st==3)finish_hand_cycle(cc,0);
 else if(gHandCycle.mode==2&&gHandCycle.active&&st>=4&&st<=8)gHandCycle.started=1;
 if(gInput.active){
  if(gStrikeFault)abort_strike(cc,gStrikeFault==2?"COMBAT CANCEL: invalid weapon at hit; no fallback damage.":"COMBAT ERROR: cbleftattack unavailable; check Data Files/Animations/xbase_anim[.1st]/combat_left_wl.kf and [Game] use additional anim sources.");
  else if(gInput.started&&(st<=3||st==9)){if(gVerbose)log_line("COMBAT END: native Follow complete; hand unlocked.");restore_current_weapon();}
  else if(GetTickCount64()-gStrikeAt>30000&&!combat_attack_pressed())abort_strike(cc,"COMBAT TIMEOUT: released attack did not finish.");
  else if(!gInput.started&&GetTickCount64()-gStrikeAt>2000)abort_strike(cc,"COMBAT CANCEL: native controller did not accept attack.");
 }
 /* RC40: native update can finish Follow (8 -> 3) and the cleanup above
    releases active/paired input. Reconcile after BOTH operations. RC39's
    AfterRun handover alone was undone by the next pre-update stale state. */
 combat_ready_after_controller(cc,anim,dual,ready,throwReady,leftThrown);
 combat_fp_observe_live(cc,anim);
 if(gDualInput)sync_player_attack(gLocalPlayer);
 return result;
}
static void hook_npc_hit(void *self,const PtrABI *actor,float strength,int type){
 int local=actor&&actor->mRef==gControllerRef&&gGameplayThread==GetCurrentThreadId();
 if(!local&&gNpcHitOriginal){
  void*inv=0;int hand=combat_summon_hit81(actor,&inv);
  if(hand){void*oldInv=necroHitInventory81;int oldHand=necroHitHand81;
   necroHitInventory81=inv;necroHitHand81=hand;
   mark_attack(actor,hand,0,type==1?"slash":type==2?"thrust":"chop");
   combat_forge_hit(self,actor,strength,type);
   necroHitInventory81=oldInv;necroHitHand81=oldHand;return;
  }
 }
 if(local&&gDualStrike){
  if(gStrikeHitConsumed)return;
  if(gStrikeFault||!gInput.started||!strike_weapon_unchanged()||!player_dual_ready(gLocalPlayer)){gStrikeFault=2;return;}
  gStrikeHitConsumed=1;
  const char *kind=type==1?"slash":type==2?"thrust":"chop";
  gDualDamageHand=1;mark_attack(actor,1,1,kind);
  #ifdef BTW_COMBAT_FORGE_RUNTIME49_H
  combat_forge_hit(self,actor,strength,type);
#else
  if(gNpcHitOriginal)gNpcHitOriginal(self,actor,strength,type);
#endif
  /* There is only ONE native outbound Attack buffer. Flush the right result
     before calculating the left result, or the second result overwrites it. */
  if(!flush_attack_packet(actor)){gDualDamageHand=0;log_line("COMBAT BOTH: left hit skipped; right packet could not be flushed.");return;}
  if(!strike_weapon_unchanged()||!player_dual_ready(gLocalPlayer)){gDualDamageHand=0;return;}
  clear_second_hit_packet(actor);gDualDamageHand=2;
  if(btw_best_unlocked82(BTWSkills_BestAttackLevel82())){int best=combat_best_item82(&gStrikeLeftWeapon);if(best>=0)type=best;}
  kind=type==1?"slash":type==2?"thrust":"chop";mark_attack(actor,2,1,kind);
  #ifdef BTW_COMBAT_FORGE_RUNTIME49_H
  combat_forge_hit(self,actor,strength,type);
#else
  if(gNpcHitOriginal)gNpcHitOriginal(self,actor,strength,type);
#endif
  gDualDamageHand=0;
  if(gVerbose)log_line("COMBAT BOTH: native right+left hit attempts; separate packet results.");
  return;
 }
 int owned=local&&gInput.active==2&&gOffhandStrikeActive;
 if(owned){
  if(gStrikeHitConsumed){if(gVerbose)log_line("COMBAT HIT BLOCKED: duplicate left hit key.");return;}
  if(gStrikeFault||!gInput.started||!strike_weapon_unchanged()||!player_dual_ready(gLocalPlayer)){
   gStrikeFault=2;log_line("COMBAT HIT CANCELLED: left weapon/draw state changed before hit.");return;
  }
  gStrikeHitConsumed=1;
  mark_attack(actor,2,0,type==1?"slash":type==2?"thrust":"chop");
 }
 #ifdef BTW_COMBAT_FORGE_RUNTIME49_H
  combat_forge_hit(self,actor,strength,type);
#else
  if(gNpcHitOriginal)gNpcHitOriginal(self,actor,strength,type);
#endif
}
static int install_hit_hook(void){
 unsigned char *t=gHost+0x33d3d0u;
 gNpcHitOriginal=(NpcHitFn)make_trampoline(t,18);
 return gNpcHitOriginal&&patch_abs_jump(t,18,(void*)hook_npc_hit);
}

static int install_left_visibility_hook(void){
 unsigned char*t=gHost+0x6b090u;
 static const unsigned char sig[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20};
 if(!readable(t,sizeof(sig))||memcmp(t,sig,sizeof(sig)))return 0;
 gShowLeftOriginal=(void(*)(void*,unsigned char))make_trampoline(t,sizeof(sig));
 return gShowLeftOriginal&&patch_abs_jump(t,sizeof(sig),(void*)hook_show_left);
}
static int install_controller_hook(void){
 unsigned char *t=gHost+0x463320u;
 static const unsigned char sig[15]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20};
 if(!readable(t,15)||memcmp(t,sig,15))return 0;
 void *tr=make_trampoline(t,sizeof(sig));if(!tr)return 0;
 gWeaponUpdateOriginal=(unsigned char(*)(void*,void*))tr;
 if(patch_abs_jump(t,sizeof(sig),(void*)hook_weapon_update))return 1;
 gWeaponUpdateOriginal=0;VirtualFree(tr,0,0x8000u);return 0;
}
static int install_throw_pair_hook(void){
 /* WeaponAnimation::releaseArrow exact 18-byte prologue.  If another module
    owns the RVA, ordinary right throws stay native and pair mode is disabled. */
 unsigned char *t=gHost+0x726f0u;
 static const unsigned char sig[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x20,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
 if(!readable(t,sizeof(sig))||memcmp(t,sig,sizeof(sig))){log_line("THROW BOTH: releaseArrow signature unavailable; paired launch disabled.");return 1;}
 void *tr=make_trampoline(t,sizeof(sig));if(!tr){log_line("THROW BOTH: releaseArrow trampoline allocation failed; paired launch disabled.");return 1;}
 gThrowReleaseOriginal=(ThrowReleaseFn)tr;
 if(!patch_abs_jump(t,sizeof(sig),(void*)&hook_throw_release)){gThrowReleaseOriginal=0;log_line("THROW BOTH: releaseArrow patch refused; paired launch disabled.");return 1;}
 gStatus|=STATUS_THROW_PAIR;log_line("READY THROW BOTH: two native releaseArrow calls with independent right/left snapshots.");return 1;
}

/* Offhand animation integration.
   Moves the complete CharacterController state machine to cbleftattack, derived
   from the supplied multi-animation WeaponOneHand motion, for the duration of a left strike. This preserves charge strength,
   text-key Hit timing and the stock Npc::hit path. */
static char gLastAnimGroup[64],gLastAnimStart[64];
static void copy_small(char *dst,size_t cap,const char *src){size_t i=0;if(!cap)return;if(src){for(i=0;i+1<cap&&src[i];i++)dst[i]=src[i];}dst[i]=0;}
static int melee_attack_key(const char *s){return s&&(prefix(s,"chop ")||prefix(s,"slash ")||prefix(s,"thrust "));}
static int ranged_attack_key(const char *s){return s&&prefix(s,"shoot ");}
extern int BTWSkills_CriticalProfile68(const void*,int*,int*,int*);
static void combat_summon_speed68(void *anim,const char *group,const char *start,float *speedmult){
 if(!anim||!group||!start||!speedmult||!(*speedmult>0.f&&*speedmult<1000.f)||gGameplayThread!=GetCurrentThreadId()||!readable(anim,0xe0u+sizeof(PtrABI)))return;
 int attack=melee_attack_key(start)||ranged_attack_key(start); /* all native phases */
 if(!attack&&(!strcmp(group,"attack1")||!strcmp(group,"attack2")||!strcmp(group,"attack3")||!strcmp(group,"swimattack1")||!strcmp(group,"swimattack2")||!strcmp(group,"swimattack3")))attack=!strcmp(start,"start");
 if(!attack&&!strcmp(group,"spellcast"))attack=!strcmp(start,"self start")||!strcmp(start,"touch start")||!strcmp(start,"target start");
 if(!attack)return;int c=0,p=0,s=0;const PtrABI*actor=(const PtrABI*)((char*)anim+0xe0u);
 if(BTWSkills_CriticalProfile68(actor,&c,&p,&s)&&s>0&&s<=10)*speedmult*=1.f+(BTWBoss_Level83(actor)?.2f:.08f)*(float)s;
}
int BTWSkills_MeleeTempoNode(int classId);
static void apply_class_attack_speed(void *anim,const char *start,float *speedmult){
 if(!speedmult||!is_local_animation(anim)||!start||!gSkillsGetClass||!gSkillsGetNode)return;
 int cls=gSkillsGetClass(),node=BTWSkills_MeleeTempoNode(cls);
 if(node){if(!melee_attack_key(start))return;}
 else{
  if(!((cls==7&&ranged_attack_key(start))||(cls==8&&(melee_attack_key(start)||ranged_attack_key(start)))))return;
  node=2;
 }
 int level=gSkillsGetNode(cls,node);if(level>10)level=10;
 if(level>0)*speedmult*=1.f+.08f*(float)level;
}
static void hook_anim_play(void *anim,const NativeString *group,const void *priority,int blendMask,unsigned char autodisable,float speedmult,const NativeString *start,const NativeString *stop,float startpoint,size_t loops,unsigned char loopfallback){
 const char *g=ns_data(group),*key=ns_data(start);int local=is_local_animation(anim);
 blendMask=combat_throw_phase_mask(anim,g,local,blendMask);
 if(local)blendMask=combat_mixed_weapon_mask54(anim,g,blendMask);
 combat_summon_tag81(anim,key);
 combat_summon_speed68(anim,g,key,&speedmult);
 apply_class_attack_speed(anim,key,&speedmult);
 int attack=local&&(gInput.active||gPrimaryAttack)&&melee_attack_key(key)&&g&&strcmp(g,"shieldraise");
 const NativeString *actualGroup=group;int pairedThrowPlay=0;
 if(local&&gHandCycle.active&&gHandCycle.mode&&g&&key){
  if(gHandCycle.mode==1&&!strcmp(g,"spellcast")&&
     (prefix(key,"self ")||prefix(key,"touch ")||prefix(key,"target "))){
   /* Keep literal spellcast group: TES3MP handleTextKey requires that name
      for its native release. Mask only the selected arm plus torso. */
   gHandCycle.started=1;blendMask=combat_arm_mask(anim,gHandCycle.active==2,1);
  }else if(gHandCycle.mode==2&&ranged_attack_key(key)){
   if(gHandCycle.active==2){
    if(!begin_left_throw(anim)){gThrowFault=1;return;}
    actualGroup=(NativeString*)((char*)gLocalUpdateCC+CC_CURRENT_WEAPON_OFF);
    blendMask=combat_arm_mask(anim,1,1); /* FP is arm-only; TP keeps torso sway. */
   }else if(gHandCycle.active==3&&gThrowPairActive){
    /* Let the native controller play its right-hand clip.  The left visual
       layer is added immediately after that call; release is coordinated by
       hook_throw_release rather than by a second alternating input cycle. */
    pairedThrowPlay=1;blendMask=combat_arm_mask(anim,0,1);
   }else if(gHandCycle.active==1){
    blendMask=combat_throw_native_right_mask(anim,blendMask);
   }
   gHandCycle.started=1;
   if(gVerbose){log_line(gHandCycle.active==2?"THROW: left shoot phase accepted":"THROW: right shoot phase accepted");}
  }
 }
 if(attack){
  gInput.started=1;
  if(gInput.active==2||gDualStrike||gDualInput){
   if(!swap_current_weapon_to_left()){gStrikeFault=1;return;}
   actualGroup=(NativeString*)((char*)gPlayerController+CC_CURRENT_WEAPON_OFF);
   speedmult*=gLeftSpeedRatio;
   blendMask=gDualStrike?combat_dual_mask(anim):combat_arm_mask(anim,gInput.active==2,1); /* FP excludes torso/camera; TP keeps authored sway. */
   /* Preserve the whole native priority vector. Animation::play erases states
      with exactly equal priority; inventing left priority=8 leaves stale states. */
   gOffhandAnimSeen=1;
  }
 }
 if(attack)mark_attack((PtrABI*)((char*)gPlayerController+CC_PTR_OFF),gInput.active,gDualStrike,key);
 if(gRemoteRenderCC&&anim==*(void**)((char*)gRemoteRenderCC+CC_ANIM_OFF)&&melee_attack_key(key)){
  actualGroup=(NativeString*)((char*)gRemoteRenderCC+CC_CURRENT_WEAPON_OFF);
  blendMask=gRemoteRenderPaired?combat_dual_mask(anim):combat_arm_mask(anim,gRemoteRenderHand==2,1);
 }
 /* Apply after left/pair dispatch chose the actual group. In particular the
    native shield block lives outside the narrow updateWeaponState scope. */
 unsigned fpMode67=0u;
 if(combat_fp_live_mask_context67(anim,&fpMode67))blendMask=combat_fp_action_mask67(ns_data(actualGroup),blendMask,fpMode67,gCombatFPGaitScope54);
 if(gAnimPlayOriginal)gAnimPlayOriginal(anim,actualGroup,priority,blendMask,autodisable,speedmult,start,stop,startpoint,loops,loopfallback);
 if((local||gCombatFPGaitScope54)&&gAnimPlayOriginal&&gAnimGetInfoOriginal&&combat_fp_identity(anim)&&gAnimGetInfoOriginal(anim,actualGroup,0,0)){
  combat_mixed_gait_capture54(anim,actualGroup,start,stop);
  if(local)combat_solo_holster_play54(anim,ns_data(actualGroup),key,speedmult);
 }
 /* The accepted START is cosmetic only: hit/fatigue/inventory stay at the
    existing native impact. Charge/min/max/follow never restart this layer. */
 if(local&&gAnimPlayOriginal&&gAnimGetInfoOriginal)
  combat_forge_play53((const PtrABI*)((char*)gPlayerController+CC_PTR_OFF),key,
   gDualStrike?3u:gInput.active==2?2u:1u,gAnimGetInfoOriginal(anim,actualGroup,0,0));
 if(!local&&readable(anim,0xf8)&&gAnimGetInfoOriginal){
  const PtrABI*a=(const PtrABI*)((char*)anim+0xe0);if(BTWBoss_Level83(a)){
   NecroAI81*s=necro_state81(a,0);int hand=s&&s->hand?(int)s->hand:gRemoteRenderHand==2?2:1;
   combat_forge_play53(a,key,hand==2?2u:1u,gAnimGetInfoOriginal(anim,actualGroup,0,0));
   if(g&&!strcmp(g,"shield")&&left_armor_info(actor_inventory(a),0))forge_event49(a,2,0,1);
  }
 }
 if(local&&pairedThrowPlay&&gThrowPairActive){
  if(!combat_throw_left_attachment_set(anim,1)){
   gThrowFault=1;gThrowFaultReason=combat_throw_attachment_reason();
  }else{
   NativeString leftGroup,leftStart,leftStop;const char *leftKey,*leftStopKey;
   int phase=combat_throw_phase(key,ns_data(stop),speedmult);
   if(!combat_throw_visual_keys((unsigned)phase,&leftKey,&leftStopKey)){gThrowFault=1;return;}
   gThrowPairVisualPhase=(unsigned)phase;
   ns_make_sso(&leftGroup,"cbthrowvis");
   ns_borrow_c(&leftStart,leftKey);ns_borrow_c(&leftStop,leftStopKey);
   int leftPriority[4]={1,7,8,0};gThrowPairSide=1;
   gAnimPlayOriginal(anim,&leftGroup,leftPriority,combat_arm_mask(anim,1,1),autodisable,speedmult,&leftStart,&leftStop,startpoint,loops,loopfallback);
   gThrowPairSide=0;
   if(!gAnimGetInfoOriginal(anim,&leftGroup,0,0)){gThrowFault=1;gThrowFaultReason="THROW BOTH: left animation layer was not loaded";}
  }
 }
 if(local&&gHandCycle.mode==2&&(gHandCycle.active==2||gHandCycle.active==3)&&!gThrowFault)
  mark_throw_transition((const PtrABI*)((char*)gPlayerController+CC_PTR_OFF),2,gHandCycle.active==3,speedmult,key,ns_data(stop),startpoint);
 if(local&&gThrowSwapped&&ranged_attack_key(key)&&!gAnimGetInfoOriginal(anim,actualGroup,0,0)){gThrowFault=1;gThrowFaultReason="THROW: cbthrowleft phase not loaded by Animation::play; inspect Data Files and additional sources setting.";}
 if(attack&&(gInput.active==2||gDualStrike||gDualInput)&&!gAnimGetInfoOriginal(anim,actualGroup,0,0))gStrikeFault=1;
 if(local&&g&&key){copy_small(gLastAnimGroup,sizeof(gLastAnimGroup),ns_data(actualGroup));copy_small(gLastAnimStart,sizeof(gLastAnimStart),key);
  if(attack&&gVerbose){char b[240];_snprintf(b,sizeof(b),"COMBAT ANIM: hand=%d group=%s key=%s mask=%d",gInput.active,ns_data(actualGroup),key,blendMask);b[sizeof(b)-1]=0;log_line(b);}}
}
static int install_classifier_hooks(void){
 unsigned char *b=gHost+RVA_CLASSIFY_BROAD,*f=gHost+RVA_CLASSIFY_FIREMODE;static const unsigned char bp[15]={0x48,0x89,0x74,0x24,0x10,0x57,0x48,0x83,0xec,0x20,0x48,0x83,0x79,0x18,0x0f};
 if(!readable(b,sizeof(bp))||memcmp(b,bp,sizeof(bp))||!readable(f,sizeof(bp))||memcmp(f,bp,sizeof(bp))){log_line("REFUSED DWR: classifier signatures mismatch.");return 0;}
 void *tr=make_trampoline(b,sizeof(bp));if(!tr)return 0;gBroadOriginalRaw=tr;if(!patch_abs_jump(b,sizeof(bp),(void*)&hook_broad_classifier))return 0;if(!patch_abs_jump(f,sizeof(bp),(void*)&hook_firemode_classifier))return 0;
 gStatus|=STATUS_DWR_CLASSIFIER;log_line("READY DWR: legacy fire-mode classifier replaced by strict dwr_ prefix; broad firearm path extended with dwr_.");return 1;
}
static int install_fov_patch(void){
 if(!gEnableAimZoom)return 1;unsigned char *br=gHost+RVA_FOV_BRANCH;static const unsigned char expect[2]={0x74,0x4f};unsigned char nops[2]={0x90,0x90};uint32_t *factor=(uint32_t*)(gHost+RVA_FOV_GENERIC_FACTOR);
 if(!readable(br,2)||memcmp(br,expect,2)||!readable(factor,4)||*factor!=0x3f59999au){log_line("REFUSED FOV: camera signature/0.85 factor mismatch.");return 0;}
 if(gAimFovPercent<30)gAimFovPercent=30;if(gAimFovPercent>90)gAimFovPercent=90;float fv=(float)gAimFovPercent/100.0f;uint32_t v=0;memcpy(&v,&fv,4);
 if(!patch_bytes(br,nops,2))return 0;if(!patch_bytes(factor,&v,4))return 0;gStatus|=STATUS_FOV;char b[180];_snprintf(b,sizeof(b),"READY FOV: Aim enabled for ordinary WEAP; FOV factor=%d%% (smaller = stronger zoom).",gAimFovPercent);b[sizeof(b)-1]=0;log_line(b);return 1;
}
static int install_equipment_hooks(void){
 unsigned char *s=gHost+RVA_WEAPON_SLOTS,*c=gHost+RVA_WEAPON_CANEQUIP;static const unsigned char sp[20]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x48,0x89,0x7c,0x24,0x18,0x55,0x41,0x56,0x41,0x57};static const unsigned char cp[20]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20};
 static const unsigned char actionCall[]={0xff,0x90,0xe0,0x01,0x00,0x00};
 static const unsigned char equipCall[]={0xff,0xd3};
 const unsigned char *action=gHost+RVA_ACTION_EQUIP_SLOTS_RETURN-sizeof(actionCall);
 const unsigned char *equip=gHost+RVA_INV_EQUIP_SLOTS_RETURN-sizeof(equipCall);
 if(!readable(s,sizeof(sp))||memcmp(s,sp,sizeof(sp))||!readable(c,sizeof(cp))||memcmp(c,cp,sizeof(cp))||
    !readable(action,sizeof(actionCall))||memcmp(action,actionCall,sizeof(actionCall))||
    !readable(equip,sizeof(equipCall))||memcmp(equip,equipCall,sizeof(equipCall))){
  log_line("REFUSED OFFHAND EQUIP: Weapon/ActionEquip signatures mismatch.");return 0;
 }
 void *ts=make_trampoline(s,sizeof(sp)),*tc=make_trampoline(c,sizeof(cp));if(!ts||!tc)return 0;gWeaponSlotsOriginalRaw=ts;gWeaponCanEquipOriginalRaw=tc;if(!patch_abs_jump(s,sizeof(sp),(void*)&hook_weapon_slots)||!patch_abs_jump(c,sizeof(cp),(void*)&hook_weapon_canequip))return 0;
 gStatus|=STATUS_OFFHAND_EQUIP;log_line("READY OFFHAND EQUIP: Spellforge light/heavy pair policy enabled.");return 1;
}
static int install_runtime_hooks(void){
 if(!gEnableOffhand&&!gEnableShieldBlock)return 1;unsigned char *gs=gHost+RVA_INV_GETSLOT,*aim=gHost+RVA_PLAYER_SET_AIM,*atk=gHost+RVA_PLAYER_SET_ATTACK,*ccatk=gHost+RVA_CC_SET_ATTACK;
 static const unsigned char gp[14]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xda,0xe8,0x22,0xfb,0xff,0xff};static const unsigned char ap[6]={0x88,0x91,0xca,0x04,0x00,0x00};static const unsigned char tp[6]={0x88,0x91,0xc8,0x04,0x00,0x00};static const unsigned char cp[7]={0x88,0x91,0xd0,0x01,0x00,0x00,0xc3};
 if(!readable(gs,sizeof(gp))||memcmp(gs,gp,sizeof(gp))||!readable(aim,6)||memcmp(aim,ap,6)||!readable(atk,6)||memcmp(atk,tp,6)||!readable(ccatk,7)||memcmp(ccatk,cp,7)){log_line("REFUSED COMBAT RUNTIME: getSlot/Player/CharacterController setter signatures mismatch.");return 0;}
 if(gEnableOffhand&& !patch_abs_jump(gs,sizeof(gp),(void*)&hook_getslot))return 0;if(!patch_small_to_relay(aim,6,(void*)&hook_player_set_aim))return 0;if(!patch_small_to_relay(atk,6,(void*)&hook_player_set_attack))return 0;if(!patch_small_to_relay(ccatk,7,(void*)&hook_cc_set_attack))return 0;
 gStatus|=STATUS_OFFHAND_RUNTIME;if(gEnableShieldBlock)gStatus|=STATUS_SHIELD_BLOCK;log_line("READY COMBAT RUNTIME: shield RMB block restored; offhand strike context is latched through Hit/Follow and redirects stock hit mechanics to CarriedLeft.");return 1;
}
static int install_animation_observer(void){
 if(!gEnableAnimationObserver)return 1;unsigned char *t=gHost+RVA_ANIM_PLAY,*gi=gHost+RVA_ANIM_GETINFO;
 static const unsigned char pro[18]={0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0x6c,0x24,0xd8};
 static const unsigned char gip[20]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20};
 if(!readable(gi,sizeof(gip))||memcmp(gi,gip,sizeof(gip))){log_line("REFUSED ANIM: Animation::getInfo signature mismatch.");return 0;}
 gAnimGetInfoOriginal=(AnimGetInfoFn)gi; /* read-only; cleanup is post-update */
 if(readable(t,sizeof(pro))&&!memcmp(t,pro,sizeof(pro))){
  void *tr=make_trampoline(t,sizeof(pro));if(!tr)return 0;
  gAnimPlayOriginal=(AnimPlayFn)tr;
  if(!patch_abs_jump(t,sizeof(pro),(void*)&hook_anim_play)){
   gAnimPlayOriginal=0;VirtualFree(tr,0,0x8000u);return 0;
  }
  gStatus|=STATUS_ANIM_OBSERVER;log_line("READY ANIM: Animation::play offhand layer installed; getInfo remains native.");return 1;
 }
 if(readable(t,14)&&t[0]==0xff&&t[1]==0x25&&t[2]==0&&t[3]==0&&t[4]==0&&t[5]==0){void *existing=*(void**)(t+6);if(!existing||!readable(existing,1)){log_line("REFUSED ANIM: existing jump target invalid.");return 0;}gAnimPlayOriginal=(AnimPlayFn)existing;if(!patch_abs_jump(t,18,(void*)&hook_anim_play))return 0;gStatus|=(STATUS_ANIM_OBSERVER|STATUS_ANIM_CHAINED);log_line("READY ANIM: chained after BTWSkills Animation::play; getInfo remains native.");return 1;}
 log_line("REFUSED ANIM: Animation::play is neither pristine nor compatible chained hook.");return 0;
}
static void patch_legacy_text(void){
 /* Same-size-or-shorter in-memory cosmetic correction. Raw RVA resolved from the exact binary. */
 unsigned char *p=gHost+0x7a1ca8u;const char *old="You must have a rifle equipped.";const char *nw="You must have a DWR weapon.";size_t oldn=strlen(old)+1,n=strlen(nw)+1;if(readable(p,oldn)&&!memcmp(p,old,oldn)){DWORD prot=0,tmp=0;if(VirtualProtect(p,oldn,PAGE_EXECUTE_READWRITE,&prot)){memset(p,0,oldn);memcpy(p,nw,n);VirtualProtect(p,oldn,prot,&tmp);}}
}

BTW_MODULE_API unsigned int BTWCombat_GetVersion(void){return VERSION;}
BTW_MODULE_API unsigned int BTWCombat_GetBuild(void){return 0x00020212u;}
BTW_MODULE_API int BTWCombat_IsInstalled(void){return gInstalled?1:0;}
BTW_MODULE_API unsigned int BTWCombat_GetStatusFlags(void){return (unsigned int)gStatus;}
BTW_MODULE_API int BTWCombat_IsOffhandActive(void){return (gOffhandHeld||gOffhandStrikeActive)?1:0;}
BTW_MODULE_API int BTWCombat_IsDwrId(const char *id){return prefix(id,"dwr_")?1:0;}
BTW_MODULE_API const char *BTWCombat_GetLastAnimationGroup(void){return gLastAnimGroup;}
BTW_MODULE_API const char *BTWCombat_GetLastAnimationStart(void){return gLastAnimStart;}

static void make_paths(void){wchar_t p[MAX_PATH];DWORD n=GetModuleFileNameW(0,p,MAX_PATH);if(!n||n>=MAX_PATH){gLogPath[0]=gIniPath[0]=0;return;}wchar_t *s=wcsrchr(p,L'\\');if(!s||s-p>MAX_PATH-12){gLogPath[0]=gIniPath[0]=0;return;}*(s+1)=0;wcscpy(gLogPath,L"NUL");wcscpy(gIniPath,p);wcscat(gIniPath,L"BTWCore.ini");}

/* The engine loads KF through VFS, not LoadLibrary. A loose-file check is only
   diagnostic: other configured data roots can legitimately supply the group. */
static void diagnose_animation_files(void){
 const wchar_t *suffixes[]={L"Data Files\\Animations\\xbase_anim\\combat_left_wl.kf",L"Data Files\\Animations\\xbase_anim.1st\\combat_left_wl.kf"};
 wchar_t base[MAX_PATH];DWORD n=GetModuleFileNameW(0,base,MAX_PATH);
 if(!n||n>=MAX_PATH)return;
 wchar_t *slash=wcsrchr(base,L'\\');if(!slash)return;*(slash+1)=0;
 for(unsigned i=0;i<2;i++){
  wchar_t path[MAX_PATH];if(wcslen(base)+wcslen(suffixes[i])>=MAX_PATH)continue;
  wcscpy(path,base);wcscat(path,suffixes[i]);
  HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
  if(f!=INVALID_HANDLE_VALUE){CloseHandle(f);log_line(i?"KF FILE OK: Data Files/Animations/xbase_anim.1st/combat_left_wl.kf":"KF FILE OK: Data Files/Animations/xbase_anim/combat_left_wl.kf");}
  else log_line(i?"KF FILE NOT FOUND: first-person WL; check Data Files/Animations or another configured data root.":"KF FILE NOT FOUND: third-person WL; check Data Files/Animations or another configured data root.");
 }
 log_line("KF ENGINE: group=cbleftattack; requires [Game] use additional anim sources=true and Data Files in the VFS. File presence alone does not prove loading.");
}

/* 0=not started, 1=initializing, 2=ready, -1=failed.
   BTWSkills 2.1.3 calls BTWCombat_Initialize synchronously after its own hooks,
   so no Interlocked* WinAPI imports are used. */
static volatile LONG gInitState=0;

int BTWSkills_GuardStats216(const void*);
static void combat_guard_ambient216(float *health,const float *requested,const void *stats,unsigned char allowOverMax){
 float current=*requested;
 /* Native setCurrent would clamp a lethal hit into zero before setHealth.
    Read the original loss here so mitigation also works at low health. */
 float before=health[3];
 if(current<before&&GetCurrentThreadId()==gGameplayThread){
  int rank=BTWSkills_GuardStats216(stats);
  if(rank>0)current=before-sf_guard_health216(before-current,rank);
 }
 ((void(*)(float*,const float*,unsigned char,unsigned char))(gHost+0x366c50u))(health,&current,0,allowOverMax);
}
static int combat_install_guard_ambient216(void){
 /* World::hurtStandingActors / hurtCollidingActors, applyElementalShields,
    and Actors' drowning path. Each call stores a copied DynamicStat. */
 static const struct { unsigned rva,n,stats; unsigned char code[18]; } sites[]={
  {0x26b320u,16,6,{0x45,0x33,0xc0,0x48,0x8d,0x55,0x8f,0x48,0x8d,0x4d,0xaf,0xe8,0x20,0xb9,0x0f,0}},
  {0x26b770u,16,6,{0x45,0x33,0xc0,0x48,0x8d,0x55,0x8f,0x48,0x8d,0x4d,0xaf,0xe8,0xd0,0xb4,0x0f,0}},
  {0x399904u,18,7,{0x45,0x33,0xc0,0x48,0x8d,0x54,0x24,0x40,0x48,0x8d,0x4c,0x24,0x68,0xe8,0x3a,0xd3,0xfc,0xff}},
  {0x3b7160u,18,6,{0x45,0x33,0xc0,0x48,0x8d,0x54,0x24,0x40,0x48,0x8d,0x4c,0x24,0x60,0xe8,0xde,0xfa,0xfa,0xff}}
 };
 unsigned char patched[4][18];
 for(unsigned i=0;i<4;i++){
  const unsigned char *target=gHost+sites[i].rva;
  if(!readable(target,sites[i].n)||memcmp(target,sites[i].code,sites[i].n))return 0;
 }
 unsigned char *relay=alloc_relay_near(gHost+sites[0].rva,(void*)combat_guard_ambient216);
 if(!relay)return 0;
 for(unsigned i=0;i<4;i++){
  intptr_t displacement=(intptr_t)relay-(intptr_t)(gHost+sites[i].rva+sites[i].n);
  if(displacement<(-2147483647LL-1LL)||displacement>2147483647LL){VirtualFree(relay,0,0x8000u);return 0;}
  memcpy(patched[i],sites[i].code,sites[i].n);
  patched[i][0]=0x4d;patched[i][1]=0x8b;patched[i][2]=(unsigned char)(0xc0u+sites[i].stats); /* mov r8, r14/r15 */
  int32_t relative=(int32_t)displacement;memcpy(patched[i]+sites[i].n-4,&relative,sizeof(relative));
 }
 for(unsigned i=0;i<4;i++){
  if(patch_bytes(gHost+sites[i].rva,patched[i],sites[i].n))continue;
  int restored=1;
  while(i){--i;restored=patch_bytes(gHost+sites[i].rva,sites[i].code,sites[i].n)&&restored;}
  if(restored)VirtualFree(relay,0,0x8000u);
  return 0;
 }
 return 1;
}

static int (*combatEnchantOriginal215)(float,const PtrABI*);
static int combat_enchant_cost215(float base,const PtrABI*caster){
 int cost=combatEnchantOriginal215(base,caster);
 int rank=BTWSkills_LocalRank205(caster,6,9);
 if(rank>=10)return 0;
 if(rank<=0||cost<=1)return cost;
 /* Each rank keeps 80 percent of the previous cost. The final rank has no
    engine minimum because it is applied after the native cost calculation. */
 float factor=1.f;for(int i=0;i<rank;i++)factor*=.8f;
 int reduced=(int)(cost*factor+.5f);return reduced>0?reduced:1;
}
static int combat_install_enchant215(void){
 static const unsigned char sig[]={0x48,0x83,0xec,0x58,0x48,0x8b,0x0a,0x0f,0x29,0x74,0x24,0x40,0x0f,0x28,0xf0};
 unsigned char *target=gHost+0x3bf810u;
 if(!readable(target,sizeof(sig))||memcmp(target,sig,sizeof(sig)))return 0;
 void *tr=make_trampoline(target,sizeof(sig));if(!tr)return 0;
 combatEnchantOriginal215=(int(*)(float,const PtrABI*))tr;
 if(patch_abs_jump(target,sizeof(sig),(void*)combat_enchant_cost215))return 1;
 combatEnchantOriginal215=0;VirtualFree(tr,0,0x8000u);return 0;
}
static int combat_preflight(void){
 static const unsigned char leftSig[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20};
 if(!readable(gHost+0x6b090u,sizeof(leftSig))||memcmp(gHost+0x6b090u,leftSig,sizeof(leftSig)))return 0;

 struct Check { unsigned rva; const char *bytes; unsigned n; };
 static const struct Check checks[]={
  {0x2a96a0u,"\x48\x89\x5c\x24\x08\x48\x89\x74\x24\x10\x48\x89\x7c\x24\x18",15},
  {0x40fa70u,"\x40\x53\x48\x83\xec\x40",6},
  {0x40f260u,"\x40\x53\x48\x83\xec\x40",6},
  {0x4108cbu,"\xe8\xe0\x95\xe9\xff",5},
  {0x60a465u,"\xc6\x43\x08\x94",4},
  {0x33d3d0u,"\x48\x8b\xc4\x48\x89\x58\x20\x55\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57",18},
  {0x45c0f0u,"\x88\x91\xd0\x01\x00\x00\xc3",7},
  {0x463320u,"\x48\x89\x5c\x24\x10\x48\x89\x74\x24\x18\x48\x89\x7c\x24\x20",15},
  {0x29fae0u,"\x88\x91\xca\x04\x00\x00",6},
  {0x29faf0u,"\x88\x91\xc8\x04\x00\x00",6},
  {0x2a9eb0u,"\x40\x53\x48\x83\xec\x20\x48\x8b\xda\xe8\x22\xfb\xff\xff",14},
  {0x3be8f0u,"\x48\x89\x74\x24\x10\x57\x48\x83\xec\x20\x48\x83\x79\x18\x0f",15},
  {0x3be9f0u,"\x48\x89\x74\x24\x10\x57\x48\x83\xec\x20\x48\x83\x79\x18\x0f",15},
  {0x340fe0u,"\x48\x89\x5c\x24\x08\x48\x89\x74\x24\x10\x48\x89\x7c\x24\x18\x55\x41\x56\x41\x57",20},
  {0x340a90u,"\x48\x89\x5c\x24\x08\x48\x89\x6c\x24\x10\x48\x89\x74\x24\x18\x48\x89\x7c\x24\x20",20},
  {0x04d590u,"\x48\x89\x5c\x24\x08\x48\x89\x6c\x24\x10\x48\x89\x74\x24\x18\x48\x89\x7c\x24\x20",20},
  {0x04d3f0u,"\x48\x89\x5c\x24\x10\x48\x89\x6c\x24\x18\x48\x89\x74\x24\x20",15},
  {0x465111u,"\x41\x80\xbe\xd0\x01\x00\x00\x00",8}
 };
 for(unsigned i=0;i<sizeof(checks)/sizeof(checks[0]);i++){
  const struct Check *c=&checks[i];if(!readable(gHost+c->rva,c->n)||memcmp(gHost+c->rva,c->bytes,c->n)){
   log_hex_status("COMBAT REFUSED before patching: incompatible/occupied RVA=",c->rva);return 0;}
 }
 unsigned char *a=gHost+RVA_ANIM_PLAY;
 static const unsigned char sig[]={0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0x6c,0x24,0xd8};
 if(!readable(a,18))return 0;
 if(memcmp(a,sig,18)&&(memcmp(a,"\xff\x25\x00\x00\x00\x00",6)||!readable(*(void**)(a+6),1)))return 0;
 if(gEnableAimZoom&&(!readable(gHost+RVA_FOV_BRANCH,2)||memcmp(gHost+RVA_FOV_BRANCH,"\x74\x4f",2)||!readable(gHost+RVA_FOV_GENERIC_FACTOR,4)||*(uint32_t*)(gHost+RVA_FOV_GENERIC_FACTOR)!=0x3f59999au))return 0;
 return 1;
}

BTW_MODULE_API int BTWCombat_Initialize(void){
 LONG expected=0;
 if(!__atomic_compare_exchange_n(&gInitState,&expected,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return expected==2;
 make_paths();log_line("BOOT: Combat 2.2.10 RC12.34; repaired non-empty FP/TP KF pipeline + Kuznets two-handed unlock + RMB shield/LMB attack; kick removed.");
 diagnose_animation_files();
 gHost=(unsigned char*)GetModuleHandleW(0);if(!gHost){log_line("REFUSED: host module unavailable.");gInitState=-1;return 0;}
 log_line("HOST CHECK: core validates EXE hash; Combat preflights every target before patching.");
 /* STATUS_HASH_OK compatibility bit means preflight succeeded in standalone Combat. */
 gVerbose=GetPrivateProfileIntW(L"BTWCombat",L"Verbose",1,gIniPath);
 gEnableAnimationObserver=1; /* required for offhand, not a diagnostic option */
 gBothButtonsMode=GetPrivateProfileIntW(L"BTWCombat",L"BothButtonsMode",1,gIniPath)==1;
 gNetEnabled=GetPrivateProfileIntW(L"BTWCombat",L"NetSync",1,gIniPath)!=0;
 gEnableOffhand=GetPrivateProfileIntW(L"BTWCombat",L"Offhand",1,gIniPath);
 gEnableAimZoom=GetPrivateProfileIntW(L"BTWCombat",L"AimZoom",1,gIniPath);
 gAimFovPercent=GetPrivateProfileIntW(L"BTWCombat",L"AimFovPercent",55,gIniPath);
 gEnableShieldBlock=GetPrivateProfileIntW(L"BTWCombat",L"ShieldBlock",1,gIniPath);
 gEnableMixedSpell=GetPrivateProfileIntW(L"BTWCombat",L"MixedSpellWeapon",1,gIniPath)!=0;
 gEnableMixedTwoHand=GetPrivateProfileIntW(L"BTWCombat",L"MixedSpellTwoHanded",1,gIniPath)!=0;
 if(!combat_preflight()){gInitState=-1;log_line("COMBAT REFUSED: preflight failed; module applied no patches.");return 0;}
 gStatus|=STATUS_HASH_OK;resolve_skill_bridge();
 if(combat_throw_attachment_init())log_line("THROW LEFT SCENE PREFLIGHT: scene API passed; per-attack live bone and animation checks required.");
 else log_line("THROW LEFT UNAVAILABLE: scene graph API preflight failed; right throw remains native.");
 int ok=1;
 if(!install_classifier_hooks())ok=0;
 if(ok&&!install_fov_patch())ok=0;
 if(ok&&!install_equipment_hooks())ok=0;
 if(ok&&!combat_install_loadout_hook())ok=0;
 if(ok&&!install_runtime_hooks())ok=0;
 if(ok&&!install_animation_observer())ok=0;
 if(ok&&!install_controller_hook())ok=0;
 /* Optional visual route. A signature/resource mismatch preserves RC40 ready
    rendering; combat/native hits remain installed and unchanged. */
 if(ok)combat_fp_install_locomotion();
 if(ok&&!install_throw_pair_hook())ok=0;
 if(ok&&!install_hit_hook())ok=0;
 if(ok&&!combat_summon_install81())ok=0;
 if(ok&&!combat_best_install82())ok=0;
 if(ok&&!boss_combat_install83())ok=0;
 if(ok&&!boss_resources_install84())ok=0;
 if(ok&&!combat_install_durability191())log_line("DURABILITY191: signature check failed; native wear retained.");
 if(ok&&!npc_shield_install85())ok=0;
 if(ok&&!critical_install68())ok=0;
 if(ok&&!critical_resistance_install205())log_line("Skills: weapon resistance call sites differ; using native resistance.");
 if(ok&&!shield_install68())ok=0;
 if(ok&&!dodge_install77())ok=0;
 if(ok&&!container_install78())ok=0;
 if(ok&&!potion_install120())ok=0;
 if(ok&&!arrow_damage_install87())log_line("ARROW87: native projectile ABI refused; conversion disabled.");
 if(ok)smith_install102();
 if(ok&&!combat_forge_install())log_line("SPELLFORGE49: native ABI mismatch; new skills refused, existing combat retained.");
 if(ok&&!install_left_visibility_hook())ok=0;
 if(ok&&!combat_throw_bridge_init())ok=0;
 if(ok&&!combat_right_sheath_install54())ok=0;
 if(ok&&!combat_install_enchant215())log_line("Enchant cost: native signature unavailable.");
 if(ok&&!combat_install_guard_ambient216())log_line("Guardian ambient damage: native signature unavailable.");
#ifdef BTW_CORE_PRIVATE
 if(ok&&!finisher_install231())log_line("Finisher231: unsupported native contact boundary.");
 if(ok&&!parry_install228())log_line("Parry228: unsupported native contact boundary.");
 if(ok&&!movement_install228())log_line("Movement228: unsupported controller boundaries.");
#endif
 if(ok){patch_legacy_text();gInstalled=1;gInitState=2;log_hex_status("READY: Combat 2.2.10 RC12.34 status=",(unsigned long)gStatus);return 1;}
 log_line("PARTIAL/REFUSED: initialization stopped after a failed safety check.");gInitState=-1;return 0;
}

BTW_MODULE_API int BTWCombat_Shutdown(void){
 /* Runtime unhooking is intentionally unsupported: restoring chained hooks while BTWSkills and
    game threads are live is less safe than keeping the module loaded until process exit. */
 return 0;
}


#ifndef BTW_COMBAT_EMBEDDED
BOOL WINAPI DllMain(HINSTANCE self,DWORD reason,LPVOID reserved){(void)reserved;if(reason==DLL_PROCESS_ATTACH)DisableThreadLibraryCalls(self);return TRUE;}
#endif
