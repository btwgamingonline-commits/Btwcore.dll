#ifndef BTW_QUEST_ITEMS_RUNTIME_H
#define BTW_QUEST_ITEMS_RUNTIME_H
#include "items_catalog.h"
#include "items_protection165.h"
#include "items_policy.h"
#ifndef QI_MISSING100
#define QI_MISSING100(item,ref) ((void)0)
#endif
#ifndef QI_COPIES100
#define QI_COPIES100(world,pos,cell) ((void)0)
#endif
#ifndef QI_CALL
#define QI_CALL(rva,type) ((type)(host+(rva)))
#endif
#define QI_MAX_LIVE 64u
#define QI_INVENTORY_LIMIT 8192u
typedef struct{QHPtr ptr;unsigned item;double distance;char id[161];}QILive;
static QILive qiLive[QI_MAX_LIVE];
typedef struct{unsigned location;BYTE present;}QIObservation;
static QIObservation qiObservations[256];static unsigned qiObservationCount;
static unsigned qiLiveCount,qiDrawn,qiStatus,qiLimit=16,qiInterval=1000,qiBudget=32,qiOwnerBudget=2;
static unsigned qiNeeded[QI_ITEM_COUNT],qiCursor[QI_ITEM_COUNT],qiFirstItem;
static int qiCounts[QI_ITEM_COUNT],qiKnown,qiReady,qiEnabled=1,qiPreviewImported;
static ULONGLONG qiLast;

static int qiABI(void){
 /* These are independently checked against the exact EXE, in addition to
  * its SHA. CellStore::getCell and World::isCellExterior anchor the layout. */
 static const BYTE begin[]={0x40,0x53,0x48,0x83,0xec,0x20,0x41,0x8b};
 static const BYTE end[]={0x33,0xc0,0xc7,0x02,0xff,0xff,0xff,0xff};
 static const BYTE deref[]={0x40,0x53,0x48,0x83,0xec,0x40,0x48,0x8b};
 static const BYTE next[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74};
 static const BYTE cell[]={0x48,0x8b,0x41,0x20,0xc3};
 static const BYTE unique[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x6c};
 static const BYTE search[]={0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41};
 static const BYTE owner[]={0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20,0x41,0x56};
 return qhABI()&&qhSignature(0x28eac0,begin,sizeof(begin))&&qhSignature(0x28eb20,end,sizeof(end))
  &&qhSignature(0x28baa0,deref,sizeof(deref))&&qhSignature(0x28bdc0,next,sizeof(next))
  &&qhSignature(0x2bd790,cell,sizeof(cell))&&qhSignature(0x271840,unique,sizeof(unique))
  &&qhSignature(0x2712c0,search,sizeof(search))&&qhSignature(0x265d70,owner,sizeof(owner))
  &&qmHostRange(host+0x7b7268+42*8,8)&&*(void**)(host+0x7b7268+42*8)==host+0x2712c0
  &&qmHostRange(host+0x7b7268+45*8,8)&&*(void**)(host+0x7b7268+45*8)==host+0x271840
  &&qmHostRange(host+0x7b7268+47*8,8)&&*(void**)(host+0x7b7268+47*8)==host+0x265d70;
}
static unsigned qiItemId(const char*id){
 unsigned lo=0,hi=QI_ITEM_COUNT;
 while(lo<hi){unsigned mid=lo+(hi-lo)/2;int c=_stricmp(id,qiItems[mid].id);if(c>0)lo=mid+1;else hi=mid;}
 return lo<QI_ITEM_COUNT&&!_stricmp(id,qiItems[lo].id)?lo:QI_ITEM_COUNT;
}
static void*qiInventory(const QHPtr*p){
 if(!p||!readable(p->ref,0x10))return 0;void*cl=*(void**)((BYTE*)p->ref+8);
 if(!readable(cl,8))return 0;void**vt=*(void***)cl;unsigned getter=0;
 if(vt==(void**)(host+0x7bd2c0))getter=0x338760;
 else if(vt==(void**)(host+0x7bcd40))getter=0x330960;
 else if(vt==(void**)(host+0x7cb820))getter=0x44b810;
 if(!getter||!qmHostRange(vt,21*8)||vt[20]!=host+getter)return 0;
 void*inv=QI_CALL(getter,void*(*)(void*,const QHPtr*))(cl,p);return readable(inv,8)?inv:0;
}
/* Iterators contain no owned allocations. Traverse native iterator functions,
 * never copy or modify the game's inventory lists. Bound every traversal. */
static int qiReadInventory(const QHPtr*p,int all,unsigned item){
 void*inv=qiInventory(p);if(!inv)return -1;
 uint64_t it[17]={0},end[17]={0};
 QI_CALL(0x28eac0,void*(*)(void*,void*,int))(inv,it,0xffff);
 QI_CALL(0x28eb20,void*(*)(void*,void*))(inv,end);
 int total=0;unsigned iterations=0;
 while(QI_CALL(0x283160,BYTE(*)(const void*,const void*))(it,end)){
  if(iterations++>=QI_INVENTORY_LIMIT){qiStatus|=128u;return -1;}
  QHPtr value={0};QI_CALL(0x28baa0,void*(*)(const void*,QHPtr*))(it,&value);
  char id[161];if(!actorId(&value,id))return -1;
  unsigned key=qiItemId(id);
  if(key<QI_ITEM_COUNT&&(all||key==item)){
   void*rd=QI_CALL(0x2ad490,void*(*)(const QHPtr*))(&value);
   if(!readable(rd,0x60))return -1;int count=*(int*)((BYTE*)rd+0x5c);
   if(count==(-INT_MAX-1))return -1;if(count<0)count=-count;
   int old=all?qiCounts[key]:total;if(count>INT_MAX-old)return -1;
   if(all)qiCounts[key]+=count;else total+=count;
  }
  QI_CALL(0x28bdc0,void*(*)(void*))(it);
 }return total;
}
static int qiCell(const QHPtr*p,char out[201],int*interior){
 if(!p||!readable(p->cell,0x28))return 0;
 void*cell=QI_CALL(0x2bd790,void*(*)(void*))(p->cell);
 if(!readable(cell,0x64))return 0;
 unsigned flags=*(unsigned*)((BYTE*)cell+0x58);*interior=(flags&1)!=0;
 if(*interior)return copyString((QStr*)cell,out,200);
 int x=*(int*)((BYTE*)cell+0x5c),y=*(int*)((BYTE*)cell+0x60);
 _snprintf(out,201,"%d, %d",x,y);out[200]=0;return 1;
}
static int qiObject(const QHPtr*p,float pos[3]){
 void*rd=0;if(!qhPosition(p,pos,&rd)||!readable(rd,0x60))return 0;
 BYTE*r=rd;if(r[0x58]||r[0x59]!=1||!*(int*)(r+0x5c))return 0;
 /* TES3MP 0.8.1 RefData starts with mBaseNode; Locals follows at +8.
  * +0x120 is NOT the scene node. See the pinned refdata.hpp source. */
 return readable(*(void**)r,8);
}
static int qiMapActive93(unsigned item,unsigned needed){
 if(!item)return 1;
 return item<=QI_ITEM_COUNT&&qiReady&&qiEnabled&&qiStillNeeded(qiKnown,qiCounts[item-1],needed);
}
static int qiMapAllowed(unsigned item,unsigned needed,unsigned location){
 if(!item)return 1;
 if(item>QI_ITEM_COUNT||!qiReady||!qiEnabled||!qiStillNeeded(qiKnown,qiCounts[item-1],needed))return 0;
 for(unsigned i=0;i<qiObservationCount;i++)if(qiObservations[i].location==location)return qiObservations[i].present;
 return 1; /* unvisited locations remain static hints */
}
static void qiSelect(const QHPtr*p,unsigned item,double distance){
 for(unsigned i=0;i<qiLiveCount;i++)if(qiLive[i].ptr.ref==p->ref)return;
 unsigned at=0;while(at<qiLiveCount&&qiLive[at].distance<=distance)at++;
 if(at>=qiLimit)return;unsigned n=qiLiveCount<qiLimit?qiLiveCount++:qiLimit-1;
 for(unsigned i=n;i>at;i--)qiLive[i]=qiLive[i-1];memset(&qiLive[at],0,sizeof(qiLive[at]));
 qiLive[at].ptr=*p;qiLive[at].item=item;qiLive[at].distance=distance;actorId(p,qiLive[at].id);
}
static void qiHide(void){qiDrawn=0;qiStatus&=~8u;}
static int qiActorMarked(const QHPtr*p){
 for(unsigned i=0;i<qiLiveCount;i++)if(qiLive[i].ptr.ref==p->ref)return 1;return 0;
}
static void qiDispose(void){
 qiLiveCount=qiDrawn=qiStatus=qiObservationCount=0;qiKnown=qiReady=0;qiLast=0;qiFirstItem=0;
 memset(qiLive,0,sizeof(qiLive));memset(qiCounts,0,sizeof(qiCounts));memset(qiCursor,0,sizeof(qiCursor));
}
static int qiInitialize(void){
 wchar_t ini[1024];DWORD n=GetModuleFileNameW(self,ini,1024);if(!n||n>=1000)return 0;
 wchar_t*slash=wcsrchr(ini,'\\');if(!slash)return 0;slash[1]=0;wcscat(ini,Q_INI_NAME72);
 qiEnabled=GetPrivateProfileIntW(L"QuestItems",L"Enabled",1,ini)!=0;
 qiPreviewImported=GetPrivateProfileIntW(L"QuestItems",L"PreviewImported",0,ini)!=0;
 if(!qiEnabled){qiStatus=16;return 1;}
 unsigned v=GetPrivateProfileIntW(L"QuestItems",L"MaxMarkers",16,ini);qiLimit=v<1?1:v>64?64:v;
 v=GetPrivateProfileIntW(L"QuestItems",L"ScanMilliseconds",1000,ini);qiInterval=v<500?500:v>5000?5000:v;
 v=GetPrivateProfileIntW(L"QuestItems",L"MaxLookups",32,ini);qiBudget=v<8?8:v>256?256:v;
 v=GetPrivateProfileIntW(L"QuestItems",L"MaxOwnerSearches",2,ini);qiOwnerBudget=v>8?8:v;
 if(!qiABI()){qiStatus=32;return 0;}qiReady=1;qiStatus=1;return 1;
}
static void qiTick(void){
 if(!qiReady||!qiEnabled)return;
 ULONGLONG now=GetTickCount64();if(qiLast&&now-qiLast<qiInterval)return;qiLast=now;
 if(!logged()){qiKnown=0;qiLiveCount=qiDrawn=0;qiStatus=1;return;}
 qiLiveCount=qiDrawn=qiObservationCount=0;qiKnown=0;qiStatus=1;
 void*e=*(void**)(host+0x98a010),*world=qhWorld(e);if(!world||!qmJournal(e,now))return;
 void*player=*(void**)((BYTE*)world+0xb48);if(!readable(player,0x240))return;
 QHPtr pp={0};QI_CALL(0x29ef50,QHPtr*(*)(void*,QHPtr*))(player,&pp);
 float playerpos[3];if(!qhPosition(&pp,playerpos,0))return;
 memset(qiCounts,0,sizeof(qiCounts));if(qiReadInventory(&pp,1,0)<0)return;
 qiKnown=1;qiStatus|=2u;memset(qiNeeded,0,sizeof(qiNeeded));
 for(unsigned i=0;i<QI_RULE_COUNT;i++){
  const QIRule*r=&qiRules[i];if(qiRequirementAllowed(r)&&qiStillNeeded(1,qiCounts[r->item],r->needed)
    &&r->needed>qiNeeded[r->item])qiNeeded[r->item]=r->needed;
 }
 if(qiPreviewImported)for(unsigned i=0;i<QI_ITEM_COUNT;i++)if(qiImported[i]&&!qiCounts[i]&&!qiNeeded[i])qiNeeded[i]=1;
 char current[201];int interior;if(!qiCell(&pp,current,&interior))return;
 QI_COPIES100(world,playerpos,current);
 unsigned lookups=0,owners=0,firstItem=qiFirstItem,lastOwner=qiFirstItem;
 for(unsigned k=0;k<QI_ITEM_COUNT;k++){
  unsigned item=(firstItem+k)%QI_ITEM_COUNT;if(!qiNeeded[item])continue;qiStatus|=4u;
  unsigned begin=qiLocationOffsets[item],end=qiLocationOffsets[item+1],size=end-begin;
  unsigned start=size?qiCursor[item]%size:0;int found=0;
  for(unsigned j=0;j<size;j++){
   unsigned at=(start+j)%size;const QILocation*l=&qiLocations[begin+at];
   int targetInterior=(l->kind&4u)!=0;
   if(interior!=targetInterior||(interior&&_stricmp(current,l->cell))||!qhNear(playerpos,l->xyz,qhRadius))continue;
   if(lookups>=qiBudget){qiCursor[item]=at;qiFirstItem=item;qiStatus|=64u;return;}
   lookups++;QHPtr ptr={0};
   QI_CALL(0x271840,QHPtr*(*)(void*,QHPtr*,unsigned,unsigned))(world,&ptr,l->refnum,0);
   char id[161],cell[201];int inside;float pos[3];
   if(!ptr.ref||!actorId(&ptr,id)||_stricmp(id,l->id)||!qiCell(&ptr,cell,&inside)
    ||inside!=targetInterior||_stricmp(cell,l->cell)||!qiObject(&ptr,pos)||!qhNear(playerpos,pos,qhRadius)){
    if(qiProtected165[item]&&qhNear(playerpos,l->xyz,1024.f))QI_MISSING100(item+1,l->refnum);
    continue;
   }
   unsigned kind=l->kind&3u;
   if(kind){int count=qiReadInventory(&ptr,0,item);
    if(qiProtected165[item]&&(l->kind&8u)&&qhNear(playerpos,pos,1024.f))QI_MISSING100(item+1,l->refnum);
    if(count>=0&&qiObservationCount<256)qiObservations[qiObservationCount++]=(QIObservation){begin+at+1,(BYTE)(count>0)};
    if(count<=0){if(qiProtected165[item]&&qhNear(playerpos,l->xyz,1024.f))QI_MISSING100(item+1,l->refnum);continue;}
   }
   if(!kind&&_stricmp(id,qiItems[item].id))continue;
   qiSelect(&ptr,item,qhDistance2(playerpos,pos));found=1;
  }
  qiCursor[item]=0;
  /* Limited active-world discovery also covers generated references, leveled
   * loot and items transferred to another loaded NPC/container. Search never
   * loads inactive cells. Reject the local player's own inventory. */
  if(!found&&owners<qiOwnerBudget){
   owners++;lastOwner=item;QHPtr itemPtr={0},owner={0};QStr id=borrowed(qiItems[item].id);
   QI_CALL(0x2712c0,QHPtr*(*)(void*,QHPtr*,const QStr*,BYTE,BYTE))(world,&itemPtr,&id,1,1);
   if(itemPtr.ref){
    /* vtable47=findContainer(ConstPtr), 0x265d70. Slot46/0x275510
    * is updatePtrsWithRefId(std::string BY VALUE): calling it with a Ptr
    * corrupts the stack and frees it as a heap string (RC74 dump). */
   if(itemPtr.container)QI_CALL(0x265d70,QHPtr*(*)(void*,QHPtr*,const QHPtr*))(world,&owner,&itemPtr);
    else owner=itemPtr;
    float pos[3];char actual[161];
    if(owner.ref&&owner.ref!=pp.ref&&actorId(&itemPtr,actual)&&!_stricmp(actual,qiItems[item].id)
     &&qiObject(&owner,pos)&&qhNear(playerpos,pos,qhRadius))qiSelect(&owner,item,qhDistance2(playerpos,pos));
   }
  }
 }
 qiFirstItem=((owners?lastOwner:firstItem)+1)%QI_ITEM_COUNT;
}
static unsigned qiAppend(const QHCamera*camera,const float player[3],int width,int height,unsigned used){
 qiDrawn=0;qiStatus&=~8u;
 for(unsigned i=0;i<qiLiveCount&&used<qhLimit;i++){
  QILive*l=&qiLive[i];if(qnHasVisible111(&l->ptr))continue;float pos[3];if(!qiNeeded[l->item]||!qiObject(&l->ptr,pos)||!qhNear(player,pos,qhRadius))continue;
  /* Identity is rechecked after every unload/reload before drawing. */
  char id[161];if(!actorId(&l->ptr,id)||_stricmp(id,l->id))continue;
  void*cl=*(void**)((BYTE*)l->ptr.ref+8);void**vt=readable(cl,8)?*(void***)cl:0;
  pos[2]+=((vt==(void**)(host+0x7bd2c0)||vt==(void**)(host+0x7bcd40))
           ?qhHeight:QH_ITEM_FALLBACK);
  int x,y;if(!qhProject(camera,pos,width,height,24,&x,&y))continue;
  qhDraw(used++,4,x,y);qiDrawn++;
 }
 if(qiDrawn)qiStatus|=8u;return used;
}
#endif
