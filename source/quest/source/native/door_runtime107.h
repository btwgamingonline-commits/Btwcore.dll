#ifndef BTW_QUEST_DOOR107_H
#define BTW_QUEST_DOOR107_H
#include "door_catalog107.h"
/* Route hints refer to actual loaded doors, never spawn a world object or load
 * another cell. Cache selection until journal/cell changes; at most16 live lookups. */
static const QDRoute107*qdRoute107(const char*cell){unsigned lo=0,hi=QD_ROUTE_COUNT107;
 while(lo<hi){unsigned m=lo+(hi-lo)/2;int c=_stricmp(qdRoutes107[m].cell,cell);if(c<0)lo=m+1;else hi=m;}
 return lo<QD_ROUTE_COUNT107&&!_stricmp(qdRoutes107[lo].cell,cell)?qdRoutes107+lo:0;
}
static ULONGLONG qdRefresh107;
static unsigned qdSelected107[16],qdCount107,qdRevision107;static char qdCell107[201];
static void qdRemember107(unsigned step){for(unsigned i=0;i<qdCount107;i++)if(qdSelected107[i]==step)return;if(qdCount107<16)qdSelected107[qdCount107++]=step;}
static void qdTick107(void*scene,void*world,const float*player){
 void*own=readable((BYTE*)world+0xb48,8)?*(void**)((BYTE*)world+0xb48):0;if(!own)return;
 QHPtr pp={0};QI_CALL(0x29ef50,QHPtr*(*)(void*,QHPtr*))(own,&pp);
 char cell[201];int inside;if(!qiCell(&pp,cell,&inside))return;
 ULONGLONG now=GetTickCount64();
 if(qdRevision107!=qmJournalRevision||_stricmp(qdCell107,cell)||!qdRefresh107||now-qdRefresh107>=1000){
  qdRefresh107=now;
  qdCount107=0;qdRevision107=qmJournalRevision;memcpy(qdCell107,cell,strlen(cell)+1);
  char from[230];if(inside)_snprintf(from,sizeof(from),"interior:%s",cell);
  else{memcpy(from,"exterior:",9);unsigned n=9;for(unsigned i=0;cell[i]&&n<229;i++)if(cell[i]!=32)from[n++]=cell[i];from[n]=0;}
  const QDRoute107*exitRoute=inside?qdRoute107(cell):0;
  for(unsigned i=0;i<QM_RULE_COUNT;i++){
   const QMRule*r=qmRules+i;if(r->stage<=0||!qmRuleAllowed(r))continue;
   const QMTarget*t=qmTargets+r->target;if((t->flags&1)&&inside&&!_stricmp(t->cell,cell))continue;
   const QDRoute107*route=(t->flags&1)?qdRoute107(t->cell):0;int found=0;
   if(route)for(unsigned j=0;j<route->count;j++){
    unsigned step=route->begin+j;if(!_stricmp(qdSteps107[step].from,from)){qdRemember107(step);found=1;break;}
   }
   if(!found&&exitRoute&&exitRoute->exit!=~0u)qdRemember107(exitRoute->exit);
  }
 }
 for(unsigned i=0;i<qdCount107;i++){
  const QDStep107*s=qdSteps107+qdSelected107[i];QHPtr p={0};
  QI_CALL(0x271840,QHPtr*(*)(void*,QHPtr*,unsigned,unsigned))(world,&p,s->ref,0);
  char id[161],actual[201];int interior;float pos[3];void*rd=0;
  if(!p.ref||!actorId(&p,id)||_stricmp(id,s->id)||!qiCell(&p,actual,&interior)||interior!=inside||_stricmp(actual,cell)||!qiObject(&p,pos)||!qhNear(player,pos,qhRadius)||!qhPosition(&p,pos,&rd))continue;
  qnWant(scene,&p,rd,3,1);
 }
}
#endif
