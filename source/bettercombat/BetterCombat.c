#include "../integration/module_api.h"
#include "win_min.h"
#ifndef BTW_BETTERCOMBAT_EMBEDDED
int _fltused=0;
#endif

#define BC_VERSION 0x00040400u
#define BC_BUILD 9u
#define RVA_SPAWN_BLOOD 0x271f70u
#define RVA_SPAWN_EFFECT 0x2728c0u
#define RVA_STRING_ASSIGN 0x03da10u
#define RVA_STRING_DESTROY 0x03d670u
#define RVA_ENGINE_FRAME 0x430f20u
#define RVA_MAIN_FRAME 0x46e5c0u
#define RVA_MAIN_FRAME_CALL 0x43108au
#define RVA_SET_HEALTH 0x368e60u
#define RVA_SET_DYNAMIC 0x368d20u
#define RVA_MAIN_RELAY 0xa66c80u
#define RVA_ENV_GET 0x3c87c0u
#define RVA_ENV_GET_WORLD 0x08bf70u
#define RVA_PTR_GET_REFDATA 0x2ad490u
#define RVA_NPC_GETHIT_CALL 0x33d7bcu
#define RVA_NPC_GETHIT_RELAY 0xa66ca0u
#define RVA_FORCE_ADDITIONAL_ANIMS 0x04983au
#define RVA_FORCE_ADDITIONAL_BRANCH 0x049841u
#define WORLD_VTBL_GETHITCONTACT_OFF 0x268u
#define WORLD_VTBL_QUEUEMOVEMENT_OFF 0x2d8u
#define PICKUP_PAT_VTABLE_RVA 0x7d7e78u
#define PICKUP_PAT_POS_X_OFF 0xf0u
#define PICKUP_PAT_POS_Y_OFF 0xf4u
#define PICKUP_PAT_POS_Z_OFF 0xf8u
#define PICKUP_PAT_MIN_SIZE 0x130u
#define SPAWN_BLOOD_STOLEN 21u
#define ENGINE_FRAME_STOLEN 15u
#define SET_HEALTH_STOLEN 14u

#define BC_STATUS_HOST_OK       0x00000001u
#define BC_STATUS_RESOURCES_OK  0x00000002u
#define BC_STATUS_HOOKED        0x00000004u
#define BC_STATUS_SOUND_OK      0x00000008u
#define BC_STATUS_ACTIVE        0x00000010u
#define BC_STATUS_SLOWMO        0x00000020u
#define BC_STATUS_NET_BYPASS    0x00000040u
#define BC_STATUS_POSTFX_HOOKED 0x00000080u
#define BC_STATUS_POSTFX_READY  0x00000100u
#define BC_STATUS_SHAKE         0x00000200u
#define BC_STATUS_FLASH         0x00000400u
#define BC_STATUS_IMPACT_EXT    0x00001000u
#define BC_STATUS_HITREACT_RES  0x00002000u
#define BC_STATUS_WORLD_HOOKS   0x00004000u
#define BC_STATUS_LOOSE_FLIGHT  0x00008000u
#define BC_STATUS_IMPALE_AUTO   0x00010000u
#define BC_STATUS_HITREACT_AUTO 0x00020000u
#define BC_STATUS_PICKUP_CLONE  0x00080000u
#define BC_STATUS_IMPALE_CALL   0x00100000u
#define BC_STATUS_DEATH_HOOK    0x00200000u
#define BC_STATUS_DEATH_ASSETS  0x00400000u
#define BC_STATUS_DEATH_FADE   0x00800000u
#define BC_STATUS_MAGIC_CAUSE  0x01000000u

#define MAX_MODELS 8
#define ENCOUNTER_MEMORY_MS 5000ull
#define LONG_ENCOUNTER_MS 20000ull
#define KILL_CORRELATION_MS 40ull

/* Local lethal-hit timing. Networking continues to use real frame time. */
#define SMALL_SLOWMO_CHANCE_PCT 25u
#define SMALL_SLOWMO_SCALE 0.30f
#define SMALL_SLOWMO_DURATION_MS 1000ull
#define BIG_SLOWMO_SCALE 0.20f
#define BIG_SLOWMO_DURATION_MS 2000ull
#define SLOW_IN_FRAC 0.04f
#define SLOW_HOLD_FRAC 0.30f
#define SLOW_OUT_FRAC 0.66f

typedef struct { union { char small[16]; char *heap; } data; uint64_t size,capacity; } NativeString;
typedef struct { void *mRef; void *mCell; void *mContainerStore; } PtrABI;
typedef struct { float x,y,z; } Vec3f;
typedef struct { float pos[3]; float rot[3]; } PositionABI;
typedef struct { PtrABI target; Vec3f hit; float pad; } HitPairABI;
typedef struct { float base,modified,currentModified,current; } DynamicStatFloat;
_Static_assert(sizeof(NativeString)==32,"MSVC string ABI");
_Static_assert(sizeof(PtrABI)==24,"MWWorld::Ptr ABI");
_Static_assert(sizeof(DynamicStatFloat)==16,"DynamicStat<float> ABI");
_Static_assert(sizeof(PositionABI)==24,"ESM::Position ABI");
_Static_assert(sizeof(HitPairABI)==40,"std::pair<Ptr,Vec3> ABI");

typedef void (*StringAssignFn)(NativeString*,const char*,size_t);
typedef void (*StringDestroyFn)(NativeString*);
typedef void (*SpawnBloodFn)(void*,const PtrABI*,const Vec3f*);
typedef void (*SpawnEffectFn)(void*,const NativeString*,const NativeString*,const Vec3f*,float,unsigned char);
typedef BOOL (*EngineFrameFn)(void*,float);
typedef void (*MainFrameFn)(float);
typedef void (*SetDynamicFn)(void*,int,const DynamicStatFloat*);
typedef void *(*EnvGetFn)(void);
typedef void *(*EnvGetWorldFn)(void*);
typedef void *(*PtrGetRefDataFn)(const PtrABI*);
typedef HitPairABI *(*GetHitContactFn)(void*,HitPairABI*,const PtrABI*,float,void*);
typedef void (*QueueMovementFn)(void*,const PtrABI*,const Vec3f*);

static unsigned char *gHost;
static SpawnBloodFn gSpawnBloodOriginal;
static EngineFrameFn gEngineFrameOriginal;
static unsigned gStatus;
/* DeathFX runtime knobs are local and bounded; preflight may leave them idle. */
static unsigned bdSlowEnabled=1,bdAccentAllowed=0;
static wchar_t gLogPath[MAX_PATH];
static NativeString gEmpty;
static NativeString gModels[MAX_MODELS];
static int gStringsReady;
static unsigned gImpactCount;
static void *gLastWorld;
static PtrABI gLastHitTarget;
static int gHaveLastHitTarget;

static volatile ULONGLONG gRecentBloodAt;
static volatile ULONGLONG gEncounterStartedAt;
static volatile ULONGLONG gLastEncounterActivity;
static volatile ULONGLONG gLastKillTriggeredAt;
static volatile ULONGLONG gSlowStartedAt;
static volatile ULONGLONG gSlowDurationMs;
static volatile float gSlowMinScale=1.0f;
static volatile float gRealFrameDt;
static volatile unsigned gSlowmoCount;

static const char *kModels[MAX_MODELS]={
 "meshes\\e\\impact\\metalSpark.nif",
 "meshes\\e\\impact\\parrySpark.nif",
 "meshes\\e\\impact\\shieldBlock.nif",
 "meshes\\e\\impact\\cloudSmall.nif",
 "meshes\\e\\impact\\cloudLarge.nif",
 "meshes\\e\\impact\\waterSplash.nif",
 "meshes\\e\\impact\\bloodSplat.nif",
 "meshes\\e\\impact\\stoneSpark.nif"
};

#define IDX_IMPACT_METAL 0
#define IDX_IMPACT_PARRY 1
#define IDX_IMPACT_SHIELD 2
#define IDX_IMPACT_CLOUD_SMALL 3
#define IDX_IMPACT_CLOUD_LARGE 4
#define IDX_IMPACT_WATER 5
#define IDX_IMPACT_BLOOD 6
#define IDX_IMPACT_STONE 7
#define HEALTH_TRACK_COUNT 128

typedef struct {
 void *stats,*ref,*cell;
 Vec3f pos;
 float current,modified;
 ULONGLONG stamp,damageAt,bloodAt,refToken,actorToken;
 unsigned kind,physicalPending,lethal;
} HealthTrack;
static HealthTrack gHealthTrack[HEALTH_TRACK_COUNT];

static void ns_make_empty(NativeString *s){memset(s,0,sizeof(*s));s->capacity=15;s->data.small[0]=0;}
static void ns_assign(NativeString *s,const char *v){((StringAssignFn)(gHost+RVA_STRING_ASSIGN))(s,v,strlen(v));}
static void ns_destroy(NativeString *s){((StringDestroyFn)(gHost+RVA_STRING_DESTROY))(s);}

static void log_line(const char *s){ (void)s; /* RC92: non-auction diagnostics disabled. */ }
static void log_u(const char *prefix,unsigned v){char b[128];_snprintf(b,sizeof(b),"%s%u",prefix,v);log_line(b);}
static int readable(const void *p,size_t n){MEMORY_BASIC_INFORMATION m;if(!p||!n||!VirtualQuery(p,&m,sizeof(m))||m.State!=MEM_COMMIT||(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return 0;uintptr_t a=(uintptr_t)p,e=(uintptr_t)m.BaseAddress+m.RegionSize;return a<=e&&n<=e-a;}
static int file_exists(const wchar_t *p){HANDLE h=CreateFileW(p,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);if(h==INVALID_HANDLE_VALUE)return 0;CloseHandle(h);return 1;}
static void append_w(wchar_t *dst,size_t cap,const wchar_t *src){size_t a=wcslen(dst),b=wcslen(src);if(a+b+1>=cap)return;wcscat(dst,src);}
static void make_path(wchar_t *out,size_t cap,const wchar_t *rel){DWORD n=GetModuleFileNameW(0,out,(DWORD)cap);if(!n||n>=cap){out[0]=0;return;}wchar_t *p=wcsrchr(out,L'\\');if(!p){out[0]=0;return;}p[1]=0;append_w(out,cap,rel);}

static int patch_bytes(void *target,const void *bytes,size_t n){DWORD old=0,tmp=0;if(!readable(target,n)||!VirtualProtect(target,n,PAGE_EXECUTE_READWRITE,&old))return 0;memcpy(target,bytes,n);VirtualProtect(target,n,old,&tmp);FlushInstructionCache(GetCurrentProcess(),target,n);return 1;}
static void *make_trampoline(unsigned char *target,size_t stolen){unsigned char *t=(unsigned char*)VirtualAlloc(0,stolen+14,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(!t)return 0;memcpy(t,target,stolen);unsigned char *j=t+stolen;j[0]=0xff;j[1]=0x25;j[2]=j[3]=j[4]=j[5]=0;*(uintptr_t*)(j+6)=(uintptr_t)(target+stolen);FlushInstructionCache(GetCurrentProcess(),t,stolen+14);return t;}
static int patch_abs_jump(unsigned char *target,size_t stolen,void *hook){if(stolen<14)return 0;DWORD old=0,tmp=0;if(!VirtualProtect(target,stolen,PAGE_EXECUTE_READWRITE,&old))return 0;memset(target,0x90,stolen);target[0]=0xff;target[1]=0x25;target[2]=target[3]=target[4]=target[5]=0;*(uintptr_t*)(target+6)=(uintptr_t)hook;VirtualProtect(target,stolen,old,&tmp);FlushInstructionCache(GetCurrentProcess(),target,stolen);return 1;}

static void init_strings(void){
 if(gStringsReady)return;ns_make_empty(&gEmpty);
 for(int i=0;i<MAX_MODELS;i++){ns_make_empty(&gModels[i]);ns_assign(&gModels[i],kModels[i]);}
 gStringsReady=1;
}
static int render_model(void *world,int index,const Vec3f *pos,float scale){
 if(!(gStatus&BC_STATUS_ACTIVE)||!world||!pos||index<0||index>=MAX_MODELS)return 0;
 /* Legacy material exports must obey the same lethal-only policy as hooks.
    Only the confirmed death callback may arm a spark accent. */
 if((index==IDX_IMPACT_METAL||index==IDX_IMPACT_PARRY||index==IDX_IMPACT_SHIELD||index==IDX_IMPACT_STONE)&&!bdAccentAllowed)return 0;
 if(index==IDX_IMPACT_BLOOD)return 0; /* No additional blood/decal layer. */
 if(!gStringsReady)init_strings();
 ((SpawnEffectFn)(gHost+RVA_SPAWN_EFFECT))(world,&gModels[index],&gEmpty,pos,scale,0);
 gImpactCount++;
 return 1;
}
static HealthTrack *health_slot(void *stats){HealthTrack *empty=0,*old=&gHealthTrack[0];for(unsigned i=0;i<HEALTH_TRACK_COUNT;i++){HealthTrack *h=&gHealthTrack[i];if(h->stats==stats)return h;if(!h->stats&&!empty)empty=h;if(h->stamp<old->stamp)old=h;}return empty?empty:old;}
static float shake_scale_for_fraction(float f){if(f<0)f=0;if(f>1)f=1;float t=(f-0.10f)/0.30f;if(t<0)t=0;if(t>1)t=1;return 0.5f+t;}

static int bc_pat_node(void *node){return node&&readable(node,PICKUP_PAT_MIN_SIZE)&&*(void**)node==(void*)(gHost+PICKUP_PAT_VTABLE_RVA);}
static void *bc_ptr_node(const PtrABI *ptr){if(!ptr||!ptr->mRef)return 0;PtrGetRefDataFn f=(PtrGetRefDataFn)(gHost+RVA_PTR_GET_REFDATA);void *rd=f?f(ptr):0;if(!readable(rd,sizeof(void*)))return 0;return *(void**)rd;}

static float ease_out_cubic(float x){float y=1.0f-x;return 1.0f-y*y*y;}
static float ease_in_cubic(float x){return x*x*x;}
static float slowmo_scale_at(ULONGLONG now){
 ULONGLONG start=gSlowStartedAt,dur=gSlowDurationMs;
 if(!start||!dur||now<=start)return 1.0f;
 ULONGLONG age=now-start;
 if(age>=dur){gSlowStartedAt=0;gSlowDurationMs=0;gSlowMinScale=1.0f;gStatus&=~BC_STATUS_SLOWMO;return 1.0f;}
 float t=(float)age/(float)dur;
 float min=gSlowMinScale;
 if(t<SLOW_IN_FRAC){float x=t/SLOW_IN_FRAC;float e=ease_out_cubic(x);return 1.0f+(min-1.0f)*e;}
 if(t<SLOW_IN_FRAC+SLOW_HOLD_FRAC)return min;
 {float x=(t-(SLOW_IN_FRAC+SLOW_HOLD_FRAC))/SLOW_OUT_FRAC;if(x>1.0f)x=1.0f;float e=ease_in_cubic(x);return min+(1.0f-min)*e;}
}
#include "postfx.inc"

static int start_slowmo(float scale,ULONGLONG duration,const char *tag){
 if(!bdAccentAllowed||!bdSlowEnabled||!(gStatus&BC_STATUS_ACTIVE))return 0;
 gSlowMinScale=scale;gSlowDurationMs=duration;gSlowStartedAt=GetTickCount64();gSlowmoCount++;gStatus|=BC_STATUS_SLOWMO;
 start_flash(duration);
 log_line(tag);
 return 1;
}

/* RC12.25: bounded, fail-closed finishing/death presentation.  The runtime
   keeps native kill/loot authority and only adds one local visual event per
   confirmed death; effectTick records fire/frost/poison causes for tiered
   assets without a per-frame actor scan. */
#ifdef BTW_BETTERCOMBAT_EMBEDDED
extern void BTWSkills_SecondLifeFrame68(void);
extern int BTWSkills_ApplySecondLife68(const void*,void*);
extern int BTWCombat_BlockEffectTick68(const void*,const void*,float);
extern int BTWSkills_LocalRank205(const void*,int,int);
#include "../skills/damage_math134.h"
#endif
#include "deathfx_runtime.inc"

static void hook_spawn_blood(void *world,const PtrABI *ptr,const Vec3f *pos){
 ULONGLONG now=GetTickCount64();
 gLastWorld=world;
 if(gStatus&BC_STATUS_ACTIVE)bd_note_blood(ptr,pos);
 if(!gEncounterStartedAt||now-gLastEncounterActivity>ENCOUNTER_MEMORY_MS)gEncounterStartedAt=now;
 gLastEncounterActivity=now;gRecentBloodAt=now;
 /* Native living-hit splatter remains; a dead actor never spawns blood.
    No custom sounds, sparks, drops or persistent pools are added here. */
 if(!(gStatus&BC_STATUS_ACTIVE)||bd_native_blood_allowed(ptr))gSpawnBloodOriginal(world,ptr,pos);
}

/* CreatureStats::setHealth is a 10-byte thunk to setDynamic(Health). We replace
   the thunk and call the real implementation directly, avoiding a relocated
   relative-jump trampoline. */
static void hook_set_health(void *stats,const DynamicStatFloat *value){
 float before=readable(stats,0x74)?*(float*)((unsigned char*)stats+0x70):0.f;
 float maximum=readable(stats,0x6c)?*(float*)((unsigned char*)stats+0x68):0.f;
 float oldCurrent=0.0f,oldModified=0.0f;int hadOld=0;HealthTrack *h=health_slot(stats);
 if(h&&h->stats==stats){oldCurrent=h->current;oldModified=h->modified;hadOld=1;}
 ((SetDynamicFn)(gHost+RVA_SET_DYNAMIC))(stats,0,value);
 if((gStatus&BC_STATUS_ACTIVE)&&value)bd_health_changed(stats,before,value->current,maximum);
 if(!value)return;
 if(h){h->stats=stats;h->current=value->current;h->modified=value->modified;h->stamp=GetTickCount64();}
 ULONGLONG now=GetTickCount64(),hit=gRecentBloodAt;
 if(!hit||now<hit||now-hit>KILL_CORRELATION_MS)return;
 float damage=hadOld?(oldCurrent-value->current):0.0f;float denom=hadOld&&oldModified>1.0f?oldModified:(value->modified>1.0f?value->modified:1.0f);float fraction=damage>0?damage/denom:0.25f;
 if(fraction>=0.10f&&value->current>0.0f){float sc=shake_scale_for_fraction(fraction);start_shake(sc,sc);}
 /* Only CharacterController::kill can confirm a death. The health hook
    records cause/shake and cannot trigger a finisher for a stale blood hit. */
}

#ifdef BTW_BETTERCOMBAT_EMBEDDED
float BTWCombat_ForgeReach(const void*,float);
#endif
static HitPairABI *hook_npc_get_hit_contact(void *world,HitPairABI *out,const PtrABI *ptr,float distance,void *targets){
#ifdef BTW_BETTERCOMBAT_EMBEDDED
 distance=BTWCombat_ForgeReach(ptr,distance);
#endif
 HitPairABI *r=out;gHaveLastHitTarget=0;if(world&&readable(world,sizeof(void*))){void **vt=*(void***)world;if(readable(vt,WORLD_VTBL_GETHITCONTACT_OFF+sizeof(void*))){GetHitContactFn fn=(GetHitContactFn)*(void**)((unsigned char*)vt+WORLD_VTBL_GETHITCONTACT_OFF);if(fn)r=fn(world,out,ptr,distance,targets);}}
 HitPairABI *v=r?r:out;if(v&&v->target.mRef){gLastWorld=world;gLastHitTarget=v->target;gHaveLastHitTarget=1;gStatus|=BC_STATUS_IMPALE_AUTO|BC_STATUS_IMPALE_CALL;}return r;
}

/* TES3MP/OpenMW exposes queueMovement on World immediately after positionToIndex
   (vtable slot 0x2d8 in the shipped 0.8.1 client). It is local-space movement,
   so negative local Y pushes a victim away from the attacker-facing direction.
   The target snapshot is captured by getHitContact and consumed once by Combat. */
BTW_MODULE_API int BetterCombat_ApplyKick(float strength){
 if(!gLastWorld||!gHaveLastHitTarget||strength<=0.f||strength>1000.f)return 0;
 void **vt=*(void***)gLastWorld;
 if(!readable(vt,WORLD_VTBL_QUEUEMOVEMENT_OFF+sizeof(void*)))return 0;
 QueueMovementFn fn=(QueueMovementFn)*(void**)((unsigned char*)vt+WORLD_VTBL_QUEUEMOVEMENT_OFF);
 if(!fn)return 0;
 Vec3f force={0.f,-strength,strength*0.12f};fn(gLastWorld,&gLastHitTarget,&force);gHaveLastHitTarget=0;return 1;
}
static int install_npc_hit_contact_bridge(void){unsigned char *call=gHost+RVA_NPC_GETHIT_CALL,*relay=gHost+RVA_NPC_GETHIT_RELAY;static const unsigned char sig[6]={0xff,0x90,0x68,0x02,0x00,0x00};if(!readable(call,sizeof(sig))||memcmp(call,sig,sizeof(sig))){log_line("IMPALE: Npc::hit getHitContact callsite mismatch.");return 0;}for(unsigned i=0;i<14;i++)if(relay[i]!=0){log_line("IMPALE: relay cave occupied.");return 0;}unsigned char stub[14]={0xff,0x25,0,0,0,0,0,0,0,0,0,0,0,0};*(uintptr_t*)(stub+6)=(uintptr_t)hook_npc_get_hit_contact;if(!patch_bytes(relay,stub,sizeof(stub)))return 0;int64_t disp=(int64_t)(relay-(call+5));if(disp<(int64_t)-2147483647-1||disp>(int64_t)2147483647)return 0;unsigned char op[6]={0xe8,0,0,0,0,0x90};*(int32_t*)(op+1)=(int32_t)disp;if(!patch_bytes(call,op,sizeof(op)))return 0;log_line("IMPALE: exact Npc::hit contact bridge installed.");return 1;}

/* Engine receives scaled simulation dt. The one TES3MP networking frame call is
   relayed back to real dt, so RakNet/player interpolation continues in wall time. */
static void hook_main_frame(float ignored){(void)ignored;((MainFrameFn)(gHost+RVA_MAIN_FRAME))(gRealFrameDt);}
static BOOL hook_engine_frame(void *engine,float dt){
 gRealFrameDt=dt;
#ifdef BTW_BETTERCOMBAT_EMBEDDED
 BTWSkills_SecondLifeFrame68();
#endif
 /* RC12.29: defeated actors retain their inventory; no loose-gear visual path. */
 float scale=slowmo_scale_at(GetTickCount64());
#if BDFX_ENABLE_ASH_REMAINS
 bdFrameSerial++;
#endif
 BOOL ok=gEngineFrameOriginal(engine,dt*scale);
 bd_tick_after_world(dt*scale);
 return ok;
}
static int install_main_frame_relay(void){
 unsigned char *relay=gHost+RVA_MAIN_RELAY;
 unsigned char stub[14]={0xff,0x25,0,0,0,0,0,0,0,0,0,0,0,0};
 *(uintptr_t*)(stub+6)=(uintptr_t)hook_main_frame;
 if(!patch_bytes(relay,stub,sizeof(stub)))return 0;
 unsigned char call[5];call[0]=0xe8;
 int64_t disp=(int64_t)(relay-(gHost+RVA_MAIN_FRAME_CALL+5));
 if(disp<(int64_t)-2147483647-1||disp>(int64_t)2147483647)return 0;
 *(int32_t*)(call+1)=(int32_t)disp;
 return patch_bytes(gHost+RVA_MAIN_FRAME_CALL,call,sizeof(call));
}

BTW_MODULE_API int BetterCombat_RenderGeneric(float x,float y,float z){Vec3f p={x,y,z};return render_model(gLastWorld,IDX_IMPACT_METAL,&p,0.70f);}
BTW_MODULE_API int BetterCombat_RenderMetalImpact(float x,float y,float z){Vec3f p={x,y,z};return render_model(gLastWorld,IDX_IMPACT_METAL,&p,0.80f);}
BTW_MODULE_API int BetterCombat_RenderParry(float x,float y,float z){Vec3f p={x,y,z};return render_model(gLastWorld,IDX_IMPACT_PARRY,&p,0.72f);}
BTW_MODULE_API int BetterCombat_RenderShieldBlock(float x,float y,float z){Vec3f p={x,y,z};return render_model(gLastWorld,IDX_IMPACT_SHIELD,&p,0.75f);}
BTW_MODULE_API int BetterCombat_TriggerSlowmoSmall(void){return start_slowmo(SMALL_SLOWMO_SCALE,SMALL_SLOWMO_DURATION_MS,"SLOWMO: lethal small");}
BTW_MODULE_API int BetterCombat_TriggerSlowmoBig(void){return start_slowmo(BIG_SLOWMO_SCALE,BIG_SLOWMO_DURATION_MS,"SLOWMO: lethal big");}
BTW_MODULE_API unsigned BetterCombat_GetSlowmoScaleX1000(void){float s=slowmo_scale_at(GetTickCount64());if(s<0)s=0;if(s>1)s=1;return (unsigned)(s*1000.0f+0.5f);}
BTW_MODULE_API unsigned BetterCombat_GetSlowmoCount(void){return gSlowmoCount;}
BTW_MODULE_API int BetterCombat_RenderImpactMaterial(unsigned material,float x,float y,float z){Vec3f p={x,y,z};switch(material){case 1:return render_model(gLastWorld,IDX_IMPACT_METAL,&p,0.85f);case 2:return render_model(gLastWorld,IDX_IMPACT_CLOUD_SMALL,&p,0.85f);case 3:return render_model(gLastWorld,IDX_IMPACT_CLOUD_SMALL,&p,0.82f);case 4:return render_model(gLastWorld,IDX_IMPACT_WATER,&p,0.90f);case 5:return 0;case 6:return render_model(gLastWorld,IDX_IMPACT_PARRY,&p,0.80f);case 7:return render_model(gLastWorld,IDX_IMPACT_SHIELD,&p,0.80f);default:return render_model(gLastWorld,IDX_IMPACT_CLOUD_SMALL,&p,0.70f);}}
BTW_MODULE_API int BetterCombat_TriggerShake(unsigned strengthX1000,unsigned durationX1000){float a=(float)strengthX1000/1000.0f,b=(float)durationX1000/1000.0f;start_shake(a,b);return 1;}
BTW_MODULE_API unsigned BetterCombat_GetShakeCount(void){return gShakeCount;}
BTW_MODULE_API unsigned BetterCombat_GetFlashCount(void){return gFlashCount;}
BTW_MODULE_API unsigned BetterCombat_GetBloodVfxCount(void){return 0;}
BTW_MODULE_API unsigned BetterCombat_GetVersion(void){return BC_VERSION;}
BTW_MODULE_API unsigned BetterCombat_GetBuild(void){return BC_BUILD;}
BTW_MODULE_API unsigned BetterCombat_GetStatusFlags(void){return gStatus;}
BTW_MODULE_API unsigned BetterCombat_GetImpactCount(void){return gImpactCount;}

BTW_MODULE_API int BetterCombat_Initialize(void){
 if(gStatus&BC_STATUS_HOOKED)return 1;
 gHost=(unsigned char*)GetModuleHandleW(0);if(!gHost)return 0;
 wcscpy(gLogPath,L"NUL");
 log_line("=== BetterCombat: native corpses, lethal finisher and impact/kick ===");
 static const unsigned char bloodsig[21]={0x48,0x89,0x5c,0x24,0x20,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0x6c,0x24,0xb0};
 static const unsigned char effsig[16]={0x0f,0xb6,0x44,0x24,0x30,0x48,0x8b,0x89,0x60,0x0b,0x00,0x00,0x88,0x44,0x24,0x30};
 static const unsigned char enginesig[15]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x18,0x56,0x57,0x41,0x55,0x41,0x56,0x41,0x57};
 static const unsigned char maincallsig[5]={0xe8,0x31,0xd5,0x03,0x00};
 static const unsigned char healthsig[14]={0x4c,0x8b,0xc2,0x33,0xd2,0xe9,0xb6,0xfe,0xff,0xff,0xcc,0xcc,0xcc,0xcc};
 static const unsigned char animsig[9]={0x80,0x3d,0xff,0xe8,0x93,0x00,0x00,0x74,0x10};
 static const unsigned char envsig[8]={0x48,0x8b,0x05,0x49,0x18,0x5c,0x00,0xc3};
 static const unsigned char worldsig[4]={0x48,0x8b,0x01,0xc3};
 if(!readable(gHost+RVA_SPAWN_BLOOD,sizeof(bloodsig))||memcmp(gHost+RVA_SPAWN_BLOOD,bloodsig,sizeof(bloodsig))){log_line("REFUSED: World::spawnBloodEffect signature mismatch.");return 0;}
 if(!readable(gHost+RVA_SPAWN_EFFECT,sizeof(effsig))||memcmp(gHost+RVA_SPAWN_EFFECT,effsig,sizeof(effsig))){log_line("REFUSED: World::spawnEffect signature mismatch.");return 0;}
 if(!readable(gHost+RVA_ENGINE_FRAME,sizeof(enginesig))||memcmp(gHost+RVA_ENGINE_FRAME,enginesig,sizeof(enginesig))){log_line("REFUSED: Engine::frame signature mismatch.");return 0;}
 if(!readable(gHost+RVA_MAIN_FRAME_CALL,sizeof(maincallsig))||memcmp(gHost+RVA_MAIN_FRAME_CALL,maincallsig,sizeof(maincallsig))){log_line("REFUSED: Main::frame callsite mismatch.");return 0;}
 if(!readable(gHost+RVA_SET_HEALTH,sizeof(healthsig))||memcmp(gHost+RVA_SET_HEALTH,healthsig,sizeof(healthsig))){log_line("REFUSED: CreatureStats::setHealth thunk mismatch.");return 0;}
 if(!readable(gHost+RVA_FORCE_ADDITIONAL_ANIMS,sizeof(animsig))||memcmp(gHost+RVA_FORCE_ADDITIONAL_ANIMS,animsig,sizeof(animsig))){log_line("REFUSED: additional animation source branch mismatch.");return 0;}
 if(!readable(gHost+RVA_ENV_GET,sizeof(envsig))||memcmp(gHost+RVA_ENV_GET,envsig,sizeof(envsig))){log_line("REFUSED: Environment::get signature mismatch.");return 0;}
 if(!readable(gHost+RVA_ENV_GET_WORLD,sizeof(worldsig))||memcmp(gHost+RVA_ENV_GET_WORLD,worldsig,sizeof(worldsig))){log_line("REFUSED: Environment::getWorld signature mismatch.");return 0;}
 {unsigned char *relay=gHost+RVA_MAIN_RELAY;for(unsigned i=0;i<14;i++)if(relay[i]!=0){log_line("REFUSED: Main-frame relay cave is not empty.");return 0;}}
 gStatus|=BC_STATUS_HOST_OK;
 /* The old collapse/fade/reform hooks stay in the source for rollback. */
#if BDFX_ENABLE_ASH_REMAINS
 if(bd_preflight()&&bd_resources()&&bd_prepare_hooks()){
  if(bd_install_hooks()) log_line("DEATHFX: lethal finisher + magic-cause hooks active (bounded records=128, effects=16).");
  else log_line("DEATHFX: hook transaction refused; native combat remains active.");
 }else log_line("DEATHFX: ABI/resource preflight refused; feature disabled fail-closed.");
#else
 if(bd_preflight()&&bd_resources()&&bd_install_finisher_hooks())
  log_line("FINISHER: lethal cue, magic block and SecondLife hooks active.");
#endif
 wchar_t nif[MAX_PATH],tex[MAX_PATH];
 make_path(nif,MAX_PATH,L"Data Files\\meshes\\e\\impact\\metalSpark.nif");
 make_path(tex,MAX_PATH,L"Data Files\\textures\\e\\spark_orange.dds");
 if(file_exists(nif)&&file_exists(tex)){gStatus|=BC_STATUS_RESOURCES_OK|BC_STATUS_IMPACT_EXT;log_line("RESOURCES: native finisher spark resources available.");}
 else log_line("RESOURCES: finisher sparks unavailable; native combat and death presentation remain active.");
 {wchar_t p[MAX_PATH];make_path(p,MAX_PATH,L"Data Files\\Animations\\xbase_anim\\zz_bettercombat_hitreact.kf");if(file_exists(p)){gStatus|=BC_STATUS_HITREACT_RES;log_line("RESOURCES: replacement hit reaction KF set available.");}else log_line("RESOURCES: HitReaction KF missing.");}
 gSpawnBloodOriginal=(SpawnBloodFn)make_trampoline(gHost+RVA_SPAWN_BLOOD,SPAWN_BLOOD_STOLEN);
 gEngineFrameOriginal=(EngineFrameFn)make_trampoline(gHost+RVA_ENGINE_FRAME,ENGINE_FRAME_STOLEN);
 if(!gSpawnBloodOriginal||!gEngineFrameOriginal){log_line("ERROR: trampoline allocation failed.");return 0;}
 if(!install_main_frame_relay()){log_line("ERROR: failed to install real-time TES3MP Main::frame relay.");return 0;}
 if(!install_npc_hit_contact_bridge()){log_line("ERROR: failed to install exact melee Impale bridge.");return 0;}
 {const unsigned char nop2[2]={0x90,0x90};if(!patch_bytes(gHost+RVA_FORCE_ADDITIONAL_BRANCH,nop2,2)){log_line("ERROR: failed to force additional animation sources.");return 0;}gStatus|=BC_STATUS_HITREACT_AUTO;log_line("HITREACTION: additional KF loading forced for hit1..hit4.");}
 if(!patch_abs_jump(gHost+RVA_SET_HEALTH,SET_HEALTH_STOLEN,(void*)hook_set_health)){log_line("ERROR: failed to install lethal-health detector.");return 0;}
 if(!patch_abs_jump(gHost+RVA_SPAWN_BLOOD,SPAWN_BLOOD_STOLEN,(void*)hook_spawn_blood)){log_line("ERROR: failed to install impact hook.");return 0;}
 if(!patch_abs_jump(gHost+RVA_ENGINE_FRAME,ENGINE_FRAME_STOLEN,(void*)hook_engine_frame)){log_line("ERROR: failed to install local simulation-time hook.");return 0;}
 if(!install_swap_hook())log_line("POSTFX: swap hook unavailable; game remains playable, but shake/filter are disabled.");
 gStatus|=BC_STATUS_HOOKED|BC_STATUS_ACTIVE|BC_STATUS_NET_BYPASS;
 log_line("READY: lethal-only native sparks and gold finish filter; no custom attack audio or blood pools.");
 log_line("RC12.29: defeated actor inventory remains native; no item scatter or placeObject hook.");
 return 1;
}
#ifdef BTW_BETTERCOMBAT_EMBEDDED
#include "gameplay68.inc"
#endif
BTW_MODULE_API int BetterCombat_AutoLoad(void){return BetterCombat_Initialize();}
BTW_MODULE_API int BetterCombat_Shutdown(void){gStatus&=~BC_STATUS_ACTIVE;gSlowStartedAt=0;gSlowDurationMs=0;gShakeStartedAt=0;gFlashStartedAt=0;bdAccentAllowed=0;bdAccentPending=0;return 1;}

#ifndef BTW_BETTERCOMBAT_EMBEDDED
BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,LPVOID reserved){(void)reserved;if(reason==DLL_PROCESS_ATTACH)DisableThreadLibraryCalls((HMODULE)h);return TRUE;}
#endif
