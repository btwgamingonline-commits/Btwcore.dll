#include "../integration/module_api.h"
/* AI NAV RC10: live binary adapter, included once after network helpers.
   Native KF still samples once, writes NIF channels, then calls setMatrix.
   One IAT slot dispatches ONLY return RVA 0x5056cd through pose_thunk.s.
   No copied KF prologue, no callback traversal, no cached node dereferences.
   Matrixd and unscaled NIF rotation have different formats: do NOT memcpy one
   into the other. Typed source adapter remains a separate alternative.
   Assumptions are validated by exact EXE SHA + byte signatures + RTTI vtables.
   Runtime scope: native AnimationTime sources, named Bip01 child bones.
   Non-biped roots, weapons, effects and accumulation root pass through unchanged. */
#include "BTWBlendBridge.h"
#ifndef POSE_ABI
#define POSE_ABI
#endif
#include "pose_signatures.h"
#ifndef BTWNETSYNC_EMBEDDED
/* Standalone pose runtime tests/builds have no NetSync equipment table. */
static unsigned netsync_remote_weapon_pose(void *anim,ULONGLONG now){(void)anim;(void)now;return 0;}
#endif
#define POSE_CAP 8192u
#define POSE_PROBES 32u
#define POSE_DELETED ((uintptr_t)1)
#define POSE_NODE_VT 0x7e9d20u
#define POSE_SOURCE_VT 0x790cb8u
#define POSE_IAT 0x789b78u
/* Actual IAT address is generated/checked against the PE before building. */
typedef void (POSE_ABI *PoseMatrixFn)(void*,const double*);
typedef void* (POSE_ABI *PoseDeleteFn)(void*,unsigned);
PoseMatrixFn gPoseNativeMatrix;
uintptr_t gPoseReturnAddress;
static PoseDeleteFn poseDeleteOriginal;
void POSE_ABI BTWNetSync_MatrixThunk(void);
static volatile unsigned poseLock,poseEpoch=1;
static unsigned poseInstalled;
static unsigned long long poseCalls,poseApplied,poseTransitions,poseResets,poseSkipped;
/* Local FP arms are a separate opt-in path: no change to the TP rule. */
static int pose_decode(const double*,BTWBlendPose*);
#include "pose_fp_pair.h"
typedef struct {
 uintptr_t node,source,sourceOwner,time,timeOwner,track;
 uintptr_t animation,root,actor;
 ULONGLONG last;
 unsigned epoch,transition,weaponRevision,poseDirect,viewRevision;
 unsigned tpClass,fpClass,fpEligible,fpAttack,fpMotion,fpSampleValid;
 float fpSampleTime;
 PoseFPPairState fp;
 double displayed[16];
 BTWBlendState blend;
} PoseEntry;
static PoseEntry poseEntries[POSE_CAP];
static int pose_trylock(void){unsigned e=0;return __atomic_compare_exchange_n(&poseLock,&e,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);}
static void pose_unlock(void){__atomic_store_n(&poseLock,0,__ATOMIC_RELEASE);}
static double pose_abs(double x){return x<0?-x:x;}
static int pose_finite(double x){return x==x&&x>-10000000.&&x<10000000.;}
static int pose_writable(void*p,size_t n){MEMORY_BASIC_INFORMATION m;if(!p||!VirtualQuery(p,&m,sizeof(m))||m.State!=MEM_COMMIT||(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return 0;unsigned q=m.Protect&255;if(q!=4&&q!=8&&q!=0x40&&q!=0x80)return 0;uintptr_t a=(uintptr_t)p,end=(uintptr_t)m.BaseAddress+m.RegionSize;return a<=end&&n<=end-a;}
static char pose_ascii_lower(char c){return c>='A'&&c<='Z'?(char)(c+32):c;}
static int pose_bone(void*node){
 /* Object::_name at +0x18 verified at NodeMapVisitor::apply RVA 0x4f6e95.
    Native std::string is READ ONLY, never copied/constructed/destroyed here. */
 const unsigned char*s=(const unsigned char*)node+0x18;
 size_t n=*(const size_t*)(s+16),cap=*(const size_t*)(s+24);
 if(n<7||n>63||cap<n)return 0;const char*p=cap>15?*(const char*const*)s:(const char*)s;
 if(!readable(p,n+1)||p[n])return 0;
 const char prefix[]="bip01 ";for(unsigned i=0;i<6;i++)if(pose_ascii_lower(p[i])!=prefix[i])return 0;
 /* TES3MP names several attachment nodes Bip01 as well. Leave their
    local transforms with the equipment/KF owner, along with look bones. */
 static const char *const excluded[]={"head","neck","shortbladeonehand","longbladeonehand",
  "longbladetwoclose","bluntonehand","blunttwoclose","blunttwowide","speartwowide",
  "axeonehand","axetwoclose","marksmanbow","marksmancrossbow","marksmanthrown",
  "attachshield","arrow","weapon bone","weapon bone left","shield bone"};
 for(unsigned i=0;i<sizeof(excluded)/sizeof(excluded[0]);i++){
  const char *a=excluded[i],*b=p+6;
  while(*a&&*a==pose_ascii_lower(*b)){a++;b++;}
  if(!*a&&!*b)return 0;
 }
 return 1;
}
/* OSG uses row-vector matrices. Convert its transposed 3x3 into a standard quat. */
static int pose_decode(const double*m,BTWBlendPose*p){
 for(unsigned i=0;i<16;i++)if(!pose_finite(m[i]))return 0;
 if(pose_abs(m[3])+pose_abs(m[7])+pose_abs(m[11])+pose_abs(m[15]-1)>1e-4)return 0;
 double scales[3];for(unsigned i=0;i<3;i++)scales[i]=__builtin_sqrt(m[i*4]*m[i*4]+m[i*4+1]*m[i*4+1]+m[i*4+2]*m[i*4+2]);
 double s=(scales[0]+scales[1]+scales[2])/3.;if(s<1e-5||s>1000)return 0;
 if(pose_abs(scales[0]-s)+pose_abs(scales[1]-s)+pose_abs(scales[2]-s)>s*.001)return 0;
 double a[3][3];for(unsigned i=0;i<3;i++)for(unsigned j=0;j<3;j++)a[i][j]=m[j*4+i]/s;
 for(unsigned i=0;i<3;i++)for(unsigned j=i+1;j<3;j++)if(pose_abs(a[i][0]*a[j][0]+a[i][1]*a[j][1]+a[i][2]*a[j][2])>.001)return 0;
 double det=a[0][0]*(a[1][1]*a[2][2]-a[1][2]*a[2][1])-a[0][1]*(a[1][0]*a[2][2]-a[1][2]*a[2][0])+a[0][2]*(a[1][0]*a[2][1]-a[1][1]*a[2][0]);
 if(det<.999||det>1.001)return 0;double q[4],t=a[0][0]+a[1][1]+a[2][2];
 if(t>0){double k=2*__builtin_sqrt(t+1);q[3]=.25*k;q[0]=(a[2][1]-a[1][2])/k;q[1]=(a[0][2]-a[2][0])/k;q[2]=(a[1][0]-a[0][1])/k;}
 else {unsigned i=a[1][1]>a[0][0]?1:0;if(a[2][2]>a[i][i])i=2;unsigned j=(i+1)%3,k=(j+1)%3;double v=2*__builtin_sqrt(1+a[i][i]-a[j][j]-a[k][k]);if(v<1e-8)return 0;q[i]=.25*v;q[3]=(a[k][j]-a[j][k])/v;q[j]=(a[j][i]+a[i][j])/v;q[k]=(a[k][i]+a[i][k])/v;}
 for(unsigned i=0;i<4;i++)p->rotation[i]=(float)q[i];for(unsigned i=0;i<3;i++)p->position[i]=(float)m[12+i];p->scale=(float)s;return 1;
}
static void pose_encode(const BTWBlendPose*p,double*m,float*rot){
 double x=p->rotation[0],y=p->rotation[1],z=p->rotation[2],w=p->rotation[3];
 double k=2/(x*x+y*y+z*z+w*w);
 double a[9]={1-k*(y*y+z*z),k*(x*y-z*w),k*(x*z+y*w),k*(x*y+z*w),1-k*(x*x+z*z),k*(y*z-x*w),k*(x*z-y*w),k*(y*z+x*w),1-k*(x*x+y*y)};
 memset(m,0,16*sizeof(double));m[15]=1;
 for(unsigned i=0;i<3;i++){m[12+i]=p->position[i];for(unsigned j=0;j<3;j++){m[j*4+i]=a[i*3+j]*p->scale;rot[i*3+j]=(float)a[i*3+j];}}
}
static PoseEntry*pose_slot(uintptr_t node,ULONGLONG now){
 unsigned h=(unsigned)((node>>4)^(node>>19))&(POSE_CAP-1);PoseEntry*freeSlot=0;
 for(unsigned i=0;i<POSE_PROBES;i++){
  PoseEntry*e=&poseEntries[(h+i)&(POSE_CAP-1)];
  if(e->node==node)return e;
  if(!freeSlot&&(!e->node||e->node==POSE_DELETED||now-e->last>2000))freeSlot=e;
  /* A never-used slot terminates the collision chain. Expiry and deletion
     leave the chain intact, so another live player's track cannot be missed. */
  if(!e->node)break;
 }
 if(freeSlot){memset(freeSlot,0,sizeof(*freeSlot));freeSlot->node=node;}return freeSlot;
}
/* RC11: register live NPC source ownership once per actor update. The source
   objects at Animation+0x88 + i*16 are verified at constructor 0x461eb..0x4627c.
   NpcAnimation::mViewMode+0x4c8 is verified at setRenderBin 0x6ac64.
   No cached C++ pointer is dereferenced. Unregistered sources pass through. */
#define POSE_SCOPE_CAP 4096u
typedef struct {uintptr_t source,owner,carrier,animation,objectRoot,actorRef;double carrierMatrix[16];ULONGLONG last;unsigned firstPerson,weaponRevision,poseDirect,viewRevision,fpPolicy,blendGroup;} PoseScope;
static PoseScope poseScopes[POSE_SCOPE_CAP];
static ULONGLONG poseFrameTime;
typedef void* (POSE_ABI *PoseRunFn)(void*,void*,float);
static PoseRunFn poseRunOriginal;
static PoseScope*pose_scope(uintptr_t source,int create,ULONGLONG now){
 unsigned h=(unsigned)((source>>4)^(source>>19))&(POSE_SCOPE_CAP-1);
 PoseScope *freeSlot=0;
 for(unsigned i=0;i<8;i++){
  PoseScope*s=&poseScopes[(h+i)&(POSE_SCOPE_CAP-1)];
  if(s->source==source)return s;
  if(create&&!freeSlot&&(!s->source||now-s->last>500))freeSlot=s;
  if(!s->source)break;
 }
 return freeSlot;
}
#ifdef BTWNETSYNC_EMBEDDED
/* H30 is dispatched before the native run with the live Animation pointer. */
int BTWSkills_CastBeforeRun(void *anim);
int BTWSkills_CastPoseDirect(void *anim);
void BTWCombat_BeforeRun(void *anim);
int BTWCombat_ThrowPoseDirect(void *anim);
void BTWCombat_AfterRun(void *anim);
int BTWCombat_GetCarrierMatrixPolicy(void *anim,void **node,double *matrix);
unsigned BTWCombat_FirstPersonPosePolicy(void *anim);
#endif
static void*POSE_ABI pose_run(void*anim,void*out,float dt){
 #ifdef BTWNETSYNC_EMBEDDED
 /* Native run advances the animation clock; KF matrix callbacks run later
    during OSG traversal. Keep the phase policy with each source scope, not
    in a temporary global that disappears as soon as this function returns. */
 BTWCombat_BeforeRun(anim);
 btw_action_before_run(anim);
 BTWSkills_CastBeforeRun(anim);
 int castOrConsumeDirect=BTWSkills_CastPoseDirect(anim)||btw_action_pose_direct(anim);
 int castDirect=castOrConsumeDirect||BTWCombat_ThrowPoseDirect(anim);
 #else
 int castDirect=0;
 #endif
 void *result=poseRunOriginal(anim,out,dt);
 void *carrier=0;double carrierMatrix[16];unsigned fpPolicy=0;
#ifdef BTWNETSYNC_EMBEDDED
 BTWCombat_AfterRun(anim);
 fpPolicy=BTWCombat_FirstPersonPosePolicy(anim);
 if(castOrConsumeDirect)fpPolicy=0;
 if(!BTWCombat_GetCarrierMatrixPolicy(anim,&carrier,carrierMatrix))carrier=0;
#endif
 if(gEnabled&&readable(anim,0x4cc)&&pose_trylock()){
  ULONGLONG now=GetTickCount64();poseFrameTime=now;unsigned view=*(unsigned*)((char*)anim+0x4c8);
  /* Snapshot identity from this live Animation only. Stored keys are compared
     numerically; no retained actor, scene or controller pointer is read. */
  uintptr_t objectRoot=*(uintptr_t*)((char*)anim+0x48u),actorRef=*(uintptr_t*)((char*)anim+0xe0u);
  unsigned weaponRevision=netsync_remote_weapon_pose(anim,now);
  /* A remote left carrier is attached by Combat after equipment reception.
     Treat a change of that marker as a pose generation transition so cached
     hand matrices cannot bleed across an equip/unequip, controller replacement
     or actor identity change. */
  for(unsigned b=0;b<4;b++){
   uintptr_t src=*(uintptr_t*)((char*)anim+0x88+b*16),owner=*(uintptr_t*)((char*)anim+0x90+b*16);
   if(!src||!owner)continue;
   PoseScope*entry=pose_scope(src,1,now);
   if(entry){
    if(entry->source==src&&(entry->firstPerson!=(view!=0)||entry->owner!=owner))entry->viewRevision++;
    entry->source=src;entry->owner=owner;entry->last=now;entry->firstPerson=view!=0;entry->weaponRevision=weaponRevision;entry->poseDirect=castDirect!=0;entry->fpPolicy=fpPolicy;entry->blendGroup=b;
    entry->animation=(uintptr_t)anim;entry->objectRoot=objectRoot;entry->actorRef=actorRef;
    entry->carrier=(uintptr_t)carrier;if(carrier)memcpy(entry->carrierMatrix,carrierMatrix,sizeof(carrierMatrix));
   }
  }
  pose_unlock();
 }
 return result;
}
/* Exactly one native setter call. Never feed display smoothing back into the
   native unkeyed NIF rotation/scale channels or camera/procedural controllers. */
void POSE_ABI BTWNetSync_MatrixHook(void*node,const double*target,void*track,void*visitor){
 (void)visitor;
 double matrix[16];float rotation[9];int apply=0;const double *nativeTarget=target;
 if(!gEnabled||!node||!target||!track)goto native;
 /* These three pointers are live arguments at the SHA/signature-gated native
    setter call. Native code has just read/written them; no per-bone VirtualQuery. */
 uintptr_t src=*(uintptr_t*)((char*)track+0x18),owner=*(uintptr_t*)((char*)track+0x20);
 if(!src||*(uintptr_t*)src!=(uintptr_t)(gHost+POSE_SOURCE_VT))goto native;
 uintptr_t time=*(uintptr_t*)(src+8),timeOwner=*(uintptr_t*)(src+16);
 if(!time)goto native;
 if(!pose_trylock())goto native;
 PoseScope*scope=pose_scope(src,0,0);
 if(!scope||scope->owner!=owner||poseFrameTime-scope->last>500){pose_unlock();goto native;}
 if(scope->carrier==(uintptr_t)node){
  memcpy(matrix,scope->carrierMatrix,sizeof(matrix));nativeTarget=matrix;pose_unlock();goto native;
 }
 if(*(uintptr_t*)node!=(uintptr_t)(gHost+POSE_NODE_VT)){pose_unlock();goto native;}
 ULONGLONG now=scope->last;
 PoseEntry*e=pose_slot((uintptr_t)node,now);
 if(!e){poseSkipped++;pose_unlock();goto native;}
 unsigned epoch=__atomic_load_n(&poseEpoch,__ATOMIC_RELAXED);
 int newGraph=e->epoch!=epoch||e->animation!=scope->animation||e->root!=scope->objectRoot||
     e->actor!=scope->actorRef||now<e->last||now-e->last>500;
 if(newGraph){
  e->tpClass=e->fpClass=0;
  e->animation=scope->animation;e->root=scope->objectRoot;e->actor=scope->actorRef;
 }
 if(scope->firstPerson){
  /* Only the live local combat policy can opt in. Classification of
     rejected names is cached too; weapon/camera nodes incur no repeated read. */
  if(!e->fpClass||e->epoch!=epoch)e->fpClass=pose_fp_pair_classify(node);
  unsigned side=e->fpClass==2?4u:e->fpClass==3?8u:0u;
  unsigned allowed=(scope->fpPolicy>>4)&3u; /* zero: both, bit0: left, bit1: right */
  unsigned eligible=(scope->fpPolicy&1u)&&side&&scope->blendGroup==e->fpClass&&
   (!allowed||(allowed&(side>>2)));
  unsigned attacking=(scope->fpPolicy&side)!=0, motion=scope->fpPolicy>>8;
  /* AnimationTime's live shared float was just sampled by native KF. Detect
     an actual backward sample (loop/phase seam), never a shared_ptr change.
     An attacking arm still passes through byte exactly in pair_step below. */
  float sampleTime=0;if(eligible)memcpy(&sampleTime,(const void*)time,sizeof(sampleTime));
  unsigned sampleValid=eligible&&pose_finite(sampleTime);
  int rewound=!attacking&&sampleValid&&e->fpSampleValid&&sampleTime+.0001f<e->fpSampleTime;
  int reset=newGraph||(e->source==src&&(e->sourceOwner!=owner||e->viewRevision!=scope->viewRevision))||
   !e->fpEligible||!eligible;
  int changed=e->source!=src||e->track!=(uintptr_t)track||e->weaponRevision!=scope->weaponRevision||
   e->fpMotion!=motion||(e->fpAttack&&!attacking)||rewound;
  if(eligible){
   poseCalls++;
   if(reset)poseResets++;
   else if(changed){e->transition++;poseTransitions++;}
   apply=pose_fp_pair_step(&e->fp,e->displayed,target,now,reset,changed,attacking,matrix);
   if(apply)poseApplied++;
  }else e->fp.active=0;
  e->fpEligible=eligible;e->fpAttack=attacking;e->fpMotion=motion;
  e->fpSampleTime=sampleTime;e->fpSampleValid=sampleValid;
  e->source=src;e->sourceOwner=owner;e->time=time;e->timeOwner=timeOwner;
  e->track=(uintptr_t)track;e->last=now;e->epoch=epoch;
  e->weaponRevision=scope->weaponRevision;e->poseDirect=scope->poseDirect;e->viewRevision=scope->viewRevision;
  if(eligible)memcpy(e->displayed,apply?matrix:target,sizeof(e->displayed));
  pose_unlock();
  if(apply){gPoseNativeMatrix(node,matrix);return;}
  goto native;
 }
 e->fpEligible=0;e->fp.active=0;
 if(!e->tpClass)e->tpClass=pose_bone(node)?1:2;
 if(e->tpClass==2){
  e->epoch=epoch;e->last=now;
  pose_unlock();goto native;
 }
 poseCalls++;
 int reset=newGraph||e->source!=src||e->sourceOwner!=owner||e->weaponRevision!=scope->weaponRevision||
     e->poseDirect!=scope->poseDirect||e->viewRevision!=scope->viewRevision;
 if(reset){
  memset(&e->blend,0,sizeof(e->blend));e->blend.size=sizeof(e->blend);poseResets++;
 }
 int changed=e->track!=(uintptr_t)track||e->time!=time||e->timeOwner!=timeOwner;
 if(changed){e->transition++;poseTransitions++;}
 if(!scope->poseDirect&&!reset&&(changed||e->blend.active)){
  BTWBlendPose from,to,out;
  /* BlendPose reads the displayed pose only when its transition changes.
     During the remaining transition frames its stored start pose is already
     validated. Reuse it and avoid a second matrix decomposition per bone. */
  int validFrom;
  if(changed)validFrom=pose_decode(e->displayed,&from);
  else {from=e->blend.from;validFrom=1;}
  if(validFrom&&pose_decode(target,&to)){
   BTWBlendRule rule={.15f,3u};
   /* Translation and scale remain exactly native: retain bone lengths/root motion. */
   if(BTWNetSync_BlendPose(&e->blend,&from,&to,(double)now*.001,e->transition,2,0,&rule,&out)&&e->blend.active){
    pose_encode(&out,matrix,rotation);matrix[12]=target[12];matrix[13]=target[13];matrix[14]=target[14];apply=1;poseApplied++;
   }
  }else {e->blend.initialized=0;e->blend.active=0;}
 }else {
  e->blend.initialized=1;e->blend.transition=e->transition;e->blend.lastTime=(double)now*.001;e->blend.active=0;
 }
 e->source=src;e->sourceOwner=owner;e->time=time;e->timeOwner=timeOwner;e->track=(uintptr_t)track;e->last=now;e->epoch=epoch;e->weaponRevision=scope->weaponRevision;e->poseDirect=scope->poseDirect;e->viewRevision=scope->viewRevision;
 memcpy(e->displayed,apply?matrix:target,sizeof(e->displayed));
 pose_unlock();
 if(apply){gPoseNativeMatrix(node,matrix);return;}
native:
 gPoseNativeMatrix(node,nativeTarget);
}
static void*POSE_ABI pose_delete(void*node,unsigned flags){
 /* Remove numerical keys while object is still live. No stale node is read. */
 if(pose_trylock()){
  unsigned h=(unsigned)(((uintptr_t)node>>4)^((uintptr_t)node>>19))&(POSE_CAP-1);
  for(unsigned i=0;i<POSE_PROBES;i++){
   PoseEntry*e=&poseEntries[(h+i)&(POSE_CAP-1)];
   if(!e->node)break;
   if(e->node==(uintptr_t)node){e->node=POSE_DELETED;break;}
  }
  pose_unlock();
 }else __atomic_add_fetch(&poseEpoch,1,__ATOMIC_RELAXED);
 return poseDeleteOriginal(node,flags);
}
BTW_MODULE_API int BTWNetSync_IsPoseInstalled(void){return poseInstalled!=0;}
BTW_MODULE_API int BTWNetSync_GetPoseStats(unsigned long long*out,unsigned count){
 if(count<6||!pose_writable(out,6*sizeof(*out))||!pose_trylock())return 0;
 out[0]=poseCalls;out[1]=poseApplied;out[2]=poseTransitions;out[3]=poseResets;out[4]=poseSkipped;out[5]=poseInstalled;pose_unlock();return 1;
}
static int pose_install(void){
 for(unsigned i=0;i<sizeof(poseSignatures)/sizeof(poseSignatures[0]);i++){const PoseSignature*s=&poseSignatures[i];if(!readable(gHost+s->rva,s->size)||memcmp(gHost+s->rva,s->bytes,s->size))return 0;}
 static const unsigned char callsite[]={0x48,0x8d,0x54,0x24,0x30,0x48,0x8b,0xcb,0xff,0x15,0xab,0x44,0x28,0x00};
 if(memcmp(gHost+0x5056bf,callsite,sizeof(callsite)))return 0;
 void**run=(void**)(gHost+0x799d58u); /* NpcAnimation::runAnimation, slot 5 */
 static const unsigned char runBytes[]={0x40,0x53,0x56,0x57,0x48,0x81,0xec,0x90,0x0,0x0,0x0,0xf,0x29,0xb4,0x24,0x80,0x0,0x0,0x0,0xf,0x29,0x7c,0x24,0x70,0x44,0xf,0x29,0x44,0x24,0x60};
 if(*run!=gHost+0x6a9b0u||memcmp(gHost+0x6a9b0u,runBytes,sizeof(runBytes)))return 0;
 void**slot=(void**)(gHost+POSE_IAT),**dtor=(void**)(gHost+POSE_NODE_VT+8);
 HMODULE osg=GetModuleHandleW(L"osg.dll");if(!osg)return 0;
 void*setter=GetProcAddress(osg,"?setMatrix@MatrixTransform@osg@@QEAAXAEBVMatrixd@2@@Z");
 if(!setter||*slot!=setter||*dtor!=gHost+0x5c0ed0)return 0;
 gPoseNativeMatrix=(PoseMatrixFn)setter;poseDeleteOriginal=(PoseDeleteFn)*dtor;gPoseReturnAddress=(uintptr_t)(gHost+0x5056cd);
 poseRunOriginal=(PoseRunFn)*run;
 DWORD a,b,c,unused;if(!VirtualProtect(dtor,8,PAGE_EXECUTE_READWRITE,&a))return 0;
 if(!VirtualProtect(slot,8,PAGE_EXECUTE_READWRITE,&b)){VirtualProtect(dtor,8,a,&unused);return 0;}
 if(!VirtualProtect(run,8,PAGE_EXECUTE_READWRITE,&c)){VirtualProtect(slot,8,b,&unused);VirtualProtect(dtor,8,a,&unused);return 0;}
 /* Aligned atomic stores, no live instruction bytes rewritten. Do not unload DLL. */
 __atomic_store_n(run,(void*)&pose_run,__ATOMIC_RELEASE);
 __atomic_store_n(dtor,(void*)&pose_delete,__ATOMIC_RELEASE);
 __atomic_store_n(slot,(void*)&BTWNetSync_MatrixThunk,__ATOMIC_RELEASE);
 VirtualProtect(run,8,c,&unused);VirtualProtect(slot,8,b,&unused);VirtualProtect(dtor,8,a,&unused);poseInstalled=1;
 log_line("POSE BRIDGE INSTALLED RC11: registered NPC sources; native channels preserved; TP rotation rule unchanged; local combat FP arm recovery opt-in.");return 1;
}

static void pose_log_stats(void){
 static ULONGLONG last;ULONGLONG now=GetTickCount64();if(now-last<10000||!poseInstalled)return;last=now;
 unsigned long long x[6];if(BTWNetSync_GetPoseStats(x,6)){char b[240];_snprintf(b,sizeof(b),"POSE STATS calls=%llu applied=%llu transitions=%llu resets=%llu tableFull=%llu installed=%llu",x[0],x[1],x[2],x[3],x[4],x[5]);b[sizeof(b)-1]=0;log_line(b);}
}

static void pose_reset_epoch(void){__atomic_add_fetch(&poseEpoch,1,__ATOMIC_RELAXED);}
