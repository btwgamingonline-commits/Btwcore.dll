#ifndef BTW_QUEST_TARGET_REQUESTS100_H
#define BTW_QUEST_TARGET_REQUESTS100_H
/* Loss recovery is a hint, never a grant. The server rechecks stage, source,
 * distance and owner. One request/500 ms; each key/10 s, bounded 64 slots. */
typedef struct{unsigned item,ref;char kind;ULONGLONG due;}QERequest100;
static QERequest100 qeRequests100[64];
static unsigned qeNonce100,qeCursor100,qeActor100;
static ULONGLONG qeLast100,qeScan100;
static void qeMissing100(char kind,unsigned item,unsigned ref){
 if(!serverReady||!nonce||!sendCommand)return;
 ULONGLONG now=GetTickCount64();
 if(qeNonce100!=nonce){memset(qeRequests100,0,sizeof(qeRequests100));qeNonce100=nonce;qeCursor100=0;qeLast100=0;}
 if(qeLast100&&now-qeLast100<500)return;
 for(unsigned i=0;i<64;i++)if(qeRequests100[i].kind==kind&&qeRequests100[i].item==item&&qeRequests100[i].ref==ref&&now<qeRequests100[i].due)return;
 char line[100];_snprintf(line,sizeof(line),"/btwquest ensure %u %c %u %u",nonce,kind,item,ref);line[99]=0;
 if(sendCommand(line)){
  qeLast100=now;QERequest100*r=&qeRequests100[qeCursor100++%64];
  *r=(QERequest100){item,ref,kind,now+10000};
 }
}
#define QI_MISSING100(item,ref) qeMissing100('I',item,ref)
static void qeCopies100(void*,const float*,const char*);
#define QI_COPIES100(world,pos,cell) qeCopies100(world,pos,cell)
#endif
