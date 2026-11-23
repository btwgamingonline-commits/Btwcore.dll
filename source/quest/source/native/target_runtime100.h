#ifndef BTW_QUEST_TARGET_RUNTIME100_H
#define BTW_QUEST_TARGET_RUNTIME100_H
#include "target_anchors120.h"
/* Recovery copies have server-supplied unique mpNum; refId discovery alone can
 * return the original disabled source. Resolve exact identity, then verify id. */
/*120: Only the server-provided personal identity satisfies an active NPC
 * objective. A living shared original must not suppress this player's copy.
 * No discovery traversal, allocation or request once the exact copy is alive. */
static int qeHasNPC120(void*world,unsigned actor,const char*current,int inside){
 int count=0;if(!global("btw_qt100_count",&count)||count<0||count>32)return 0;
 for(int i=0;i<count;i++){
  char name[40];int id=0,mp=0;
  _snprintf(name,sizeof(name),"btw_qt100_id%d",i);if(!global(name,&id)||id!=-(int)(actor+1))continue;
  _snprintf(name,sizeof(name),"btw_qt100_mp%d",i);if(!global(name,&mp)||mp<1)continue;
  QHPtr ptr={0};QI_CALL(0x271840,QHPtr*(*)(void*,QHPtr*,unsigned,unsigned))(world,&ptr,0,(unsigned)mp);
  char actualId[161],cell[201];int actualInside=0;float xyz[3];
  if(ptr.ref&&actorId(&ptr,actualId)&&!_stricmp(actualId,qhActors[actor].id)&&qiCell(&ptr,cell,&actualInside)
   &&actualInside==inside&&!_stricmp(cell,current)&&qhNPC(&ptr,xyz,0))return 1;
  return 0; /* server publishes at most one unique row per active actor */
 }
 return 0;
}
static void qeCopies100(void*world,const float*player,const char*current){
 if(!serverReady)return;int n=0;
 if(!global("btw_qt100_count",&n)||n<0||n>32)return;
 for(int i=0;i<n;i++){
  char name[40];int item=0,mp=0;
  _snprintf(name,sizeof(name),"btw_qt100_id%d",i);if(!global(name,&item)||item<1||(unsigned)item>QI_ITEM_COUNT||!qiNeeded[item-1])continue;
  _snprintf(name,sizeof(name),"btw_qt100_mp%d",i);if(!global(name,&mp)||mp<1)continue;
  QHPtr ptr={0};QI_CALL(0x271840,QHPtr*(*)(void*,QHPtr*,unsigned,unsigned))(world,&ptr,0,(unsigned)mp);
  char id[161],cell[201];int inside;float pos[3];
  if(ptr.ref&&actorId(&ptr,id)&&!_stricmp(id,qiItems[item-1].id)&&qiCell(&ptr,cell,&inside)
   &&!_stricmp(current,cell)&&qiObject(&ptr,pos)&&qhNear(player,pos,qhRadius))qiSelect(&ptr,(unsigned)item-1,qhDistance2(player,pos));
 }
}
static void qeTick100(void){
 if(!serverReady||!logged()||!qhReady)return;
 ULONGLONG now=GetTickCount64();if(qeScan100&&now-qeScan100<1000)return;qeScan100=now;
 void*e=*(void**)(host+0x98a010),*world=qhWorld(e);if(!world)return;
 void*player=*(void**)((BYTE*)world+0xb48);if(!readable(player,0x240))return;
 QHPtr pp={0};QI_CALL(0x29ef50,QHPtr*(*)(void*,QHPtr*))(player,&pp);
 float pos[3];char cell[201];int inside;if(!qhPosition(&pp,pos,0)||!qiCell(&pp,cell,&inside))return;
 /* Catalogue walk is cheap; at most two native ref lookups/second. No cell
  * loads, scene traversal, heap allocations or per-reference callbacks. */
 unsigned lookups=0;
 for(unsigned i=0;i<QH_ACTOR_COUNT;i++){
  unsigned at=qeActor100++%QH_ACTOR_COUNT;QHActor anchor=qhActors[at];const QHActor*a=&anchor;
  if(qhActorPolicy(at)!=3||!qeAnchor120(at,pos,cell,inside,&anchor))continue;
  int targetInside=!memcmp(a->cell,"interior:",9);
  if(inside!=targetInside||!qhNear(pos,a->xyz,1024.f))continue;
  const char*name=a->cell+9;char exterior[64];
  if(!targetInside){float fx=a->xyz[0]/8192.f,fy=a->xyz[1]/8192.f;int x=(int)fx,y=(int)fy;if(fx<x)x--;if(fy<y)y--;_snprintf(exterior,sizeof(exterior),"%d, %d",x,y);name=exterior;}
  if(_stricmp(cell,name))continue;
  if(!qeHasNPC120(world,at,cell,inside))qeMissing100('N',at+1,0);
  if(++lookups>=2)break;
 }
}
#endif
