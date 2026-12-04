/* Executes production items_runtime.h with native ABI calls substituted by
 * deterministic engine fixtures. This is not a Windows/gameplay test. */
#define __declspec(x)
#include "../native/win_min.h"
#include "../native/quest_catalog.h"
#include "../native/head_projection.h"
int printf(const char*,...);void exit(int);int strcasecmp(const char*,const char*);
int vsnprintf(char*,size_t,const char*,__builtin_va_list);
int _snprintf(char*p,size_t n,const char*f,...){__builtin_va_list v;__builtin_va_start(v,f);int r=vsnprintf(p,n,f,v);__builtin_va_end(v);return r;}
int _stricmp(const char*a,const char*b){return strcasecmp(a,b);}
#define CHECK(x)do{if(!(x)){printf("FAIL items %d: %s\n",__LINE__,#x);exit(1);}}while(0)
typedef struct{union{char small[16];char*ptr;}data;uint64_t length,capacity;}QStr;
typedef struct{void*ref,*cell,*container;}QHPtr;
typedef struct{unsigned short qid;unsigned char op;int value;}QMCond;
static BYTE image[0xa00000],*host=image;static HMODULE self;
static int qmStages[Q_CATALOG_COUNT];static unsigned qhLimit=32;
static float qhRadius=4096,qhHeight=148;
static unsigned drawCalls,drawKind,nativeLookups,searches;
static ULONGLONG now=10000;static int online=1;
static int qmCompare(int a,unsigned op,int b){switch(op){case 0:return a==b;case 1:return a!=b;case 2:return a>b;case 3:return a>=b;case 4:return a<b;case 5:return a<=b;default:return 0;}}
static int readable(const void*p,size_t n){return p&&(uintptr_t)p>4096&&n<0x2000000;}
static int qmHostRange(const void*p,size_t n){return (BYTE*)p>=host&&(BYTE*)p+n<=host+sizeof(image);}
static int qhABI(void){return 1;}
static int qhSignature(unsigned r,const BYTE*b,unsigned n){(void)r;(void)b;(void)n;return 1;}
static QStr borrowed(const char*s){QStr out={0};out.length=strlen(s);out.capacity=out.length<16?15:out.length;if(out.length<16)memcpy(out.data.small,s,out.length+1);else out.data.ptr=(char*)s;return out;}
static int copyString(const QStr*s,char*out,unsigned max){if(s->length>max)return 0;memcpy(out,s->capacity<16?s->data.small:s->data.ptr,s->length);out[s->length]=0;return 1;}
typedef struct Obj Obj;
typedef struct{Obj*items[12];unsigned count;}Inv;
struct Obj{BYTE raw[0x300];char id[161];float pos[3];Inv inv;QHPtr ptr;unsigned refnum;};
static Obj objects[20];static unsigned objectCount;static Obj*playerObj;static BYTE world[0xb68],cellStore[0x28],cellRecord[0x70];static void*environment[8];
static int actorId(const void*raw,char*out){const QHPtr*p=raw;if(!p||!p->ref)return 0;Obj*o=p->ref;memcpy(out,o->id,strlen(o->id)+1);return 1;}
static int qhPosition(const QHPtr*p,float out[3],void**rd){if(!p||!p->ref||!p->cell||p->container)return 0;Obj*o=p->ref;memcpy(out,o->pos,sizeof(o->pos));if(rd)*rd=o->raw+0x188;return 1;}
static void*qhWorld(void*e){return e?world:0;}
static int qmJournal(void*e,ULONGLONG n){(void)e;(void)n;return 1;}
static int logged(void){return online;}
ULONGLONG GetTickCount64(void){return now;}
static void qhDraw(unsigned slot,unsigned kind,int x,int y){CHECK(slot<qhLimit);(void)x;(void)y;drawCalls++;drawKind=kind;}
static void*qiTestCall(unsigned r);
#define QI_CALL(r,type) ((type)qiTestCall(r))
/* This isolated item fixture has no NIF layer. Hybrid coverage is in111. */
static int qnHasVisible111(const QHPtr*p){(void)p;return 0;}
#include "../native/items_runtime.h"

static Obj*make(const char*id,unsigned vtable,unsigned refnum){
 CHECK(objectCount<20);Obj*o=&objects[objectCount++];memset(o,0,sizeof(*o));memcpy(o->id,id,strlen(id)+1);o->refnum=refnum;
 o->ptr=(QHPtr){o,cellStore,0};o->raw[0x188+0x59]=1;*(int*)(o->raw+0x188+0x5c)=1;
 *(void**)(o->raw+0x188)=o; /* real mBaseNode; Locals starts at +8 */
 *(void**)(o->raw+8)=o->raw+0x100;*(void**)(o->raw+0x100)=host+vtable;return o;
}
static void*inventory(void*c,const QHPtr*p){(void)c;return &((Obj*)p->ref)->inv;}
static void*iterBegin(void*v,void*out,int mask){CHECK(mask==0xffff);uint64_t*i=out;i[0]=0;i[1]=(uintptr_t)v;return out;}
static void*iterEnd(void*v,void*out){uint64_t*i=out;i[0]=((Inv*)v)->count;i[1]=(uintptr_t)v;return out;}
static BYTE iterDifferent(const void*a,const void*b){return ((const uint64_t*)a)[0]!=((const uint64_t*)b)[0];}
static void*iterValue(const void*v,QHPtr*out){const uint64_t*i=v;Inv*inv=(void*)(uintptr_t)i[1];CHECK(i[0]<inv->count);*out=inv->items[i[0]]->ptr;out->cell=0;out->container=inv;return out;}
static void*iterNext(void*v){((uint64_t*)v)[0]++;return v;}
static void*refData(const QHPtr*p){return ((Obj*)p->ref)->raw+0x188;}
static void*getCell(void*c){CHECK(c==cellStore);return cellRecord;}
static QHPtr*player(void*p,QHPtr*out){(void)p;*out=playerObj->ptr;return out;}
static QHPtr*unique(void*w,QHPtr*out,unsigned ref,unsigned mp){CHECK(w==world&&mp==0);nativeLookups++;memset(out,0,sizeof(*out));for(unsigned i=1;i<objectCount;i++)if(objects[i].refnum==ref&&ref){*out=objects[i].ptr;break;}return out;}
static QHPtr*search(void*w,QHPtr*out,const QStr*id,BYTE active,BYTE inside){CHECK(w==world&&active&&inside);searches++;char text[161];copyString(id,text,160);memset(out,0,sizeof(*out));
 for(unsigned i=1;i<objectCount;i++)if(!_stricmp(objects[i].id,text)){*out=objects[i].ptr;return out;}
 for(unsigned i=1;i<objectCount;i++)for(unsigned j=0;j<objects[i].inv.count;j++)if(!_stricmp(objects[i].inv.items[j]->id,text)){
  *out=objects[i].inv.items[j]->ptr;out->cell=0;out->container=&objects[i].inv;return out;}
 return out;}
static QHPtr*findOwner(void*w,QHPtr*out,const QHPtr*item){CHECK(w==world);memset(out,0,sizeof(*out));
 for(unsigned i=0;i<objectCount;i++)if(item->container==&objects[i].inv){*out=objects[i].ptr;break;}return out;}
static void*qiTestCall(unsigned r){switch(r){
 case 0x338760:case 0x330960:case 0x44b810:return inventory;
 case 0x28eac0:return iterBegin;case 0x28eb20:return iterEnd;case 0x283160:return iterDifferent;
 case 0x28baa0:return iterValue;case 0x28bdc0:return iterNext;case 0x2ad490:return refData;
 case 0x2bd790:return getCell;case 0x29ef50:return player;case 0x271840:return unique;
 case 0x2712c0:return search;case 0x265d70:return findOwner;
 default:CHECK(0);return 0;}}
static const QIRule*ruleFor(const char*id){unsigned item=qiItemId(id);for(unsigned i=0;i<QI_RULE_COUNT;i++)if(qiRules[i].item==item)return &qiRules[i];return 0;}
static void prepare(const QIRule*r){
 memset(qmStages,0,sizeof(qmStages));qmStages[r->qid-1]=r->stage;
 for(unsigned i=0;i<r->count;i++){const QMCond*c=&qiConditions[r->condition+i];if(!qmCompare(qmStages[c->qid-1],c->op,c->value))
  qmStages[c->qid-1]=c->value+(c->op==1||c->op==2?1:c->op==4?-1:0);}
 CHECK(qiRequirementAllowed(r));
}
static void reset(const QIRule*r,const QILocation*l){
 qiDispose();qiReady=qiEnabled=1;qiStatus=1;qiBudget=32;qiOwnerBudget=2;qiLimit=16;
 memset(objects,0,sizeof(objects));objectCount=0;playerObj=make("player",0x7bd2c0,0);
 memset(cellRecord,0,sizeof(cellRecord));QStr name=borrowed(l->cell);memcpy(cellRecord,&name,sizeof(name));*(int*)(cellRecord+0x58)=1;
 *(void**)(cellStore+0x20)=cellRecord;memcpy(playerObj->pos,l->xyz,sizeof(l->xyz));*(void**)(world+0xb48)=playerObj;
 *(void**)(host+0x98a010)=environment;now+=1000;online=1;nativeLookups=searches=drawCalls=0;prepare(r);
}
int main(void){
 *(void**)(host+0x7bd2c0+20*8)=host+0x338760;*(void**)(host+0x7bcd40+20*8)=host+0x330960;*(void**)(host+0x7cb820+20*8)=host+0x44b810;
 const QIRule*r=ruleFor("misc_skull_llevule");CHECK(r);const QILocation*l=&qiLocations[qiLocationOffsets[r->item]];CHECK(l->kind&4u);reset(r,l);
 Obj*skull=make(l->id,0, l->refnum);memcpy(skull->pos,l->xyz,sizeof(l->xyz));
 qiTick();CHECK(qiKnown&&qiLiveCount==1&&nativeLookups>0&&qiMapAllowed(r->item+1,r->needed,0));
 unsigned calls=nativeLookups;now+=100;qiTick();CHECK(nativeLookups==calls); /* no per-frame world scan */
 float pos[3];CHECK(qiObject(&skull->ptr,pos)); /* Locals=0 does not hide mBaseNode */
 *(void**)(skull->raw+0x188)=0;*(void**)(skull->raw+0x188+0x120)=skull;
 CHECK(!qiObject(&skull->ptr,pos)); /* CustomData is not a replacement scene node */
 *(void**)(skull->raw+0x188)=skull;
 QHCamera cam={0};cam.view[0]=cam.view[5]=cam.view[10]=cam.view[15]=1;cam.projection[0]=cam.projection[5]=cam.projection[10]=cam.projection[15]=1;
 cam.view[12]=-skull->pos[0];cam.view[13]=-skull->pos[1];cam.view[14]=-skull->pos[2]-QH_ITEM_FALLBACK;
 CHECK(qiAppend(&cam,playerObj->pos,800,600,0)==1&&drawKind==4&&qiDrawn==1);
 playerObj->inv.items[0]=skull;playerObj->inv.count=1;now+=1000;qiTick();CHECK(qiKnown&&!qiLiveCount&&!qiMapAllowed(r->item+1,r->needed,0));
 playerObj->inv.count=0;now+=1000;qmStages[r->qid-1]=0;qiTick();CHECK(!qiLiveCount); /* unstarted */
 prepare(r);now+=1000;qiBudget=0;qiTick();CHECK(qiStatus&64u); /* hard native lookup ceiling */
 r=ruleFor("key_abebaalslaves_01");CHECK(r);l=0;for(unsigned i=qiLocationOffsets[r->item];i<qiLocationOffsets[r->item+1];i++)if((qiLocations[i].kind&3u)==1){l=&qiLocations[i];break;}CHECK(l);reset(r,l);
 Obj*barrel=make(l->id,0x7cb820,l->refnum);memcpy(barrel->pos,l->xyz,sizeof(l->xyz));qiOwnerBudget=0;
 qiTick();CHECK(!qiLiveCount);
 unsigned location=(unsigned)(l-qiLocations)+1;
 CHECK(!qiMapAllowed(r->item+1,r->needed,location));
 Obj*bowl=make(qiItems[r->item].id,0,0);barrel->inv.items[0]=bowl;barrel->inv.count=1;
 now+=1000;qiTick();CHECK(qiLiveCount==1&&qiLive[0].ptr.ref==barrel&&qiActorMarked(&barrel->ptr));
 CHECK(qiMapAllowed(r->item+1,r->needed,location));
 barrel->inv.count=0;now+=1000;qiTick();CHECK(!qiLiveCount); /* empty container stops glowing */
 /* Move the item to another loaded holder: discovery uses the actual owner. */
 Obj*npc=make("test_moved_owner",0x7bd2c0,987);memcpy(npc->pos,playerObj->pos,sizeof(npc->pos));npc->inv.items[0]=bowl;npc->inv.count=1;
 bowl->ptr.cell=0;bowl->ptr.container=&npc->inv;qiOwnerBudget=2;now+=1000;qiTick();CHECK(qiLiveCount==1&&qiLive[0].ptr.ref==npc&&searches>0&&searches<=2);
 online=0;now+=1000;qiTick();CHECK(!qiKnown&&!qiLiveCount&&!qiMapAllowed(r->item+1,1,0));qiHide();CHECK(!qiDrawn);
 CHECK(qiStillNeeded(1,1,2)&&!qiStillNeeded(1,2,2)&&!qiStillNeeded(0,0,1)&&!qiStillNeeded(1,-1,1));
 qiDispose();CHECK(!qiReady&&!qiKnown&&!qiLiveCount);
 printf("PASS production item runtime: inventory, active stages, pickup, empty container, moved NPC owner, local icon, Locals/mBaseNode, scan throttle, lookup cap, logout, disposal\n");return 0;
}
