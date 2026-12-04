#ifndef BTW_QUEST_ITEMS_POLICY_H
#define BTW_QUEST_ITEMS_POLICY_H
/* No host calls. Used by the actual inventory/marker runtime and C tests. */
static int qiRequirementAllowed(const QIRule*r){
 if(!r->qid||r->qid>Q_CATALOG_COUNT||r->item>=QI_ITEM_COUNT||r->stage<=0
  ||qmStages[r->qid-1]!=r->stage||!r->needed)return 0;
 for(unsigned i=0;i<r->count;i++){
  const QMCond*c=&qiConditions[r->condition+i];
  if(!c->qid||c->qid>Q_CATALOG_COUNT||!qmCompare(qmStages[c->qid-1],c->op,c->value))return 0;
 }return 1;
}
static int qiStillNeeded(int known,int count,unsigned needed){return known&&count>=0&&needed>0&&(unsigned)count<needed;}
#endif
