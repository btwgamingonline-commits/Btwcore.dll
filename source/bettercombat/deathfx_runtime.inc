#include "../integration/module_api.h"
/* RC12.21: exact TES3MP 0.8.1 Win64 host ABI; included after postfx helpers.
   Events carry copied positions and opaque identities, never owned actors. */
#include "deathfx_policy.h"
#define BDFX_ENABLE_ASH_REMAINS 0
#if BDFX_ENABLE_ASH_REMAINS
#include "deathfx_assets.h"
#include "dustfx_assets.h"
#endif
#define BDFX_RVA_KILL 0x455f80u
#define BDFX_RVA_VISIBILITY 0x45c210u
#define BDFX_RVA_EFFECT_TICK 0x3bff50u
#define BDFX_RVA_IS_DEAD 0x367dd0u
#define BDFX_RVA_DEATH_FINISHED 0x367de0u
#define BDFX_RVA_DEDICATED_PLAYER 0x3df000u
#define BDFX_RVA_POSITION 0x24d560u
#define BDFX_RVA_CC_RESURRECT 0x45bf10u
#define BDFX_RVA_CC_UPDATE 0x45ccf0u
#define BDFX_RVA_EFFECT_UPDATE 0x711c0u
#define BDFX_NPC_CLASS_VTABLE 0x7bd2c0u
#define BDFX_CREATURE_CLASS_VTABLE 0x7bcd40u
#define BDFX_KILL_STOLEN 17u
#define BDFX_VISIBILITY_STOLEN 18u
#define BDFX_EFFECT_TICK_STOLEN 15u
#define BDFX_CC_RESURRECT_STOLEN 16u
#define BDFX_CC_UPDATE_STOLEN 14u
#define BDFX_EFFECT_UPDATE_STOLEN 16u
typedef int (*BDFxKillFn)(void*);
typedef void (*BDFxVisibilityFn)(void*,float);
typedef unsigned char (*BDFxEffectTickFn)(void*,const PtrABI*,const void*,float);
typedef unsigned char (*BDFxStatsBoolFn)(void*);
typedef unsigned char (*BDFxPlayerFn)(const PtrABI*);
typedef void *(*BDFxStatsFn)(void*,const PtrABI*);
typedef PositionABI *(*BDFxPositionFn)(void*);
typedef void (*BDFxResurrectFn)(void*);
typedef void (*BDFxCCUpdateFn)(void*,float);
typedef void (*BDFxEffectUpdateFn)(void*,float);
static BDFxKillFn bdKillOriginal;
static BDFxEffectTickFn bdEffectTickOriginal;
static BDFxResurrectFn bdResurrectOriginal;
static unsigned bdPlayerDeaths,bdSkippedPlayers;
static unsigned bdStrongEnabled=1;
#if BDFX_ENABLE_ASH_REMAINS
static BDFxVisibilityFn bdVisibilityOriginal;
static BDFxCCUpdateFn bdCCUpdateOriginal;
static BDFxEffectUpdateFn bdEffectUpdateOriginal;
static BDFxPolicy bdPolicy;
static NativeString bdModels[BDFX_ASSET_COUNT];
static NativeString bdDustModels[BDDUST_ASSET_COUNT];
/* SpawnEffect returns void and owns each finite scene independently. A policy
   reversal/retirement must not release its renderer budget prematurely. */
static float bdRenderLeases[BDFX_MAX_ACTIVE];
static unsigned bdRenderLive,bdRenderPeak;
static Vec3f bdPositions[BDFX_MAX_RECORDS];
static float bdScales[BDFX_MAX_RECORDS];
static ULONGLONG bdQueuedAt[BDFX_MAX_RECORDS],bdSeenFrame[BDFX_MAX_RECORDS],bdFrameSerial;
static unsigned bdRenderCount;
static unsigned bdCauseCounts[4];
static unsigned bdLocalTouched;
static unsigned bdDeathEnabled=1,bdFadeEnabled=1;
static int bdStringsReady;
#endif
static unsigned bdAccentPending;
static ULONGLONG bdLastAccentAt;
static Vec3f bdAccentPosition;
static const unsigned char bdKillSig[BDFX_KILL_STOLEN]={0x48,0x89,0x5c,0x24,0x10,0x57,0x48,0x83,0xec,0x40,0x83,0xb9,0xc0,0,0,0,0};
static const unsigned char bdVisibilitySig[BDFX_VISIBILITY_STOLEN]={0x48,0x89,0x5c,0x24,0x10,0x57,0x48,0x83,0xec,0x70,0x48,0x8b,0xf9,0x0f,0x29,0x7c,0x24,0x50};
static const unsigned char bdEffectTickSig[BDFX_EFFECT_TICK_STOLEN]={0x48,0x8b,0xc4,0x55,0x53,0x56,0x57,0x41,0x56,0x41,0x57,0x48,0x8d,0x68,0xa1};
static const unsigned char bdResurrectSig[BDFX_CC_RESURRECT_STOLEN]={0x40,0x57,0x48,0x83,0xec,0x20,0x83,0xb9,0xc0,0,0,0,0,0x48,0x8b,0xf9};
static const unsigned char bdCCUpdateSig[BDFX_CC_UPDATE_STOLEN]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55};
static const unsigned char bdEffectUpdateSig[BDFX_EFFECT_UPDATE_STOLEN]={0x48,0x89,0x5c,0x24,0x10,0x56,0x48,0x83,0xec,0x40,0x48,0x8b,0x01,0x48,0x8b,0xf1};
static int bd_signature(unsigned rva,const unsigned char *sig,size_t n){return readable(gHost+rva,n)&&!memcmp(gHost+rva,sig,n);}
static int bd_preflight(void){
 static const unsigned char dead[]={0x0f,0xb6,0x81,0xa0,0x01,0,0,0xc3};
 static const unsigned char finished[]={0x0f,0xb6,0x81,0xa1,0x01,0,0,0xc3};
 static const unsigned char player[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x83,0x39,0,0x48,0x8b,0xd9,0x74,0x3a};
 static const unsigned char position[]={0x48,0x8d,0x41,0x60,0xc3};
 if(!bd_signature(BDFX_RVA_KILL,bdKillSig,sizeof(bdKillSig))||!bd_signature(BDFX_RVA_EFFECT_TICK,bdEffectTickSig,sizeof(bdEffectTickSig))||!bd_signature(BDFX_RVA_IS_DEAD,dead,sizeof(dead))||!bd_signature(BDFX_RVA_DEATH_FINISHED,finished,sizeof(finished))||!bd_signature(BDFX_RVA_DEDICATED_PLAYER,player,sizeof(player))||!bd_signature(BDFX_RVA_POSITION,position,sizeof(position)))return 0;
 if(!bd_signature(BDFX_RVA_CC_RESURRECT,bdResurrectSig,sizeof(bdResurrectSig)))return 0;
#if BDFX_ENABLE_ASH_REMAINS
 if(!bd_signature(BDFX_RVA_VISIBILITY,bdVisibilitySig,sizeof(bdVisibilitySig))||
    !bd_signature(BDFX_RVA_CC_UPDATE,bdCCUpdateSig,sizeof(bdCCUpdateSig))||
    !bd_signature(BDFX_RVA_EFFECT_UPDATE,bdEffectUpdateSig,sizeof(bdEffectUpdateSig)))return 0;
#endif
 for(unsigned i=0;i<2;i++){
  unsigned vt=i?BDFX_CREATURE_CLASS_VTABLE:BDFX_NPC_CLASS_VTABLE;
  unsigned getter=i?0x3309a0u:0x3387a0u;
  if(!readable(gHost+vt+0x30,8)||*(void**)(gHost+vt+0x30)!=(void*)(gHost+getter))return 0;
 }
 return 1;
}
static const char *bd_native_text(const NativeString *s){
 if(!readable(s,sizeof(*s))||s->size>1023||s->capacity<s->size)return 0;
 const char *p=s->capacity<16?s->data.small:s->data.heap;
 return readable(p,(size_t)s->size+1)&&p[s->size]==0?p:0;
}
static int bd_actor(const PtrABI *ptr,void **statsOut,const char **idOut){
 if(!readable(ptr,sizeof(*ptr))||!ptr->mRef||ptr->mContainerStore||!readable(ptr->mRef,0x48))return 0;
 void *cls=*(void**)((unsigned char*)ptr->mRef+8);if(!readable(cls,8))return 0;
 void *vt=*(void**)cls;
 if(vt!=(void*)(gHost+BDFX_NPC_CLASS_VTABLE)&&vt!=(void*)(gHost+BDFX_CREATURE_CLASS_VTABLE))return 0;
 BDFxStatsFn getStats=(BDFxStatsFn)*(void**)((unsigned char*)vt+0x30);
 void *stats=getStats(cls,ptr);if(!readable(stats,0x20c))return 0;
 const char *id=bd_native_text((NativeString*)((unsigned char*)ptr->mRef+0x28));if(!id)return 0;
 if(statsOut)*statsOut=stats;if(idOut)*idOut=id;return 1;
}
static int bd_native_blood_allowed(const PtrABI *ptr){
 void *stats=0;
 /* Unknown/non-actor pointers keep native handling. Known actors must still
    be alive with positive health, including local and remote players. */
 if(!bd_actor(ptr,&stats,0))return 1;
 return *(float*)((unsigned char*)stats+0x70)>0.f&&
  !((BDFxStatsBoolFn)(gHost+BDFX_RVA_IS_DEAD))(stats);
}
static int bd_player(const PtrABI *ptr,const char *id){return (id&&!_stricmp(id,"player"))||((BDFxPlayerFn)(gHost+BDFX_RVA_DEDICATED_PLAYER))(ptr);}
static int bd_position(const PtrABI *ptr,Vec3f *p){
 void *rd=((PtrGetRefDataFn)(gHost+RVA_PTR_GET_REFDATA))(ptr);if(!readable(rd,0x78))return 0;
 PositionABI *pos=((BDFxPositionFn)(gHost+BDFX_RVA_POSITION))(rd);if(!readable(pos,sizeof(*pos)))return 0;
 p->x=pos->pos[0];p->y=pos->pos[1];p->z=pos->pos[2];
 return p->x>-10000000.f&&p->x<10000000.f&&p->y>-10000000.f&&p->y<10000000.f&&p->z>-10000000.f&&p->z<10000000.f;
}
#if BDFX_ENABLE_ASH_REMAINS
static float bd_scale(const PtrABI *ptr){
 /* Supported host uses SceneUtil::PositionAttitudeTransform with Vec3f scale
    at 0x120, not the similarly named OSG class with Vec3d members. */
 void *node=bc_ptr_node(ptr);if(!bc_pat_node(node))return 1.f;
 const float *scale=(const float*)((unsigned char*)node+0x120);float s=scale[0];
 if(scale[1]>s)s=scale[1];if(scale[2]>s)s=scale[2];
 if(!(s>0.f)||s>64.f)return 1.f;if(s<0.25f)s=0.25f;if(s>4.f)s=4.f;return s;
}
#endif
static BDFxKey bd_key(void *cc,const PtrABI *ptr,void *stats){
 const unsigned char *ref=(const unsigned char*)ptr->mRef;
 ULONGLONG refToken=(ULONGLONG)*(const uint32_t*)(ref+0x18)|((ULONGLONG)*(const uint32_t*)(ref+0x20)<<32);
 ULONGLONG actorToken=(ULONGLONG)*(const uint32_t*)(ref+0x1c)|((ULONGLONG)*(const uint32_t*)((unsigned char*)stats+0x208)<<32);
 BDFxKey key={(uintptr_t)ptr->mRef,(uintptr_t)ptr->mCell,(uintptr_t)cc,refToken,actorToken};return key;
}
#if BDFX_ENABLE_ASH_REMAINS
static unsigned bd_duration(unsigned tier){return tier?bdDustDurationMs[tier-1u]:bdFxDurationMs[0];}
static int bd_local_player(const PtrABI *ptr){
 if(!readable(ptr,sizeof(*ptr))||!readable(ptr->mRef,0x48))return 0;
 const char *id=bd_native_text((NativeString*)((unsigned char*)ptr->mRef+0x28));
 return id&&!_stricmp(id,"player");
}
static int bd_candidate(const PtrABI *ptr){
 for(unsigned i=0;i<BDFX_MAX_RECORDS;i++)if(bdPolicy.records[i].used&&bdPolicy.records[i].key.ref==(uintptr_t)ptr->mRef)return 1;
 return 0;
}
static BDFxRecord *bd_live_record(void *cc,const PtrABI *ptr,void *stats){
 BDFxKey key=bd_key(cc,ptr,stats);BDFxRecord *found=0;
 for(unsigned i=0;i<BDFX_MAX_RECORDS;i++){
  BDFxRecord *r=&bdPolicy.records[i];if(!r->used||r->key.ref!=key.ref)continue;
  if(bdfx_same_actor(r->key,key)){r->key=key;found=r;}
  else {BDFxKey old=r->key;bdfx_forget(&bdPolicy,old);}
 }
 return found;
}
static int bd_queue_record(BDFxRecord *r,const PtrABI *ptr){
 unsigned slot=(unsigned)(r-bdPolicy.records);
 if(!bd_position(ptr,&bdPositions[slot])){BDFxKey key=r->key;bdfx_forget(&bdPolicy,key);bdPolicy.dropped++;return 0;}
 bdScales[slot]=bd_scale(ptr);
 bdQueuedAt[slot]=GetTickCount64();bdSeenFrame[slot]=0;
 if(bd_local_player(ptr))bdLocalTouched=1;
 return 1;
}
static void bd_begin_reform(void *cc,const PtrABI *ptr,void *stats,int confirmed){
 BDFxRecord *r=bd_live_record(cc,ptr,stats);
 if(r&&!r->player){BDFxKey key=r->key;bdfx_forget(&bdPolicy,key);return;}
 if(r&&r->phase==BDFX_PHASE_REFORM)return;
 if(r&&!r->emitted){
  /* A death that was never rendered never hid the model. Preserve its normal
     visibility instead of showing a reverse cloud for an unseen collapse. */
  BDFxKey key=r->key;bdfx_forget(&bdPolicy,key);return;
 }
 if(!r){
  /* Native resurrect can replace the controller during a shrine teleport.
     A confirmed death-state reset allows a bounded ash reform at the new
     position, even when no old live controller is retained. */
  if(!confirmed||(!bd_local_player(ptr)&&!bd_player(ptr,0))||!bdDeathEnabled||!(gStatus&BC_STATUS_DEATH_ASSETS))return;
  r=bdfx_start(&bdPolicy,bd_key(cc,ptr,stats),BDFX_KIND_ASH,1,bd_duration(1));if(!r)return;
  bdPolicy.accepted--;r->player=1;r->emitted=1;r->ageMs=r->durationMs;
 }
 float alpha=bdfx_alpha(r);
 if(!bdfx_reform(&bdPolicy,r,bd_duration(r->tier),alpha)){
  BDFxKey key=r->key;bdfx_forget(&bdPolicy,key);return;
 }
 bd_queue_record(r,ptr);
}
#endif
static HealthTrack *bd_track(void *stats,const PtrABI *ptr){
 HealthTrack *h=health_slot(stats);if(h->stats!=stats){memset(h,0,sizeof(*h));h->stats=stats;}
 if(ptr){BDFxKey key=bd_key(0,ptr,stats);if(h->ref!=ptr->mRef||h->cell!=ptr->mCell||h->refToken!=key.refToken||h->actorToken!=key.actorToken){memset(h,0,sizeof(*h));h->stats=stats;}
  h->ref=ptr->mRef;h->cell=ptr->mCell;h->refToken=key.refToken;h->actorToken=key.actorToken;}
 h->stamp=GetTickCount64();return h;
}
static void bd_queue_accent(const Vec3f *pos){
 ULONGLONG now=GetTickCount64();if(!bdStrongEnabled||bdAccentPending||!pos||(bdLastAccentAt&&now-bdLastAccentAt<BDFX_ACCENT_GUARD_MS))return;
 bdAccentPosition=*pos;bdAccentPending=1;bdLastAccentAt=now;
}
static void bd_note_blood(const PtrABI *ptr,const Vec3f *pos){
 void *stats=0;if(!bd_actor(ptr,&stats,0)||!pos)return;
 HealthTrack *h=bd_track(stats,ptr);h->pos=*pos;h->bloodAt=GetTickCount64();h->physicalPending=1;
}
static void bd_health_changed(void *stats,float before,float after,float maximum){
 (void)maximum;
 HealthTrack *h=bd_track(stats,0);if(!(before>0.f&&before>after))return;
 h->kind=BDFX_KIND_ASH;h->damageAt=GetTickCount64();
 h->lethal=after<=0.f;
 h->physicalPending=0;
}
static unsigned char bd_hook_effect_tick(void *stats,const PtrABI *ptr,const void *effectKey,float magnitude){
#ifdef BTW_BETTERCOMBAT_EMBEDDED
 if(BTWCombat_BlockEffectTick68(ptr,effectKey,magnitude))return 1;
 if(magnitude>0.f&&readable(effectKey,8)){
  int effect=*(const int*)effectKey;
  if(effect==14||effect==15||effect==16||effect==23||effect==27||effect==86||effect==135)
   magnitude=sf_guard_health216(magnitude,BTWSkills_LocalRank205(ptr,5,5));
 }
#endif
 float before=readable(stats,0x74)?*(float*)((unsigned char*)stats+0x70):0.f;
 unsigned char result=bdEffectTickOriginal(stats,ptr,effectKey,magnitude);
 if(!(gStatus&BC_STATUS_ACTIVE)||!readable(stats,0x74)||!readable(effectKey,8))return result;
 float after=*(float*)((unsigned char*)stats+0x70);if(!(before>0.f&&before>after))return result;
 void *liveStats=0;if(!bd_actor(ptr,&liveStats,0)||liveStats!=stats)return result;
 HealthTrack *h=bd_track(stats,ptr);h->kind=bdfx_kind_for_effect(*(const int*)effectKey);h->damageAt=GetTickCount64();h->physicalPending=0;
 h->lethal=after<=0.f;
 Vec3f pos;if(bd_position(ptr,&pos)){pos.z+=42.f;h->pos=pos;}
 return result;
}
static int bd_hook_kill(void *cc){
 int eligible=0,isPlayer=0;PtrABI ptr={0};void *stats=0;const char *id=0;Vec3f pos;
 if((gStatus&BC_STATUS_ACTIVE)&&readable(cc,0xc4)&&*(int*)((unsigned char*)cc+0xc0)==0){
  ptr=*(PtrABI*)((unsigned char*)cc+8);
  if(bd_actor(&ptr,&stats,&id)&&((BDFxStatsBoolFn)(gHost+BDFX_RVA_IS_DEAD))(stats)&&!((BDFxStatsBoolFn)(gHost+BDFX_RVA_DEATH_FINISHED))(stats)){
   isPlayer=bd_player(&ptr,id);eligible=bd_position(&ptr,&pos);
  }
 }
 int result=bdKillOriginal(cc);
 if(!eligible||result!=0||!(gStatus&BC_STATUS_ACTIVE))return result;
 unsigned tier=bdfx_tier(id);HealthTrack *h=health_slot(stats);ULONGLONG now=GetTickCount64();
 if(isPlayer&&!tier)tier=1;
 BDFxKey key=bd_key(cc,&ptr,stats);
 int freshLethal=h->stats==stats&&h->ref==ptr.mRef&&h->cell==ptr.mCell&&h->refToken==key.refToken&&h->actorToken==key.actorToken&&h->lethal&&h->damageAt&&now>=h->damageAt&&now-h->damageAt<=1000ull;
#if BDFX_ENABLE_ASH_REMAINS
 unsigned kind=freshLethal?h->kind:BDFX_KIND_ASH;
 if(bdDeathEnabled&&(gStatus&BC_STATUS_DEATH_ASSETS)){
  /* Native state None -> Result_DeathAnimStarted proves a new lifetime even if
     resurrection and the next lethal hit occur between visibility updates. */
  BDFxRecord *prior=bd_live_record(cc,&ptr,stats);if(prior){BDFxKey old=prior->key;bdfx_forget(&bdPolicy,old);}
  BDFxRecord *r=bdfx_start(&bdPolicy,key,kind,tier,bd_duration(tier));
  if(r){r->player=(unsigned)isPlayer;if(bd_queue_record(r,&ptr)){bdCauseCounts[kind]++;if(isPlayer)bdPlayerDeaths++;}}
 }
#else
 if(isPlayer){bdPlayerDeaths++;bdSkippedPlayers++;}
#endif
 /* This is the only event that can arm sparks/slow motion: native kill()
    accepted a living-controller -> death-animation transition. Health loss,
    contact queries, blocked attacks and object impacts cannot arm it. */
 Vec3f accent=pos;accent.z+=42.f;
 if(freshLethal)accent=h->pos;
 bd_queue_accent(&accent);
 bdAccentAllowed=1;
 int slow=0;
 if(bdSlowEnabled&&(!gLastKillTriggeredAt||now-gLastKillTriggeredAt>=1500ull)){
  ULONGLONG fight=gEncounterStartedAt&&now>=gEncounterStartedAt?now-gEncounterStartedAt:0;
  if(fight>=LONG_ENCOUNTER_MS||tier==3u){slow=start_slowmo(BIG_SLOWMO_SCALE,BIG_SLOWMO_DURATION_MS,"DEATH: tier3/long fight slow motion");gEncounterStartedAt=0;}
  else if(((uint32_t)(now^(now>>13)^(uintptr_t)stats)%100u)<SMALL_SLOWMO_CHANCE_PCT)slow=start_slowmo(SMALL_SLOWMO_SCALE,SMALL_SLOWMO_DURATION_MS,"DEATH: short slow motion");
  if(slow)gLastKillTriggeredAt=now;
 }
 bdAccentAllowed=0;
 start_shake(tier>=2u?1.35f:0.9f,1.f);
 return result;
}
#if BDFX_ENABLE_ASH_REMAINS
static void bd_hook_visibility(void *cc,float visibility){
 if((gStatus&BC_STATUS_ACTIVE)&&(bdPolicy.accepted||bdPolicy.reformed)&&readable(cc,0xc4)){
  const PtrABI *ptr=(const PtrABI*)((unsigned char*)cc+8);
  if(bd_candidate(ptr)){
   void *stats=0;BDFxRecord *r=0;
   if(bd_actor(ptr,&stats,0))r=bd_live_record(cc,ptr,stats);
   if(r){
    int dead=((BDFxStatsBoolFn)(gHost+BDFX_RVA_IS_DEAD))(stats)!=0;
    if(!dead&&r->phase==BDFX_PHASE_COLLAPSE){bd_begin_reform(cc,ptr,stats,0);r=bd_live_record(cc,ptr,stats);}
    if(r){
     unsigned slot=(unsigned)(r-bdPolicy.records);bdSeenFrame[slot]=bdFrameSerial;
     if(!r->emitted)bd_position(ptr,&bdPositions[slot]);
     if(bdFadeEnabled){float alpha=bdfx_alpha(r);if(visibility>alpha)visibility=alpha;}
     if(r->phase==BDFX_PHASE_REFORM&&!r->active&&r->emitted){BDFxKey key=r->key;bdfx_forget(&bdPolicy,key);}
    }
   }
  }
 }
 /* CharacterController's original function applies invisibility/chameleon
    after the distance factor. Never force a cloaked player opaque. */
 bdVisibilityOriginal(cc,visibility);
}
#endif
static void bd_hook_resurrect(void *cc){
 int wasDead=readable(cc,0xc4)&&*(int*)((unsigned char*)cc+0xc0)!=0;
 bdResurrectOriginal(cc);
#ifdef BTW_BETTERCOMBAT_EMBEDDED
 if(wasDead&&readable(cc,0xc4)&&*(int*)((unsigned char*)cc+0xc0)==0){
  const PtrABI *ptr=(const PtrABI*)((unsigned char*)cc+8);void *stats=0;
  if(bd_actor(ptr,&stats,0))BTWSkills_ApplySecondLife68(ptr,stats);
 }
#endif
#if BDFX_ENABLE_ASH_REMAINS
 if(wasDead&&(gStatus&BC_STATUS_ACTIVE)&&(gStatus&BC_STATUS_DEATH_HOOK)&&readable(cc,0xc4)&&*(int*)((unsigned char*)cc+0xc0)==0){
  const PtrABI *ptr=(const PtrABI*)((unsigned char*)cc+8);void *stats=0;
  if(bd_actor(ptr,&stats,0))bd_begin_reform(cc,ptr,stats,1);
 }
#endif
}
#if BDFX_ENABLE_ASH_REMAINS
static void bd_hook_cc_update(void *cc,float simulationDt){
 bdCCUpdateOriginal(cc,simulationDt);
 if(!(gStatus&BC_STATUS_ACTIVE)||!readable(cc,0xc4))return;
 if(!bdPolicy.accepted&&!bdPolicy.reformed&&!bdLocalTouched)return;
 const PtrABI *ptr=(const PtrABI*)((unsigned char*)cc+8);
 if(bd_candidate(ptr)){
  void *stats=0;if(bd_actor(ptr,&stats,0)){
   BDFxRecord *r=bd_live_record(cc,ptr,stats);
   if(r){
    if(!((BDFxStatsBoolFn)(gHost+BDFX_RVA_IS_DEAD))(stats)&&r->phase==BDFX_PHASE_COLLAPSE)bd_begin_reform(cc,ptr,stats,0);
    r=bd_live_record(cc,ptr,stats);
    if(r){unsigned slot=(unsigned)(r-bdPolicy.records);bdSeenFrame[slot]=bdFrameSerial;if(!r->emitted)bd_position(ptr,&bdPositions[slot]);}
   }
  }
 }
 /* Actors::updateVisibility intentionally skips the local player. The live
    CC callback supplies opacity and restores it after any dropped/recycled
    record, while continuing to respect original invisibility effects. */
 if(bdLocalTouched&&bd_local_player(ptr))bd_hook_visibility(cc,1.f);
}
static void bd_hook_effect_update(void *manager,float simulationDt){
 bdEffectUpdateOriginal(manager,simulationDt);
 if(!(gStatus&BC_STATUS_ACTIVE))return;
 bdfx_advance(&bdPolicy,simulationDt*1000.f);
 float elapsed=simulationDt*1000.f;
 if(elapsed>0.f&&elapsed<=10000.f){
  for(unsigned i=0;i<BDFX_MAX_ACTIVE;i++)if(bdRenderLeases[i]>0.f){
   bdRenderLeases[i]-=elapsed;if(!(bdRenderLeases[i]>0.f)){bdRenderLeases[i]=0.f;if(bdRenderLive)bdRenderLive--;}
  }
 }
}
#endif
static void bd_tick_after_world(float simulationDt){
 (void)simulationDt;
 if(!(gStatus&BC_STATUS_ACTIVE))return;
#if !BDFX_ENABLE_ASH_REMAINS
 if(!bdAccentPending)return;
#endif
 void *env=((EnvGetFn)(gHost+RVA_ENV_GET))();void *world=env?((EnvGetWorldFn)(gHost+RVA_ENV_GET_WORLD))(env):0;
#if BDFX_ENABLE_ASH_REMAINS
 ULONGLONG now=GetTickCount64();
 for(unsigned i=0;i<BDFX_MAX_RECORDS;i++){
  BDFxRecord *r=&bdPolicy.records[i];
  if(r->used&&!r->emitted&&(!world||(now>=bdQueuedAt[i]&&now-bdQueuedAt[i]>1000ull))){BDFxKey key=r->key;bdfx_forget(&bdPolicy,key);bdPolicy.dropped++;}
 }
 if(!world){
  bdAccentPending=0;
  for(unsigned i=0;i<BDFX_MAX_RECORDS;i++)if(bdPolicy.records[i].used){BDFxKey key=bdPolicy.records[i].key;bdfx_forget(&bdPolicy,key);}
  memset(bdRenderLeases,0,sizeof(bdRenderLeases));bdRenderLive=0;return;
 }
#else
 if(!world){bdAccentPending=0;return;}
#endif
 if(bdAccentPending){bdAccentAllowed=1;if(gStatus&BC_STATUS_RESOURCES_OK)render_model(world,IDX_IMPACT_METAL,&bdAccentPosition,0.62f);bdAccentAllowed=0;bdAccentPending=0;start_shake(0.6f,0.8f);}
#if BDFX_ENABLE_ASH_REMAINS
 for(unsigned i=0;i<BDFX_MAX_RECORDS;i++){
  BDFxRecord *r=&bdPolicy.records[i];if(!r->used||!r->active||r->emitted||bdSeenFrame[i]!=bdFrameSerial)continue;
  unsigned lease=BDFX_MAX_ACTIVE;
  for(unsigned j=0;j<BDFX_MAX_ACTIVE;j++)if(!(bdRenderLeases[j]>0.f)){lease=j;break;}
  if(lease==BDFX_MAX_ACTIVE){BDFxKey key=r->key;bdfx_forget(&bdPolicy,key);bdPolicy.dropped++;continue;}
  /* Reserve before spawn. Forgetting/reversing the phase does not cancel a
     finite World effect, so its lease stays until its own duration elapses. */
  bdRenderLeases[lease]=r->durationMs+100.f;bdRenderLive++;if(bdRenderLive>bdRenderPeak)bdRenderPeak=bdRenderLive;
  NativeString *model=r->tier?&bdDustModels[r->kind*6u+(r->tier-1u)*2u+r->phase]:&bdModels[r->kind*4u];
  ((SpawnEffectFn)(gHost+RVA_SPAWN_EFFECT))(world,model,&gEmpty,&bdPositions[i],bdScales[i],0);
  r->emitted=1;bdRenderCount++;
 }
#endif
}
static int bd_resources(void){
 wchar_t ini[MAX_PATH];make_path(ini,MAX_PATH,L"BTWCore.ini");
#define BDFX_OPTION(dst,key) dst=GetPrivateProfileIntW(L"BetterCombat",L##key,1,ini)!=0
 BDFX_OPTION(bdStrongEnabled,"StrongHit");BDFX_OPTION(bdSlowEnabled,"SlowMotion");
#if BDFX_ENABLE_ASH_REMAINS
 BDFX_OPTION(bdDeathEnabled,"DeathFX");BDFX_OPTION(bdFadeEnabled,"DeathFade");
 wchar_t path[MAX_PATH];
#undef BDFX_OPTION
 for(unsigned i=0;i<BDFX_ASSET_COUNT;i++){
  make_path(path,MAX_PATH,L"Data Files\\");size_t at=wcslen(path),n=strlen(bdFxModelPaths[i]);if(at+n>=MAX_PATH)return 0;
  for(size_t j=0;j<=n;j++)path[at+j]=(wchar_t)(unsigned char)bdFxModelPaths[i][j];if(!file_exists(path))return 0;
 }
 for(unsigned i=0;i<BDDUST_ASSET_COUNT;i++){
  make_path(path,MAX_PATH,L"Data Files\\");size_t at=wcslen(path),n=strlen(bdDustModelPaths[i]);if(at+n>=MAX_PATH)return 0;
  for(size_t j=0;j<=n;j++)path[at+j]=(wchar_t)(unsigned char)bdDustModelPaths[i][j];if(!file_exists(path))return 0;
 }
 make_path(path,MAX_PATH,L"Data Files\\textures\\btw\\deathfx\\ash.tga");if(!file_exists(path))return 0;
 make_path(path,MAX_PATH,L"Data Files\\textures\\btw\\dustfx\\dust_fleck.tga");if(!file_exists(path))return 0;
 make_path(path,MAX_PATH,L"Data Files\\textures\\btw\\dustfx\\singularity_point.tga");if(!file_exists(path))return 0;
 for(unsigned i=0;i<BDFX_ASSET_COUNT;i++){ns_make_empty(&bdModels[i]);ns_assign(&bdModels[i],bdFxModelPaths[i]);}
 for(unsigned i=0;i<BDDUST_ASSET_COUNT;i++){ns_make_empty(&bdDustModels[i]);ns_assign(&bdDustModels[i],bdDustModelPaths[i]);}
 bdStringsReady=1;gStatus|=BC_STATUS_DEATH_ASSETS;return 1;
#else
#undef BDFX_OPTION
 return 1;
#endif
}
#if BDFX_ENABLE_ASH_REMAINS
static int bd_prepare_hooks(void){
 bdKillOriginal=(BDFxKillFn)make_trampoline(gHost+BDFX_RVA_KILL,BDFX_KILL_STOLEN);
 bdVisibilityOriginal=(BDFxVisibilityFn)make_trampoline(gHost+BDFX_RVA_VISIBILITY,BDFX_VISIBILITY_STOLEN);
 bdEffectTickOriginal=(BDFxEffectTickFn)make_trampoline(gHost+BDFX_RVA_EFFECT_TICK,BDFX_EFFECT_TICK_STOLEN);
 bdResurrectOriginal=(BDFxResurrectFn)make_trampoline(gHost+BDFX_RVA_CC_RESURRECT,BDFX_CC_RESURRECT_STOLEN);
 bdCCUpdateOriginal=(BDFxCCUpdateFn)make_trampoline(gHost+BDFX_RVA_CC_UPDATE,BDFX_CC_UPDATE_STOLEN);
 bdEffectUpdateOriginal=(BDFxEffectUpdateFn)make_trampoline(gHost+BDFX_RVA_EFFECT_UPDATE,BDFX_EFFECT_UPDATE_STOLEN);
 return bdKillOriginal&&bdVisibilityOriginal&&bdEffectTickOriginal&&bdResurrectOriginal&&bdCCUpdateOriginal&&bdEffectUpdateOriginal;
}
static int bd_install_hooks(void){
 if(!patch_abs_jump(gHost+BDFX_RVA_KILL,BDFX_KILL_STOLEN,(void*)bd_hook_kill))return 0;
 if(!patch_abs_jump(gHost+BDFX_RVA_VISIBILITY,BDFX_VISIBILITY_STOLEN,(void*)bd_hook_visibility)){patch_bytes(gHost+BDFX_RVA_KILL,bdKillSig,sizeof(bdKillSig));return 0;}
 if(!patch_abs_jump(gHost+BDFX_RVA_EFFECT_TICK,BDFX_EFFECT_TICK_STOLEN,(void*)bd_hook_effect_tick)){patch_bytes(gHost+BDFX_RVA_VISIBILITY,bdVisibilitySig,sizeof(bdVisibilitySig));patch_bytes(gHost+BDFX_RVA_KILL,bdKillSig,sizeof(bdKillSig));return 0;}
 if(!patch_abs_jump(gHost+BDFX_RVA_CC_RESURRECT,BDFX_CC_RESURRECT_STOLEN,(void*)bd_hook_resurrect))goto rollback;
 if(!patch_abs_jump(gHost+BDFX_RVA_CC_UPDATE,BDFX_CC_UPDATE_STOLEN,(void*)bd_hook_cc_update)){patch_bytes(gHost+BDFX_RVA_CC_RESURRECT,bdResurrectSig,sizeof(bdResurrectSig));goto rollback;}
 if(!patch_abs_jump(gHost+BDFX_RVA_EFFECT_UPDATE,BDFX_EFFECT_UPDATE_STOLEN,(void*)bd_hook_effect_update)){
  patch_bytes(gHost+BDFX_RVA_CC_UPDATE,bdCCUpdateSig,sizeof(bdCCUpdateSig));patch_bytes(gHost+BDFX_RVA_CC_RESURRECT,bdResurrectSig,sizeof(bdResurrectSig));goto rollback;
 }
 gStatus|=BC_STATUS_DEATH_HOOK|BC_STATUS_MAGIC_CAUSE;if(bdFadeEnabled)gStatus|=BC_STATUS_DEATH_FADE;return 1;
rollback:
 patch_bytes(gHost+BDFX_RVA_EFFECT_TICK,bdEffectTickSig,sizeof(bdEffectTickSig));patch_bytes(gHost+BDFX_RVA_VISIBILITY,bdVisibilitySig,sizeof(bdVisibilitySig));patch_bytes(gHost+BDFX_RVA_KILL,bdKillSig,sizeof(bdKillSig));return 0;
}
BTW_MODULE_API unsigned BetterCombat_GetDeathCount(void){return bdPolicy.accepted;}
BTW_MODULE_API unsigned BetterCombat_GetDeathRendered(void){return bdRenderCount;}
BTW_MODULE_API unsigned BetterCombat_GetDeathActive(void){return bdPolicy.active;}
BTW_MODULE_API unsigned BetterCombat_GetDeathDropped(void){return bdPolicy.dropped;}
BTW_MODULE_API unsigned BetterCombat_GetDeathCauseCount(unsigned kind){return kind<4?bdCauseCounts[kind]:0;}
BTW_MODULE_API unsigned BetterCombat_GetDeathPlayerSkipped(void){return bdSkippedPlayers;}
BTW_MODULE_API unsigned BetterCombat_GetPlayerDeathCount(void){return bdPlayerDeaths;}
BTW_MODULE_API unsigned BetterCombat_GetDustReformCount(void){return bdPolicy.reformed;}
BTW_MODULE_API unsigned BetterCombat_GetDustRenderLive(void){return bdRenderLive;}
BTW_MODULE_API unsigned BetterCombat_GetDustRenderPeak(void){return bdRenderPeak;}
#else
/* Keep the confirmed-death cue, magic block and native SecondLife hook.
   No character alpha, collapse rendering or ash asset initialization. */
BOOL WINAPI VirtualFree(LPVOID,SIZE_T,DWORD);
static int bd_install_finisher_hooks(void){
 struct Site {
  unsigned rva;
  const unsigned char *signature;
  size_t size;
  void *hook;
  void *code;
 } sites[]={
  {BDFX_RVA_KILL,bdKillSig,sizeof(bdKillSig),(void*)bd_hook_kill,0},
  {BDFX_RVA_EFFECT_TICK,bdEffectTickSig,sizeof(bdEffectTickSig),(void*)bd_hook_effect_tick,0},
  {BDFX_RVA_CC_RESURRECT,bdResurrectSig,sizeof(bdResurrectSig),(void*)bd_hook_resurrect,0}
 };
 unsigned patched=0;
 for(unsigned i=0;i<3;i++){
  sites[i].code=make_trampoline(gHost+sites[i].rva,sites[i].size);
  if(!sites[i].code)goto fail;
 }
 bdKillOriginal=(BDFxKillFn)sites[0].code;
 bdEffectTickOriginal=(BDFxEffectTickFn)sites[1].code;
 bdResurrectOriginal=(BDFxResurrectFn)sites[2].code;
 for(;patched<3;patched++){
  const struct Site *site=sites+patched;
  if(!patch_abs_jump(gHost+site->rva,site->size,site->hook))goto fail;
 }
 gStatus|=BC_STATUS_DEATH_HOOK|BC_STATUS_MAGIC_CAUSE;
 return 1;
fail:
 for(unsigned i=0;i<3;i++){
  const struct Site *site=sites+i;
  if(site->code&&(i>=patched||patch_bytes(gHost+site->rva,site->signature,site->size)))
   VirtualFree(site->code,0,0x8000u);
 }
 return 0;
}
BTW_MODULE_API unsigned BetterCombat_GetDeathCount(void){return 0;}
BTW_MODULE_API unsigned BetterCombat_GetDeathRendered(void){return 0;}
BTW_MODULE_API unsigned BetterCombat_GetDeathActive(void){return 0;}
BTW_MODULE_API unsigned BetterCombat_GetDeathDropped(void){return 0;}
BTW_MODULE_API unsigned BetterCombat_GetDeathCauseCount(unsigned kind){(void)kind;return 0;}
BTW_MODULE_API unsigned BetterCombat_GetDeathPlayerSkipped(void){return bdSkippedPlayers;}
BTW_MODULE_API unsigned BetterCombat_GetPlayerDeathCount(void){return bdPlayerDeaths;}
BTW_MODULE_API unsigned BetterCombat_GetDustReformCount(void){return 0;}
BTW_MODULE_API unsigned BetterCombat_GetDustRenderLive(void){return 0;}
BTW_MODULE_API unsigned BetterCombat_GetDustRenderPeak(void){return 0;}
#endif
