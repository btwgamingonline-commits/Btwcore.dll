#include "../integration/module_api.h"
#ifndef BTW_PALMFX_RUNTIME22_H
#define BTW_PALMFX_RUNTIME22_H
/* Include after combat_spell_bridge.h. Uses the EXISTING SF play observer and
   NetSync pose observer; never installs another CharacterController hook.
   Exact target image: e7b08f49d0e3c37820120df5ae252f7f5114cbcafdf76d1a4771c72d042f5977.
   Machine/source evidence: source/vendor/tes3mp_0_8_1/palm22_native_sources
   and tools/check_palm22_abi.py. Module principles: BTW_MODULES_RU.md. */
#include "palmfx_policy22.h"
#include "sf_elemental_profile22.h"
#ifndef BTW_CAST_HAND_SYNC_H
/* Portable palm harnesses compile this header without the optional Skills
   gesture transport. The unified native unit includes cast_hand_sync.h first. */
static void btw_cast_hand_present(void *anim,const SfPtr *actor){(void)anim;(void)actor;}
#endif
#define PALM22_ADD_RVA 0x049bf0u
#define PALM22_REMOVE_RVA 0x050290u
#define PALM22_NODE_RVA 0x04de30u
#define PALM22_INFO_RVA 0x04d590u
#define PALM22_LOOPS_RVA 0x04d680u
#define PALM22_DTOR_RVA 0x047690u
#define PALM22_BINDING_CACHE_MS 100u
typedef struct { int *begin,*end,*capacity; } Palm22IntVector;
_Static_assert(sizeof(Palm22IntVector)==24,"native std::vector<int> ABI");
typedef void (*Palm22AddFn)(void *,const NativeString *,int,unsigned char,const NativeString *,const NativeString *);
typedef void (*Palm22RemoveFn)(void *,int);
typedef void *(*Palm22NodeFn)(void *,const NativeString *);
typedef unsigned char (*Palm22InfoFn)(void *,const NativeString *,float *,float *);
typedef void (*Palm22LoopsFn)(const void *,Palm22IntVector *);
typedef void (*Palm22DtorFn)(void *);
typedef void *(*Palm22PlayerPtrFn)(void *,SfPtr *);
typedef int (*Palm22DrawFn)(const void *);
typedef unsigned char (*Palm22DeadFn)(const void *);
typedef int (*Palm22ActorIdFn)(const void *);
static Palm22AddFn palm22Add;
static Palm22RemoveFn palm22Remove;
static Palm22NodeFn palm22Node;
static Palm22InfoFn palm22Info;
static Palm22LoopsFn palm22LoopsOriginal;
static Palm22DtorFn palm22DtorOriginal;
static Palm22PlayerPtrFn palm22PlayerPtr;
static Palm22DrawFn palm22Draw;
static Palm22DeadFn palm22Dead;
static Palm22ActorIdFn palm22ActorId;
static int palm22Ready,palm22LoopsInstalled,palm22DtorInstalled;
typedef struct {
 void *anim,*root,*insert,*world;SfPtr actor;int actorId;unsigned view;
 Palm22State state;
} Palm22Entry;
typedef struct { void *anim,*root,*insert,*world,*stats;SfPtr actor;int actorId,draw,dead;unsigned view;float alpha; } Palm22Context;
static Palm22Entry palm22Entries[PALM22_CAP];
static Palm22Entry *palm22LastEntry;
/* The observer runs from both animation and the 20 Hz service.  Keep the
   authoritative IDs, while avoiding a native binding + ESM walk on every
   observer call.  A world/actor change invalidates this bounded cache. */
typedef struct {
 SfPtr actor; void *world; ULONGLONG stamp;
 char right[192],left[192],selected[192]; int element[2]; int valid;
} Palm22BindingCache;
static Palm22BindingCache palm22BindingCache;
static unsigned long long palm22Profile[4]; /* bindingReads, esmReads, cacheHits, entryScans */
static void palm22_profile_inc(unsigned i){if(i<4&&palm22Profile[i]!=~0ULL)palm22Profile[i]++;}
static void palm22_binding_reset(void){memset(&palm22BindingCache,0,sizeof(palm22BindingCache));}
static const char *palm22Bones[2]={"Bip01 R Hand","Bip01 L Hand"};
static const char *palm22Models[5]={0,"meshes\\btw\\palmfx22\\fire_palm.nif","meshes\\btw\\palmfx22\\frost_palm.nif","meshes\\btw\\palmfx22\\shock_palm.nif","meshes\\btw\\palmfx22\\poison_palm.nif"};
static int palm22_id(unsigned hand){return hand?PALM22_LEFT_ID:PALM22_RIGHT_ID;}
static int palm22_writable(void *ptr,size_t bytes){
 MEMORY_BASIC_INFORMATION m;if(!ptr||!VirtualQuery(ptr,&m,sizeof(m))||m.State!=MEM_COMMIT||
    (m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return 0;unsigned p=m.Protect&255u;
 if(p!=4&&p!=8&&p!=0x40&&p!=0x80)return 0;
 uintptr_t a=(uintptr_t)ptr,end=(uintptr_t)m.BaseAddress+m.RegionSize;return a<=end&&bytes<=end-a;
}
static int palm22_vector_count(const Palm22IntVector *v,unsigned *count){
 if(!v||!readable(v,sizeof(*v)))return 0;uintptr_t b=(uintptr_t)v->begin,e=(uintptr_t)v->end,c=(uintptr_t)v->capacity;
 if(!b){if(e||c)return 0;*count=0;return 1;}
 if(e<b||c<e||(e-b)%sizeof(int)||(c-b)%sizeof(int)||(e-b)/sizeof(int)>65536u)return 0;
 if(e!=b&&!readable(v->begin,e-b))return 0;*count=(unsigned)((e-b)/sizeof(int));return 1;
}
static void palm22_loops_hook(const void *anim,Palm22IntVector *out){
 unsigned prefix=0;int valid=palm22_vector_count(out,&prefix);
 palm22LoopsOriginal(anim,out);
 unsigned count=0;if(!valid||!palm22_vector_count(out,&count)||prefix>count)return;
 unsigned present=0;for(unsigned i=prefix;i<count;i++){
  if(out->begin[i]==PALM22_RIGHT_ID)present|=1u;if(out->begin[i]==PALM22_LEFT_ID)present|=2u;
 }
 /* Native removeEffects() or another graph reset can erase attached loops
    without changing Animation's address. Observe only this CURRENT getter's
    results; forget numerical ownership so the next live run can reattach. */
 for(unsigned i=0;i<PALM22_CAP;i++)if(palm22Entries[i].anim==anim)
  for(unsigned h=0;h<2;h++)if(!(present&(1u<<h)))palm22Entries[i].state.attached[h]=0;
 if(count==prefix||
    !palm22_writable(out,sizeof(*out))||!palm22_writable(out->begin,(size_t)count*sizeof(int)))return;
 unsigned keep=palm22_filter_ids(out->begin,count,prefix);out->end=out->begin+keep;
}
/* The destructor is a live-object lifetime boundary. Only numerical cache
   entries are erased here; native Animation::~Animation removes its graph. */
static void palm22_dtor_hook(void *anim){
 for(unsigned i=0;i<PALM22_CAP;i++)if(palm22Entries[i].anim==anim){if(palm22LastEntry==&palm22Entries[i])palm22LastEntry=0;memset(&palm22Entries[i],0,sizeof(palm22Entries[i]));}
 palm22DtorOriginal(anim);
}
static void *palm22_actor_stats(const SfPtr *actor){
 if(!actor||!actor->mRef||!readable(actor->mRef,16))return 0;
 void *cl=*(void **)((char *)actor->mRef+8);
 if(!readable(cl,8)||*(void **)cl!=host+0x7bd2c0u||!readable(*(void **)cl,0x38))return 0;
 void *stats=((void *(*)(void *,const SfPtr *))(*(void ***)cl)[6])(cl,actor);
 return readable(stats,0x210)?stats:0;
}
static int palm22_local_actor(SfPtr *actor){
 void *world=current_world();if(!actor||!world||!palm22PlayerPtr||!readable((char *)world+0xb48,8))return 0;
 void *player=*(void **)((char *)world+0xb48);if(!readable(player,8))return 0;
 memset(actor,0,sizeof(*actor));palm22PlayerPtr(player,actor);return actor->mRef!=0;
}
/* The exact existing Skills three-effect orb uses a zero-damage first ENAM
   as an elemental marker. Preserve that visual identity, including the real
   poison payload. Every other spell keeps maximum-magnitude classification;
   no spell-name/record-ID inference or gameplay record change is involved. */
static int palm22_element_for_record(const void *spell){
 if(!readable(spell,0x68)||*(const int *)spell!=0)return PALM22_NONE;
 const SfEffectList *fx=(const SfEffectList *)((const char *)spell+0x50);
 uintptr_t b=(uintptr_t)fx->begin,e=(uintptr_t)fx->end;
 if(!b||e<=b||(e-b)%sizeof(SfEnam)||(e-b)/sizeof(SfEnam)>64||!readable((void *)b,e-b))return PALM22_NONE;
 int marker=sf22_spellforge_element_marker(fx->begin,(e-b)/sizeof(SfEnam));
 if(marker)return marker==14?PALM22_FIRE:marker==16?PALM22_FROST:PALM22_SHOCK;
 int element=PALM22_NONE,best=-1;
 for(const SfEnam *f=fx->begin;f<fx->end;f++){
  int candidate=f->effectId==14?PALM22_FIRE:f->effectId==16?PALM22_FROST:f->effectId==15?PALM22_SHOCK:f->effectId==27?PALM22_POISON:PALM22_NONE;
  if(!candidate)continue;int magnitude=f->magnMax>f->magnMin?f->magnMax:f->magnMin;if(magnitude<0)magnitude=0;
  if(magnitude>best){best=magnitude;element=candidate;}
 }
 return element;
}
static int palm22_element_for_spell(const char *id){
 if(!id||!id[0])return PALM22_NONE;return palm22_element_for_record(cb_spell_local_record(id));
}
static int palm22_local_snapshot(SfPtr *actor,int out[2],int *drawn){
 if(!actor||!out||!drawn)return 0;out[0]=out[1]=0;*drawn=0;
 if(!__atomic_load_n(&palm22Ready,__ATOMIC_ACQUIRE)||!palm22_local_actor(actor))return 0;
 void *stats=palm22_actor_stats(actor);if(!stats)return 0;
 *drawn=palm22Draw(stats)==2&&!palm22Dead(stats);if(!*drawn)return 1;
 void *world=current_world(); ULONGLONG now=GetTickCount64();
 Palm22BindingCache *cache=&palm22BindingCache;
 int fresh=cache->valid&&cache->world==world&&palm22_ptr_equal(&cache->actor,actor)&&
   now-cache->stamp<PALM22_BINDING_CACHE_MS;
 if(fresh){palm22_profile_inc(2);out[0]=cache->element[0];out[1]=cache->element[1];return 1;}
 char selected[192]={0},right[192]={0},left[192]={0};
 palm22_profile_inc(0);int ok=BTWCombatSpell_GetBindings(right,sizeof(right),left,sizeof(left));
 if(!ok){
  /* Preserve the pre-cache bridge contract: a missing per-hand assignment
     falls back to the authoritative selected spell, so an enabled cast still
     shows both palms while the server/GUI rehydrates bindings. */
  palm22_binding_reset();
  if(BTWCombatSpell_GetSelected(selected,sizeof(selected))&&selected[0]){
   out[0]=palm22_element_for_spell(selected);out[1]=out[0];
  }
  return 1;
 }
 if(!right[0]||!left[0])BTWCombatSpell_GetSelected(selected,sizeof(selected));
 int changed=!cache->valid||cache->world!=world||!palm22_ptr_equal(&cache->actor,actor)||
   strcmp(cache->right,right)||strcmp(cache->left,left)||strcmp(cache->selected,selected);
 if(changed){
  palm22_profile_inc(1);
  out[0]=palm22_element_for_spell(right[0]?right:selected);
  out[1]=palm22_element_for_spell(left[0]?left:selected);
  memcpy(cache->right,right,sizeof(cache->right));memcpy(cache->left,left,sizeof(cache->left));
  memcpy(cache->selected,selected,sizeof(cache->selected));cache->element[0]=out[0];cache->element[1]=out[1];
 }else{out[0]=cache->element[0];out[1]=cache->element[1];}
 cache->actor=*actor;cache->world=world;cache->stamp=now;cache->valid=1;
 return 1;
}
static int palm22_context(void *anim,Palm22Context *ctx){
 if(!anim||!readable(anim,0x4cc)||!ctx)return 0;memset(ctx,0,sizeof(*ctx));
 ctx->anim=anim;ctx->root=*(void **)((char *)anim+0x48);ctx->insert=*(void **)((char *)anim+0x40);
 ctx->world=current_world();ctx->actor=*(SfPtr *)((char *)anim+0xe0);ctx->view=*(unsigned *)((char *)anim+0x4c8);
 ctx->alpha=*(float *)((char *)anim+0x168);
 if(!ctx->world||!readable(ctx->root,8)||!readable(ctx->insert,8)||!ctx->actor.mRef)return 0;
 ctx->stats=palm22_actor_stats(&ctx->actor);if(!ctx->stats)return 0;
 ctx->draw=palm22Draw(ctx->stats);ctx->dead=palm22Dead(ctx->stats);ctx->actorId=palm22ActorId(ctx->stats);
 return ctx->actorId>=0;
}
static Palm22Entry *palm22_entry(const Palm22Context *c,int create){
 Palm22Entry *freeSlot=0;
 if(palm22LastEntry&&palm22LastEntry->anim==c->anim){
  Palm22Entry *e=palm22LastEntry;
  if(e->root==c->root&&e->insert==c->insert&&e->world==c->world&&e->view==c->view&&e->actorId==c->actorId&&palm22_ptr_equal(&e->actor,&c->actor))return e;
  palm22LastEntry=0;
 }
 palm22_profile_inc(3);
 for(unsigned i=0;i<PALM22_CAP;i++){
  Palm22Entry *e=&palm22Entries[i];if(!e->anim){if(!freeSlot)freeSlot=e;continue;}
  if(e->anim!=c->anim)continue;
  if(e->root!=c->root||e->insert!=c->insert||e->world!=c->world||e->view!=c->view||
     e->actorId!=c->actorId||!palm22_ptr_equal(&e->actor,&c->actor)){
   /* Only the CURRENT live animation is touched. Old bone/root pointers in
      the cache are never dereferenced, even if their addresses are readable. */
   palm22Remove(c->anim,PALM22_RIGHT_ID);palm22Remove(c->anim,PALM22_LEFT_ID);memset(e,0,sizeof(*e));freeSlot=e;break;
  }
  palm22LastEntry=e;return e;
 }
 if(!create||!freeSlot)return 0;
 freeSlot->anim=c->anim;freeSlot->root=c->root;freeSlot->insert=c->insert;freeSlot->world=c->world;
 freeSlot->actor=c->actor;freeSlot->actorId=c->actorId;freeSlot->view=c->view;palm22LastEntry=freeSlot;return freeSlot;
}
static int palm22_eligible(const Palm22Context *c){
 /* This release is scoped to the supplied third-person stance. Unknown and
    first-person view modes pass through without adding/revealing an effect. */
 return c->draw==2&&!c->dead&&c->view==0&&c->alpha==c->alpha&&c->alpha>=.999f&&c->alpha<=1.001f;
}
static void palm22_apply(void *anim,const Palm22Plan *plan){
 for(unsigned h=0;h<2;h++)if(plan->remove&(1u<<h))palm22Remove(anim,palm22_id(h));
 for(unsigned h=0;h<2;h++)if(plan->add&(1u<<h)){
  NativeString model=borrowed(palm22Models[plan->elements[h]]),bone=borrowed(palm22Bones[h]),texture=borrowed("");
  palm22Add(anim,&model,palm22_id(h),1,&bone,&texture);
 }
}
static void palm22_anim_before_play(void *anim,const char *group,const char *start){
 if(!__atomic_load_n(&palm22Ready,__ATOMIC_ACQUIRE))return;
 Palm22Context c;if(!palm22_context(anim,&c))return;
 int eligible=palm22_eligible(&c);Palm22Entry *e=palm22_entry(&c,eligible);if(!e)return;
 Palm22Plan p=palm22_before_plan(&e->state,eligible,group,start);palm22_apply(anim,&p);
 if(!eligible)memset(e,0,sizeof(*e));
}
BTW_MODULE_API void BTWSpellPalms_AfterRun(void *anim,float dt,int enabled){
 /* H30 transitions are dispatched before native run by NetSync.
    AfterRun is reserved for palm attachment state and never consumes H30. */
 if(!__atomic_load_n(&palm22Ready,__ATOMIC_ACQUIRE))return;
 Palm22Context c;if(!palm22_context(anim,&c))return;
 int eligible=enabled&&palm22_eligible(&c);Palm22Entry *e=palm22_entry(&c,eligible);if(!e)return;
 int desired[2]={0,0};
 if(eligible){
  SfPtr local={0};if(palm22_local_actor(&local)&&palm22_ptr_equal(&local,&c.actor)){
   int drawn=0;if(!palm22_local_snapshot(&local,desired,&drawn)||!drawn)eligible=0;
  }else if(!palm22_remote_elements(&c.actor,desired))eligible=0;
 }
 if(eligible)for(unsigned h=0;h<2;h++)if(desired[h]&&desired[h]!=e->state.attached[h]){
  NativeString bone=borrowed(palm22Bones[h]);if(!palm22Node(anim,&bone))desired[h]=0;
 }
 float complete=0.f;NativeString group=borrowed("spellcast");
 int needsInfo=e->state.phase==PALM22_UNSEEN||e->state.phase==PALM22_EQUIPPING;
 int exists=eligible&&needsInfo?palm22Info(anim,&group,&complete,0):0;
 Palm22Plan p=palm22_after_plan(&e->state,eligible,dt,exists,complete,desired);palm22_apply(anim,&p);
 if(!eligible||(!desired[0]&&!desired[1]&&e->state.phase==PALM22_READY))memset(e,0,sizeof(*e));
}
typedef struct {unsigned rva;const unsigned char *bytes;unsigned size;} Palm22Signature;
static const unsigned char palm22AddSig[]={0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0xac,0x24,0xb8,0xfc,0xff,0xff};
static const unsigned char palm22RemoveSig[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20,0x55};
static const unsigned char palm22NodeSig[]={0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x83,0xec,0x60};
static const unsigned char palm22InfoSig[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20};
static const unsigned char palm22LoopsSig[]={0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
static const unsigned char palm22DtorSig[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57,0x48,0x83,0xec,0x20};
static const unsigned char palm22DrawSig[]={0x8b,0x01,0xc3};
static const unsigned char palm22DeadSig[]={0x0f,0xb6,0x81,0xa0,0x01,0x00,0x00,0xc3};
static const unsigned char palm22IdSig[]={0x8b,0x81,0x08,0x02,0x00,0x00,0x83,0xf8,0xff,0x75,0x17};
static int palm22_install(void){
 if(__atomic_load_n(&palm22Ready,__ATOMIC_ACQUIRE))return 1;
 /* The post-run observer cannot guarantee remove-before-holster by itself.
    Do not attach anything unless the existing pre-play hook is installed. */
 if(!sfAnimHookReady||!sfAnimPlayOriginal){log_line("PALM22 REFUSED: required native pre-play observer is unavailable.");return 0;}
 const Palm22Signature guards[]={
  {PALM22_ADD_RVA,palm22AddSig,sizeof(palm22AddSig)},{PALM22_REMOVE_RVA,palm22RemoveSig,sizeof(palm22RemoveSig)},
  {PALM22_NODE_RVA,palm22NodeSig,sizeof(palm22NodeSig)},{PALM22_INFO_RVA,palm22InfoSig,sizeof(palm22InfoSig)},
  {0x28f4d0u,palm22DrawSig,sizeof(palm22DrawSig)},{0x367dd0u,palm22DeadSig,sizeof(palm22DeadSig)},
  {0x367770u,palm22IdSig,sizeof(palm22IdSig)}};
 if(!cb_spell_abi())return 0;
 for(unsigned i=0;i<sizeof(guards)/sizeof(guards[0]);i++)if(!readable(host+guards[i].rva,guards[i].size)||
    memcmp(host+guards[i].rva,guards[i].bytes,guards[i].size)){
  log_line("PALM22 REFUSED: native effect/stats ABI mismatch.");return 0;
 }
 if((!palm22LoopsInstalled&&(!readable(host+PALM22_LOOPS_RVA,sizeof(palm22LoopsSig))||memcmp(host+PALM22_LOOPS_RVA,palm22LoopsSig,sizeof(palm22LoopsSig))))||
    (!palm22DtorInstalled&&(!readable(host+PALM22_DTOR_RVA,sizeof(palm22DtorSig))||memcmp(host+PALM22_DTOR_RVA,palm22DtorSig,sizeof(palm22DtorSig)))))return 0;
 if(!palm22LoopsInstalled){
  void *tr=sf_make_trampoline(host+PALM22_LOOPS_RVA,sizeof(palm22LoopsSig));if(!tr)return 0;
  memcpy(&palm22LoopsOriginal,&tr,sizeof(tr));
  if(!sf_patch_jump(host+PALM22_LOOPS_RVA,sizeof(palm22LoopsSig),(void *)&palm22_loops_hook))return 0;
  palm22LoopsInstalled=1;
 }
 if(!palm22DtorInstalled){
  void *tr=sf_make_trampoline(host+PALM22_DTOR_RVA,sizeof(palm22DtorSig));if(!tr)return 0;
  memcpy(&palm22DtorOriginal,&tr,sizeof(tr));
  if(!sf_patch_jump(host+PALM22_DTOR_RVA,sizeof(palm22DtorSig),(void *)&palm22_dtor_hook))return 0;
  palm22DtorInstalled=1;
 }
 palm22Add=(Palm22AddFn)(host+PALM22_ADD_RVA);palm22Remove=(Palm22RemoveFn)(host+PALM22_REMOVE_RVA);
 palm22Node=(Palm22NodeFn)(host+PALM22_NODE_RVA);palm22Info=(Palm22InfoFn)(host+PALM22_INFO_RVA);
 palm22PlayerPtr=(Palm22PlayerPtrFn)(host+0x29ef50u);palm22Draw=(Palm22DrawFn)(host+0x28f4d0u);
 palm22Dead=(Palm22DeadFn)(host+0x367dd0u);palm22ActorId=(Palm22ActorIdFn)(host+0x367770u);
 __atomic_store_n(&palm22Ready,1,__ATOMIC_RELEASE);
 log_line("PALM22 READY: third-person bone-attached independent elements; owned loop filter and live destructor cleanup.");return 1;
}
#endif
