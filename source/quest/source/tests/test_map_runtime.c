#define __declspec(x)
#include "../native/win_min.h"
#include "../native/quest_catalog.h"
int printf(const char*,...);void exit(int);
int vsnprintf(char*,size_t,const char*,__builtin_va_list);
int _snprintf(char*p,size_t n,const char*f,...){__builtin_va_list v;__builtin_va_start(v,f);int r=vsnprintf(p,n,f,v);__builtin_va_end(v);return r;}
#define CHECK(x)do{if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);exit(1);}}while(0)
typedef struct{union{char small[16];char*ptr;}data;uint64_t length,capacity;} QStr;
static BYTE hostBytes[0xa00000],guiBytes[0x100000];static BYTE*host=hostBytes;static HMODULE self;
static int readable(const void*p,size_t n){return p&&(uintptr_t)p>4096&&n<0x1000000;}
static QStr borrowed(const char*p){QStr s;memset(&s,0,sizeof(s));s.length=strlen(p);s.capacity=s.length<16?15:s.length;
 if(s.length<16)memcpy(s.data.small,p,s.length+1);else s.data.ptr=(char*)p;return s;}
static int copyString(const QStr*s,char*out,unsigned max){if(s->length>max)return 0;const char*p=s->capacity<16?s->data.small:s->data.ptr;memcpy(out,p,s->length);out[s->length]=0;return 1;}
static int online=1;static ULONGLONG clockTime=10000;
static int logged(void){return online;}
ULONGLONG GetTickCount64(void){return clockTime;}
static int quest_check_module(HMODULE m,const BYTE*expected){(void)m;(void)expected;return 1;}
int _stricmp(const char*a,const char*b){return strcmp(a,b);}
static int qiMapAllowed(unsigned,unsigned,unsigned);
static int qiMapActive93(unsigned item,unsigned needed){return qiMapAllowed(item,needed,0);}
#include "../native/map_runtime.h"
static int qiMapAllowed(unsigned item,unsigned needed,unsigned location){(void)needed;(void)location;return !item;}
typedef struct{int x,y,w,h;} Rect;
typedef struct Widget{void*vt;Rect rect;QStr name;struct Widget*parent,*children[300];unsigned count;int visible,alive,green;
 char storage[80];const char*note;} Widget;
static Widget pool[1024];static unsigned poolCount,created,destroyed,coordinates,visibility,properties80;
static Widget*roots[2];static unsigned rootCount=1;static void*env[8];static BYTE manager[2048],mapObject[1024],journalObject[64];
#ifndef QM_MANAGER_TEST_TYPE79
#define QM_MANAGER_TEST_TYPE79 ".?AVWindowManager@MWGui@@"
#endif
static unsigned hostAt=0x2000,guiAt=0x2000;
static unsigned allocate(unsigned*at,unsigned size){unsigned out=*at;*at=(*at+size+7)&~7u;return out;}
static unsigned typeDesc(BYTE*image,unsigned*at,const char*name){unsigned x=allocate(at,200);memcpy(image+x+16,name,strlen(name)+1);return x;}
static void rtti(void*object,BYTE*image,unsigned*at,const char*name,const char*baseType,int baseOffset){
 unsigned td=typeDesc(image,at,name),col=allocate(at,24),hier=allocate(at,16),arr=allocate(at,8),desc=allocate(at,24),vt=allocate(at,64);
 unsigned*c=(void*)(image+col);c[0]=1;c[3]=td;c[4]=hier;c[5]=col;
 unsigned*h=(void*)(image+hier);h[2]=baseType?2:1;h[3]=arr;
 unsigned*a=(void*)(image+arr);a[0]=desc;
 int*d=(void*)(image+desc);d[0]=td;d[3]=-1;
 if(baseType){unsigned btd=typeDesc(image,at,baseType),bd=allocate(at,24);a[1]=bd;
  d=(void*)(image+bd);d[0]=btd;d[2]=baseOffset;d[3]=-1;}
 *(void**)(image+vt)=image+col;*(void***)object=(void**)(image+vt+8);
}
static Widget*widget(Widget*parent,const char*name,int w,int h){
 CHECK(poolCount<1024);Widget*p=&pool[poolCount++];memset(p,0,sizeof(*p));
 rtti(p,guiBytes,&guiAt,".?AVImageBox@MyGUI@@",".?AVUserData@MyGUI@@",0);
 memcpy(p->storage,name,strlen(name)+1);p->name=borrowed(p->storage);p->rect.w=w;p->rect.h=h;p->parent=parent;p->visible=p->alive=1;
 if(parent){CHECK(parent->count<300);parent->children[parent->count++]=p;}return p;
}
static void*gui(void){return roots;}
static void*enumerate(void*g,BtwUiEnum*out){(void)g;out->begin=(void**)roots;out->end=(void**)(roots+rootCount);return out;}
static size_t children(void*w){return ((Widget*)w)->count;}
static void*child(void*w,size_t i){return ((Widget*)w)->children[i];}
static void*parent(void*w){return ((Widget*)w)->parent;}
static const BtwUiString*nameOf(void*w){return (const BtwUiString*)&((Widget*)w)->name;}
static BYTE visible(void*w){return ((Widget*)w)->visible;}
static int width(void*r){return ((Rect*)r)->w;}
static int height(void*r){return ((Rect*)r)->h;}
static int left(void*r){return ((Rect*)r)->x;}
static int top(void*r){return ((Rect*)r)->y;}
static void*create(void*p,const QStr*t,const QStr*s,int x,int y,int w,int h,unsigned a,const QStr*n){
 (void)t;(void)s;(void)x;(void)y;(void)a;char text[80];CHECK(copyString(n,text,79));created++;return widget(p,text,w,h);}
static void setVisible(void*w,BYTE show){CHECK(((Widget*)w)->alive);((Widget*)w)->visible=show;visibility++;}
static void coord(void*w,int x,int y,int width,int height){CHECK(((Widget*)w)->alive);((Widget*)w)->rect=(Rect){x,y,width,height};coordinates++;}
static void property(void*w,const QStr*k,const QStr*v){char key[80],value[160];CHECK(copyString(k,key,79)&&copyString(v,value,159));properties80++;if(!strcmp(key,"Colour")){CHECK(!strcmp(value,"0.2 1 0.2 1")||!strcmp(value,"1 1 1 1"));((Widget*)w)->green=!strcmp(value,"0.2 1 0.2 1");}}
static void userString(void*w,const QStr*k,const QStr*v){char key[80];copyString(k,key,79);
 if(!strcmp(key,"Caption_TextOneLine"))((Widget*)w)->note=v->capacity<16?v->data.small:v->data.ptr;}
static void destroy(void*g,void*w){(void)g;Widget*p=w;CHECK(p->alive);p->alive=0;destroyed++;
 if(p->parent){Widget*q=p->parent;for(unsigned i=0;i<q->count;i++)if(q->children[i]==p){for(unsigned j=i+1;j<q->count;j++)q->children[j-1]=q->children[j];q->count--;break;}}}
static void depth(void*w,int d){(void)w;(void)d;}
static int prepareRule(const QMRule*r){
 memset(qmStages,0,sizeof(qmStages));qmStages[r->qid-1]=r->stage;
 for(unsigned i=0;i<r->count;i++){const QMCond*c=&qmConditions[r->condition+i];
  if(!c->qid||c->qid>Q_CATALOG_COUNT)return 0;
  if(qmCompare(qmStages[c->qid-1],c->op,c->value))continue;
  qmStages[c->qid-1]=c->value+(c->op==1||c->op==2?1:c->op==4?-1:0);
 }
 return qmRuleAllowed(r);
}
static int projectsOnWorld(const QMRule*r){
 const QMTarget*t=&qmTargets[r->target];float x,y;
 return (t->flags&2)&&qmProjectGlobal(t->gx,t->gy,QM_MIN_X,QM_MAX_X,QM_MIN_Y,QM_MAX_Y,
  (QM_MAX_X-QM_MIN_X+1)*18,(QM_MAX_Y-QM_MIN_Y+1)*18,&x,&y);
}
static const QMRule*activeRule(void){
 for(unsigned i=0;i<QM_RULE_COUNT;i++)if(qmRules[i].stage>0&&projectsOnWorld(&qmRules[i])&&prepareRule(&qmRules[i]))return &qmRules[i];
 return 0;
}
static int targetHasAllowedRule(unsigned target,int active){
 for(unsigned i=0;i<QM_RULE_COUNT;i++)if(qmRules[i].target==target&&
  (qmRules[i].stage>0)==active&&qmRuleAllowed(&qmRules[i]))return 1;
 return 0;
}
static int preparePriorityCase(void){
 /* Require an available giver before every available active objective in the
    generated ordering. A single unsorted pass would fill MaxMarkers=1 wrongly. */
 for(unsigned n=QM_RULE_COUNT;n>0;n--){const QMRule*r=&qmRules[n-1];
  if(r->stage<=0||!projectsOnWorld(r)||!prepareRule(r))continue;
  unsigned firstActive=QM_RULE_COUNT,firstGiver=QM_RULE_COUNT;
  for(unsigned i=0;i<QM_RULE_COUNT;i++)if(qmRuleAllowed(&qmRules[i])&&projectsOnWorld(&qmRules[i])){
   if(qmRules[i].stage>0&&firstActive==QM_RULE_COUNT)firstActive=i;
   if(qmRules[i].stage==0&&firstGiver==QM_RULE_COUNT)firstGiver=i;
  }
  if(firstGiver<firstActive&&firstActive<QM_RULE_COUNT)return 1;
 }
 return 0;
}
static void tick(void){clockTime+=101;qmLastJournal=clockTime;qmTick();}
int main(void){
 CHECK(offsetof(QMLocalBase,prefix)==48&&offsetof(QMLocalBase,tile)==84);
 CHECK(offsetof(QMRenderer,segment)==100&&offsetof(QMRenderer,bounds)==116);
 qmHostSize=sizeof(hostBytes);qmGuiImage=guiBytes;qmGuiSize=sizeof(guiBytes);
 buGui=gui;buEnum=enumerate;buCount=children;buChild=child;buParent=parent;buName=nameOf;buVisible=visible;
 buWidth=width;buHeight=height;buLeft=left;buTop=top;
 qmCreate=create;qmVisible=setVisible;qmCoord=coord;qmProperty=property;qmUserString=userString;qmDestroy=destroy;qmDepth=depth;
 qmReady=qmEnabled=1;qmShowGivers=0;qmStatus=1;qmInterval=100;
 Widget*root=widget(0,"Map_Main",800,600);roots[0]=root;
 Widget*local=widget(root,"Map_LocalMap",800,600);Widget*global=widget(root,"Map_GlobalMap",800,600);global->visible=0;
 widget(global,"Map_GlobalMapImage",(QM_MAX_X-QM_MIN_X+1)*18,(QM_MAX_Y-QM_MIN_Y+1)*18);
 Widget*manual=widget(local,"ManualUserNote",16,16);
 rtti(manager,host,&hostAt,QM_MANAGER_TEST_TYPE79,0,0);
 rtti(mapObject,host,&hostAt,".?AVMapWindow@MWGui@@",".?AVLocalMapBase@MWGui@@",120);
 rtti(journalObject,host,&hostAt,".?AVJournal@MWDialogue@@",0,0);
 env[3]=manager;env[6]=journalObject;*(void**)(host+0x98a010)=env;*(void**)(manager+0x100)=mapObject;
 CHECK(qmCast(mapObject,".?AVLocalMapBase@MWGui@@")==mapObject+120);
 CHECK(!qmCast(mapObject,"missing"));CHECK(!qmIs((void*)16,"anything"));
 QMLocalBase*b=(void*)(mapObject+120);memset(b,0,sizeof(*b));b->local=local;b->tile=256;b->distance=2;b->cells=5;
 QMGlobal worldMap={0};worldMap.cellSize=18;worldMap.width=(QM_MAX_X-QM_MIN_X+1)*18;worldMap.height=(QM_MAX_Y-QM_MIN_Y+1)*18;worldMap.minx=QM_MIN_X;worldMap.maxx=QM_MAX_X;worldMap.miny=QM_MIN_Y;worldMap.maxy=QM_MAX_Y;*(void**)(mapObject+0x208)=&worldMap;
 QMRenderer renderer;memset(&renderer,0,sizeof(renderer));b->renderer=&renderer;
 CHECK(qmBind(env)==b&&qmObject==mapObject);
 /* The synthetic fixture must reject the absent upstream class too; its
    accepted manager name is supplied by the actual PE RTTI regression. */
 static BYTE upstreamManager[2048];
 rtti(upstreamManager,host,&hostAt,".?AVWindowManagerImp@MWGui@@",0,0);
 *(void**)(upstreamManager+0x100)=mapObject;env[3]=upstreamManager;
 CHECK(!qmBind(env)&&!qmObject&&!qmGlobalWidget&&!qmBindMini(env));
 env[3]=manager;CHECK(qmBind(env)==b);
 CHECK(offsetof(QMGlobal,width)==0x98&&offsetof(QMGlobal,maxy)==0xac);
 QMGlobal got;CHECK(qmBounds(worldMap.width,worldMap.height,&got));
 /* The live LAND bounds may extend beyond the original static catalog. */
 worldMap.minx-=3;worldMap.width+=3*worldMap.cellSize;
 CHECK(qmBounds(worldMap.width,worldMap.height,&got)&&got.minx==QM_MIN_X-3);
 CHECK(!qmBounds(worldMap.width-1,worldMap.height,&got));
 worldMap.minx+=3;worldMap.width-=3*worldMap.cellSize;
 float outside[2]={100,200},inside[2]={2,3},anchorx,anchory;
 qmObserveOrigin(outside,0,"0, 0");qmObserveOrigin(inside,1,"UnindexedTestCell_A");
 CHECK(qmAnchor("UnindexedTestCell_A",&anchorx,&anchory)&&anchorx==100&&anchory==200);
 qmObserveOrigin(inside,1,"UnindexedTestCell_B");
 CHECK(qmAnchor("UnindexedTestCell_B",&anchorx,&anchory)&&anchorx==100&&anchory==200);
 CHECK(QM_RULE_COUNT&&QM_TARGET_COUNT);const QMRule*rule=activeRule();CHECK(rule&&rule->stage>0);
 const QMTarget*t=&qmTargets[rule->target];CHECK(qmRuleAllowed(rule));
 if(t->flags&1){b->interior=1;b->prefix=borrowed(t->cell);renderer.interior=1;renderer.segment=8192;
  renderer.bounds[0]=t->x-4096;renderer.bounds[1]=t->y-4096;renderer.bounds[3]=t->x+4096;renderer.bounds[4]=t->y+4096;
 }else{b->x=(int)(t->x/8192);b->y=(int)(t->y/8192);}
 qmLastJournal=clockTime;qmTick();CHECK(qmDrawn>0&&created>0&&manual->alive);
 CHECK(((Widget*)qmWidgets[0][0])->green);
 unsigned oldCoordinates=coordinates,oldCreated=created,oldVisibility=visibility,oldProperties80=properties80;
 tick();CHECK(coordinates==oldCoordinates&&created==oldCreated&&visibility==oldVisibility&&properties80==oldProperties80);
 CHECK(qmWidgets[0][0]&&((Widget*)qmWidgets[0][0])->note);
 CHECK(!strcmp(((Widget*)qmWidgets[0][0])->note,qmTargets[qmWidgetTarget[0][0]].note));
 memset(qmStages,0,sizeof(qmStages));tick();CHECK(!qmDrawn&&manual->alive);
 global->visible=1;local->visible=0;CHECK(prepareRule(rule));tick();CHECK(qmDrawn>0);
 /* Starting hints may now exist at journal zero. Active objectives still win
    the visible cap and remain visible when only starting hints are disabled. */
 qmShowGivers=1;qmLimit=1;CHECK(preparePriorityCase());tick();CHECK(qmDrawn>=1);
 unsigned activeTarget=qmWidgetTarget[1][0];CHECK(targetHasAllowedRule(activeTarget,1));
 qmShowGivers=0;tick();CHECK(qmDrawn>=1&&qmWidgetTarget[1][0]==activeTarget);
 CHECK(targetHasAllowedRule(qmWidgetTarget[1][0],1));
 qmShowGivers=1;qmLimit=64;memset(qmStages,0,sizeof(qmStages));tick();CHECK(qmDrawn>0);
 for(unsigned i=0;i<QM_MAX_VISIBLE;i++)if(qmShown[1][i]){
  CHECK(targetHasAllowedRule(qmWidgetTarget[1][i],0));CHECK(!((Widget*)qmWidgets[1][i])->green);
  for(unsigned j=0;j<i;j++)if(qmShown[1][j])CHECK(!qmSameTarget(qmWidgetTarget[1][i],qmWidgetTarget[1][j]));
 }
 qmShowGivers=0;tick();CHECK(!qmDrawn);
 qmStages[rule->qid-1]=rule->stage;online=0;tick();CHECK(!qmDrawn&&qmStages[rule->qid-1]==0);
 qmStages[rule->qid-1]=rule->stage;qmNewSession();CHECK(qmStages[rule->qid-1]==0&&!qmDrawn);
 CHECK(!qmLearnedCount&&!qmHavePrevious);
 /* A second player/session starts with no inherited private marker state. */
 online=1;tick();CHECK(!qmDrawn);
 /* RC76: HUD minimap is an independent LocalMapBase and remains visible
    when the MapWindow is closed. A fresh RTTI base offset proves no HUD cast
    or arbitrary MiniMapBox size is substituted for the actual tile canvas. */
 CHECK(prepareRule(rule));qmLimit=1;
 static BYTE hudObject[1024];rtti(hudObject,host,&hostAt,".?AVHUD@MWGui@@",".?AVLocalMapBase@MWGui@@",104);
 *(void**)(manager+0xe8)=hudObject;
 Widget*hroot=widget(0,"Hud_Main",800,600);roots[1]=hroot;rootCount=2;
 Widget*mini=widget(hroot,"HudPrefix76_MiniMap",200,200);
 QMLocalBase*mb=(void*)(hudObject+104);memset(mb,0,sizeof(*mb));mb->local=mini;mb->tile=128;mb->cells=5;mb->distance=2;
 mb->x=b->x;mb->y=b->y;mb->interior=b->interior;mb->prefix=b->prefix;mb->renderer=b->renderer;
 local->visible=global->visible=0;tick();CHECK(qmDrawn>=1&&qmShown[2][0]&&!qmShown[0][0]&&!qmShown[1][0]);
 CHECK(qmBindMini(env)==mb&&qmMiniObject==hudObject);
 QStr type=borrowed("ImageBox");(void)type;
 Widget*mw=qmWidgets[2][0];const QMTarget*mt=&qmTargets[qmWidgetTarget[2][0]];
 QMView snapshot;char pref[201];float mx,my;
 CHECK(qmViewSnapshot(mb,&snapshot,pref));CHECK(qmProject(&snapshot,mt->x,mt->y,&mx,&my));
 CHECK(qmEdge93(&mx,&my,(float)((snapshot.distance*2+1)*snapshot.tile),(float)((snapshot.distance*2+1)*snapshot.tile),24.f));
 CHECK(mw->rect.x==(int)mx-24&&mw->rect.y==(int)my-24&&mw->rect.w==48&&mw->rect.h==48);
 unsigned stableCreated=created,stableCoord=coordinates;
 for(unsigned i=0;i<10000;i++)tick();CHECK(created==stableCreated&&coordinates==stableCoord);
 /* A global view must work even when LocalMap geometry is unready. */
 global->visible=1;mini->visible=0;b->cells=0;qmLastJournal=clockTime;tick();
 CHECK(qmDrawn>=1&&qmShown[1][0]&&!qmShown[2][0]);
 b->cells=b->distance*2+1;
 /* Hide the whole HUD, not just MiniMap: no markers bleed into menus. */
 global->visible=0;mini->visible=1;hroot->visible=0;tick();CHECK(!qmDrawn);
 hroot->visible=1;tick();CHECK(qmDrawn>=1);
 online=0;tick();CHECK(!qmDrawn);online=1;CHECK(prepareRule(rule));tick();CHECK(qmDrawn>=1);
 qmDispose();CHECK(manual->alive&&destroyed==created);
 printf("PASS actual map runtime: supported WindowManager RTTI binding and rejection of absent upstream type, stage filters, active priority, giver toggle and deduplication, local/global/HUD minimap, independent geometry,10000 idle updates, UTF-8 tooltips, idle layout, session reset, manual notes and cleanup\n");return 0;
}
