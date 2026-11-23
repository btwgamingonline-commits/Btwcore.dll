#include "../integration/host_fingerprint.h"
#include "../integration/module_api.h"
/* AI NAV RC11: pose_runtime.h + pose_thunk.s are the ACTIVE binary pose bridge.
   Exact supported EXE only. Live bridge uses default sineOut 250ms for Bip01 child
   bones. Source-level adapter is an alternative, not required for this EXE.
   Keep DLL resident: IAT/vtable hooks stay installed for process lifetime. */
#include "win_min.h"
#include "BTWNetSyncBridge.h"
#ifndef BTWNETSYNC_EMBEDDED
int _fltused=0;
#endif


#ifndef GENERIC_WRITE
#define GENERIC_WRITE 0x40000000u
#endif
#ifndef CREATE_ALWAYS
#define CREATE_ALWAYS 2u
#endif
#define SUPPORTED_MOVE_RVA 0x003dc4e0u
#define POSITION_OFF       0x027cu
#define DIRECTION_OFF      0x0294u
#define REFERENCE_OFF      0x17c0u
#define MOVE_STOLEN        16u
#define MAX_TRACKED        128u
#define AVG_WINDOW_MAX     8u

#define STATUS_HASH_OK       0x00000001u
#define STATUS_SIGNATURE_OK  0x00000002u
#define STATUS_HOOKED        0x00000004u
#define STATUS_ACTIVE        0x00000008u
#define STATUS_PREDICTING    0x00000010u
#define STATUS_FAILSAFE      0x80000000u
#define STATUS_PROJECTILE_BRIDGE 0x00000100u
#define STATUS_ANIMATION_BRIDGE  0x00000200u

#define MAX_PROJECTILE_SMOOTH 256u
#define MAX_ANIM_SMOOTH 128u
#include "../integration/animation_cache187.h"
#define MAX_REMOTE_WEAPON_POSE BTW_ANIMATION_CACHE_CAP187
#define PROJECTILE_WINDOW_MAX 8u
#define ANIM_WINDOW_MAX 8u

typedef struct {
    unsigned used,family; int projectileId; ULONGLONG lastMs;
    float hist[PROJECTILE_WINDOW_MAX][3]; unsigned count,head;
} ProjectileSmoothState;

typedef struct {
    unsigned used,family,flags,lastHash; void *anim; ULONGLONG lastMs;
    float speeds[ANIM_WINDOW_MAX]; unsigned count,head; float lastStartpoint;
} AnimationSmoothState;

typedef void (*DedicatedMoveFn)(void*,float);

typedef struct {
    float pos[3];
    float rot[3];
} PositionABI;
typedef struct {void *ref,*cell,*container;} NetSyncPtr;
typedef struct {float value[3];} NetSyncVec;
typedef void (*NetSyncRenderMoveFn)(void*,const NetSyncPtr*,const NetSyncVec*);
typedef void (*NetSyncRenderRotateFn)(void*,const NetSyncPtr*,const double*);

#define TIMELINE_CAPACITY 32u
typedef struct { ULONGLONG time; float position[3]; unsigned moving; } TimelineSample;
typedef struct {
    void *referenceIdentity,*actorIdentity,*cellIdentity;
    void *renderNodeIdentity,*containerIdentity;
    ULONGLONG frameMs;
    float frameDt;
    unsigned renderReady,rotationReady,rotationAdvanced;
    double displayQuaternion[4];
    TimelineSample timeline[TIMELINE_CAPACITY];
    unsigned timelineCount,timelineHead,playheadReady;
    double playheadMs;
    void *player;
    ULONGLONG lastSeenMs;
    ULONGLONG lastSnapshotMs;
    PositionABI rawPosition, rawDirection;

    float gapHistory[AVG_WINDOW_MAX];
    unsigned historyCount,historyHead;
    float avgGapMs,jitterMs;

    float presentedPos[3],presentedVelocity[3],guideVelocity[3];
    unsigned initialized;
} PlayerSmoothState;

typedef struct {
    unsigned trackedPlayers;
    unsigned long long snapshots;
    unsigned long long predictedFrames;
    unsigned long long hardResets;
    unsigned maxObservedGapMs;
} BTWNetSyncStats;

static unsigned char *gHost;
static wchar_t gIniPath[MAX_PATH],gLogPath[MAX_PATH];
static volatile LONG gInstalled=0;
static volatile LONG gEnabled=1;
static unsigned gStatus=0;
static DWORD gGameplayThread=0;
static DedicatedMoveFn gUpdateOriginal=0;
static NetSyncRenderMoveFn gRenderMoveOriginal=0;
static NetSyncRenderRotateFn gRenderRotateOriginal=0;
static PlayerSmoothState gStates[MAX_TRACKED];
static unsigned gRemoteRenderIndex[256];
static BTWNetSyncStats gStats;
static ProjectileSmoothState gProjectileStates[MAX_PROJECTILE_SMOOTH];
static AnimationSmoothState gAnimationStates[MAX_ANIM_SMOOTH];
typedef struct {
    void *anim,*actor;
    unsigned flags;
    unsigned revision;
    short weaponType;
    ULONGLONG lastMs;
} RemoteWeaponPoseState;
static RemoteWeaponPoseState gRemoteWeaponPoses[MAX_REMOTE_WEAPON_POSE];
static unsigned gRemoteWeaponPoseCount;
static unsigned gRemoteWeaponPoseRevision=1u;
static void reset_remote_weapon_poses(void){
    memset(gRemoteWeaponPoses,0,sizeof(gRemoteWeaponPoses));
    gRemoteWeaponPoseCount=0;
}
static int cfgProjectileWindow=5;
static int cfgProjectileCurrentPct=35;
static int cfgAnimationWindow=4;
static int cfgAnimationDuplicateMs=55;
static int cfgAnimationCurrentPct=40;

static int cfgCatchupMs=90;
static int cfgAcceleration=4200;
static int cfgDeceleration=5200;
static int cfgRotationCatchupMs=170;
static int cfgAverageWindow=6;
static int cfgVelocityGuideMs=38;
static int cfgRestDistanceX100=5;
static int cfgRestSpeedX100=12;
static int cfgTeleportDistance=600;
static int cfgMaxVelocity=5000;
static int cfgVerbose=1;
static int cfgAllowSignatureOnly=0;

static const unsigned char kExpectedExeSha256[32]=BTW_HOST_SHA256_BYTES;

static void log_line(const char *s){ (void)s; /* RC92: non-auction diagnostics disabled. */ }
static int readable(const void *p,size_t n){MEMORY_BASIC_INFORMATION m;if(!p||!n||!VirtualQuery(p,&m,sizeof(m))||m.State!=MEM_COMMIT||(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return 0;uintptr_t a=(uintptr_t)p,end=(uintptr_t)m.BaseAddress+m.RegionSize;return a<=end&&n<=end-a;}
static float f_abs(float x){return x<0.f?-x:x;}
static float f_clamp(float x,float lo,float hi){return x<lo?lo:(x>hi?hi:x);}
static int f_sane(float x){return x==x&&x>-10000000.f&&x<10000000.f;}
static float max3abs(float a,float b,float c){float x=f_abs(a),y=f_abs(b),z=f_abs(c);if(y>x)x=y;if(z>x)x=z;return x;}
static float angle_delta(float a,float b){const float p=6.28318530718f,h=p*.5f;float d=a-b;d-=p*(int)(d/p);if(d>h)d-=p;if(d<-h)d+=p;return d;} /* ESM::Position radians */

typedef struct { uint32_t h[8]; uint64_t bits; unsigned char buf[64]; unsigned used; } NetSha256Ctx;
static uint32_t net_rotr32(uint32_t x,unsigned n){return (x>>n)|(x<<(32-n));}
static uint32_t net_be32(const unsigned char *p){return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];}
static void net_put_be32(unsigned char *p,uint32_t v){p[0]=(unsigned char)(v>>24);p[1]=(unsigned char)(v>>16);p[2]=(unsigned char)(v>>8);p[3]=(unsigned char)v;}
static void net_sha256_block(NetSha256Ctx *c,const unsigned char *p){
 static const uint32_t k[64]={0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u};
 uint32_t w[64],a,b,d,e,f,g,h,t1,t2,cc;unsigned i;for(i=0;i<16;i++)w[i]=net_be32(p+i*4);for(i=16;i<64;i++){uint32_t s0=net_rotr32(w[i-15],7)^net_rotr32(w[i-15],18)^(w[i-15]>>3);uint32_t s1=net_rotr32(w[i-2],17)^net_rotr32(w[i-2],19)^(w[i-2]>>10);w[i]=w[i-16]+s0+w[i-7]+s1;}
 a=c->h[0];b=c->h[1];cc=c->h[2];d=c->h[3];e=c->h[4];f=c->h[5];g=c->h[6];h=c->h[7];
 for(i=0;i<64;i++){uint32_t s1=net_rotr32(e,6)^net_rotr32(e,11)^net_rotr32(e,25);uint32_t ch=(e&f)^((~e)&g);t1=h+s1+ch+k[i]+w[i];uint32_t s0=net_rotr32(a,2)^net_rotr32(a,13)^net_rotr32(a,22);uint32_t maj=(a&b)^(a&cc)^(b&cc);t2=s0+maj;h=g;g=f;f=e;e=d+t1;d=cc;cc=b;b=a;a=t1+t2;} c->h[0]+=a;c->h[1]+=b;c->h[2]+=cc;c->h[3]+=d;c->h[4]+=e;c->h[5]+=f;c->h[6]+=g;c->h[7]+=h;
}
static void net_sha256_init(NetSha256Ctx *c){static const uint32_t iv[8]={0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u};memcpy(c->h,iv,sizeof(iv));c->bits=0;c->used=0;}
static void net_sha256_update(NetSha256Ctx *c,const unsigned char *p,size_t n){c->bits+=(uint64_t)n*8u;while(n){unsigned take=64-c->used;if(take>n)take=(unsigned)n;memcpy(c->buf+c->used,p,take);c->used+=take;p+=take;n-=take;if(c->used==64){net_sha256_block(c,c->buf);c->used=0;}}}
static void net_sha256_final(NetSha256Ctx *c,unsigned char out[32]){uint64_t bits=c->bits;unsigned i;c->buf[c->used++]=0x80;if(c->used>56){while(c->used<64)c->buf[c->used++]=0;net_sha256_block(c,c->buf);c->used=0;}while(c->used<56)c->buf[c->used++]=0;for(i=0;i<8;i++)c->buf[56+i]=(unsigned char)(bits>>(56-i*8));net_sha256_block(c,c->buf);for(i=0;i<8;i++)net_put_be32(out+i*4,c->h[i]);}
static int sha256_file(HMODULE module,const unsigned char expected[32]){
 wchar_t path[MAX_PATH];DWORD n=GetModuleFileNameW(module,path,MAX_PATH);if(!n||n>=MAX_PATH)return 0;HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,0,0);if(f==INVALID_HANDLE_VALUE)return 0;
 unsigned char *buf=(unsigned char*)HeapAlloc(GetProcessHeap(),0,32768);if(!buf){CloseHandle(f);return 0;}NetSha256Ctx c;net_sha256_init(&c);DWORD got=0;int ok=1;for(;;){got=0;if(!ReadFile(f,buf,32768,&got,0)){ok=0;break;}if(!got)break;net_sha256_update(&c,buf,got);}unsigned char dig[32];if(ok){net_sha256_final(&c,dig);ok=!memcmp(dig,expected,32);}HeapFree(GetProcessHeap(),0,buf);CloseHandle(f);return ok;
}

static int patch_bytes(void *target,const void *bytes,size_t n){DWORD old=0,tmp=0;if(!readable(target,n)||!VirtualProtect(target,n,PAGE_EXECUTE_READWRITE,&old))return 0;memcpy(target,bytes,n);VirtualProtect(target,n,old,&tmp);FlushInstructionCache(GetCurrentProcess(),target,n);return 1;}


/* RC12.14: TES3MP DedicatedPlayer::setEquipment drops the packet's slot when
   calling equipItem(refId). Preserve it across that synchronous native call.
   Verified exact image: loop slot R12D, call 3dd9f9 -> 3dc1f0, packet refId
   this+0xcd8+slot*80. No state survives between frames and no new packet exists. */
typedef struct { union { char small[16]; char *heap; } data; uint64_t size,capacity; } NetEquipString;
static void *gRemoteEquipPlayer;
static int gRemoteEquipSlot=-1;
static DWORD gRemoteEquipThread;
static const char *equip_string(const NetEquipString *s){
 if(!readable(s,sizeof(*s))||s->size>255||s->capacity<s->size)return 0;
 const char *p=s->capacity<=15?s->data.small:s->data.heap;
 return readable(p,(size_t)s->size+1)&&p[s->size]==0?p:0;
}
static int equip_same_id(const char *a,const char *b){
 if(!a||!b)return 0;
 for(;*a&&*b;a++,b++){unsigned x=(unsigned char)*a,y=(unsigned char)*b;if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)return 0;}
 return *a==*b;
}

/* Equipment packets may legitimately repeat a refId (different charge,
   enchantment or stack).  The native equip call is still the authoritative
   edge at which the remote mesh must be invalidated.  Keep a generation per
   remote actor rather than relying on a refId-only comparison or on a later
   showWeapons callback (that callback is not guaranteed for observers). */
#define MAX_REMOTE_EQUIP_REV 128u
typedef struct {
 void *player;
 unsigned char actor[24];
 unsigned revision;
} RemoteEquipRevision;
static RemoteEquipRevision gRemoteEquipRevisions[MAX_REMOTE_EQUIP_REV];
static unsigned gRemoteEquipRevisionClock=1u;
static RemoteEquipRevision *remote_equip_revision_slot(void *player,int create){
 if(!player)return 0;
 RemoteEquipRevision *freeSlot=0,*oldest=&gRemoteEquipRevisions[0];
 for(unsigned i=0;i<MAX_REMOTE_EQUIP_REV;i++){
  RemoteEquipRevision *s=&gRemoteEquipRevisions[i];
  if(s->player==player)return s;
  if(!s->player&&!freeSlot)freeSlot=s;
  if(s->revision<oldest->revision)oldest=s;
 }
 if(!create)return 0;
 RemoteEquipRevision *s=freeSlot?freeSlot:oldest;
 memset(s,0,sizeof(*s));s->player=player;s->revision=++gRemoteEquipRevisionClock;
 return s;
}
static void remote_equip_revision_note(void *player){
 if(!player||!readable((char*)player+REFERENCE_OFF+8,24))return;
 RemoteEquipRevision *s=remote_equip_revision_slot(player,1);if(!s)return;
 memcpy(s->actor,(char*)player+REFERENCE_OFF+8,24);
 s->revision=++gRemoteEquipRevisionClock;if(!s->revision)s->revision=++gRemoteEquipRevisionClock;
}
BTW_MODULE_API unsigned BTWNetSync_GetRemoteEquipRevision(const void *npcPtr){
 /* The caller identity is live for this invocation. Validate its page once,
    not again for every cached player (including unused table entries). */
 if(!npcPtr||!readable(npcPtr,24))return 0;
 unsigned char actor[24];memcpy(actor,npcPtr,sizeof(actor));
 for(unsigned i=0;i<MAX_REMOTE_EQUIP_REV;i++){
  RemoteEquipRevision *s=&gRemoteEquipRevisions[i];
  if(s->player&&!memcmp(s->actor,actor,sizeof(actor)))return s->revision;
 }
 return 0;
}
/* Called by Combat's equipment class hooks. itemRefId is an engine std::string;
   npcPtr may be NULL for getEquipmentSlots (which has no actor argument). */
BTW_MODULE_API int BTWNetSync_GetRemoteEquipSlot(const void *itemRefId,const void *npcPtr){
 if(!gRemoteEquipPlayer||gRemoteEquipThread!=GetCurrentThreadId()||gRemoteEquipSlot<0||gRemoteEquipSlot>=19)return -1;
 if(npcPtr){
  const void *remotePtr=(char*)gRemoteEquipPlayer+REFERENCE_OFF+8;
  if(!readable(npcPtr,24)||!readable(remotePtr,24)||memcmp(npcPtr,remotePtr,24))return -1;
 }
 const NetEquipString *expected=(const NetEquipString*)((char*)gRemoteEquipPlayer+0xcd8+80*gRemoteEquipSlot);
 return equip_same_id(equip_string((const NetEquipString*)itemRefId),equip_string(expected))?gRemoteEquipSlot:-1;
}
static void netsync_remote_equip(void *player,void *itemId,unsigned char noSound,unsigned slot){
 void *prior=gRemoteEquipPlayer;int priorSlot=gRemoteEquipSlot;DWORD priorThread=gRemoteEquipThread;
 gRemoteEquipPlayer=player;gRemoteEquipSlot=slot<19?(int)slot:-1;gRemoteEquipThread=GetCurrentThreadId();
 ((void(*)(void*,void*,unsigned char))(gHost+0x3dc1f0u))(player,itemId,noSound);
 /* The receiver may reuse the same scene carrier for a new left item.  Bump
    the opaque actor generation while the exact packet slot is still in scope;
    Combat consumes it on the next live remote controller update and forces a
    native hide/show rebuild before applying the deterministic carrier pose. */
 remote_equip_revision_note(player);
 gRemoteEquipPlayer=prior;gRemoteEquipSlot=priorSlot;gRemoteEquipThread=priorThread;
}
static int install_remote_equipment_sync(void){
 static const unsigned char sig[]={0x44,0x0f,0xb6,0xc3,0x48,0x8b,0xd0,0x49,0x8b,0xce,0xe8,0xf2,0xe7,0xff,0xff};
 unsigned char *call=gHost+0x3dd9f9u;
 if(!readable(call-10,sizeof(sig))||memcmp(call-10,sig,sizeof(sig)))return 0;
 /* Relay: mov r9d,r12d; jmp [rip+0]; dq wrapper. Native call's return address,
    shadow space and stack arguments remain unchanged. */
 uintptr_t base=(uintptr_t)call&~(uintptr_t)0xffff;
 for(uintptr_t d=0x10000;d<0x70000000ull;d+=0x10000){for(int side=0;side<2;side++){
  uintptr_t addr=side?base-d:base+d;if(side&&base<d)continue;
  unsigned char *relay=(unsigned char*)VirtualAlloc((void*)addr,0x1000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(!relay)continue;
  relay[0]=0x45;relay[1]=0x89;relay[2]=0xe1;relay[3]=0xff;relay[4]=0x25;relay[5]=relay[6]=relay[7]=relay[8]=0;
  uintptr_t destination=(uintptr_t)&netsync_remote_equip;memcpy(relay+9,&destination,sizeof(destination));
  if(!FlushInstructionCache(GetCurrentProcess(),relay,17)){
   VirtualFree(relay,0,0x8000u);return 0;
  }
  unsigned char patch[5]={0xe8};int relative=(int)((intptr_t)relay-(intptr_t)(call+5));memcpy(patch+1,&relative,sizeof(relative));
  /* patch_bytes returns false only before writing the branch. Release the
     unpublished page; an installed relay remains owned by resident Core. */
  if(!patch_bytes(call,patch,5)){VirtualFree(relay,0,0x8000u);return 0;}
  return 1;
 }}
 return 0;
}

/* Combat calls this after applying a received left-slot equipment update.
   The native showWeapons callback is not guaranteed to run for a remote
   actor, so keep a short-lived identity marker for the pose bridge. No node,
   inventory or actor memory is retained or dereferenced here. */
BTW_MODULE_API void BTWNetSync_SetRemoteWeaponPose(void *anim,void *actor,unsigned flags,short weaponType){
    if(!anim||!actor||(!flags&&!gRemoteWeaponPoseCount))return;
    unsigned bucket=btw_animation_hash187(anim);
    RemoteWeaponPoseState *freeSlot=0,*oldest=0;
    for(unsigned i=0;i<BTW_ANIMATION_CACHE_PROBES187;i++){
        RemoteWeaponPoseState *s=&gRemoteWeaponPoses[(bucket+i)&(MAX_REMOTE_WEAPON_POSE-1u)];
        if(s->anim==anim){
            if(!flags){
                memset(s,0,sizeof(*s));
                gRemoteWeaponPoseCount--;
                return;
            }
            if(s->actor!=actor||s->flags!=flags||s->weaponType!=weaponType)
                s->revision=++gRemoteWeaponPoseRevision;
            s->actor=actor;s->flags=flags;s->weaponType=weaponType;s->lastMs=GetTickCount64();return;
        }
        if(!s->anim){if(!freeSlot)freeSlot=s;}
        else if(!oldest||s->lastMs<oldest->lastMs)oldest=s;
    }
    /* Removals leave empty slots inside probe chains. Every miss therefore
       checks the complete bounded window, preserving colliding actors. */
    if(!flags)return;
    RemoteWeaponPoseState *s=freeSlot?freeSlot:oldest;
    if(!s)return;
    if(!s->anim)gRemoteWeaponPoseCount++;
    s->anim=anim;s->actor=actor;s->flags=flags;s->weaponType=weaponType;
    s->revision=++gRemoteWeaponPoseRevision;s->lastMs=GetTickCount64();
}
static unsigned netsync_remote_weapon_pose(void *anim,ULONGLONG now){
    if(!anim||!gRemoteWeaponPoseCount)return 0;
    unsigned bucket=btw_animation_hash187(anim);
    for(unsigned i=0;i<BTW_ANIMATION_CACHE_PROBES187;i++){
        RemoteWeaponPoseState *s=&gRemoteWeaponPoses[(bucket+i)&(MAX_REMOTE_WEAPON_POSE-1u)];
        if(s->anim!=anim)continue;
        if(now<s->lastMs||now-s->lastMs>1500u){
            memset(s,0,sizeof(*s));
            gRemoteWeaponPoseCount--;
            return 0;
        }
        return s->revision;
    }
    return 0;
}

static int host_signature_ok(void){
    static const unsigned char prologue[MOVE_STOLEN]={0x4c,0x8b,0xdc,0x53,0x48,0x81,0xec,0xd0,0x00,0x00,0x00,0x41,0x0f,0x29,0x7b,0xd8};
    static const unsigned char posLoad[9]={0xf3,0x44,0x0f,0x10,0x8b,0x7c,0x02,0x00,0x00};
    static const unsigned char dist80[8]={0xf3,0x0f,0x10,0x25,0xd6,0x8e,0x3e,0x00};
    static const unsigned char mul15[8]={0xf3,0x0f,0x59,0x3d,0xd0,0xf4,0x3d,0x00};
    return readable(gHost+SUPPORTED_MOVE_RVA,MOVE_STOLEN)&&!memcmp(gHost+SUPPORTED_MOVE_RVA,prologue,sizeof(prologue))&&
           readable(gHost+0x003dc562u,sizeof(posLoad))&&!memcmp(gHost+0x003dc562u,posLoad,sizeof(posLoad))&&
           readable(gHost+0x003dc57au,sizeof(dist80))&&!memcmp(gHost+0x003dc57au,dist80,sizeof(dist80))&&
           readable(gHost+0x003dc5d4u,sizeof(mul15))&&!memcmp(gHost+0x003dc5d4u,mul15,sizeof(mul15));
}

/* RC7-BASE-DEBUG: settings are intentionally hardcoded in the DLL.
   No BTWNetSync.ini is read or created. */

static void clear_state(PlayerSmoothState *s){memset(s,0,sizeof(*s));}
static PlayerSmoothState *state_for(void *player,ULONGLONG now){
    PlayerSmoothState *freeSlot=0,*oldest=&gStates[0];
    for(unsigned i=0;i<MAX_TRACKED;i++){
        PlayerSmoothState *s=&gStates[i];
        if(s->player==player){if(now-s->lastSeenMs>2000u){clear_state(s);s->player=player;}s->lastSeenMs=now;return s;}
        if(!s->player){if(!freeSlot)freeSlot=s;}
        else if(s->lastSeenMs<oldest->lastSeenMs)oldest=s;
    }
    PlayerSmoothState *s=freeSlot?freeSlot:oldest;clear_state(s);s->player=player;s->lastSeenMs=now;return s;
}
static unsigned count_tracked(ULONGLONG now){unsigned n=0;for(unsigned i=0;i<MAX_TRACKED;i++){if(gStates[i].player&&now-gStates[i].lastSeenMs<30000)n++;else if(gStates[i].player&&now-gStates[i].lastSeenMs>=30000)clear_state(&gStates[i]);}return n;}

#include "netsync_timeline.h"
#include "remote_movement53.h"


static float vec_len3(const float v[3]){float x=v[0]*v[0]+v[1]*v[1]+v[2]*v[2];return x>0.f?__builtin_sqrtf(x):0.f;}
static int vec_norm3(float v[3]){float n=vec_len3(v);if(n<.00001f)return 0;v[0]/=n;v[1]/=n;v[2]/=n;return 1;}
static unsigned hash_text2(const char *a,const char *b){unsigned h=2166136261u;const char *p=a?a:"";for(;*p;p++){h^=(unsigned char)*p;h*=16777619u;}h^=0xffu;h*=16777619u;p=b?b:"";for(;*p;p++){h^=(unsigned char)*p;h*=16777619u;}return h?h:1u;}
static ProjectileSmoothState *projectile_state(unsigned family,int id,ULONGLONG now){ProjectileSmoothState *freeSlot=0,*oldest=&gProjectileStates[0];for(unsigned i=0;i<MAX_PROJECTILE_SMOOTH;i++){ProjectileSmoothState *s=&gProjectileStates[i];if(s->used&&s->family==family&&s->projectileId==id){if(now-s->lastMs>500u){s->count=s->head=0;}s->lastMs=now;return s;}if(!s->used&&!freeSlot)freeSlot=s;if(s->lastMs<oldest->lastMs)oldest=s;}ProjectileSmoothState *s=freeSlot?freeSlot:oldest;memset(s,0,sizeof(*s));s->used=1;s->family=family;s->projectileId=id;s->lastMs=now;return s;}
static AnimationSmoothState *anim_state(void *anim,unsigned family,ULONGLONG now){AnimationSmoothState *freeSlot=0,*oldest=&gAnimationStates[0];for(unsigned i=0;i<MAX_ANIM_SMOOTH;i++){AnimationSmoothState *s=&gAnimationStates[i];if(s->used&&s->anim==anim&&s->family==family){return s;}if(!s->used&&!freeSlot)freeSlot=s;if(s->lastMs<oldest->lastMs)oldest=s;}AnimationSmoothState *s=freeSlot?freeSlot:oldest;memset(s,0,sizeof(*s));s->used=1;s->anim=anim;s->family=family;s->lastMs=now;return s;}

BTW_MODULE_API unsigned BTWNetSync_GetBridgeABI(void){return BTWNETSYNC_BRIDGE_ABI;}
BTW_MODULE_API int BTWNetSync_FilterDirection(unsigned family,int projectileId,float dt,const float inDir[3],float outDir[3]){
    if((gGameplayThread&&gGameplayThread!=GetCurrentThreadId())||!gInstalled||!gEnabled||!inDir||!outDir||projectileId<0||!readable(inDir,12)||!readable(outDir,12))return 0;
    float cur[3]={inDir[0],inDir[1],inDir[2]};if(!f_sane(cur[0])||!f_sane(cur[1])||!f_sane(cur[2]))return 0;if(!vec_norm3(cur))return 0;ULONGLONG now=GetTickCount64();ProjectileSmoothState *s=projectile_state(family,projectileId,now);unsigned idx=s->head%PROJECTILE_WINDOW_MAX;for(int i=0;i<3;i++)s->hist[idx][i]=cur[i];s->head=(idx+1u)%PROJECTILE_WINDOW_MAX;if(s->count<PROJECTILE_WINDOW_MAX)s->count++;
    unsigned n=s->count<(unsigned)cfgProjectileWindow?s->count:(unsigned)cfgProjectileWindow;float mean[3]={0,0,0};for(unsigned k=0;k<n;k++){unsigned j=(s->head+PROJECTILE_WINDOW_MAX-1u-k)%PROJECTILE_WINDOW_MAX;for(int i=0;i<3;i++)mean[i]+=s->hist[j][i];}float inv=1.f/(float)n;for(int i=0;i<3;i++)mean[i]*=inv;if(!vec_norm3(mean)){memcpy(outDir,cur,12);return 1;}float cw=(float)cfgProjectileCurrentPct*.01f;for(int i=0;i<3;i++)outDir[i]=mean[i]*(1.f-cw)+cur[i]*cw;if(!vec_norm3(outDir))memcpy(outDir,cur,12);gStatus|=STATUS_PROJECTILE_BRIDGE;(void)dt;return 1;
}

/* RC8: no event sequence ID exists in ABI v1. Identical group/start can be a
   legitimate new attack/cast, so time-window suppression and speed averaging were unsafe.
   Pose crossfades belong after keyframe sampling, not in gameplay Animation::play. */
BTW_MODULE_API int BTWNetSync_FilterAnimation(void *anim,unsigned family,unsigned flags,float *speedmult,float *startpoint,const char *group,const char *start){
 (void)family;(void)flags;(void)group;(void)start;
 if(gInstalled&&gEnabled&&anim&&speedmult&&startpoint&&readable(speedmult,4)&&readable(startpoint,4))gStatus|=STATUS_ANIMATION_BRIDGE;
 return 1;
}

#include "remote_movement_install53.h"

/* Internal embedded-module owner query, deliberately absent from PE exports
 * and the 133-entry private API. Weather may accept only this exact owner. */
int BTWNetSync_WeatherMoveOwner55(void **hook,void **original){
    if(hook)*hook=0;if(original)*original=0;
    if(!hook||!original||__atomic_load_n(&gInstalled,__ATOMIC_ACQUIRE)!=1||!gRenderMoveOriginal)return 0;
    *hook=(void *)netsync_render_move_hook;
    memcpy(original,&gRenderMoveOriginal,sizeof(*original));return 1;
}

BTW_MODULE_API unsigned BTWNetSync_GetVersion(void){return BTWNETSYNC_VERSION;}
BTW_MODULE_API unsigned BTWNetSync_GetBuild(void){return BTWNETSYNC_BUILD;}
BTW_MODULE_API unsigned BTWNetSync_GetStatusFlags(void){return gStatus;}
BTW_MODULE_API int BTWNetSync_IsInstalled(void){return gInstalled==1;}
static void pose_reset_epoch(void);
BTW_MODULE_API int BTWNetSync_SetEnabled(int enabled){if(gEnabled!=(enabled?1:0)){pose_reset_epoch();memset(gStates,0,sizeof(gStates));memset(gRemoteRenderIndex,0,sizeof(gRemoteRenderIndex));memset(gProjectileStates,0,sizeof(gProjectileStates));reset_remote_weapon_poses();}gEnabled=enabled?1:0;return gEnabled?1:0;}
BTW_MODULE_API int BTWNetSync_GetStats(BTWNetSyncStats *out){if(!out||!readable(out,sizeof(*out)))return 0;*out=gStats;out->trackedPlayers=count_tracked(GetTickCount64());return 1;}
BTW_MODULE_API void BTWNetSync_Reset(void){pose_reset_epoch();memset(gStates,0,sizeof(gStates));memset(gRemoteRenderIndex,0,sizeof(gRemoteRenderIndex));memset(gProjectileStates,0,sizeof(gProjectileStates));memset(gAnimationStates,0,sizeof(gAnimationStates));reset_remote_weapon_poses();memset(&gStats,0,sizeof(gStats));gStatus&=~(STATUS_ACTIVE|STATUS_PREDICTING|STATUS_PROJECTILE_BRIDGE|STATUS_ANIMATION_BRIDGE);}
static void pose_log_stats(void);
#ifdef BTWNETSYNC_EMBEDDED
static void btw_action_expire(ULONGLONG now);
BTW_MODULE_API void BTWNetSync_ResetAnimationVisual(void);
#endif
BTW_MODULE_API void BTWNetSync_Tick(void){pose_log_stats();static ULONGLONG last=0;ULONGLONG now=GetTickCount64();
#ifdef BTWNETSYNC_EMBEDDED
 btw_action_expire(now);
#endif
 gStats.trackedPlayers=count_tracked(now);if(cfgVerbose&&now-last>=10000){char b[256];_snprintf(b,sizeof(b),"STATS players=%u snapshots=%llu predictedFrames=%llu hardResets=%llu maxGapMs=%u",gStats.trackedPlayers,gStats.snapshots,gStats.predictedFrames,gStats.hardResets,gStats.maxObservedGapMs);b[sizeof(b)-1]=0;log_line(b);last=now;}}
BTW_MODULE_API int BTWNetSync_Shutdown(void){pose_reset_epoch();reset_remote_weapon_poses();gEnabled=0;
#ifdef BTWNETSYNC_EMBEDDED
 BTWNetSync_ResetAnimationVisual();
#endif
 return 1;}

#ifdef BTWNETSYNC_EMBEDDED
#include "action_events.h"
#endif
#include "pose_runtime.h"

BTW_MODULE_API int BTWNetSync_Initialize(void){
    if(gInstalled!=0)return gInstalled==1;gInstalled=-1;
    gHost=(unsigned char*)GetModuleHandleW(0);if(!gHost){gInstalled=0;return 0;}
    DWORD n=GetModuleFileNameW(0,gLogPath,MAX_PATH);if(!n||n>=MAX_PATH){gInstalled=0;return 0;}wchar_t *p=wcsrchr(gLogPath,L'\\');if(!p||p-gLogPath>MAX_PATH-32){gInstalled=0;return 0;}wcscpy(p+1,L"NUL");
    /* RC92: do not create/truncate NetSync diagnostics. */
    log_line("BOOT NETSYNC: 1.5.0 build98; dedicated receiver + render-only remote movement + live Matrixd pose bridge.");
    log_line("ANIM SAFETY: FilterAnimation is reachable only from the original RC7 remote-cast/remote-melee contexts; local Animation::play transitions are untouched.");
    int hashOk=sha256_file(0,kExpectedExeSha256);if(hashOk){gStatus|=STATUS_HASH_OK;log_line("CHECK EXE SHA256: PASS");}else log_line("CHECK EXE SHA256: FAIL");
    int sigOk=host_signature_ok();if(sigOk){gStatus|=STATUS_SIGNATURE_OK;log_line("CHECK DedicatedPlayer::move signature: PASS");}else log_line("CHECK DedicatedPlayer::move signature: FAIL");
    if(!sigOk){log_line("REFUSED: DedicatedPlayer::move signature mismatch; host left untouched.");gStatus|=STATUS_FAILSAFE;gInstalled=0;return 0;}
    if(!hashOk&&!cfgAllowSignatureOnly){log_line("REFUSED: unsupported EXE SHA-256. This build requires the exact supported EXE; no signature-only override is exposed.");gStatus|=STATUS_FAILSAFE;gInstalled=0;return 0;}
    if(!install_hook()){gStatus|=STATUS_FAILSAFE;gInstalled=0;return 0;}
    gStatus|=STATUS_HOOKED;gInstalled=1;
    if(install_remote_equipment_sync()){gStatus|=0x800u;log_line("REMOTE EQUIPMENT READY: packet slot preserved for Combat offhand stance/attack reconstruction.");}else log_line("REMOTE EQUIPMENT REFUSED: exact call-site signature/allocation failed; other NetSync features remain active.");
    if(pose_install())gStatus|=0x400u;else log_line("POSE BRIDGE REFUSED: IAT/signature conflict; remote movement remains active.");
    log_line("READY NETSYNC RC12.53 build98: PlayerList update observes remote packets; renderer filters translation/attitude only; native World, physics and movement duration remain unchanged.");return 1;
}

#ifndef BTWNETSYNC_EMBEDDED
BOOL WINAPI DllMain(HINSTANCE self,DWORD reason,LPVOID reserved){(void)self;(void)reason;(void)reserved;return TRUE;}
#endif
