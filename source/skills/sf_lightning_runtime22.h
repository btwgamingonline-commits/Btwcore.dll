#ifndef BTW_SF_LIGHTNING_RUNTIME22_H
#define BTW_SF_LIGHTNING_RUNTIME22_H
#include "sf_lightning_policy22.h"
#include "sf_lightning_trace22.h"
#include "sf_lightning_codec22.h"
#include "sf_lightning_collision22.h"
#define SF22_GET_TARGET_RVA 0x40fd10u
#define SF22_PHYSICS_SWEEP_RVA 0x31efd0u
#define SF22_MAGIC_CLEANUP_RVA 0x30cbd0u
#define SF22_VALID_TARGETS_RVA 0x326290u
#define SF22_RENDER_HALF_EXTENTS_RVA 0x31c970u
#define SF22_DIRTY_BOUND_IAT 0x78a5a0u
#define SF22_PAT_VTABLE_RVA 0x7910a0u
#define SF22_NET_INSTANT_BIT (1u<<19)
#define SF22_NET_ACTOR_SENTINEL 22.125f
#define SF22_NET_WORLD_SENTINEL 22.25f
static int sf22EventRemaining;
static int sf_lightning_abi(void){
 static const unsigned char getTarget[]={0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x6c,0x24,0x20,0x56,0x57,0x41,0x54,0x41,0x56,0x41,0x57};
 static const unsigned char sweep[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x70,0x20,0x55,0x57,0x41,0x56};
 static const unsigned char clean[]={0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9,0x48,0x8b,0xfa};
 static const unsigned char valid[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x83,0xec,0x20};
 static const unsigned char dead[]={0x0f,0xb6,0x81,0xa0,0x01,0x00,0x00,0xc3};
 static const unsigned char worldFx[]={0x0f,0xb6,0x44,0x24,0x30,0x48,0x8b,0x89,0x60,0x0b,0x00,0x00};
 static const unsigned char renderFx[]={0x0f,0xb6,0x44,0x24,0x30,0x48,0x8b,0x89,0xe0,0x00,0x00,0x00};
 static const unsigned char parent[]={0x49,0x8b,0x4e,0x10,0x48,0x8b,0x01};
 static const unsigned char search[]={0x4c,0x8b,0xdc,0x53,0x55,0x41,0x57,0x48,0x83,0xec,0x70};
 /* A partially installed Spellforge must retain ordinary bolt flight: the
    synchronous release depends on the existing native processHits wrapper. */
 return __atomic_load_n(&sf22CollisionReady,__ATOMIC_ACQUIRE)&&sfHitsHookReady&&sfProcessHitsOriginal&&host&&readable(host+SF22_GET_TARGET_RVA,sizeof(getTarget))&&!memcmp(host+SF22_GET_TARGET_RVA,getTarget,sizeof(getTarget))&&readable(host+SF22_PHYSICS_SWEEP_RVA,sizeof(sweep))&&!memcmp(host+SF22_PHYSICS_SWEEP_RVA,sweep,sizeof(sweep))
  &&readable(host+SF22_MAGIC_CLEANUP_RVA,sizeof(clean))&&!memcmp(host+SF22_MAGIC_CLEANUP_RVA,clean,sizeof(clean))
  &&readable(host+SF22_VALID_TARGETS_RVA,sizeof(valid))&&!memcmp(host+SF22_VALID_TARGETS_RVA,valid,sizeof(valid))
  &&readable(host+0x367dd0,sizeof(dead))&&!memcmp(host+0x367dd0,dead,sizeof(dead))
  &&readable(host+0x2728c0,sizeof(worldFx))&&!memcmp(host+0x2728c0,worldFx,sizeof(worldFx))
  &&readable(host+0x42260,sizeof(renderFx))&&!memcmp(host+0x42260,renderFx,sizeof(renderFx))
  &&readable(host+0x70ecb,sizeof(parent))&&!memcmp(host+0x70ecb,parent,sizeof(parent))
  &&readable(host+0x2f55b0,sizeof(search))&&!memcmp(host+0x2f55b0,search,sizeof(search));
}
static int sf_lightning_spell(const char *id){
 if(!id||!*id||!sf_lightning_abi())return 0;void *world=current_world();if(!world)return 0;
 NativeString key=borrowed(id);void *spell=((void *(*)(void *,const NativeString *))(host+0x2f55b0))((char *)world+0x768,&key);
 if(!readable(spell,0x68)||*(int*)spell!=0)return 0;
 const SfEffectList *fx=(const SfEffectList*)((char*)spell+0x50);uintptr_t b=(uintptr_t)fx->begin,e=(uintptr_t)fx->end;
 if(!b||e<=b||(e-b)%sizeof(SfEnam)||(e-b)/sizeof(SfEnam)>64||!readable((void*)b,e-b))return 0;
 size_t count=(e-b)/sizeof(SfEnam);
 return sf22_target_shock_spell(fx->begin,count)||sf22_spellforge_element_marker(fx->begin,count)==SF22_SHOCK_DAMAGE;
}
static void *sf_lightning_actor_stats(const SfPtr *actor){
 if(!actor||!actor->mRef||!readable(actor->mRef,16))return 0;
 void *cl=*(void**)((char*)actor->mRef+8);
 if(!readable(cl,8)||!readable(*(void**)cl,0x238))return 0;void **vt=*(void***)cl;
 if(!((unsigned char(*)(void*))vt[0x230/8])(cl))return 0;
 void *stats=((void *(*)(void *,const SfPtr*))vt[6])(cl,actor);
 return readable(stats,0x1a1)?stats:0;
}
static int sf_lightning_actor_alive(const SfPtr *actor){void *stats=sf_lightning_actor_stats(actor);return stats&&!((unsigned char(*)(void*))(host+0x367dd0))(stats);}
/* Match ProjectileManager::launchMagicBolt: actor position + rendering
   half-height * 2 * Constants::TorsoHeight (0.75). Fixed +64 misses small
   creatures and aims below large ones, so a chain may appear to stop at impact.
   The native Vec3f return uses RCX=this, RDX=12-byte output, R8=Ptr copy. */
static int sf_lightning_target_position(const SfPtr *actor,float out[3]){
 if(!actor||!actor->mRef||!readable(actor->mRef,0x30)||!out)return 0;
 void *mgr=sf_resolve_projectile_manager();if(!readable(mgr,0x20))return 0;
 void *physics=*(void**)((char*)mgr+0x18);if(!readable(physics,0x70))return 0;
 static const unsigned char extentSig[]={0x40,0x53,0x48,0x83,0xec,0x20,0x4c,0x8b,0x49,0x68};
 if(!readable(host+SF22_RENDER_HALF_EXTENTS_RVA,sizeof(extentSig))||memcmp(host+SF22_RENDER_HALF_EXTENTS_RVA,extentSig,sizeof(extentSig)))return 0;
 void *ref=((void*(*)(const SfPtr*))(host+0x2ad490))(actor);
 const float *pos=ref?((const float*(*)(void*))(host+0x24d560))(ref):0;
 if(!readable(pos,3*sizeof(float)))return 0;
 float half[3]={0};SfPtr copy=*actor;
 ((float*(*)(void*,float*,const SfPtr*))(host+SF22_RENDER_HALF_EXTENTS_RVA))(physics,half,&copy);
 if(!sf22_finite(half[2])||half[2]<=0.f||half[2]>10000.f)return 0;
 for(int i=0;i<3;i++){if(!sf22_finite(pos[i]))return 0;out[i]=pos[i];}
 out[2]+=half[2]*1.5f;return sf22_finite(out[2]);
}
static int sf_lightning_map_keys(void *manager,void **keys,size_t *count){
 *count=0;if(!readable(manager,0x20))return 0;
 size_t expected=*(size_t*)((char*)manager+8);if(expected>=SF22_EFFECT_KEYS_MAX)return 0;
 void *head=*(void**)manager;if(!readable(head,0x20))return 0;
 void *node=*(void**)head;
 while(node!=head){
  if(!readable(node,0x40)||*((unsigned char*)node+0x19)||*count>=expected)return 0;
  keys[(*count)++]=*(void**)((char*)node+0x20);
  void *right=*(void**)((char*)node+0x10);if(!readable(right,0x20))return 0;
  if(!*((unsigned char*)right+0x19)){
   node=right;unsigned hops=0;
   while(1){if(!readable(node,0x20)||++hops>SF22_EFFECT_KEYS_MAX)return 0;void *left=*(void**)node;if(!readable(left,0x20))return 0;if(*((unsigned char*)left+0x19))break;node=left;}
  }else{
   void *parent=*(void**)((char*)node+8);unsigned hops=0;
   while(parent!=head){if(!readable(parent,0x20)||++hops>SF22_EFFECT_KEYS_MAX)return 0;if(node!=*(void**)((char*)parent+0x10))break;node=parent;parent=*(void**)((char*)parent+8);}
   node=parent;
  }
 }
 return *count==expected;
}
static void sf_lightning_beam(const float start[3],const float end[3]){
 float d[3]={end[0]-start[0],end[1]-start[1],end[2]-start[2]},len=sf_len3(d);if(!(len>.5f&&len<=SF22_BEAM_RANGE+1.f)||!sf_norm3(d))return;
 void *world=current_world();if(!readable(world,0xb68))return;void *render=*(void**)((char*)world+0xb60);
 if(!readable(render,0xe8))return;void *manager=*(void**)((char*)render+0xe0);
 void *before[SF22_EFFECT_KEYS_MAX],*after[SF22_EFFECT_KEYS_MAX];size_t beforeCount=0,afterCount=0;
 if(!sf_lightning_map_keys(manager,before,&beforeCount)||beforeCount+1>=SF22_EFFECT_KEYS_MAX)return;
 /* RC43: MW-native Valkyrie flipbook, authored along +Y, 0..100 units.
    Keep the collision endpoints, network segment and renderer ownership. */
 NativeString model=borrowed("meshes\\btw\\lightning43\\Dark_Valkyrie_Projectile.nif"),empty=borrowed("");
 ((void(*)(void*,const NativeString*,const NativeString*,const float*,float,unsigned char))(host+0x2728c0))(world,&model,&empty,start,1.f,0);
 if(!sf_lightning_map_keys(manager,after,&afterCount))return;
 void *node=sf22_unique_new_key(before,beforeCount,after,afterCount);
 if(!readable(node,0x158)||*(void**)node!=host+SF22_PAT_VTABLE_RVA||!readable(host+SF22_DIRTY_BOUND_IAT,sizeof(void*)))return;
 double q[4];if(!sf22_beam_quaternion(d,q))return;
 /* Bind both transform endpoints explicitly; do not inherit a camera-space
    placement from the instantiated effect's transform. */
 for(int i=0;i<3;i++)*(double*)((char*)node+0xf0+i*8)=start[i];
 for(int i=0;i<4;i++)*(double*)((char*)node+0x108+i*8)=q[i];
 *(double*)((char*)node+0x128)=1.;*(double*)((char*)node+0x130)=(double)len/100.;*(double*)((char*)node+0x138)=1.;
 void (*dirty)(void*)=0;memcpy(&dirty,host+SF22_DIRTY_BOUND_IAT,sizeof(dirty));if(dirty)dirty(node);
 /* No renderer pointer survives this call; EffectManager owns/removes it. */
}
typedef struct {void *manager,*physics,*projectile;unsigned char *state;int id;Sf22SweepCapture *capture,*previous;} Sf22NativeTrace;
static void sf22_native_sweep(void *p,const float *end){Sf22NativeTrace *c=(Sf22NativeTrace*)p;((void(*)(void*,int,const float*))(host+SF22_PHYSICS_SWEEP_RVA))(c->physics,c->id,end);sf22_capture_end(c->capture,c->previous);}
static void sf22_native_position(void *p,float *pos){Sf22NativeTrace *c=(Sf22NativeTrace*)p;((void(*)(void*,float*))(host+SF_PROJECTILE_GETPOS_RVA))(c->projectile,pos);}
static int sf22_native_active(void *p){return *((unsigned char*)((Sf22NativeTrace*)p)->projectile+0x8a)!=0;}
static void sf22_native_cleanup(void *p){Sf22NativeTrace *c=(Sf22NativeTrace*)p;sf_meta_remove(c->id);((void(*)(void*,void*))(host+SF22_MAGIC_CLEANUP_RVA))(c->manager,c->state);}
static void sf22_native_beam(void *p,const float *start,const float *end){(void)p;sf_lightning_beam(start,end);}
static int sf22_launch_origin107(const unsigned char*state,float out[3]){
 if(!readable(state,0x100))return 0;void*launch=*(void*const*)state;
 if(!readable(launch,0x108))return 0;
 for(unsigned i=0;i<3;i++){double v=*(double*)((char*)launch+0xf0+i*8);if(!(v>=-8000000.&&v<=8000000.))return 0;out[i]=(float)v;}return 1;
}
static int sf_lightning_resolve(void *mgr,unsigned char *state,const float requestedEnd[3],float actual[3]){
 if(!sf_lightning_abi()||!readable(mgr,0x50)||!readable(state,0x100)||state[0x70])return -1;
 void *physics=*(void**)((char*)mgr+0x18);int id=*(int*)(state+0x1c);if(!physics)return -1;
 void *projectile=((void*(*)(void*,int))(host+SF_GET_PROJECTILE_RVA))(physics,id);if(!readable(projectile,0x180)||!*((unsigned char*)projectile+0x8a))return -1;
 float start[3],end[3];SfBoltMeta*originMeta116=sf_meta_find(id);
 if(originMeta116&&originMeta116->generation==0){
  const SfPtr*caster116=(const SfPtr*)(state+0x20);
  if(!sf_lightning_target_position(caster116,start)){
   if(!sf_ptr_position(caster116,start))return -1;/* sf_ptr_position already includes the torso +64. */
  }
  /* Re-establish the same physical/render origin at the final sweep boundary.
   * A failed optional camera-aim/anchor path must never fall back to cursor origin.
   * Children/ricochets/replicated segments retain their explicit contact origin. */
  ((void(*)(void*,const float*))(host+SF_PROJECTILE_SETPOS_RVA))(projectile,start);
  sf_set_node_position(*(void**)state,start);
 }else if(!sf22_launch_origin107(state,start))return -1;
 if(requestedEnd)memcpy(end,requestedEnd,sizeof(end));else{float dir[3];sf_forward_from_node(*(void**)state,dir);for(int i=0;i<3;i++)end[i]=start[i]+dir[i]*SF22_BEAM_RANGE;}
 Sf22SweepCapture capture={0},*previous=0;capture.projectile=projectile;
 if(!sf22_capture_begin(&capture,&previous)){SfBoltMeta *meta=sf_meta_find(id);if(meta)meta->instantShock=0;return -1;}
 Sf22NativeTrace context={mgr,physics,projectile,state,id,&capture,previous};const Sf22TraceOps ops={sf22_native_sweep,sf22_native_position,sf22_native_active,sf22_native_cleanup,sf22_native_beam};
 int hit=sf22_trace(&ops,&context,start,end,actual);sf22_capture_end(&capture,previous);return hit;
}
static int sf_pick_lightning_target(const float pos[3],const SfPtr *caster,const SfBoltMeta *meta,SfPtr *out){
 SfPtr *b=0,*e=0;if(!sf_collect_actors(pos,SF22_CHAIN_RANGE,&b,&e,0))return 0;float best=SF22_CHAIN_RANGE*SF22_CHAIN_RANGE;int found=0;
 for(SfPtr *it=b;it<e;it++){
  if(!sf22_chain_candidate(it->mRef,caster?caster->mRef:0,meta->visited,meta->visitedCount,sf_lightning_actor_alive(it)))continue;
  float tp[3];if(!sf_lightning_target_position(it,tp))continue;float d[3]={tp[0]-pos[0],tp[1]-pos[1],tp[2]-pos[2]},d2=sf_dot3(d,d);
  if(d2<4.f||d2>=best)continue;best=d2;*out=*it;found=1;
 }
 return found;
}
static void sf_lightning_valid_targets(void *projectile,const float start[3],const SfPtr *caster,const SfBoltMeta *meta){
 SfPtr *b=0,*e=0;if(!sf_collect_actors(start,SF22_BEAM_RANGE,&b,&e,0))return;size_t count=0;
 for(SfPtr *it=b;it<e;it++)if(sf22_chain_candidate(it->mRef,caster?caster->mRef:0,meta->visited,meta->visitedCount,sf_lightning_actor_alive(it)))sfActorScratch[count++]=*it;
 /* Empty vector means ALL targets in engine. A caster-only filter excludes all
    visited actors while retaining world/terrain collision even without peers. */
 if(!count&&caster&&caster->mRef){sfActorScratch[0]=*caster;count=1;}
 SfPtrVector v={sfActorScratch,sfActorScratch+count,sfActorScratch+count};
 ((void(*)(void*,const SfPtrVector*))(host+SF22_VALID_TARGETS_RVA))(projectile,&v);
}
static void sf_lightning_capture(void *mgr,SfHitEvent *events,int *count){
 unsigned char *b=*(unsigned char**)((char*)mgr+0x28),*e=*(unsigned char**)((char*)mgr+0x30);void *physics=*(void**)((char*)mgr+0x18);
 if(!b||!e||e<b||!physics||(uintptr_t)(e-b)%0x100)return;
 for(unsigned char *state=b;state+0x100<=e&&*count<64;state+=0x100){
  if(state[0x70])continue;int id=*(int*)(state+0x1c);SfBoltMeta *m=sf_meta_find(id);if(!m||!m->instantShock)continue;
  void *p=((void*(*)(void*,int))(host+SF_GET_PROJECTILE_RVA))(physics,id);if(!readable(p,0x110)||*((unsigned char*)p+0x8a))continue;
  SfHitEvent *ev=&events[(*count)++];memset(ev,0,sizeof(*ev));ev->projectileId=id;ev->meta=*m;ev->caster=*(SfPtr*)(state+0x20);ev->target=*(SfPtr*)((char*)p+0xa8);
  ((void(*)(void*,float*))(host+SF_PROJECTILE_GETPOS_RVA))(p,ev->pos);for(int i=0;i<3;i++)ev->normal[i]=(float)*(double*)((char*)p+0xf0+i*8);sf_forward_from_node(*(void**)state,ev->dir);
  const char *idText=sf_native_string_data((NativeString*)(state+0x78));sf_copy_text(ev->spell,sizeof(ev->spell),idText?idText:"");sf_meta_remove(id);
 }
}
static int sf_lightning_identity(const SfPtr *actor,Sf22Identity *out){
 memset(out,0,sizeof(*out));if(!actor||!actor->mRef)return 1;
 SfTargetLayout target;memset(&target,0,sizeof(target));
 ((SfTargetLayout*(*)(SfTargetLayout*,const SfPtr*))(host+SF22_GET_TARGET_RVA))(&target,actor);
 int ok=1;if(target.isPlayer){out->type=2;memcpy(&out->guid,target.guid,sizeof(out->guid));}
 else{const char *id=sf_native_string_data(&target.refId);if(!id||!target.refId.size||target.refId.size>191)ok=0;else{out->type=1;out->refNum=target.refNum;out->mpNum=target.mpNum;sf_copy_text(out->refId,sizeof(out->refId),id);}}
 ((void(*)(NativeString*))(host+SF_NATIVE_STRING_DTOR_RVA))(&target.name);
 ((void(*)(NativeString*))(host+SF_NATIVE_STRING_DTOR_RVA))(&target.refId);return ok;
}
static int sf_lightning_target_by_identity(const float end[3],const SfPtr *caster,const Sf22Identity *id,SfPtr *out){
 SfPtr *b=0,*e=0;if(!id->type||!sf_collect_actors(end,SF22_BEAM_RANGE,&b,&e,0))return 0;int found=0;
 for(SfPtr *it=b;it<e;it++){
  if(!it->mRef||it->mRef==(caster?caster->mRef:0))continue;Sf22Identity candidate;
  if(!sf_lightning_identity(it,&candidate)||candidate.type!=id->type)continue;
  int matches=id->type==2?candidate.guid==id->guid:candidate.refNum==id->refNum&&candidate.mpNum==id->mpNum&&!_stricmp(candidate.refId,id->refId);
  if(matches){if(found)return 0;*out=*it;found=1;}
 }
 return found;
}
static int sf_send_lightning_segment(const char *spell,const float start[3],const float end[3],const SfBoltMeta *meta,int ric,int split,int chain,void *mgr,int projectileId){
 if(!sfNetReplication||!spell||!*spell||!meta||!meta->authority)return 0;
 void *lp=sf_local_player();if(!lp)return 0;SfCastLayout *cast=(SfCastLayout*)((char*)lp+SF_LOCAL_CAST_OFFSET);if(!readable(cast,sizeof(*cast)))return 0;
 for(int i=0;i<3;i++)if(!sf22_finite(start[i])||!sf22_finite(end[i]))return 0;
 SfPtr target={0};void *physics=*(void**)((char*)mgr+0x18),*p=physics?((void*(*)(void*,int))(host+SF_GET_PROJECTILE_RVA))(physics,projectileId):0;
 if(readable(p,0x110)&&!*((unsigned char*)p+0x8a))target=*(SfPtr*)((char*)p+0xa8);
 Sf22Identity identity;memset(&identity,0,sizeof(identity));if(sf_lightning_actor_stats(&target)&&!sf_lightning_identity(&target,&identity))return 0;
 char descriptor[SF22_DESCRIPTOR_MAX];if(!sf22_descriptor_encode(descriptor,spell,&identity))return 0;
 unsigned packed=sf_net_pack_adv(1,meta->speed,meta->homing,ric,split,chain,100)|SF22_NET_INSTANT_BIT;
 sf_send_config_packet(lp,cast,0,meta->secondary,packed);SfCastLayout saved;memcpy(&saved,cast,sizeof(saved));
 cast->spellId=borrowed(descriptor);cast->target.isPlayer=0;cast->target.refNum=SF_TAG_EXTRA;cast->target.mpNum=packed;
 cast->type=0;cast->pressed=0;cast->success=1;cast->instant=1;cast->hasProjectile=1;cast->shouldSend=0;
 for(int i=0;i<3;i++){cast->projectileOrigin[i]=start[i];cast->projectileOrigin[i+3]=end[i];}
 cast->projectileOrigin[6]=sf_lightning_actor_stats(&target)?SF22_NET_ACTOR_SENTINEL:SF22_NET_WORLD_SENTINEL;
 int ok=sf_send_cast_packet(lp);memcpy(cast,&saved,sizeof(saved));return ok;
}
static int sf_receive_lightning_segment(void *mgr,const SfCastLayout *cast,const SfPtr *caster,int homing,int ric,int split,int chain,int speed){
 if(!mgr||!cast||!caster||!caster->mRef||!sf_lightning_abi()||!sfMagicOriginal)return 0;
 if(cast->type!=0||cast->pressed||!cast->instant||!cast->success||!cast->hasProjectile)return 0;
 const char *descriptor=sf_native_string_data(&cast->spellId);char id[192];Sf22Identity identity;
 if(!descriptor||!sf22_descriptor_decode(descriptor,(size_t)cast->spellId.size,id,&identity)||!sf_lightning_spell(id))return 0;
 float start[3],end[3],d[3];for(int i=0;i<3;i++){
  start[i]=cast->projectileOrigin[i];end[i]=cast->projectileOrigin[i+3];
  if(!sf22_finite(start[i])||!sf22_finite(end[i]))return 0;d[i]=end[i]-start[i];
 }
 float sentinel=cast->projectileOrigin[6];
 if(!sf22_segment_valid(start,end)||!sf_norm3(d)||(sentinel!=SF22_NET_ACTOR_SENTINEL&&sentinel!=SF22_NET_WORLD_SENTINEL))return 0;
 if((identity.type!=0)!=(sentinel==SF22_NET_ACTOR_SENTINEL))return 0;
 SfPtr target={0};
 if(identity.type&&!sf_lightning_target_by_identity(end,caster,&identity,&target)){
  sf_lightning_beam(start,end);return 1; /* Target not loaded: visual only, never invent a victim. */
 }
 unsigned char *previous=sf_last_magic_state(mgr);int previousId=previous?*(int*)(previous+0x1c):-1;
 sfMagicDepth++;NativeString spell=borrowed(id);sfMagicOriginal(mgr,&spell,caster,d);sfMagicDepth--;
 unsigned char *state=sf_last_magic_state(mgr);if(!readable(state,0x100)||*(int*)(state+0x1c)==previousId)return 0;
 int idNumber=*(int*)(state+0x1c);void *physics=*(void**)((char*)mgr+0x18),*p=physics?((void*(*)(void*,int))(host+SF_GET_PROJECTILE_RVA))(physics,idNumber):0;
 if(!readable(p,0x110))return 0;
 ((void(*)(void*,const float*))(host+SF_PROJECTILE_SETPOS_RVA))(p,start);sf_set_node_position(*(void**)state,start);sf_set_node_direction(*(void**)state,d);
 /* Actor endpoint restricts only actor candidates; terrain/world still collide.
    World endpoint excludes every actor, preventing a visited-source re-hit. */
 SfPtr allowed=target.mRef?target:*caster;SfPtrVector targets={&allowed,&allowed+1,&allowed+1};
 ((void(*)(void*,const SfPtrVector*))(host+SF22_VALID_TARGETS_RVA))(p,&targets);
 SfRemoteConfig *cfg=sf_remote_cfg_get(caster);SfBoltMeta *meta=sf_meta_register(idNumber,homing,ric,split,chain,speed,cfg?cfg->secondary:"",1,0,0);
 if(!meta)return 0;meta->instantShock=1;float actual[3]={start[0],start[1],start[2]},sweepEnd[3];for(int i=0;i<3;i++)sweepEnd[i]=end[i]+(identity.type?d[i]*2.f:0.f);if(sf_lightning_resolve(mgr,state,sweepEnd,actual)<0)return 0;sf_process_hits_hook(mgr);return 1;
}
#endif
