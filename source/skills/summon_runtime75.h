#ifndef BTW_SUMMON_RUNTIME75_H
#define BTW_SUMMON_RUNTIME75_H
/* Server-authorized army leases. No cached scene pointers, world scans, worker
 * timers, native map writes or extra hooks. Runs on the existing gameplay frame. */
#define NS75_CAP 16
typedef struct {unsigned token,ref,mp;ULONGLONG deadline,lastReport;} SummonLease75;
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
void BTWSkills_SummonFrame75(void){
 if(!host||!BTWCore_IsReady())return;
 void*world=current_world();if(!world){BTWSkills_SummonShutdown75();return;}
 if(ns75World!=world){BTWSkills_SummonShutdown75();ns75World=world;}
 ULONGLONG now=GetTickCount64();if(now-ns75Poll<250)return;ns75Poll=now;
 int ep=0,se=0,rev=0,count=0;
 if(!global("btw_ns75_epoch",&ep)||ep<=0||ep>8388607||
    !global("btw_ns75_session",&se)||se<=0||se>8388607||
    !global("btw_ns75_rev",&rev)||rev<=0||rev>8388607)return;
 if(ep!=ns75Epoch||se!=ns75Session){
  memset(ns75Leases,0,sizeof(ns75Leases));ns75Count=ns75Revision=0;
  ns75Epoch=ep;ns75Session=se;ns75Sync=0;
 }
 if(rev!=ns75Revision){
  if(!global("btw_ns75_count",&count)||count<0||count>NS75_CAP)return;
  SummonLease75 next[NS75_CAP];memset(next,0,sizeof(next));
  for(int i=0;i<count;i++){
   int t,rl,rh,ml,mh,left;
   if(!ns75Key(i+1,"t",&t)||!ns75Key(i+1,"rl",&rl)||!ns75Key(i+1,"rh",&rh)||
      !ns75Key(i+1,"ml",&ml)||!ns75Key(i+1,"mh",&mh)||!ns75Key(i+1,"left",&left)||
      t<=0||t>8388607||rl<0||rl>65535||rh<0||rh>65535||ml<0||ml>65535||mh<0||mh>65535||left<0||left>600)return;
   next[i].token=(unsigned)t;next[i].ref=(unsigned)rl|((unsigned)rh<<16);next[i].mp=(unsigned)ml|((unsigned)mh<<16);
   if(!(next[i].ref|next[i].mp))return;
   for(int j=0;j<i;j++)if(next[j].token==next[i].token||(next[j].ref==next[i].ref&&next[j].mp==next[i].mp))return;
   next[i].deadline=now+(ULONGLONG)left*1000u;
  }
  memcpy(ns75Leases,next,sizeof(next));ns75Count=count;ns75Revision=rev;
 }
 /* A single bounded report per poll; retries continue until server revokes the
    token. A local fast clock can request but cannot approve early deletion. */
 for(int i=0;i<ns75Count;i++){
  SummonLease75*l=ns75Leases+i;
  if(now>=l->deadline&&(!l->lastReport||now-l->lastReport>=1000)){
   if(ns75Send("expire",l->token)){l->lastReport=now;}
   return;
  }
 }
 if(!ns75Sync||now-ns75Sync>=10000){if(ns75Send("sync",0))ns75Sync=now;}
}
#endif
