#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char BYTE;
#define QH_POLICY_TEST
#define QH_ACTOR_COUNT 2u
#define Q_CATALOG_COUNT 3u
typedef struct{unsigned short qid;unsigned char op;int value;} QMCond;
typedef struct{unsigned actor,qid;int stage;unsigned condition,count,kind;} QHRule;
static const QMCond qhConditions[]={{3,3,2},{1,0,0},{1,3,10}};
static const QHRule qhRules[]={
 {0,1,0,0,0,1},{0,2,10,0,2,3},{1,3,0,0,0,2},{1,3,20,2,1,3}
};
static const unsigned qhRuleOffsets[]={0,2,4};
static unsigned qmJournalRevision=1;
static int qmStages[Q_CATALOG_COUNT];
static int qmCompare(int a,unsigned op,int b){switch(op){case 0:return a==b;case 1:return a!=b;case 2:return a>b;case 3:return a>=b;case 4:return a<b;case 5:return a<=b;default:return 0;}}
#include "../native/head_policy.h"
int main(void){
 assert(qhActorPolicy(0)==1&&qhActorPolicy(1)==2&&qhActorPolicy(2)==0);
 qmStages[1]=10;qmStages[2]=1;qmJournalRevision++;
 assert(qhActorPolicy(0)==1&&qhActorPolicy(1)==0);
 qmStages[2]=2;qmJournalRevision++;
 assert(qhActorPolicy(0)==3); /* active rule takes precedence over stage0 hint */
 qmStages[0]=5;assert(qhActorPolicy(0)==3); /* one revision, cached result */
 qmJournalRevision++;assert(qhActorPolicy(0)==0); /* second condition fails */
 qmStages[0]=10;qmStages[2]=20;qmJournalRevision++;
 assert(qhActorPolicy(1)==3);
 for(unsigned i=0;i<Q_CATALOG_COUNT;i++)qmStages[i]=100;
 qmJournalRevision++;assert(qhActorPolicy(0)==0&&qhActorPolicy(1)==0);
 memset(qmStages,0,sizeof(qmStages));qmJournalRevision++;
 assert(qhActorPolicy(0)==1&&qhActorPolicy(1)==2); /* new session invalidates cache */
 puts("PASS head policy: exact stages, all secondary conditions, priority, completion, cache and reset");return 0;
}
