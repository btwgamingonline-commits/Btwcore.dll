#include "../integration/module_api.h"
#ifndef BTW_ACTION_EVENTS_H
#define BTW_ACTION_EVENTS_H
#include "action_event_codec.h"
#define BTW_ACTION_ACTORS 128u
#define BTW_ACTION_QUEUE 8u
#define BTW_ACTION_EVENT_TTL 5000u
typedef struct { void *ref,*cell,*store; } BtwActionActor;
typedef struct { union {char small[16];char *heap;} data;uint64_t size,capacity; } BtwActionString;
typedef struct {
 BtwActionActor actor;ULONGLONG received,touched;unsigned used,live,local,lastSequence,head,count;
 BtwActionEvent queue[BTW_ACTION_QUEUE];ULONGLONG queuedAt[BTW_ACTION_QUEUE];
 uintptr_t anim,root;unsigned view,activeKind,cancelKind;float progress;
} BtwActionState;
_Static_assert(sizeof(BtwActionActor)==24&&sizeof(BtwActionString)==32,"TES3MP animation event ABI");
static BtwActionState btwActionStates[BTW_ACTION_ACTORS];
static unsigned btwActionSequence,btwActionLiveStates;
static uintptr_t btwActionDirectAnim;static int btwActionDirect;
static ULONGLONG btwActionLastSweep;
int BTWSkills_SendAnimationVisual(const void*,const char*,unsigned);
int BTWSkills_ConsumptionBeforeRun(void*);
int BTWSkills_IsLocalConsumptionActor(const void*);
int BTWCombat_ActorAlive(const void*);
BTW_MODULE_API int BTWNetSync_IsPoseInstalled(void);
static void btw_action_live(BtwActionState *s,int live){
 if(s->live==(unsigned)live)return;
 if(live)btwActionLiveStates++;else if(btwActionLiveStates)btwActionLiveStates--;
 s->live=(unsigned)live;
}
BTW_MODULE_API void BTWNetSync_ResetAnimationVisual(void){
 memset(btwActionStates,0,sizeof(btwActionStates));btwActionLiveStates=0;btwActionDirectAnim=0;btwActionDirect=0;btwActionLastSweep=0;
 /* Keep sender sequence monotonic across GUI/world reconnects. Peers can
    still have the previous actor snapshot inside their deduplication TTL. */
}
BTW_MODULE_API void BTWNetSync_ClearLocalConsumption(void){
 for(unsigned i=0;i<BTW_ACTION_ACTORS;i++){
  BtwActionState *s=&btwActionStates[i];if(!s->used||!s->local)continue;
  s->head=s->count=0;s->cancelKind=s->activeKind;s->activeKind=0;
  btw_action_live(s,s->cancelKind!=0);
 }
 btwActionDirectAnim=0;btwActionDirect=0;
}
static BtwActionState *btw_action_slot(const BtwActionActor *actor,int create){
 if(!actor||!actor->ref)return 0;
 BtwActionState *freeSlot=0,*oldest=&btwActionStates[0];
 for(unsigned i=0;i<BTW_ACTION_ACTORS;i++){
  BtwActionState *s=&btwActionStates[i];
  if(s->used&&s->actor.ref==actor->ref&&s->actor.cell==actor->cell&&s->actor.store==actor->store)return s;
  if(!s->used&&!freeSlot)freeSlot=s;if(s->received<oldest->received)oldest=s;
 }
 if(!create)return 0;if(!freeSlot)freeSlot=oldest;
 if(freeSlot->live)btw_action_live(freeSlot,0);
 memset(freeSlot,0,sizeof(*freeSlot));freeSlot->used=1;freeSlot->actor=*actor;return freeSlot;
}
static BtwActionString btw_action_string(const char *name){
 BtwActionString s;memset(&s,0,sizeof(s));size_t n=strlen(name);s.size=n;s.capacity=n<=15?15:n;
 if(n<=15)memcpy(s.data.small,name,n+1);else s.data.heap=(char*)name;return s;
}
static const char *btw_action_group(unsigned kind,unsigned view){
 return kind==BTW_ACTION_DRINK?(view?"potionr":"potionl"):(view?"eating1":"eatingr");
}
BTW_MODULE_API int BTWNetSync_ReceiveAnimationVisual(const void *actor,const char *text,unsigned length,int clean){
 if(!text||length<BTW_ACTION_PREFIX_LEN||!readable(text,BTW_ACTION_PREFIX_LEN)||memcmp(text,BTW_ACTION_PREFIX,BTW_ACTION_PREFIX_LEN))return 0;
 /* Own malformed/disabled events as well, never pass them into real casting. */
 if(!gInstalled||!gEnabled||!clean||!readable(actor,sizeof(BtwActionActor))||length>=BTW_ACTION_TEXT_CAP||!readable(text,length))return 1;
 BtwActionEvent event;if(btw_action_decode(text,length,&event)!=1)return 1;
 BtwActionState *s=btw_action_slot(actor,1);if(!s)return 1;ULONGLONG now=GetTickCount64();
 if(s->lastSequence&&now-s->received<=BTW_ACTION_EVENT_TTL&&!btw_action_sequence_newer(event.sequence,s->lastSequence))return 1;
 s->lastSequence=event.sequence;s->received=now;
 if(s->count==BTW_ACTION_QUEUE){s->head=(s->head+1u)%BTW_ACTION_QUEUE;s->count--;}
 unsigned tail=(s->head+s->count)%BTW_ACTION_QUEUE;s->queue[tail]=event;s->queuedAt[tail]=now;s->count++;
 btw_action_live(s,1);return 1;
}
BTW_MODULE_API int BTWNetSync_NotifyConsumption(const void *actor,int kind){
 if(!gInstalled||!gEnabled||!BTWNetSync_IsPoseInstalled()||!readable(actor,sizeof(BtwActionActor))||kind<1||kind>2||!BTWSkills_IsLocalConsumptionActor(actor))return 0;
 if(btwActionSequence>=BTW_ACTION_SEQ_MAX)btwActionSequence=1;else btwActionSequence++;
 char text[BTW_ACTION_TEXT_CAP];int n=_snprintf(text,sizeof(text),"@AN34:%u:%u",(unsigned)kind,btwActionSequence);
 if(n<=0||(unsigned)n>=sizeof(text))return 0;
 BTWNetSync_ReceiveAnimationVisual(actor,text,(unsigned)n,1);
 BtwActionState *s=btw_action_slot(actor,0);if(!s)return 0;s->local=1;return 1;
}
static void btw_action_disable(void *anim,unsigned kind){
 const char *names[4]={"potionl","potionr","eatingr","eating1"};if(!kind)return;
 for(unsigned i=0;i<4;i++){
  BtwActionString group=btw_action_string(names[i]);
  ((void(*)(void*,const void*))(gHost+0x4d3f0u))(anim,&group);
 }
}
static void btw_action_suspend_ready(void *anim){
 /* Animation::resetActiveGroups chooses one state per complete arm group.
    Combat ready and consumption both use arm priority 8; the earlier "cb*"
    map key wins a tie, even when getInfo reports consumption progressing.
    Release only those cosmetic ready states; native hit/death/cast remain. */
 const char *names[4]={"cbdualready","cbleftready","cbrightready","cbthrowleftready"};
 for(unsigned i=0;i<4;i++){
  BtwActionString group=btw_action_string(names[i]);
  if(((unsigned char(*)(void*,const void*,float*,float*))(gHost+0x4d590u))(anim,&group,0,0))
   ((void(*)(void*,const void*))(gHost+0x4d3f0u))(anim,&group);
 }
}
static int btw_action_play(void *anim,BtwActionState *s,unsigned kind,float point,unsigned view,uintptr_t root){
 BtwActionString group=btw_action_string(btw_action_group(kind,view));
 BtwActionString start=btw_action_string("start"),stop=btw_action_string("stop");int priority[4]={1,7,8,8};
 int mask=kind==BTW_ACTION_DRINK?(view?8:6):(view?12:14);
 ((void(*)(void*,const void*,const void*,int,unsigned char,float,const void*,const void*,float,size_t,unsigned char))(gHost+0x4fb90u))
  (anim,&group,priority,mask,1,1.f,&start,&stop,point,0,1);
 float complete=point;
 if(!((unsigned char(*)(void*,const void*,float*,float*))(gHost+0x4d590u))(anim,&group,&complete,0))return 0;
 btw_action_suspend_ready(anim);
 s->activeKind=kind;s->anim=(uintptr_t)anim;s->root=root;s->view=view;s->progress=complete;
 btwActionDirect=1;return 1;
}
static void btw_action_expire(ULONGLONG now){
 if(!btwActionLiveStates||now-btwActionLastSweep<500u)return;btwActionLastSweep=now;
 for(unsigned i=0;i<BTW_ACTION_ACTORS;i++){
  BtwActionState *s=&btwActionStates[i];if(!s->live)continue;
  while(s->count&&now-s->queuedAt[s->head]>BTW_ACTION_EVENT_TTL){s->head=(s->head+1u)%BTW_ACTION_QUEUE;s->count--;}
  if((s->activeKind||s->cancelKind)&&now-s->touched>BTW_ACTION_EVENT_TTL){s->activeKind=s->cancelKind=0;}
  if(!s->count&&!s->activeKind&&!s->cancelKind)btw_action_live(s,0);
 }
}
static int btw_action_before_run(void *anim){
 btwActionDirectAnim=(uintptr_t)anim;btwActionDirect=0;
 int fallback=BTWSkills_ConsumptionBeforeRun(anim);
 /* No actor/node probing on frames without pending/playing event visuals. */
 if(!gInstalled||!gEnabled||!btwActionLiveStates)return fallback;
 if(!readable(anim,0x4ccu)||*(void**)anim!=gHost+0x799d30u)return fallback;
 BtwActionActor actor;memcpy(&actor,(char*)anim+0xe0,sizeof(actor));if(!actor.ref)return fallback;
 BtwActionState *s=btw_action_slot(&actor,0);if(!s||!s->live)return fallback;
 ULONGLONG now=GetTickCount64();
 unsigned view=*(unsigned*)((char*)anim+0x4c8u);uintptr_t root=(uintptr_t)*(void**)((char*)anim+0x48u);
 if(!BTWCombat_ActorAlive(&actor)){
  if(root){btw_action_disable(anim,s->activeKind);btw_action_disable(anim,s->cancelKind);}
  s->activeKind=s->cancelKind=s->count=0;btw_action_live(s,0);return 0;
 }
 /* Animation::play returns without a state while the model root is absent.
    Keep the pending event for the existing TTL instead of consuming it. */
 if(!root)return fallback;s->touched=now;
 if(s->cancelKind){btw_action_disable(anim,s->cancelKind);s->cancelKind=0;}
 if(s->activeKind){
  BtwActionString current=btw_action_string(btw_action_group(s->activeKind,view));float complete=0.f;
  int playing=((unsigned char(*)(void*,const void*,float*,float*))(gHost+0x4d590u))(anim,&current,&complete,0)!=0;
  if(playing&&complete<1.f){btw_action_suspend_ready(anim);s->progress=complete;s->anim=(uintptr_t)anim;s->root=root;s->view=view;btwActionDirect=1;return 0;}
  if(!playing&&(s->anim!=(uintptr_t)anim||s->root!=root||s->view!=view)&&s->progress>=0.f&&s->progress<1.f){
   btw_action_disable(anim,s->activeKind);
   if(btw_action_play(anim,s,s->activeKind,s->progress,view,root))return 1;
  }
  btw_action_disable(anim,s->activeKind);
  s->activeKind=0;
 }
 while(s->count&&now-s->queuedAt[s->head]>BTW_ACTION_EVENT_TTL){s->head=(s->head+1u)%BTW_ACTION_QUEUE;s->count--;}
 if(!s->count){btw_action_live(s,0);return fallback;}
 BtwActionEvent event=s->queue[s->head];s->head=(s->head+1u)%BTW_ACTION_QUEUE;s->count--;
 if(!btw_action_play(anim,s,event.kind,0.f,view,root)){if(!s->count)btw_action_live(s,0);return 0;}
 if(s->local){ /* One relay per actual start, never per frame/camera rebuild. */
  char text[BTW_ACTION_TEXT_CAP];int n=_snprintf(text,sizeof(text),"@AN34:%u:%u",event.kind,event.sequence);
  if(n>0&&(unsigned)n<sizeof(text))BTWSkills_SendAnimationVisual(&actor,text,(unsigned)n);
 }
 return 1;
}
static int btw_action_pose_direct(void *anim){
 return gEnabled&&btwActionDirectAnim==(uintptr_t)anim&&btwActionDirect;
}
#endif
