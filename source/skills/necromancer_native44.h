#ifndef BTW_NECROMANCER_NATIVE44_H
#define BTW_NECROMANCER_NATIVE44_H
#include "../necromancer/BTWNecromancer.h"

/* Included after combat_spell_bridge.h in BTWSkills_native.c. All native
 * operations run on the bound-input/gameplay thread, never a worker timer.
 * Evidence: vendor/tes3mp_0_8_1/rc44_necromancer/NATIVE_ABI.txt. */
#define BTW_N44_CAMERA_RAY_RVA 0x03db30u
#define BTW_N44_FIND_ACTOR_RVA 0x271720u
#define BTW_N44_STOP_COMBAT_RVA 0x37b6b0u
#define BTW_N44_SPAWN_EFFECT_RVA 0x2728c0u
#define BTW_N44_MAX_OWNED 64u
#define BTW_N44_MAX_PACKAGES 128u
#define BTW_N44_COMMAND_RANGE 4096.f

typedef struct {
 unsigned char hit,pad[3];
 float normal[3],point[3];
 unsigned char alignPtr[4];
 SfPtr object;
 int refNum,contentFile;
 float ratio;
 unsigned char tail[4];
} BtwN44Ray;
_Static_assert(sizeof(BtwN44Ray)==0x48,"TES3MP RenderingManager::RayResult ABI");
_Static_assert(offsetof(BtwN44Ray,point)==0x10,"RayResult live hit position");
_Static_assert(offsetof(BtwN44Ray,object)==0x20,"RayResult hit Ptr ABI");
typedef void *(*BtwN44RayFn)(void *,BtwN44Ray *,float,float,float,unsigned char,unsigned char);
typedef void *(*BtwN44FindActorFn)(void *,SfPtr *,int);
typedef void (*BtwN44StopFn)(void *);
typedef void (*BtwN44BoolFn)(void *,unsigned char);
typedef void (*BtwN44IntFn)(void *,int);
typedef void (*BtwN44EffectFn)(void *,const NativeString *,const NativeString *,const float *,float,unsigned char);
#ifndef BTW_N44_NATIVE
#define BTW_N44_NATIVE(type,rva) ((type)(host+(rva)))
#endif
int BTWCombat_GameplayInputAllowed(void);
static int sfN44Ready;
static void *sfN44World,*sfN44Cell,*sfN44Player;
static unsigned sfN44CellSerial;
static int sfN47Exterior;
/* Copy geometric data only; no scene/collision object survives the aim ray. */
static float sfN46AimPoint[3],sfN46AimNormal[3];
static float sfN53AimRenderPoint[3];
static void *sfN46AimWorld,*sfN46AimCell;
static int sfN46AimValid,sfN53AimRenderValid;

static int sf_n44_signature(unsigned rva,const unsigned char *bytes,size_t count){
 return host&&readable(host+rva,count)&&!memcmp(host+rva,bytes,count);
}
static int sf_n44_abi(void){
 static const unsigned char ray[]={0x48,0x8b,0xc4,0x53,0x55,0x56,0x57,0x41,0x54,0x41,0x56,0x41,0x57,0x48,0x81,0xec,0xe0,0x00,0x00,0x00};
 static const unsigned char find[]={0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20,0x41,0x56,0x48,0x83,0xec,0x70};
 static const unsigned char stop[]={0x48,0x89,0x5c,0x24,0x10,0x56,0x48,0x83,0xec,0x20,0x48,0x8b,0x41,0x08,0x48,0x8b,0xf1};
 static const unsigned char combatOnly[]={0x83,0x78,0x08,0x05};
 static const unsigned char summonMap[]={0x48,0x8d,0x81,0x20,0x02,0x00,0x00,0xc3};
 static const unsigned char ownedIdRead[]={0x83,0x7b,0x50,0xff};
 static const unsigned char actorId[]={0x8b,0x81,0x08,0x02,0x00,0x00,0x83,0xf8,0xff};
 static const unsigned char aiSequence[]={0x48,0x8d,0x81,0x78,0x01,0x00,0x00,0xc3};
 static const unsigned char alarmed[]={0x88,0x91,0xa9,0x01,0x00,0x00,0xc3};
 static const unsigned char attacked[]={0x88,0x91,0xaa,0x01,0x00,0x00,0xc3};
 static const unsigned char hitAttempt[]={0x89,0x91,0x0c,0x02,0x00,0x00,0xc3};
 static const unsigned char effect[]={0x0f,0xb6,0x44,0x24,0x30,0x48,0x8b,0x89,0x60,0x0b,0x00,0x00};
 return sf_n44_signature(BTW_N44_CAMERA_RAY_RVA,ray,sizeof(ray))&&
  sf_n44_signature(BTW_N44_FIND_ACTOR_RVA,find,sizeof(find))&&
  sf_n44_signature(BTW_N44_STOP_COMBAT_RVA,stop,sizeof(stop))&&
  sf_n44_signature(0x37b6d7u,combatOnly,sizeof(combatOnly))&&
  sf_n44_signature(0x367d50u,summonMap,sizeof(summonMap))&&
  sf_n44_signature(0x36904du,ownedIdRead,sizeof(ownedIdRead))&&
  sf_n44_signature(0x367770u,actorId,sizeof(actorId))&&
  sf_n44_signature(0x3677a0u,aiSequence,sizeof(aiSequence))&&
  sf_n44_signature(0x368a10u,alarmed,sizeof(alarmed))&&
  sf_n44_signature(0x368a20u,attacked,sizeof(attacked))&&
  sf_n44_signature(0x368e70u,hitAttempt,sizeof(hitAttempt))&&
  sf_n44_signature(BTW_N44_SPAWN_EFFECT_RVA,effect,sizeof(effect));
}
static int sf_n44_eligible(void){
 return sfN44Ready&&uiThread&&uiThread==GetCurrentThreadId()&&BTWCore_IsReady()&&enabled&&serverReady&&currentClass==3&&BTWCombat_GameplayInputAllowed();
}
static int sf_n44_alive(void){SfPtr actor={0};return sf_world_player_ptr(&actor)&&BTWCombat_ActorAlive(&actor);}
/* World::isCellExterior in the frozen EXE. Normal exterior grid transitions
   are one continuous world; entering an interior still cancels the order. */
#define BTW_N47_IS_EXTERIOR_RVA 0x26bbf0u
static int sf_n47_exterior(void *world){
 static const unsigned char sig[]={0x48,0x83,0xec,0x28,0x48,0x8b,0x89,0x68,0x0b,0x00,0x00,0xe8,0x70,0x03,0xe2,0xff};
 if(!readable(world,0xb70)||!readable(host+BTW_N47_IS_EXTERIOR_RVA,sizeof(sig))||memcmp(host+BTW_N47_IS_EXTERIOR_RVA,sig,sizeof(sig)))return 0;
 return BTW_N44_NATIVE(unsigned char(*)(void*),BTW_N47_IS_EXTERIOR_RVA)(world)!=0;
}
static unsigned sf_n44_cell_serial(void){
 SfPtr actor={0};void *world=current_world();int have=sf_world_player_ptr(&actor);
 int outside=have&&sf_n47_exterior(world);
 if(sfN44World!=world||sfN44Cell!=(have?actor.mCell:0)||sfN44Player!=(have?actor.mRef:0)){
  int sameExterior=world==sfN44World&&have&&actor.mRef==sfN44Player&&outside&&sfN47Exterior;
  sfN44World=world;sfN44Cell=have?actor.mCell:0;sfN44Player=have?actor.mRef:0;
  sfN46AimValid=0;
  if(!sameExterior&&++sfN44CellSerial==0)sfN44CellSerial=1;
 }
 sfN47Exterior=outside;
 return sfN44CellSerial;
}
static int sf_n44_finite3(const float p[3]){
 if(!p)return 0;for(int i=0;i<3;i++)if(!(p[i]>=-10000000.f&&p[i]<=10000000.f))return 0;return 1;
}
#include "necromancer_physics53.h"
static int sf_n44_aim_point(float out[3]){
 sfN46AimValid=0;sfN53AimRenderValid=0;
 if(!out||!sf_n44_eligible())return 0;
 void *world=current_world();if(!readable(world,0xb68))return 0;
 void *render=*(void**)((char*)world+0xb60);if(!readable(render,0x28))return 0;
 BtwN44Ray hit;memset(&hit,0,sizeof(hit));
 /* A fresh center-camera ray chooses the intended visible surface;
    ignore the owner and actor meshes so a command lands on ground behind
    an NPC, rather than on its moving body. No Cast buffer is consulted. */
 BTW_N44_NATIVE(BtwN44RayFn,BTW_N44_CAMERA_RAY_RVA)(render,&hit,.5f,.5f,BTW_N44_COMMAND_RANGE,1,1);
 if(!hit.hit||!sf_n44_finite3(hit.point))return 0;
 /* A wall/ceiling can be a valid rendering hit but is not a ground travel
    destination. Legacy fixtures without a normal keep their prior fallback;
    the native renderer supplies a normalized surface normal. */
 if(sf_n44_finite3(hit.normal)){
  float n2=hit.normal[0]*hit.normal[0]+hit.normal[1]*hit.normal[1]+hit.normal[2]*hit.normal[2];
  if(n2>=.25f&&n2<=4.f&&hit.normal[2]<.35f)return 0;
 }
 float visiblePoint[3];memcpy(visiblePoint,hit.point,12);
 /* Refine against the collision surface/height field, retaining the visible
    scene result when there is no physical support (decorative meshes). */
 BtwN44Ray support;if(sf_n53_support(world,hit.point,&support)){
  if(support.normal[2]<.35f)return 0;hit=support;
 }
 SfPtr actor={0};float pos[3];if(!sf_world_player_ptr(&actor)||!sf_ptr_position(&actor,pos))return 0;
 float d2=0;for(int i=0;i<3;i++){float d=hit.point[i]-pos[i];d2+=d*d;}
 if(!(d2<=BTW_N44_COMMAND_RANGE*BTW_N44_COMMAND_RANGE))return 0;
 memcpy(out,hit.point,sizeof(hit.point));
 memcpy(sfN46AimPoint,hit.point,sizeof(hit.point));memcpy(sfN46AimNormal,hit.normal,sizeof(hit.normal));
 memcpy(sfN53AimRenderPoint,visiblePoint,12);sfN53AimRenderValid=1;
 sfN46AimWorld=world;sfN46AimCell=actor.mCell;sfN46AimValid=1;return 1;
}

#include "necromancer_surface46.h"

/* Copy only IDs registered in this owner's native summoned-creature map.
   Validate the entire bounded tree before acting; no reference-id prefix,
   proximity, faction or arbitrary loaded NPC can establish ownership. */
static unsigned sf_n44_owned_ids(void *stats,int ids[BTW_N44_MAX_OWNED]){
 if(!readable(stats,0x230))return 0;
 void *map=(char*)stats+0x220;size_t expected=*(size_t*)((char*)map+8);
 if(expected>BTW_N44_MAX_OWNED)return 0;
 void *head=*(void**)map;if(!readable(head,0x20)||!*((unsigned char*)head+0x19))return 0;
 void *node=*(void**)head;unsigned count=0,visited=0;
 while(node!=head){
  if(visited++>=expected||!readable(node,0x54)||*((unsigned char*)node+0x19))return 0;
  int id=*(int*)((char*)node+0x50);if(id>=0)ids[count++]=id; /* -1: pending spawn */
  void *right=*(void**)((char*)node+0x10);if(!readable(right,0x20))return 0;
  if(!*((unsigned char*)right+0x19)){
   node=right;unsigned hops=0;
   for(;;){if(!readable(node,0x20)||++hops>BTW_N44_MAX_OWNED)return 0;void *left=*(void**)node;if(!readable(left,0x20))return 0;if(*((unsigned char*)left+0x19))break;node=left;}
  }else{
   void *parent=*(void**)((char*)node+8);unsigned hops=0;
   while(parent!=head){if(!readable(parent,0x20)||++hops>BTW_N44_MAX_OWNED)return 0;if(node!=*(void**)((char*)parent+0x10))break;node=parent;parent=*(void**)((char*)parent+8);}
   node=parent;
  }
 }
 return visited==expected?count:0;
}
static int sf_n44_ai_valid(void *seq){
 if(!readable(seq,0x18))return 0;size_t count=*(size_t*)((char*)seq+0x10);if(count>BTW_N44_MAX_PACKAGES)return 0;
 void *head=*(void**)((char*)seq+8);if(!readable(head,0x18))return 0;
 void *node=*(void**)head,*previous=head;unsigned seen=0;
 while(node!=head){
  if(++seen>count||!readable(node,0x18)||*(void**)((char*)node+8)!=previous)return 0;
  void *package=*(void**)((char*)node+0x10);if(!readable(package,0xc))return 0;
  void *vt=*(void**)package;if(!readable(vt,sizeof(void*)))return 0;
  uintptr_t dtor=(uintptr_t)*(void**)vt;if(dtor<(uintptr_t)host+0x1000||dtor>=(uintptr_t)host+0x737000)return 0;
  previous=node;node=*(void**)node;
 }
 return seen==count&&*(void**)((char*)head+8)==previous;
}
static void *sf_n44_actor_stats(const SfPtr *actor){
 /* cb_spell_stats deliberately accepts only the local player's Cast buffer;
    summons require the engine's generic Class::getCreatureStats path. */
 if(!actor||!actor->mRef||!readable(actor->mRef,16))return 0;
 void *cl=*(void**)((char*)actor->mRef+8);if(!readable(cl,8))return 0;
 void **vt=*(void***)cl;if(!readable(vt,0x238))return 0;
 uintptr_t isActor=(uintptr_t)vt[0x230/8],getStats=(uintptr_t)vt[6];
 if(isActor<(uintptr_t)host+0x1000||isActor>=(uintptr_t)host+0x737000||
    getStats<(uintptr_t)host+0x1000||getStats>=(uintptr_t)host+0x737000)return 0;
 if(!((unsigned char(*)(void*))vt[0x230/8])(cl))return 0;
 void *stats=((void*(*)(void*,const SfPtr*))vt[6])(cl,actor);
 return readable(stats,0x230)?stats:0;
}
static void sf_n44_reset_local_ai(void){
 if(!sfN44Ready||!uiThread||uiThread!=GetCurrentThreadId())return;SfPtr owner={0};void *world=current_world();
 if(!world||!sf_world_player_ptr(&owner))return;void *ownerStats=sf_n44_actor_stats(&owner);
 int ids[BTW_N44_MAX_OWNED];unsigned count=sf_n44_owned_ids(ownerStats,ids);
 for(unsigned i=0;i<count;i++){
  SfPtr actor={0};BTW_N44_NATIVE(BtwN44FindActorFn,BTW_N44_FIND_ACTOR_RVA)(world,&actor,ids[i]);
  if(!actor.mRef||actor.mRef==owner.mRef)continue;
  void *stats=sf_n44_actor_stats(&actor);if(!readable(stats,0x210)||*(int*)((char*)stats+0x208)!=ids[i])continue;
  void *seq=(char*)stats+0x178;if(!sf_n44_ai_valid(seq))continue;
  BTW_N44_NATIVE(BtwN44StopFn,BTW_N44_STOP_COMBAT_RVA)(seq);
  BTW_N44_NATIVE(BtwN44BoolFn,0x368a10u)(stats,0);
  BTW_N44_NATIVE(BtwN44BoolFn,0x368a20u)(stats,0);
  BTW_N44_NATIVE(BtwN44IntFn,0x368e70u)(stats,-1);
 }
}
static int sf_n44_send(const char *command){
 /* Clear must still be delivered on focus loss, death or a class edge;
    marker/attack eligibility is enforced by the input state machine. */
 return sfN44Ready&&uiThread&&uiThread==GetCurrentThreadId()&&BTWCore_IsReady()&&enabled&&serverReady&&command&&
  strlen(command)>=8&&!memcmp(command,"/btwnec ",8)&&current_world()&&send_command(command);
}
static int sf_n44_reset_revision(unsigned *out){
 int value=0;if(!out||!global("btw_n_reset",&value)||value<0)return 0;*out=(unsigned)value;return 1;
}
static void sf_n44_show_marker(const float point[3],int active){
 /* EffectManager owns the original, texture-free two-second marker. The
    inactive edge retains no node pointer; its finite NIF timer expires it. */
 if(!active||!sfN44Ready||!sf_n44_finite3(point))return;
 void *world=current_world();if(!readable(world,0xb68))return;
 SfPtr actor={0};int same=sfN46AimValid&&world==sfN46AimWorld&&sf_world_player_ptr(&actor)&&actor.mCell==sfN46AimCell;
 for(int i=0;i<3&&same;i++){float d=point[i]-sfN46AimPoint[i];if(d<-.01f||d>.01f)same=0;}
 if(same&&sf_n46_surface_marker(world,point,sfN46AimNormal))return;
 float draw[3]={point[0],point[1],point[2]+2.f};
 NativeString model=borrowed("meshes\\btw\\necromancer44\\command_marker.nif"),empty=borrowed("");
 BTW_N44_NATIVE(BtwN44EffectFn,BTW_N44_SPAWN_EFFECT_RVA)(world,&model,&empty,draw,1.f,0);
}
static unsigned long long sf_n44_now(void){return GetTickCount64();}
#include "necromancer_run53.h"
int BTWSkills_NecromancerInitialize(void){
 sfN44Ready=sf_n44_abi();if(!sfN44Ready)return 0;
 if(!sf_n53_run_install()){sfN44Ready=0;return 0;}
 sfN44World=sfN44Cell=sfN44Player=0;sfN44CellSerial=0;sfN47Exterior=0;
 sfN46AimValid=sfN53AimRenderValid=0;sfN46AimWorld=sfN46AimCell=0;
 BtwNecroHost h={BTW_NECRO_ABI,sizeof(BtwNecroHost),sf_n44_eligible,sf_n44_alive,sf_n44_cell_serial,sf_n44_aim_point,sf_n44_send,sf_n44_reset_local_ai,sf_n44_reset_revision,sf_n44_show_marker,sf_n44_now};
 if(!BTWNecromancer_Initialize(&h)){sfN44Ready=0;return 0;}return 1;
}
void BTWSkills_NecromancerTick(void){if(sfN44Ready&&uiThread&&uiThread==GetCurrentThreadId())BTWNecromancer_Tick();}
void BTWSkills_NecromancerShutdown(void){BTWNecromancer_Shutdown();sf_n53_run_shutdown();sfN44Ready=0;sfN44World=sfN44Cell=sfN44Player=0;sfN46AimValid=sfN53AimRenderValid=0;sfN46AimWorld=sfN46AimCell=0;}
#endif
