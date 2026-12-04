#ifndef BTW_COMBAT_THROW_PHASE_H
#define BTW_COMBAT_THROW_PHASE_H
/* Value-only cosmetic protocol. No projectile, inventory or scene pointer is
   carried by an event. The native controller remains the release authority. */
enum {
 COMBAT_THROW_LEGACY=0, COMBAT_THROW_START=1, COMBAT_THROW_CHARGE=2,
 COMBAT_THROW_WIND=3, COMBAT_THROW_RELEASE=4, COMBAT_THROW_FOLLOW=5,
 COMBAT_THROW_HOLD=6, COMBAT_THROW_CANCEL=7, COMBAT_THROW_END=8
};
typedef struct { unsigned phase,speed,point,sequence; } CombatThrowEvent;
#define COMBAT_THROW_QUEUE_CAP 16u
#define COMBAT_THROW_LEASE_MS 10000u
typedef struct {
 CombatThrowEvent events[COMBAT_THROW_QUEUE_CAP];
 unsigned head,count,lastSequence;
 unsigned long long received;
} CombatThrowQueue;
static int combat_throw_uint(const char **text,unsigned limit,unsigned *out){
 const char *p=*text;unsigned n=0;if(*p<'0'||*p>'9')return 0;
 do{unsigned d=(unsigned)(*p-'0');if(n>(limit-d)/10u||d>limit)return 0;
  n=n*10u+d;p++;
 }while(*p>='0'&&*p<='9');
 *text=p;*out=n;return 1;
}
static int combat_throw_decode(const char *kind,CombatThrowEvent *e){
 if(!kind||kind[0]!='t'||kind[1]!='p')return 0;
 const char *p=kind+2;CombatThrowEvent value={0};
 if(!combat_throw_uint(&p,8,&value.phase)||!value.phase||*p++!='@'||
    !combat_throw_uint(&p,10000,&value.speed)||*p++!='@'||
    !combat_throw_uint(&p,1000,&value.point)||*p++!='@'||
    !combat_throw_uint(&p,65535,&value.sequence)||!value.sequence||*p)return -1;
 if(!value.speed&&value.phase!=COMBAT_THROW_HOLD)return -1;
 if(value.phase==COMBAT_THROW_HOLD&&value.speed)return -1;
 *e=value;return 1;
}
static int combat_throw_phase(const char *start,const char *stop,float speed){
 if(!start||!stop)return 0;
 if(!strcmp(start,"shoot start")&&!strcmp(stop,"shoot min attack"))return COMBAT_THROW_START;
 if(!strcmp(start,"shoot min attack")&&!strcmp(stop,"shoot max attack"))return speed==0.f?COMBAT_THROW_HOLD:COMBAT_THROW_CHARGE;
 if(!strcmp(start,"shoot max attack")&&!strcmp(stop,"shoot min hit"))return COMBAT_THROW_WIND;
 if(!strcmp(start,"shoot min hit")&&!strcmp(stop,"shoot release"))return COMBAT_THROW_RELEASE;
 if(!strcmp(start,"shoot follow start")&&!strcmp(stop,"shoot follow stop"))return COMBAT_THROW_FOLLOW;
 return 0;
}
static int combat_throw_visual_keys(unsigned phase,const char **start,const char **stop){
 switch(phase){
 case COMBAT_THROW_START:*start="throw start";*stop="throw min attack";break;
 case COMBAT_THROW_CHARGE:case COMBAT_THROW_HOLD:*start="throw min attack";*stop="throw max attack";break;
 case COMBAT_THROW_WIND:*start="throw max attack";*stop="throw min hit";break;
 case COMBAT_THROW_RELEASE:*start="throw min hit";*stop="throw release";break;
 case COMBAT_THROW_FOLLOW:*start="throw follow start";*stop="throw follow stop";break;
 default:return 0;
 }
 return 1;
}
static int combat_throw_queue_push(CombatThrowQueue *q,const CombatThrowEvent *event,unsigned long long now){
 if(q->lastSequence&&now>=q->received&&now-q->received<=COMBAT_THROW_LEASE_MS){
  unsigned delta=(event->sequence-q->lastSequence)&65535u;
  if(!delta||delta>=32768u)return 0;
 }else q->head=q->count=0;
 /* A new cycle or terminal transition discards obsolete queued poses. */
 if(event->phase==COMBAT_THROW_START||event->phase>=COMBAT_THROW_CANCEL)q->head=q->count=0;
 if(q->count==COMBAT_THROW_QUEUE_CAP){q->head=(q->head+1u)%COMBAT_THROW_QUEUE_CAP;q->count--;}
 q->events[(q->head+q->count)%COMBAT_THROW_QUEUE_CAP]=*event;q->count++;
 q->lastSequence=event->sequence;q->received=now;return 1;
}
static int combat_throw_queue_pop(CombatThrowQueue *q,CombatThrowEvent *event){
 if(!q->count)return 0;
 *event=q->events[q->head];q->head=(q->head+1u)%COMBAT_THROW_QUEUE_CAP;q->count--;return 1;
}
#endif
