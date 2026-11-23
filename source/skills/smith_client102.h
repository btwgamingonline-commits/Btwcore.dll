#ifndef BTW_SMITH_CLIENT102_H
#define BTW_SMITH_CLIENT102_H
/* Main-thread one-shot handshake. No per-frame intent or stored scene refs. */
int BTWCombat_SmithDamage102(const void*,const void*,float,float,unsigned,unsigned,const float*);
void BTWCombat_SmithCritical102(const void*);
void BTWCombat_SmithVisual102(const void*,unsigned,const float*,int);
static int smithEpoch102,smithLevel102,smithProbe102,smithConsumed102,smithQueued102;
static uint32_t smithClock102;static int smithClockSession102;static ULONGLONG smithClockAt102;
static unsigned smithSequence102,smithNextChannel102=1;static ULONGLONG smithPoll102,smithBusy102,smithIntent102;static void*smithWorld102,*smithCell102;
void BTWSkills_SmithShutdown102(void){smithClockSession102=0;smithEpoch102=smithLevel102=smithProbe102=smithConsumed102=smithQueued102=0;smithPoll102=smithBusy102=smithIntent102=0;smithWorld102=smithCell102=0;smithNextChannel102=1;}
void BTWSkills_SmithSwing102(const void*ptr,int type){
 if(!host||!enabled||type<0||type>2||GetCurrentThreadId()!=uiThread||!readable(ptr,sizeof(SfPtr)))return;
 SfPtr own={0};if(!sf_world_player_ptr(&own))return;
 if(own.mRef!=((const SfPtr*)ptr)->mRef){BTWSkills_SmithBossHit116(ptr,0,0);return;}
 if(smithLevel102<1||!BTWCombat_ActorAlive(&own))return;
 unsigned metadata[20];if(BTWCombat_TrapWeapons96(&own,metadata)&&metadata[9]&&metadata[1]<=8)smithQueued102=1;
}
/*116: actual NPC weapon strike, sent only by its cell authority. No per-frame scan. */
void BTWSkills_SmithBossHit116(const void*ptr,const void*target,const float*contact){
 (void)target;(void)contact;
 if(!host||!enabled||!uiThread||GetCurrentThreadId()!=uiThread||smithEpoch102<1||!readable(ptr,sizeof(SfPtr)))return;
 const SfPtr*a=ptr;if(BTWBoss_SmithLevel178(a)<1||!BTWCombat_ActorAlive(a)||!readable(a->mRef,0x28))return;
 unsigned r=*(unsigned*)((char*)a->mRef+0x18),m=*(unsigned*)((char*)a->mRef+0x20);
 typedef struct{unsigned r,m;ULONGLONG at;}BossSmith116;static BossSmith116 recent[32];static unsigned next;
 ULONGLONG now=GetTickCount64();for(unsigned i=0;i<32;i++)if(recent[i].r==r&&recent[i].m==m&&now-recent[i].at<200)return;
 unsigned v[20];float p[3];if(!BTWCombat_TrapWeapons96(a,v)||!v[9]||v[1]>8||!sf_ptr_position(a,p))return;
 float from[3]={p[0],p[1],p[2]+48},to[3]={p[0],p[1],p[2]-224};BtwN44Ray hit;memset(&hit,0,sizeof(hit));
 if(!sf_n53_physics_ray(current_world(),from,to,&hit)||hit.normal[2]<.35f)return;
 char cmd[512];_snprintf(cmd,sizeof(cmd),"/btwsmith102 boss %d %u %u %d %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u",smithEpoch102,r,m,(int)hit.point[2],v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8],v[9],v[10],v[11],v[12],v[13],v[14],v[15],v[16],v[17],v[18],v[19]);
 if(send_command(cmd))recent[next++%32]=(BossSmith116){r,m,now};
}
static int smithIdentity102(const SfPtr*a,unsigned*r,unsigned*m,unsigned*p){
 if(!a->mRef||!readable(a->mRef,0x28))return 0;*p=0;*r=*(unsigned*)((char*)a->mRef+0x18);*m=*(unsigned*)((char*)a->mRef+0x20);
 if(CRIT68_NATIVE(unsigned char(*)(const SfPtr*),0x3df000u)(a)){
  void*player=CRIT68_NATIVE(void*(*)(const SfPtr*),0x3deb30u)(a);const NativeString*n=player?(NativeString*)((char*)player+0x490):0;
  const char*t=sf_native_string_data(n);if(!t||n->size>192||!readable(t,n->size))return 0;uint64_t x=1,y=7;
  for(unsigned i=0;i<n->size;i++){x=(x*131+(unsigned char)t[i])%2147483647;y=(y*137+(unsigned char)t[i])%2147483647;}*r=(unsigned)x;*m=(unsigned)y;*p=1;
 }
 return 1;
}
static int smithField102(const char*field,int*out){char n[64];_snprintf(n,sizeof(n),"btw_s102_%s",field);return global(n,out);}
static int smithRow102(int i,const char*field,int*out){char n[64];_snprintf(n,sizeof(n),"btw_s102_%d%s",i,field);return global(n,out);}
typedef struct{unsigned r,m,p,critical;}SmithTarget102;
typedef struct{unsigned token;unsigned masks[4];unsigned terminal,nextRow;ULONGLONG started,ackAt;}SmithLedger102;
static SmithLedger102 smithLedger102[32];static unsigned smithLedgerNext102;
static int smithDeliveryEpoch102;static unsigned smithChannel102=1;
static int smithDeliveryField102(const char*field,int*out){char n[64];_snprintf(n,sizeof(n),"btw_sd102_%u_%s",smithChannel102,field);return global(n,out);}
static int smithDeliveryRow102(int i,const char*field,int*out){char n[64];_snprintf(n,sizeof(n),"btw_sd102_%u_%d%s",smithChannel102,i,field);return global(n,out);}
static int smithJoin102(int l,int h,unsigned*out){if(l<0||l>65535||h<0||h>65535)return 0;*out=(unsigned)l|((unsigned)h<<16);return 1;}
static void smithAck105(SmithLedger102*ledger,int epoch,int token,ULONGLONG now){
 if(!ledger->ackAt||now-ledger->ackAt>=500){char command[128];
  _snprintf(command,sizeof(command),"/btwsmith102 done %d %d %u %u %u %u",epoch,token,ledger->masks[0],ledger->masks[1],ledger->masks[2],ledger->masks[3]);
  if(send_command(command))ledger->ackAt=now;
 }
}
static int smithDelivery102(const SfPtr*owner){
 int epoch=0,token=0,session=0,ownSession=0;
 if(!smithDeliveryField102("epoch",&epoch)||epoch<1||epoch>8388607||!smithDeliveryField102("token",&token)||token<1||token>8388607)return 0;
 if(!smithDeliveryField102("session",&session)||!smithField102("session",&ownSession)||session<1||session!=ownSession)return 0;
 if(epoch!=smithDeliveryEpoch102){memset(smithLedger102,0,sizeof(smithLedger102));smithLedgerNext102=0;smithDeliveryEpoch102=epoch;}
 /* A completed/expired delivery retains only its receipt. Never parse its
  * target rows or collect the scene again while awaiting the server clear. */
 ULONGLONG quickNow=GetTickCount64();
 for(unsigned i=0;i<32;i++)if(smithLedger102[i].token==(unsigned)token&&smithLedger102[i].terminal){smithAck105(smithLedger102+i,epoch,token,quickNow);return 0;}
 const char*names[]={"level","right","left","rh","lh","x","y","z","crl","crh","cml","cmh","count","own","world"};int v[15]={0};
 for(unsigned i=0;i<15;i++)if(!smithDeliveryField102(names[i],v+i))return 0;
 if(v[0]<1||v[0]>10||v[1]<1||v[1]>8388607||v[2]<0||v[2]>8388607||v[12]<0||v[12]>64||(v[13]!=0&&v[13]!=1))return 0;
 for(unsigned i=5;i<8;i++)if(v[i]< -8000000||v[i]>8000000)return 0;
 unsigned casterR=0,casterM=0;if(!smithJoin102(v[8],v[9],&casterR)||!smithJoin102(v[10],v[11],&casterM))return 0;
 int casterKind116=1;smithDeliveryField102("caster",&casterKind116);if(casterKind116<0||casterKind116>1)return 0;
 SmithTarget102 targets[64];for(int i=0;i<v[12];i++){
  const char*keys[]={"rl","rh","ml","mh","p","c"};int row[6]={0};for(unsigned j=0;j<6;j++)if(!smithDeliveryRow102(i+1,keys[j],row+j))return 0;
  if(!smithJoin102(row[0],row[1],&targets[i].r)||!smithJoin102(row[2],row[3],&targets[i].m)||row[4]<0||row[4]>2||!(row[5]==100||(row[5]>=200&&row[5]<=450&&row[5]%25==0)))return 0;
  targets[i].p=(unsigned)row[4];targets[i].critical=(unsigned)row[5];
 }
 SmithLedger102*ledger=0;for(unsigned i=0;i<32;i++)if(smithLedger102[i].token==(unsigned)token){ledger=smithLedger102+i;break;}
 ULONGLONG now=GetTickCount64();if(!ledger){ledger=smithLedger102+smithLedgerNext102++%32;memset(ledger,0,sizeof(*ledger));ledger->token=(unsigned)token;ledger->started=now;}
 float pos[3]={(float)v[5],(float)v[6],(float)v[7]},center[3]={pos[0],pos[1],pos[2]+64};
 SfPtr caster={0},apply[64];memset(apply,0,sizeof(apply));if(v[13])caster=*owner;
 int endlo=0,endhi=0;unsigned finish=0;
 if(!smithDeliveryField102("endlo",&endlo)||!smithDeliveryField102("endhi",&endhi)||!smithJoin102(endlo,endhi,&finish))return 0;
 uint32_t estimated=smithClock102+(uint32_t)(now-smithClockAt102);int timely=smithClockSession102==ownSession&&(int32_t)(finish-estimated)>0;
 if(timely&&(unsigned)v[14]==tvWorldHash96(owner)){
  SfPtr*b=0,*e=0;if(sf_collect_actors(center,264.f+44.f*(v[0]-1)+2048.f,&b,&e,0))for(SfPtr*a=b;a<e;a++){
   if(!a->mRef)continue;unsigned r,m,p;if(!smithIdentity102(a,&r,&m,&p))continue;
   if(!v[13]&&p==(unsigned)casterKind116&&r==casterR&&m==casterM)caster=*a;
   for(int i=0;i<v[12];i++)if(targets[i].p==p&&targets[i].r==r&&targets[i].m==m){apply[i]=*a;break;}
  }
  for(int i=0;i<v[12];i++)if(targets[i].p==2)apply[i]=*owner;
  unsigned weapon[20];if(caster.mRef&&BTWCombat_TrapWeapons96(&caster,weapon)&&weapon[9]&&weapon[1]<=8&&weapon[0]==(unsigned)v[3]&&(!v[2]||(weapon[19]&&weapon[11]<=8&&weapon[10]==(unsigned)v[4]))){
   /* Budget native onHit/inflict work across polls. Keep a rotating row
      cursor so temporarily missing actors cannot block a later target. */
   const unsigned count=(unsigned)v[12],start=ledger->nextRow;
   unsigned attempts=0;
   for(unsigned step=0;step<count&&attempts<8;step++){
    unsigned i=(start+step)%count;
    ledger->nextRow=(i+1)%count;
    if((ledger->masks[i/16]&(1u<<(i%16)))||!apply[i].mRef)continue;
    float where[3];if(!sf_ptr_position(apply+i,where))continue;
    float radius=264.f+44.f*(float)(v[0]-1)+128.f;
    float dx=where[0]-center[0],dy=where[1]-center[1],dz=where[2]-center[2];
    if(dx*dx+dy*dy+dz*dz>radius*radius)continue;
    attempts++;
    if(BTWCombat_SmithDamage102(&caster,apply+i,v[1]*.01f,v[2]*.01f,(unsigned)v[0],targets[i].critical,pos))
     ledger->masks[i/16]|=1u<<(i%16);
   }
  }
 }
 int complete=1;for(int i=0;i<v[12];i++)if(!(ledger->masks[i/16]&(1u<<(i%16))))complete=0;
 if(!timely||complete||now-ledger->started>=2300){
  ledger->terminal=1;smithAck105(ledger,epoch,token,now);
 }
 return 1;
}

void BTWSkills_SmithFrame102(void){
 if(!host||!enabled||!BTWCore_IsReady())return;
 /* The integration frame is already main-thread guarded. A passive weapon
  * skill must bootstrap even if Skills/Spellforge has never received UI input. */
 if(!uiThread)uiThread=GetCurrentThreadId();
 if(GetCurrentThreadId()!=uiThread)return;
 ULONGLONG now=GetTickCount64();if(smithPoll102&&now-smithPoll102<50)return;smithPoll102=now;
 SfPtr owner={0};void*w=current_world();if(!w||!sf_world_player_ptr(&owner)||!sf_critical_profile_abi68()){if(smithWorld102)BTWSkills_SmithShutdown102();return;}
 if(w!=smithWorld102||owner.mCell!=smithCell102){smithQueued102=0;smithBusy102=0;smithWorld102=w;smithCell102=owner.mCell;smithPoll102=now;}
 int epoch=0,level=0,probe=0,token=0;
 if(!smithField102("epoch",&epoch)||epoch<1||epoch>8388607||!smithField102("level",&level)||level<0||level>10)return;
 if(epoch!=smithEpoch102){BTWSkills_SmithShutdown102();smithWorld102=w;smithCell102=owner.mCell;smithEpoch102=epoch;}
 int session=0,clocklo=0,clockhi=0;unsigned serverClock=0;
 if(!smithField102("session",&session)||session<1||!smithField102("clocklo",&clocklo)||!smithField102("clockhi",&clockhi)||!smithJoin102(clocklo,clockhi,&serverClock))return;
 if(session!=smithClockSession102||serverClock!=smithClock102){smithClockSession102=session;smithClock102=serverClock;smithClockAt102=now;}
 /* Only one delivery may do scene traversal and native damage per poll.
    Visit all empty/acknowledged slots cheaply and rotate after real work. */
 for(unsigned i=0;i<4;i++){
  smithChannel102=(smithNextChannel102-1+i)%4+1;
  if(smithDelivery102(&owner)){
   smithNextChannel102=smithChannel102%4+1;
   break;
  }
 }
 if(smithLevel102!=level){smithBusy102=0;smithQueued102=0;}
 smithLevel102=level;if(!level||!BTWCombat_ActorAlive(&owner)){smithQueued102=0;return;}
 int worldHash=0;if(!smithField102("world",&worldHash)||(unsigned)worldHash!=tvWorldHash96(&owner))return;
 smithField102("probe",&probe);smithField102("token",&token);
 if(probe>0&&probe<=8388607&&probe!=smithProbe102){
  unsigned v[20];float p[3];if(BTWCombat_TrapWeapons96(&owner,v)&&sf_ptr_position(&owner,p)){
   float from[3]={p[0],p[1],p[2]+48},to[3]={p[0],p[1],p[2]-224};BtwN44Ray hit;memset(&hit,0,sizeof(hit));
   if(sf_n53_physics_ray(w,from,to,&hit)&&hit.normal[2]>=.35f){
    char cmd[512];_snprintf(cmd,sizeof(cmd),"/btwsmith102 proof %d %d %d %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u",epoch,probe,(int)hit.point[2],v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8],v[9],v[10],v[11],v[12],v[13],v[14],v[15],v[16],v[17],v[18],v[19]);
    if(send_command(cmd))smithProbe102=probe;
   }
  }
 }
 if(token>0&&token<=8388607&&token!=smithConsumed102){
  int x=0,y=0,z=0,critical=0;if(!smithField102("x",&x)||!smithField102("y",&y)||!smithField102("z",&z)||x< -8000000||x>8000000||y< -8000000||y>8000000||z< -8000000||z>8000000)return;
  smithConsumed102=token;smithBusy102=0;float pos[3]={(float)x,(float)y,(float)z};BTWCombat_SmithVisual102(&owner,(unsigned)level,pos,1);
  if(smithField102("critical",&critical)&&critical==1)BTWCombat_SmithCritical102(&owner);
  char cmd[96];_snprintf(cmd,sizeof(cmd),"/btwsmith102 seen %d %d",epoch,token);send_command(cmd);
 }
 if(smithQueued102&&(!smithBusy102||now-smithBusy102>=3000)&&(!smithIntent102||now-smithIntent102>=200)){
  smithSequence102=smithSequence102%8388607u+1u;char cmd[96];_snprintf(cmd,sizeof(cmd),"/btwsmith102 swing %d %u",epoch,smithSequence102);
  if(send_command(cmd)){smithQueued102=0;smithBusy102=now;smithIntent102=now;}
 }
}
#endif
