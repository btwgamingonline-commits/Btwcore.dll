#ifndef BTW_SUMMON_RUNTIME75_H
#define BTW_SUMMON_RUNTIME75_H
/* Server-authorized army leases. Cleanup is local on the existing game thread.
 * Both operations use the stock World API for the pinned ClassicGrid host. */
#define NS75_CAP 16
typedef struct {unsigned token,ref,mp,removed;ULONGLONG deadline,lastReport;} SummonLease75;
static SummonLease75 ns75Leases[NS75_CAP];
static int ns75Epoch,ns75Session,ns75Revision,ns75Count;
static ULONGLONG ns75Poll,ns75Sync;
static void*ns75World;
static int ns75Key(int slot,const char*field,int*out){char k[64];_snprintf(k,sizeof(k),"btw_ns75_%d%s",slot,field);return global(k,out);}
void BTWSkills_SummonShutdown75(void){
 memset(ns75Leases,0,sizeof(ns75Leases));ns75Epoch=ns75Session=ns75Revision=ns75Count=0;
 ns75Poll=ns75Sync=0;ns75World=0;
}
static int ns75Send(const char*verb,unsigned token){
 char cmd[128];_snprintf(cmd,sizeof(cmd),"/btwsummons75 %d %d %s %u",ns75Epoch,ns75Session,verb,token);
 return send_command(cmd);
}
static void ns75RemoveLocal(void *world,SummonLease75 *lease){
 static const unsigned char lookup[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x6c,0x24,0x18,0x48,0x89,0x74,0x24,0x20,0x57};
 static const unsigned char remove[]={0x48,0x89,0x5c,0x24,0x10,0x56,0x48,0x83,0xec,0x40,0x48,0x8b,0xf1,0x48,0x8b,0xda};
 if(lease->removed||lease->ref||!lease->mp||!readable(world,sizeof(void*)))return;
 void *const *vt=*(void *const *const *)world;
 if(vt!=(void *const *)(host+0x7b7268u)||vt[0x168u/8]!=host+0x271840u||vt[0x280u/8]!=host+0x261e80u||
    memcmp(host+0x271840u,lookup,sizeof(lookup))||memcmp(host+0x261e80u,remove,sizeof(remove)))return;
 SfPtr ptr={0};
 ((void *(*)(void*,SfPtr*,int,int))vt[0x168u/8])(world,&ptr,0,(int)lease->mp);
 if(!readable(ptr.mRef,0x24u)||!ptr.mCell||ptr.mContainerStore||BTWSkills_IsLocalConsumptionActor(&ptr))return;
 if(*(const unsigned*)((const char*)ptr.mRef+0x18u)!=lease->ref||
    *(const unsigned*)((const char*)ptr.mRef+0x20u)!=lease->mp)return;
 const void *klass=*(const void *const *)((const char*)ptr.mRef+8);
 if(!readable(klass,sizeof(void*)))return;
 const void *type=*(const void *const *)klass;
 if(type!=host+0x7bd2c0u&&type!=host+0x7bcd40u)return;
 ((void (*)(void*,const SfPtr*))vt[0x280u/8])(world,&ptr);
 lease->removed=1;
}

static int ns75ReadLeases(SummonLease75 next[NS75_CAP],int count,ULONGLONG now){
 for(int i=0;i<count;i++){
  int t,rl,rh,ml,mh,left;
  if(!ns75Key(i+1,"t",&t)||!ns75Key(i+1,"rl",&rl)||!ns75Key(i+1,"rh",&rh)||
     !ns75Key(i+1,"ml",&ml)||!ns75Key(i+1,"mh",&mh)||!ns75Key(i+1,"left",&left)||
     t<=0||t>8388607||rl<0||rl>65535||rh<0||rh>65535||ml<0||ml>65535||mh<0||mh>65535||left<0||left>600)return 0;
  SummonLease75 *lease=next+i;
  lease->token=(unsigned)t;lease->ref=(unsigned)rl|((unsigned)rh<<16);lease->mp=(unsigned)ml|((unsigned)mh<<16);
  if(!(lease->ref|lease->mp))return 0;
  for(int j=0;j<i;j++)if(next[j].token==lease->token||(next[j].ref==lease->ref&&next[j].mp==lease->mp))return 0;
  lease->deadline=now+(ULONGLONG)left*1000u;
  for(int j=0;j<ns75Count;j++){
   const SummonLease75 *previous=ns75Leases+j;
   if(previous->token!=lease->token||previous->ref!=lease->ref||previous->mp!=lease->mp)continue;
   if(lease->deadline>previous->deadline)lease->deadline=previous->deadline;
   lease->lastReport=previous->lastReport;lease->removed=previous->removed;break;
  }
 }
 return 1;
}
void BTWSkills_SummonFrame75(void){
 if(!host||!BTWCore_IsReady()||!uiThread||GetCurrentThreadId()!=uiThread)return;
 void*world=current_world();if(!world){BTWSkills_SummonShutdown75();return;}
 if(ns75World!=world){BTWSkills_SummonShutdown75();ns75World=world;}
 ULONGLONG now=GetTickCount64();if(now-ns75Poll<250)return;ns75Poll=now;
 if(!skills_logged183()){
  BTWSkills_SummonShutdown75();ns75World=world;ns75Poll=now;return;
 }
 int ep=0,se=0,rev=0,count=0;
 if(!global("btw_ns75_epoch",&ep)||ep<=0||ep>8388607||
    !global("btw_ns75_session",&se)||se<=0||se>8388607||
    !global("btw_ns75_rev",&rev)||rev<=0||rev>8388607)return;
 if(ep!=ns75Epoch||se!=ns75Session){
  memset(ns75Leases,0,sizeof(ns75Leases));ns75Count=ns75Revision=0;
  ns75Epoch=ep;ns75Session=se;ns75Sync=0;
 }
 if(rev!=ns75Revision){
  SummonLease75 next[NS75_CAP]={0};
  if(global("btw_ns75_count",&count)&&count>=0&&count<=NS75_CAP&&ns75ReadLeases(next,count,now)){
   for(int i=0;i<ns75Count;i++){
    SummonLease75 *lease=ns75Leases+i;int kept=0;
    for(int j=0;j<count;j++)if(next[j].ref==lease->ref&&next[j].mp==lease->mp){kept=1;break;}
    if(!kept)ns75RemoveLocal(world,lease);
   }
   memcpy(ns75Leases,next,sizeof(next));ns75Count=count;ns75Revision=rev;
  }
 }
 /* Clean up every expired local view in this poll. Only the server can
    persist deletion or remove the actor from other peers. */
 int reported=0;
 for(int i=0;i<ns75Count;i++){
  SummonLease75*l=ns75Leases+i;
  if(now<l->deadline)continue;
  ns75RemoveLocal(world,l);
  if(!reported&&(!l->lastReport||now-l->lastReport>=1000)){
   if(ns75Send("expire",l->token))l->lastReport=now;
   reported=1;
  }
 }
 if(!reported&&(!ns75Sync||now-ns75Sync>=10000)){if(ns75Send("sync",0))ns75Sync=now;}
}
#endif
