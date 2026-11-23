#ifndef BTW_QUEST_HEAD_POLICY_H
#define BTW_QUEST_HEAD_POLICY_H
#ifndef QH_POLICY_TEST
#include "head_catalog.h"
#endif
/* Journal revisions are shared with the map cache. The generated catalog is
 * grouped by actor; no journal or world calls are made while querying policy. */
static unsigned qhActorRevision[QH_ACTOR_COUNT];
static BYTE qhActorValue[QH_ACTOR_COUNT];
static unsigned qhActorPolicy(unsigned actor){
 if(actor>=QH_ACTOR_COUNT)return 0;
 if(qhActorRevision[actor]==qmJournalRevision)return qhActorValue[actor];
 unsigned kind=0;
 for(unsigned i=qhRuleOffsets[actor];i<qhRuleOffsets[actor+1];i++){
  const QHRule*r=&qhRules[i];
  if(!r->qid||r->qid>Q_CATALOG_COUNT||qmStages[r->qid-1]!=r->stage||r->kind>3)continue;
  int allowed=1;
  for(unsigned j=0;j<r->count;j++){
   const QMCond*c=&qhConditions[r->condition+j];
   if(!c->qid||c->qid>Q_CATALOG_COUNT||!qmCompare(qmStages[c->qid-1],c->op,c->value)){allowed=0;break;}
  }
  if(allowed&&r->kind>kind)kind=r->kind;
 }
 qhActorRevision[actor]=qmJournalRevision;qhActorValue[actor]=(BYTE)kind;return kind;
}
#endif
