#ifndef BTW_SF_LIGHTNING_COLLISION22_H
#define BTW_SF_LIGHTNING_COLLISION22_H
/* Exact accepted Win64 PE, built with double-precision Bullet. Its callback
   shrinks closestHitFraction before its whitelist check, and Projectile::hit
   retains the first accepted contact. During our own synchronous sweep, collect
   the nearest admitted native result, then replay that original callback once
   inside btCollisionWorld::convexSweepTest, before the scheduler releases its
   world lock. Ordinary physics and all native damage keep their original path. */
#define SF22_COLLISION_RVA 0x32bb70u
#define SF22_COLLISION_VTABLE_RVA 0x7bc8e0u
#define SF22_BULLET_SWEEP_RVA 0x6ac060u
#define SF22_ACTOR_PTR_RVA 0x321e30u
#define SF22_PROJECTILE_CASTER_RVA 0x325eb0u
#define SF22_IS_VALID_TARGET_RVA 0x3260c0u
typedef double (*Sf22CollisionFn)(void *,void *,unsigned char);
typedef void (*Sf22BulletSweepFn)(void *,const void *,const void *,const void *,void *,double);
typedef SfPtr *(*Sf22PhysicsPtrFn)(void *,SfPtr *);
typedef unsigned char (*Sf22ValidTargetFn)(void *,const SfPtr *);
static Sf22CollisionFn sf22CollisionOriginal;
static Sf22BulletSweepFn sf22SweepOriginal;
static Sf22PhysicsPtrFn sf22ActorPtr,sf22ProjectileCaster;
static Sf22ValidTargetFn sf22IsValidTarget;
typedef struct {
 void *projectile,*callback;DWORD thread;int found;double fraction;unsigned char normalWorld;
 unsigned char result[0x60] __attribute__((aligned(16)));
} Sf22SweepCapture;
static Sf22SweepCapture *sf22SweepCaptureNow;
static DWORD sf22SweepOwnerThread;
static int sf22CollisionReady;
static void *sf_make_trampoline(unsigned char *target,size_t stolen);
static int sf_patch_jump(unsigned char *target,size_t stolen,void *hook);
static Sf22SweepCapture *sf22_capture_current(void){
 /* The atomic thread owner is tested BEFORE reading the stack pointer. Only
    that same thread can publish/pop it; other physics workers never touch it. */
 DWORD thread=GetCurrentThreadId();
 if(!thread||__atomic_load_n(&sf22SweepOwnerThread,__ATOMIC_ACQUIRE)!=thread)return 0;
 return sf22SweepCaptureNow;
}
static int sf22_capture_begin(Sf22SweepCapture *capture,Sf22SweepCapture **previous){
 if(!capture||!readable(capture->projectile,0x180)||!previous||!__atomic_load_n(&sf22CollisionReady,__ATOMIC_ACQUIRE))return 0;
 DWORD thread=GetCurrentThreadId();if(!thread)return 0;
 DWORD owner=__atomic_load_n(&sf22SweepOwnerThread,__ATOMIC_ACQUIRE);
 if(owner!=thread){
  DWORD empty=0;
  if(!__atomic_compare_exchange_n(&sf22SweepOwnerThread,&empty,thread,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return 0;
 }
 *previous=sf22SweepCaptureNow;capture->thread=thread;sf22SweepCaptureNow=capture;
 return 1;
}
static void sf22_capture_end(Sf22SweepCapture *capture,Sf22SweepCapture *previous){
 if(sf22_capture_current()!=capture)return;
 sf22SweepCaptureNow=previous;
 if(!previous)__atomic_store_n(&sf22SweepOwnerThread,0,__ATOMIC_RELEASE);
}
static int sf22_callback_owned(const Sf22SweepCapture *capture,const void *callback){
 return capture&&readable(callback,0xc0)&&*(void**)callback==host+SF22_COLLISION_VTABLE_RVA&&
  *(void**)((char*)callback+0xb8)==capture->projectile;
}
static double sf22_collision_hook(void *callback,void *result,unsigned char normalWorld){
 if(!sf22CollisionOriginal)return 1.;
 Sf22SweepCapture *capture=sf22_capture_current();
 if(__atomic_load_n(&sf22CollisionReady,__ATOMIC_ACQUIRE)&&capture&&capture->projectile&&capture->callback==callback&&
    sf22_callback_owned(capture,callback)){
  if(!readable(result,0x58))return 1.;
  void *collider=*(void**)result;if(!readable(collider,0x200))return 1.;
  if(collider==*(void**)((char*)callback+0xb0))return 1.; /* Native caster object. */
  if(collider==*(void**)((char*)capture->projectile+0x80))return 1.; /* Own bolt. */
  void *broadphase=*(void**)((char*)collider+0x180);if(!readable(broadphase,0xc))return 1.;
  unsigned group=*(unsigned*)((char*)broadphase+8);
  if(group==4u||group==16u){
   void *holder=*(void**)((char*)collider+0x1f8);if(!readable(holder,group==4u?0x70:0x180))return 1.;
   SfPtr actor={0};Sf22PhysicsPtrFn get=group==4u?sf22ActorPtr:sf22ProjectileCaster;
   if(!get||!sf22IsValidTarget)return 1.;get(holder,&actor);
   if(!sf22IsValidTarget(capture->projectile,&actor))return 1.;
  }
  double fraction=*(double*)((char*)result+0x50);
  if(!(fraction>=0.&&fraction<=1.))return 1.;
  if(!capture->found||fraction<capture->fraction){
   memcpy(capture->result,result,0x58);
   capture->normalWorld=normalWorld;capture->fraction=fraction;capture->found=1;
  }
  /* A rejected contact never shortens this fraction. Only native geometry is
     compared; no ray target is fabricated and shape-info pointers are unused. */
  *(double*)((char*)callback+8)=capture->fraction;
  return capture->fraction;
 }
 return sf22CollisionOriginal(callback,result,normalWorld);
}
static int sf22_collision_replay(Sf22SweepCapture *capture){
 if(!capture||!capture->callback||!capture->found||!sf22CollisionOriginal)return 0;
 /* callback is the original live scheduler stack object; result holds only
    actual native fields. Its borrowed shapeInfo pointer is never dereferenced
    by the exact original callback. Both remain inside the native world lock. */
 sf22CollisionOriginal(capture->callback,capture->result,capture->normalWorld);return 1;
}
static void sf22_collision_sweep_hook(void *world,const void *shape,const void *from,const void *to,void *callback,double allowedPenetration){
 if(!sf22SweepOriginal)return;
 Sf22SweepCapture *capture=sf22_capture_current();
 int owned=__atomic_load_n(&sf22CollisionReady,__ATOMIC_ACQUIRE)&&capture&&!capture->callback&&
  sf22_callback_owned(capture,callback);
 if(owned){capture->callback=callback;capture->found=0;capture->fraction=1.;}
 sf22SweepOriginal(world,shape,from,to,callback,allowedPenetration);
 if(owned){sf22_collision_replay(capture);capture->callback=0;}
}
static int sf22_collision_install(void){
 if(__atomic_load_n(&sf22CollisionReady,__ATOMIC_ACQUIRE))return 1;
 if(!host||!sfHitsHookReady||!sfProcessHitsOriginal)return 0;
 static const unsigned char callback[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x48,0x89,0x70,0x10,0x48,0x89,0x78,0x18};
 static const unsigned char sweep[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x18,0x48,0x89,0x70,0x20,0x55,0x57,0x41,0x56};
 static const unsigned char getter[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57,0x48,0x83,0xec,0x20};
 if(!readable(host+SF22_COLLISION_RVA,sizeof(callback))||memcmp(host+SF22_COLLISION_RVA,callback,sizeof(callback))||
    !readable(host+SF22_BULLET_SWEEP_RVA,sizeof(sweep))||memcmp(host+SF22_BULLET_SWEEP_RVA,sweep,sizeof(sweep))||
    !readable(host+SF22_ACTOR_PTR_RVA,sizeof(getter))||memcmp(host+SF22_ACTOR_PTR_RVA,getter,sizeof(getter))||
    !readable(host+SF22_PROJECTILE_CASTER_RVA,sizeof(getter))||memcmp(host+SF22_PROJECTILE_CASTER_RVA,getter,sizeof(getter))||
    !readable(host+SF22_IS_VALID_TARGET_RVA,sizeof(getter))||memcmp(host+SF22_IS_VALID_TARGET_RVA,getter,sizeof(getter))){
  log_line("INSTANT SHOCK REFUSED: native collision/Ptr getter signatures mismatch.");return 0;
 }
 void *tr=sf_make_trampoline(host+SF22_COLLISION_RVA,sizeof(callback));if(!tr)return 0;
 void *sweepTr=sf_make_trampoline(host+SF22_BULLET_SWEEP_RVA,sizeof(sweep));if(!sweepTr)return 0;
 memcpy(&sf22CollisionOriginal,&tr,sizeof(tr));
 memcpy(&sf22SweepOriginal,&sweepTr,sizeof(sweepTr));
 void *actor=host+SF22_ACTOR_PTR_RVA,*caster=host+SF22_PROJECTILE_CASTER_RVA,*valid=host+SF22_IS_VALID_TARGET_RVA;
 memcpy(&sf22ActorPtr,&actor,sizeof(actor));memcpy(&sf22ProjectileCaster,&caster,sizeof(caster));memcpy(&sf22IsValidTarget,&valid,sizeof(valid));
 if(!sf_patch_jump(host+SF22_COLLISION_RVA,sizeof(callback),(void*)&sf22_collision_hook))return 0;
 if(!sf_patch_jump(host+SF22_BULLET_SWEEP_RVA,sizeof(sweep),(void*)&sf22_collision_sweep_hook))return 0;
 __atomic_store_n(&sf22CollisionReady,1,__ATOMIC_RELEASE);log_line("INSTANT SHOCK READY: scoped nearest native contact replay inside scheduler world lock.");return 1;
}
#endif
