#include "../integration/module_api.h"
#ifndef BTW_COMBAT_FORGE_RUNTIME49_H
#define BTW_COMBAT_FORGE_RUNTIME49_H
/* Reuse Combat's real Npc::hit scope and NetSync's live AfterRun. No input or
 * CharacterController hook is added. Cosmetic CB5 packets carry zero damage. */
#include "forge_policy49.h"
#include "forge_resources52.h"
#ifndef FORGE_MATERIAL_TICK55
#define FORGE_MATERIAL_TICK55(anim) 0
#endif
BOOL VirtualFree(LPVOID,SIZE_T,DWORD);
static int forge_file49(const wchar_t*p){HANDLE f=CreateFileW(p,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);if(f==INVALID_HANDLE_VALUE)return 0;CloseHandle(f);return 1;}
typedef struct {float base,modified,currentModified,current;} ForgeStat49;
typedef unsigned char(*ForgeBlock49)(const PtrABI*,const PtrABI*,const PtrABI*,float,float);
typedef void(*ForgeAdjust49)(float*,const PtrABI*,const PtrABI*);
typedef void(*ForgeAdd49)(void*,const NativeString*,int,unsigned char,const NativeString*,const NativeString*);
static ForgeBlock49 forgeBlock49;
static ForgeAdjust49 forgeAdjust49;
static ForgeAdd49 forgeAdd49;
static void(*forgeRemove49)(void*,int);
static const ForgeStat49*(*forgeFatigue49)(const void*);
static void(*forgeSetFatigue49)(void*,const ForgeStat49*);
static unsigned forgeStatus49,forgeHitLevel49;
/* Resource health is reported globally, but each effect owns only its actual
 * model/dependency bits. An unrelated original NIF texture cannot disable FX. */
static unsigned forgeModels52,forgeTextures52;
static int forge_ready52(unsigned model){
 return (forgeStatus49&1u)&&model<FORGE52_MODEL_COUNT&&(forgeModels52&(1u<<model))&&
  (forgeTextures52&forgeResources52[model].textures)==forgeResources52[model].textures;
}
static const PtrABI *forgeHitActor49;
static DWORD forgeHitThread49;
static int forgeGuardSent49;
static ULONGLONG forgeGuardSentAt49;
#define FORGE49_CAP 128u
#define FORGE49_SWORD_ID 0x425449u
#define FORGE49_GUARD_ID 0x42544au
typedef struct{PtrABI actor;unsigned used,guard,serial[2],type[2],swordActive[2],swordVisible[2];uintptr_t swordWeapon[2];unsigned eventType113[2];ULONGLONG eventAt113[2];ULONGLONG stamp,swordStamp[2];}ForgeActor49;
typedef struct{void*anim,*root,*insert;PtrABI actor;unsigned view,seen[2],guard,materialPending61,materialRetries61;ULONGLONG next,stamp,materialNext61;}ForgeView49;
static ForgeActor49 forgeActors49[FORGE49_CAP];
static unsigned forgeActorCount49;
static ForgeView49 forgeViews49[FORGE49_CAP];
BTW_MODULE_API unsigned BTWForge_GetStatus(void){return forgeStatus49;}
static int forge_same49(const PtrABI*a,const PtrABI*b){return a&&b&&a->mRef==b->mRef&&a->mCell==b->mCell&&a->mContainerStore==b->mContainerStore;}
static int forge_local49(const PtrABI*a){return a&&(live_ref_is_player(a->mRef)||BTWBoss_Level83(a))&&GetCurrentThreadId()==gGameplayThread;}
static int forge_level49(int guard){
 if(!(forgeStatus49&1)||!gSkillsForgeProfile49)return 0;
 int sword=0,shield=0;if(!gSkillsForgeProfile49(&sword,&shield))return 0;
 return forge49_level(guard?shield:sword);
}
static int forge_actor_level83(const PtrABI*a,int guard){int boss=BTWBoss_Level83(a);return boss?boss:forge_level49(guard);}
static void*forge_stats49(const PtrABI*a){
 if(!a||!readable(a->mRef,16))return 0;void*cl=*(void**)((char*)a->mRef+8);
 if(!readable(cl,8)||!readable(*(void**)cl,0x38))return 0;
 return ((void*(*)(void*,const PtrABI*))(*(void***)cl)[6])(cl,a);
}
static ForgeActor49*forge_actor49(const PtrABI*a,int create){
 if(!a||!a->mRef)return 0;ForgeActor49*free=0,*old=forgeActors49;
 for(unsigned i=0;i<forgeActorCount49;i++){ForgeActor49*s=forgeActors49+i;if(s->used&&forge_same49(&s->actor,a))return s;if(!s->used&&!free)free=s;if(s->stamp<old->stamp)old=s;}
 if(!create)return 0;if(forgeActorCount49<FORGE49_CAP)free=forgeActors49+forgeActorCount49++;else if(!free)free=old;memset(free,0,sizeof(*free));free->used=1;free->actor=*a;return free;
}
static void forge_event49(const PtrABI*a,int hand,int type,int guard){
 ForgeActor49*s=forge_actor49(a,1);if(!s)return;s->stamp=GetTickCount64();
 if(guard>=0)s->guard=guard!=0;else{unsigned h=hand==2;if(s->eventAt113[h]&&s->stamp-s->eventAt113[h]<120&&s->eventType113[h]==(unsigned)type)return;s->eventAt113[h]=s->stamp;s->eventType113[h]=(unsigned)type;s->type[h]=(unsigned)type;s->swordVisible[h]=1;s->swordStamp[h]=s->stamp;s->serial[h]++;if(!s->serial[h])s->serial[h]=1;}
}
static int forge_kind49(const char*k){return k&&(
#ifdef SMITH_ENABLED102
 !strcmp(k,"smith102")||
#endif
!strcmp(k,"fxi")||!strcmp(k,"fxb")||!strcmp(k,"fxm")||!strcmp(k,"fxc")||!strcmp(k,"fxs")||!strcmp(k,"fxt")||!strcmp(k,"fxg")||!strcmp(k,"fxend"));}
static void combat_forge_receive(const PtrABI*a,const CombatTag*t){
 if(!t||!forge_kind49(t->kind))return;
#ifdef SMITH_ENABLED102
 if(!strcmp(t->kind,"smith102")){BTWCombat_SmithVisual102(a,t->smithLevel102,t->smithPoint102,0);return;}
#endif
 if(!strcmp(t->kind,"fxg")||!strcmp(t->kind,"fxend"))forge_event49(a,2,0,!strcmp(t->kind,"fxg"));
 else{
  forge_event49(a,t->hand,!strcmp(t->kind,"fxm")?7:!strcmp(t->kind,"fxi")?3:!strcmp(t->kind,"fxb")?6:!strcmp(t->kind,"fxs")?1:!strcmp(t->kind,"fxt")?2:0,-1);
  ForgeActor49*s=forge_actor49(a,0);PtrABI item;
  if(s&&strcmp(t->kind,"fxm")&&slot_ptr(actor_inventory(a),t->hand==2?SLOT_LEFT:SLOT_RIGHT,&item)){s->swordWeapon[t->hand==2]=(uintptr_t)item.mRef;short wt=0;if(!strcmp(t->kind,"fxi")&&weapon_info(&item,&wt,0))s->type[t->hand==2]=3+(unsigned)(wt%3);}
 }
}
static void forge_send49(const PtrABI*a,int hand,int type,int guard,const char*id){
 const char*k=guard>=0?(guard?"fxg":"fxend"):type==1?"fxs":type==2?"fxt":"fxc";
 forge_event49(a,hand,type,guard);if(id)combat_send_visual(a,hand,0,k,id);
}
#include "forge_swing53.h"
#include "combat_brutal_runtime225.h"
static void combat_forge_invoke83(NpcHitFn native,void*self,const PtrABI*a,float strength,int type){
 unsigned previous=forgeHitLevel49;const PtrABI*old=forgeHitActor49;DWORD oldThread=forgeHitThread49;
 forgeHitLevel49=0;
 if(forge_local49(a)&&type>=0&&type<=2){
  int hand=gDualDamageHand==2||(!gDualStrike&&gOffhandStrikeActive)?2:1;
  PtrABI weapon;short wt=-1;const NativeString*id=0;void*inv=actor_inventory(a);
  unsigned level=(unsigned)forge_actor_level83(a,0);
  if(level&&slot_ptr(inv,hand==2?SLOT_LEFT:SLOT_RIGHT,&weapon)&&weapon_info(&weapon,&wt,&id)&&wt>=0&&wt<=8&&!ns_prefix(id,"dwr_")){
   forgeHitLevel49=level;forgeHitActor49=a;forgeHitThread49=GetCurrentThreadId();
   /* Native hit owns mechanics only; the confirmed swing already started FX. */
   ForgeActor49*event=forge_actor49(a,0);if(event)event->swordActive[hand==2]=0;
  }
 }
 brutal_invoke225(native,self,a,strength,type);
#ifdef SMITH_ENABLED102
 if(native&&a&&a->mRef&&(live_ref_is_player(a->mRef)||local_attack(a)))BTWSkills_SmithSwing102(a,type);
#endif
 forgeHitLevel49=previous;forgeHitActor49=old;forgeHitThread49=oldThread;
}
static void combat_forge_hit(void*self,const PtrABI*a,float strength,int type){combat_forge_invoke83(gNpcHitOriginal,self,a,strength,type);}
BTW_MODULE_API float BTWCombat_ForgeReach(const void*actor,float distance){
 return forgeHitLevel49&&GetCurrentThreadId()==forgeHitThread49&&forge_same49(actor,forgeHitActor49)?distance*forge49_reach(forgeHitLevel49):distance;
}
static void forge_adjust49(float*damage,const PtrABI*weapon,const PtrABI*a){
 forgeAdjust49(damage,weapon,a);
 if(damage&&*damage>0.f&&*damage<1.e30f&&forgeHitLevel49&&GetCurrentThreadId()==forgeHitThread49&&forge_same49(a,forgeHitActor49))
  *damage*=forge49_damage(forgeHitLevel49);
 brutal_adjust_weapon225(damage,weapon,a);
}
#ifndef FORGE_NPC_PREPARE85
#define FORGE_NPC_PREPARE85(a,b) (-1)
#define FORGE_NPC_BEGIN85(force) 0u
#define FORGE_NPC_END85(token) ((void)(token))
#define FORGE_NPC_NOTE85(a,b,blocked) ((void)0)
#define FORGE_NPC_LEVEL85(a) 0
#endif
static unsigned char forge_block49(const PtrABI*a,const PtrABI*b,const PtrABI*weapon,float damage,float strength){
 if(!(forgeStatus49&1u))return forgeBlock49(a,b,weapon,damage,strength);
#ifdef BTW_CORE_PRIVATE
 if(parry_contact228(a,b,weapon,damage,(uintptr_t)__builtin_return_address(0)))return 1;
#endif
 int mode85=FORGE_NPC_PREPARE85(a,b);if(mode85==0)return 0;
 int level=FORGE_NPC_LEVEL85(b);if(!level)level=forge_local49(b)?forge_actor_level83(b,1):0;void*stats=level?forge_stats49(b):0;
 const ForgeStat49*f=stats?forgeFatigue49(stats):0;ForgeStat49 before;
 int enabled=level&&readable(f,sizeof(*f));if(enabled){before=*f;enabled=forge49_guard_ready(level,before.current,before.modified);}
 /* Damage is used only for native shield wear; chance/facing, success packet,
    native block animation and all other mechanics still execute once. */
 BrutalDefense225 brutalDefense225={0};
 brutal_defense_begin225(&brutalDefense225,a,b,weapon,damage);
 unsigned token85=FORGE_NPC_BEGIN85(mode85==1);
 unsigned char blocked=forgeBlock49(a,b,weapon,damage,strength);
 FORGE_NPC_END85(token85);FORGE_NPC_NOTE85(a,b,blocked);
 shield_note_native_block68(a,b,weapon,damage,blocked);
 if(blocked&&enabled){
  if(BTWBoss_Level83(b))forge_event49(b,2,0,1);
  ForgeStat49 after=*forgeFatigue49(stats);after.current=before.current-forge49_cost(level);forgeSetFatigue49(stats,&after);
 }
 brutal_defense_finish225(&brutalDefense225,blocked);
 brutal_block225(a,weapon,damage,blocked);
 return blocked;
}
static void combat_forge_tick(const PtrABI*a){
 if(!(forgeStatus49&1)||!forge_local49(a))return;forge_sword_tick53(a);
 if(BTWBoss_Level83(a))return;int desired=0;
 const NativeString*id=0;int level=forge_actor_level83(a,1);void*stats=level&&gShieldHeld?forge_stats49(a):0;
 const ForgeStat49*f=stats?forgeFatigue49(stats):0;
 if(level&&f&&readable(f,sizeof(*f))&&BTWCombat_ActorAlive(a)&&left_armor_info(actor_inventory(a),&id))
  desired=forge49_guard_ready(level,f->current,f->modified);
 ULONGLONG now=GetTickCount64();
 if(desired!=forgeGuardSent49||(desired&&now-forgeGuardSentAt49>=2000)){
  if(!id)left_armor_info(actor_inventory(a),&id);
  forge_send49(a,2,0,desired,id?ns_data(id):0);forgeGuardSent49=desired;forgeGuardSentAt49=now;
 }
}
#ifdef SKILLFX_ENABLED101
extern int BTWSkills_CurseKind101(const void*);
typedef struct{
 void *anim,*root,*ref,*parent,*marker;
 unsigned kind,markerIndex;
 ULONGLONG retry,poseAt;
}CurseView101;
static CurseView101 curseViews101[128];
static CurseView101 bleedViews223[32];
static unsigned bleedViewCount223;
enum { BleedVisual223=0x425451 };
typedef struct{void*anim,*root,*ref;unsigned seen,active;}MagicView101;
static MagicView101 magicViews101[128];
static int skillLoopsReady101;
typedef struct{int*begin,*end,*capacity;}SkillVector101;
static void(*skillLoopsOriginal101)(const void*,SkillVector101*);
static void(*skillDtorOriginal101)(void*);
static int skill_vector101(const SkillVector101*v,unsigned*n){
 if(!readable(v,sizeof(*v)))return 0;
 uintptr_t b=(uintptr_t)v->begin,e=(uintptr_t)v->end,c=(uintptr_t)v->capacity;
 if(!b){if(e||c)return 0;*n=0;return 1;}
 if(e<b||c<e||(e-b)%4||(c-b)%4||(e-b)/4>65536u||!readable(v->begin,e-b))return 0;
 *n=(unsigned)((e-b)/4);return 1;
}
static void skill_loops101(const void*anim,SkillVector101*out){
 unsigned prefix=0,count=0;int valid=skill_vector101(out,&prefix);skillLoopsOriginal101(anim,out);
 if(!valid||!skill_vector101(out,&count)||count<prefix)return;
 unsigned keep=prefix;int present=0;
 for(unsigned i=prefix;i<count;i++){
  if(out->begin[i]==0x425450){present=1;continue;}
  if(out->begin[i]==BleedVisual223)continue;
  out->begin[keep++]=out->begin[i];
 }
 if(count>prefix)out->end=out->begin+keep;
 if(!present)for(unsigned i=0;i<128;i++)if(curseViews101[i].anim==anim&&curseViews101[i].kind==2)curseViews101[i].kind=0;
}
static void skill_dtor101(void*anim){
 for(unsigned i=0;i<128;i++){
  if(curseViews101[i].anim==anim)memset(curseViews101+i,0,sizeof(curseViews101[i]));
  if(magicViews101[i].anim==anim)memset(magicViews101+i,0,sizeof(magicViews101[i]));
  if(forgeViews49[i].anim==anim)memset(forgeViews49+i,0,sizeof(forgeViews49[i]));
 }
 if(bleedViewCount223)for(unsigned i=0;i<32;i++)if(bleedViews223[i].anim==anim){
  memset(bleedViews223+i,0,sizeof(bleedViews223[i]));--bleedViewCount223;break;
 }
 skillDtorOriginal101(anim);
}
static int skillfx_install101(void){
 static const unsigned char loops[]={0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
 static const unsigned char dtor[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57,0x48,0x83,0xec,0x20};
 if(skillLoopsReady101)return 1;
 unsigned char *loopSite=gHost+0x4d680,*dtorSite=gHost+0x47690;
 if(!readable(loopSite,sizeof(loops))||!readable(dtorSite,sizeof(dtor))||
    memcmp(loopSite,loops,sizeof(loops))||memcmp(dtorSite,dtor,sizeof(dtor)))return 0;
 void *l=make_trampoline(loopSite,sizeof(loops));if(!l)return 0;
 void *d=make_trampoline(dtorSite,sizeof(dtor));DWORD old=0;
 if(!d||!VirtualProtect(l,sizeof(loops)+14,PAGE_EXECUTE_READ,&old)||!VirtualProtect(d,sizeof(dtor)+14,PAGE_EXECUTE_READ,&old)){
  if(d)VirtualFree(d,0,0x8000u);VirtualFree(l,0,0x8000u);return 0;
 }
 memcpy(&skillLoopsOriginal101,&l,sizeof(l));memcpy(&skillDtorOriginal101,&d,sizeof(d));
 if(!patch_abs_jump(loopSite,sizeof(loops),skill_loops101)||!patch_abs_jump(dtorSite,sizeof(dtor),skill_dtor101)){
  if(!memcmp(loopSite,loops,sizeof(loops))||patch_bytes(loopSite,loops,sizeof(loops))){
   skillLoopsOriginal101=0;VirtualFree(l,0,0x8000u);
  }
  skillDtorOriginal101=0;VirtualFree(d,0,0x8000u);return 0;
 }
 skillLoopsReady101=1;return 1;
}
static void magic_after101(void*anim){
 if(!forgeAdd49||!forgeRemove49||(!combat_throw_live_npc(anim)&&!combat_live_creature81(anim))||!readable(anim,0xf8))return;
 const PtrABI*a=(const PtrABI*)((char*)anim+0xe0);void*root=*(void**)((char*)anim+0x48);if(!root||!a->mRef)return;
 ForgeActor49*e=forge_actor49(a,0);int active=e&&e->type[0]==7&&e->swordVisible[0]&&GetTickCount64()-e->swordStamp[0]<=1650&&BTWCombat_ActorAlive(a);
 MagicView101*v=0;for(unsigned i=0;i<128;i++)if(magicViews101[i].anim==anim){v=magicViews101+i;break;}
 if(!v&&!active)return;
 if(!v){for(unsigned i=0;i<128;i++)if(!magicViews101[i].anim||!magicViews101[i].active){v=magicViews101+i;break;}
  if(!v)return;*v=(MagicView101){anim,root,a->mRef,0,0};}
 if(v->root!=root||v->ref!=a->mRef){*v=(MagicView101){anim,root,a->mRef,0,0};}
 if(!active){if(v->active)forgeRemove49(anim,0x425452);v->active=0;return;}
 if(v->active&&v->seen==e->serial[0])return;
 const char*hand=COMBAT_THROW_BONE(anim,"Bip01 R Hand")?"Bip01 R Hand":COMBAT_THROW_BONE(anim,"Head")?"Head":"";
 NativeString path,bone,empty;ns_borrow_c(&path,"meshes\\btw\\skillfx101\\impale_thrust.nif");ns_borrow_c(&bone,hand);ns_make_sso(&empty,"");
 forgeRemove49(anim,FORGE49_SWORD_ID);forgeRemove49(anim,0x425452);forgeAdd49(anim,&path,0x425452,0,&bone,&empty);FORGE_MATERIAL_TICK55(anim);
 v->seen=e->serial[0];v->active=1;
}
typedef struct { void **begin,**end,**capacity; } CurseNodePath175;
static void (*cursePosition175)(void*,const double*);
static void (*curseWorldFloat175)(float*,const CurseNodePath175*,unsigned char);
static void (*curseWorldDouble175)(double*,const CurseNodePath175*,unsigned char);
static const float *(*curseBound175)(const void*);
static int curse_resolve175(void){
 if(cursePosition175&&(curseWorldFloat175||curseWorldDouble175))return 1;
 HMODULE osg=GetModuleHandleW(L"osg.dll");if(!osg)return 0;
 FARPROC f;
 f=GetProcAddress(osg,"?setPosition@PositionAttitudeTransform@osg@@QEAAXAEBVVec3d@2@@Z");memcpy(&cursePosition175,&f,sizeof(f));
 f=GetProcAddress(osg,"?computeLocalToWorld@osg@@YA?AVMatrixf@1@AEBV?$vector@PEAVNode@osg@@V?$allocator@PEAVNode@osg@@@std@@@std@@_N@Z");memcpy(&curseWorldFloat175,&f,sizeof(f));
 if(!curseWorldFloat175){f=GetProcAddress(osg,"?computeLocalToWorld@osg@@YA?AVMatrixd@1@AEBV?$vector@PEAVNode@osg@@V?$allocator@PEAVNode@osg@@@std@@@std@@_N@Z");memcpy(&curseWorldDouble175,&f,sizeof(f));}
 f=GetProcAddress(osg,"?getBound@Node@osg@@QEBAAEBV?$BoundingSphereImpl@VVec3f@osg@@@2@XZ");memcpy(&curseBound175,&f,sizeof(f));
 return cursePosition175&&(curseWorldFloat175||curseWorldDouble175);
}
static int curse_up175(void *parent,void *insert,double height,double *offset){
 void *chain[64];unsigned start=64;void *node=parent;
 while(start&&node){
  chain[--start]=node;if(node==insert||gThrowNumParents(node)!=1)break;
  node=gThrowParent(node,0);
 }
 if(start==64||chain[start]!=insert)return 0;
 CurseNodePath175 path={chain+start,chain+64,chain+64};double m[16];
 if(curseWorldFloat175){float v[16];curseWorldFloat175(v,&path,1);for(unsigned i=0;i<16;i++)m[i]=v[i];}
 else curseWorldDouble175(m,&path,1);
 /* Solve (offset * local-to-world).xy = 0. Never place a screen-facing
    offset inside the billboard or follow the head's animated roll. */
 double x=m[4]*m[9]-m[5]*m[8],y=m[1]*m[8]-m[0]*m[9],z=m[0]*m[5]-m[1]*m[4];
 double det=m[0]*(m[5]*m[10]-m[6]*m[9])-m[1]*(m[4]*m[10]-m[6]*m[8])+m[2]*x;
 /* The inverse's third row gives a world-up vector in this parent's axes. */
 if(!(det>1.e-8||det< -1.e-8))return 0;
 offset[0]=height*x/det;offset[1]=height*y/det;offset[2]=height*z/det;
 return offset[0]>-2048.&&offset[0]<2048.&&offset[1]>-2048.&&offset[1]<2048.&&offset[2]>-2048.&&offset[2]<2048.;
}
static int curse_marker_live175(CurseView101 *view,void *parent){
 if(!view->marker||view->parent!=parent||!parent||!fxChildren55||!fxChild55)return 0;
 unsigned count=fxChildren55(parent);
 if(view->markerIndex<count&&fxChild55(parent,view->markerIndex)==view->marker)return 1;
 if(count>128u)return 0;
 for(unsigned i=0;i<count;i++)if(fxChild55(parent,i)==view->marker){view->markerIndex=i;return 1;}
 return 0;
}
static int curse_add_effect175(void *anim,const NativeString *path,int id,int loop,const NativeString *bone,const NativeString *empty){
#ifdef _WIN32
 __try{forgeAdd49(anim,path,id,loop,bone,empty);}
 __except(_exception_code()==0xe06d7363u?1:0){return 0;}
#else
 forgeAdd49(anim,path,id,loop,bone,empty);
#endif
 return 1;
}
static void bleed_after223(void *anim,void *root,const PtrABI *actor,unsigned active){
 if(!active&&!bleedViewCount223)return;
 CurseView101 *view=0,*available=0;
 for(unsigned i=0;i<32;i++){
  if(bleedViews223[i].anim==anim){view=bleedViews223+i;break;}
  if(!bleedViews223[i].anim&&!available)available=bleedViews223+i;
 }
 if(!active){
  if(view){
   if(view->kind)forgeRemove49(anim,BleedVisual223);
   memset(view,0,sizeof(*view));--bleedViewCount223;
  }
  return;
 }
 if(!view){view=available;if(!view)return;++bleedViewCount223;}
 if(view->root!=root||view->ref!=actor->mRef){
  if(view->kind)forgeRemove49(anim,BleedVisual223);
  *view=(CurseView101){.anim=anim,.root=root,.ref=actor->mRef};
 }
 ULONGLONG now=GetTickCount64();
 if(now<view->poseAt||now<view->retry)return;
 view->poseAt=now+60;
 void *insert=*(void **)((char *)anim+0x40);
 const char *head="Bip01 Head";
 void *node=COMBAT_THROW_BONE(anim,head);
 if(!node){head="Head";node=COMBAT_THROW_BONE(anim,head);}
 if(!node||!insert||!gThrowNumParents||!gThrowParent||!forge_material_resolve55()||!curse_resolve175())return;
 void *parent=FX_AS_GROUP55(node);
 double offset[3]={0};
 if(!parent||!curse_up175(parent,insert,19.,offset))return;
 if(!curse_marker_live175(view,parent)){
  forgeRemove49(anim,BleedVisual223);view->kind=0;
  unsigned before=fxChildren55(parent);
  NativeString path,bone,empty;
  ns_borrow_c(&path,"meshes\\btw\\skillfx101\\bleed_overhead223.nif");
  ns_borrow_c(&bone,head);ns_make_sso(&empty,"");
  int ok=curse_add_effect175(anim,&path,BleedVisual223,1,&bone,&empty);
  void *marker=fxChildren55(parent)==before+1u?fxChild55(parent,before):0;
  if(!ok||!marker){
   if(marker&&gThrowRemoveChild)gThrowRemoveChild(parent,marker);
   view->marker=view->parent=0;view->retry=now+5000;return;
  }
  view->kind=1;view->parent=parent;view->marker=marker;view->markerIndex=before;
 }
 cursePosition175(view->marker,offset);
}
static void curse_after101(void*anim){
 if(!skillLoopsReady101||!forgeAdd49||!forgeRemove49||(!combat_throw_live_npc(anim)&&!combat_live_creature81(anim))||!readable(anim,0xf8))return;
 const PtrABI*a=(const PtrABI*)((char*)anim+0xe0);if(!readable(a,sizeof(*a))||!a->mRef)return;
 void*root=*(void**)((char*)anim+0x48);if(!root)return;
 unsigned visual=BTWCombat_ActorAlive(a)?(unsigned)BTWSkills_CurseKind101(a):0;
 unsigned kind=visual&3u;
 bleed_after223(anim,root,a,visual&4u);
 CurseView101*v=0;for(unsigned i=0;i<128;i++)if(curseViews101[i].anim==anim){v=curseViews101+i;break;}
 if(!v&&!kind)return;
 if(!v){for(unsigned i=0;i<128;i++)if(!curseViews101[i].anim||!curseViews101[i].kind){v=curseViews101+i;break;}
  if(!v)return;*v=(CurseView101){.anim=anim,.root=root,.ref=a->mRef};}
 if(v->root!=root||v->ref!=a->mRef)*v=(CurseView101){.anim=anim,.root=root,.ref=a->mRef};
 if(kind!=1&&v->kind==kind)return;
 ULONGLONG now=GetTickCount64();
 if(kind&&now<v->retry)return;
 if(kind==1&&v->kind==1&&now<v->poseAt)return;
 void *insert=*(void **)((char *)anim+0x40),*node=0;
 const char *head="";
 if(kind){
  node=COMBAT_THROW_BONE(anim,"Bip01 Head");
  if(node)head="Bip01 Head";
  else if((node=COMBAT_THROW_BONE(anim,"Head")))head="Head";
 }
 void *parent=kind&&forge_material_resolve55()?FX_AS_GROUP55(node?node:insert):0;
 if(v->kind!=kind||(kind==1&&parent&&!curse_marker_live175(v,parent))){
  forgeRemove49(anim,0x425450);v->kind=0;v->marker=v->parent=0;
  if(!kind)return;
  unsigned before=parent?fxChildren55(parent):0;
  NativeString path,bone,empty;ns_borrow_c(&path,kind==3?"meshes\\btw\\skillfx101\\impale_chop.nif":kind==2?"meshes\\btw\\skillfx101\\fear.nif":"meshes\\btw\\skillfx101\\curse.nif");
  ns_borrow_c(&bone,head);ns_make_sso(&empty,"");
  int ok=curse_add_effect175(anim,&path,0x425450,kind!=3,&bone,&empty);
  void *added=parent&&before<1024u&&fxChildren55(parent)==before+1u?fxChild55(parent,before):0;
  if(!ok){
   /* Native attaches its wrapper before opening the NIF. Undo this owned
      child on a failed load and avoid retrying every animation frame. */
   if(added&&gThrowRemoveChild)gThrowRemoveChild(parent,added);
   v->retry=now+5000;return;
  }
  v->kind=kind;
  if(kind==1){
   if(!added&&parent){v->kind=0;v->retry=now+1000;return;}
   v->parent=parent;v->marker=added;v->markerIndex=before;
  }
  FORGE_MATERIAL_TICK55(anim);
 }
 if(kind==1){
  v->poseAt=now+60;
  if(v->marker&&insert&&gThrowNumParents&&gThrowParent&&curse_resolve175()){
   double height=40.;
   if(!node){const float *bound=curseBound175&&readable(root,8)?curseBound175(root):0;
    double top=readable(bound,16)?(double)bound[2]+bound[3]:0.;height=top>16.&&top<1536.?top+32.:128.;}
   double offset[3]={0.,0.,height};
   if(curse_up175(parent,insert,height,offset)||!node)cursePosition175(v->marker,offset);
  }
 }
}
#else
#define curse_after101(anim) ((void)0)
#define magic_after101(anim) ((void)0)
#endif
static void combat_forge_after_run(void*anim){
 curse_after101(anim);magic_after101(anim);
 if(!(forgeStatus49&1u)||!combat_throw_live_npc(anim)||!readable(anim,0x4ccu))return;
 PtrABI a=*(PtrABI*)((char*)anim+0xe0);ForgeActor49*event=forge_actor49(&a,0);if(!event)return;
 void*root=*(void**)((char*)anim+0x48),*insert=*(void**)((char*)anim+0x40);unsigned view=*(unsigned*)((char*)anim+0x4c8u);
 if(view>1||!root||!insert)return;
 ForgeView49*e=0,*free=0,*old=forgeViews49;for(unsigned i=0;i<FORGE49_CAP;i++){
  if(forgeViews49[i].anim==anim){e=forgeViews49+i;break;}if(!forgeViews49[i].anim&&!free)free=forgeViews49+i;if(forgeViews49[i].stamp<old->stamp)old=forgeViews49+i;
 }
 if(!e)e=free?free:old;if(!e)return;
 if(e->root!=root||e->insert!=insert||e->view!=view||!forge_same49(&e->actor,&a)){
  memset(e,0,sizeof(*e));e->anim=anim;e->root=root;e->insert=insert;e->actor=a;e->view=view;
 }
 ULONGLONG now=GetTickCount64();e->stamp=now;int valid=BTWCombat_ActorAlive(&a)&&ptr_draws_weapon(&a);
 NativeString empty;ns_make_sso(&empty,"");
 /* The finite tail remains bound to the same physical item on every
    live skeleton, including remote actors after their paid hit completed. */
 for(unsigned h=0;h<2;h++)if(event->swordVisible[h]&&now-event->swordStamp[h]>(event->type[h]>=3?1650u:1000u)){event->swordVisible[h]=0;event->serial[h]++;if(!event->serial[h])event->serial[h]=1;}
 for(unsigned h=0;h<2;h++)if(event->swordVisible[h]&&event->type[h]!=7){
  PtrABI item;short type=-1;const NativeString*id=0;
  if(!valid||!slot_ptr(actor_inventory(&a),h?SLOT_LEFT:SLOT_RIGHT,&item)||!weapon_info(&item,&type,&id)||
     type<0||(type>8&&event->type[h]<3)||ns_prefix(id,"dwr_")||(event->swordWeapon[h]&&event->swordWeapon[h]!=(uintptr_t)item.mRef))
   combat_forge_cancel53(&a,(int)h+1);
 }
 for(unsigned h=0;h<2;h++)if(e->seen[h]!=event->serial[h]){
  if(!event->swordVisible[h]){forgeRemove49(anim,(int)FORGE49_SWORD_ID+(int)h*16);e->seen[h]=event->serial[h];continue;}
  if(!valid||now-event->swordStamp[h]>(event->type[h]>=3?1650u:1000u)){e->seen[h]=event->serial[h];continue;}
  unsigned type=event->type[h];if(type>6){e->seen[h]=event->serial[h];continue;}
  unsigned modelIndex=(view?0u:3u)+type;
  const char*boneName=h?"Shield Bone":"Weapon Bone";
  /* The engine throws if a requested bone is absent. Resolve the CURRENT
   * skeleton before consuming the event; equip/view rebuild may need a retry. */
  if((type<3&&!forge_ready52(modelIndex))||!COMBAT_THROW_BONE(anim,boneName))continue;
  char model[80];
  _snprintf(model,sizeof(model),"meshes\\btw\\spellforge\\%s_%s.nif",view?"fp":"tp",type==1?"slash":type==2?"thrust":"chop");
  if(type>=3)_snprintf(model,sizeof(model),"meshes\\btw\\skillfx101\\%s.nif",type==6?"blood":type==4?"impale_slash":type==5?"impale_thrust":"impale_chop");
  NativeString path,bone;ns_borrow_c(&path,model);ns_borrow_c(&bone,boneName);
  forgeRemove49(anim,(int)FORGE49_SWORD_ID+(int)h*16);forgeAdd49(anim,&path,(int)FORGE49_SWORD_ID+(int)h*16,0,&bone,&empty);
  e->seen[h]=event->serial[h];e->materialPending61=1;e->materialRetries61=0;e->materialNext61=now;
 }
 int guard=valid&&forge_ready52(6u)&&event->guard&&now-event->stamp<3500;
 if(guard&&!left_armor_info(actor_inventory(&a),0))guard=0;
 if(guard&&(!e->guard||now>=e->next)){
  if(!COMBAT_THROW_BONE(anim,"Shield Bone"))return;
  NativeString path,bone;ns_borrow_c(&path,"meshes\\btw\\spellforge\\guard.nif");ns_borrow_c(&bone,"Shield Bone");
  forgeRemove49(anim,FORGE49_GUARD_ID);forgeAdd49(anim,&path,FORGE49_GUARD_ID,0,&bone,&empty);e->next=now+1334;e->materialPending61=1;e->materialRetries61=0;e->materialNext61=now;
 }else if(!guard&&e->guard)forgeRemove49(anim,FORGE49_GUARD_ID);
 e->guard=guard;
 if(e->materialPending61&&now>=e->materialNext61){
  int pending=FORGE_MATERIAL_TICK55(anim);e->materialNext61=now+50u;
  e->materialPending61=pending&&++e->materialRetries61<12u;
 }
 /* Finite non-loop effects never enter native getLoopingEffects/spell sync. */
}
typedef struct{unsigned rva,target;void*replacement;unsigned char original[5];unsigned char*relay;DWORD protection;}ForgeSite49;
static ForgeSite49 forgeSites49[4];
static unsigned forgeRelaysRetained49;
static int forge_write49(unsigned char*p,const unsigned char*b,DWORD *protection){
 DWORD old=0,tmp=0;
 if(!VirtualProtect(p,5,PAGE_EXECUTE_READWRITE,&old))return 0;
 if(!*protection)*protection=old;
 memcpy(p,b,5);
 int restored=VirtualProtect(p,5,*protection,&tmp)!=0;
 return FlushInstructionCache(GetCurrentProcess(),p,5)&&restored;
}
static int combat_forge_install(void){
 if(forgeStatus49&1u)return 1;
 if(forgeRelaysRetained49)return 0;
 static const unsigned char fat[]={0x48,0x8d,0x81,0x84,0,0,0,0xc3};
 static const unsigned char set[]={0x0f,0x10,0x02,0x0f,0x11,0x81,0x84,0,0,0,0xc3};
 static const unsigned char add[]={0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55};
 static const unsigned char block[]={0x48,0x8b,0xc4,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
 static const unsigned char adjust[]={0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x56,0x41,0x57,0x48,0x8b,0xec,0x48,0x83,0xec,0x70};
 static const unsigned char remove[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20};
 if(memcmp(gHost+0x39a670,block,sizeof(block))||memcmp(gHost+0x3988f0,adjust,sizeof(adjust))||memcmp(gHost+0x50290,remove,sizeof(remove))||memcmp(gHost+0x367950,fat,sizeof(fat))||memcmp(gHost+0x368e30,set,sizeof(set))||memcmp(gHost+0x49bf0,add,sizeof(add)))return 0;
 forgeBlock49=(ForgeBlock49)(gHost+0x39a670);forgeAdjust49=(ForgeAdjust49)(gHost+0x3988f0);
 forgeFatigue49=(const ForgeStat49*(*)(const void*))(gHost+0x367950);forgeSetFatigue49=(void(*)(void*,const ForgeStat49*))(gHost+0x368e30);
 forgeAdd49=(ForgeAdd49)(gHost+0x49bf0);forgeRemove49=(void(*)(void*,int))(gHost+0x50290);
 forgeSites49[0]=(ForgeSite49){0x33dc9f,0x3988f0,(void*)forge_adjust49,{0},0,0};
 forgeSites49[1]=(ForgeSite49){0x333da2,0x39a670,(void*)forge_block49,{0},0,0};
 forgeSites49[2]=(ForgeSite49){0x33e134,0x39a670,(void*)forge_block49,{0},0,0};
 forgeSites49[3]=(ForgeSite49){0x4110a4,0x39a670,(void*)forge_block49,{0},0,0};
 unsigned retained=0;
 for(unsigned i=0;i<4;i++){
  ForgeSite49*s=forgeSites49+i;unsigned char*p=gHost+s->rva;
  int32_t displacement=0;memcpy(&displacement,p+1,4);
  if(p[0]!=0xe8||s->rva+5+displacement!=s->target)goto fail;
  memcpy(s->original,p,5);s->relay=alloc_relay_near(p,s->replacement);if(!s->relay)goto fail;
  DWORD old=0;if(!VirtualProtect(s->relay,0x1000,PAGE_EXECUTE_READ,&old))goto fail;
 }
 for(unsigned i=0;i<4;i++){
  ForgeSite49*s=forgeSites49+i;unsigned char b[5]={0xe8};int32_t displacement=(int32_t)((intptr_t)s->relay-(intptr_t)(gHost+s->rva+5));memcpy(b+1,&displacement,4);
  if(!forge_write49(gHost+s->rva,b,&s->protection)){
   for(unsigned j=i+1;j>0;j--){
    ForgeSite49 *site=&forgeSites49[j-1];
    if(site->protection&&!forge_write49(gHost+site->rva,site->original,&site->protection))
     retained|=1u<<(j-1); /* Restoring the original call was unconfirmed. */
   }
   goto fail;
  }
 }
 forgeStatus49=1;forgeModels52=forgeTextures52=0;
 wchar_t base[MAX_PATH];DWORD n=GetModuleFileNameW(0,base,MAX_PATH);if(!n||n>=MAX_PATH)return 1;
 wchar_t*slash=wcsrchr(base,L'\\');if(!slash)return 1;slash[1]=0;size_t prefix=wcslen(base);
 for(unsigned i=0;i<FORGE52_MODEL_COUNT;i++){wchar_t tail[100];const char*m=forgeResources52[i].model;unsigned j=0;while(m[j]){tail[j]=(wchar_t)(unsigned char)m[j];j++;}tail[j]=0;
  base[prefix]=0;if(prefix+wcslen(tail)+44>=MAX_PATH)break;wcscat(base,L"Data Files\\meshes\\btw\\spellforge\\");wcscat(base,tail);if(forge_file49(base))forgeModels52|=1u<<i;}
 for(unsigned i=0;i<FORGE52_TEXTURE_COUNT;i++){wchar_t tail[128];unsigned j=0;const char*m=forgeTextureNames52[i];while(m[j]&&j<127){tail[j]=(wchar_t)(unsigned char)m[j];j++;}tail[j]=0;
  base[prefix]=0;if(prefix+wcslen(tail)+48>=MAX_PATH)break;wcscat(base,L"Data Files\\textures\\btw\\spellforge\\");wcscat(base,tail);if(forge_file49(base))forgeTextures52|=1u<<i;}
 if(forgeModels52==((1u<<FORGE52_MODEL_COUNT)-1u))forgeStatus49|=2;
 if(forgeTextures52==((1u<<FORGE52_TEXTURE_COUNT)-1u))forgeStatus49|=4;
#ifdef SKILLFX_ENABLED101
 if(skillfx_install101())forgeStatus49|=8;
#endif
 return 1;
 fail:for(unsigned i=0;i<4;i++)if(forgeSites49[i].relay&&!(retained&(1u<<i))){VirtualFree(forgeSites49[i].relay,0,0x8000u);forgeSites49[i].relay=0;}
 forgeRelaysRetained49=retained;
 forgeStatus49=0x80000000u;return 0;
}
#endif

#ifdef SKILLFX_ENABLED101
extern int BTWSkills_Blood101(const void*,int,const void*);
extern void BTWSkills_CritSound101(void);
extern void BTWSkills_MagicCritSound107(void);
static void skill_impact101(const PtrABI*a,const PtrABI*v,const PtrABI*source,int critical){

 if(!a||!a->mRef||GetCurrentThreadId()!=gGameplayThread||!forgeAdd49)return;
 int hand=gDualDamageHand==2||gOffhandStrikeActive?2:1;PtrABI weapon;short type=-1;const NativeString*id=0;
 if(!source||!source->mRef||!slot_ptr(actor_inventory(a),hand==2?SLOT_LEFT:SLOT_RIGHT,&weapon)||!weapon_info(&weapon,&type,&id)){
  if(critical){forge_event49(a,1,7,-1);combat_send_visual(a,1,0,"fxm","__critical101__");BTWSkills_MagicCritSound107();}return;
 }
 if(!critical&&!BTWSkills_Blood101(a,type,v))return;
 ForgeActor49*s=forge_actor49(a,1);if(!s)return;
 unsigned h=hand==2;s->swordWeapon[h]=(uintptr_t)weapon.mRef;
 forge_event49(a,hand,critical?3+(type%3):6,-1);
 combat_send_visual(a,hand,0,critical?"fxi":"fxb",ns_data(id));
 if(critical)BTWSkills_CritSound101();
}

#endif /* SKILLFX_ENABLED101 */
