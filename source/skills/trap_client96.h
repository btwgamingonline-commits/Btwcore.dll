#ifndef BTW_TRAP_CLIENT96_H
#define BTW_TRAP_CLIENT96_H
void BTWCombat_Trap96(unsigned,unsigned,unsigned,unsigned,const float*,unsigned,void*);
void BTWCombat_TrapClear96(void);
int BTWCombat_TrapWeapons96(const void*,unsigned*);
typedef struct{unsigned token,kind,level,pulse;float pos[3];ULONGLONG expires;}TrapView96;
static TrapView96 tv96[32];static void*tvWorld96;static int tvEpoch96,tvRev96,tvProbe96;static unsigned tvCellWorld131;static ULONGLONG tvPoll96,tvActors96,tvRetry96;
static int tvKey96(int row,const char*field,int*out){char key[64];_snprintf(key,sizeof(key),"btw_t96_%d%s",row,field);return global(key,out);}
void BTWAudio119_TrapTriggerAt132(unsigned,unsigned);
void BTWAudio119_TrapAt132(unsigned);
#include "trap_sound131.h"
void BTWSkills_TrapShutdown96(void){BTWCombat_TrapClear96();tvSoundReset131();memset(tv96,0,sizeof(tv96));tvWorld96=0;tvCellWorld131=0;tvEpoch96=tvRev96=tvProbe96=0;tvPoll96=tvActors96=tvRetry96=0;}
static int tvType96(const SfPtr*a){
 if(!a->mRef||!readable(a->mRef,0x238))return 0;void*cl=*(void**)((char*)a->mRef+8);if(!readable(cl,8))return 0;
 void*vt=*(void**)cl;if(vt==host+0x7bcd40u)return 1; /* creature RTTI verified by test */
 if(vt!=host+0x7bd2c0u)return 0;void*st=sf_n44_actor_stats(a);if(!st)return 0;void*seq=(char*)st+0x178;
 if(!sf_n44_ai_valid(seq))return 3;void*head=*(void**)((char*)seq+8),*node=*(void**)head;
 for(unsigned i=0;node!=head&&i<128;i++,node=*(void**)node){void*p=*(void**)((char*)node+0x10);if(*(int*)((char*)p+8)==5)return 2;}return 3;
}
static unsigned tvHash96(const char*name){unsigned h=2166136261u;for(unsigned i=0;name[i]&&i<240;i++){unsigned char c=name[i];if(c>='A'&&c<='Z')c+=32;h=(h^c)*16777619u;}return h%8388607u+1u;}
static unsigned tvWorldHash96(const SfPtr*owner){
 if(!readable(owner->mCell,0x28))return 0;void*cell=((void*(*)(void*))(host+0x2bd790u))(owner->mCell);if(!readable(cell,0x64))return 0;
 if(!(*(unsigned*)((char*)cell+0x58)&1u))return tvHash96("exterior");
 const char*name=sf_native_string_data((NativeString*)cell);return name?tvHash96(name):0;
}
static void tvReport96(int epoch,const SfPtr*owner,ULONGLONG now){
 int watch=0;if(now-tvActors96<1000||!global("btw_t96_watch",&watch)||watch!=1)return;tvActors96=now;
 float pos[3];if(!sf_ptr_position(owner,pos))return;SfPtr*b=0,*e=0;if(!sf_collect_actors(pos,12000.f,&b,&e,0))return;
 char cmd[512];unsigned reports=0,used=0;int n=_snprintf(cmd,sizeof(cmd),"/btwtrap96 actors %d",epoch);
 for(SfPtr*a=b;a<e&&reports<32;a++){
  if(!a->mRef||a->mRef==owner->mRef||!BTWCombat_ActorAlive(a))continue;int kind=tvType96(a);if(!kind)continue;
  unsigned r=*(unsigned*)((char*)a->mRef+0x18),m=*(unsigned*)((char*)a->mRef+0x20);if(!(r|m))continue;
  n+=_snprintf(cmd+n,sizeof(cmd)-(size_t)n," %u %u %d",r,m,kind);used++;reports++;
  if(used==8){send_command(cmd);n=_snprintf(cmd,sizeof(cmd),"/btwtrap96 actors %d",epoch);used=0;}
 }if(used)send_command(cmd);
}
void BTWSkills_TrapFrame96(void){
 if(!host||!BTWCore_IsReady()||!enabled)return;ULONGLONG now=GetTickCount64();if(now-tvPoll96<100)return;tvPoll96=now;
 void*w=current_world();SfPtr owner={0};if(!w||!sf_world_player_ptr(&owner)){if(tvWorld96)BTWSkills_TrapShutdown96();return;}
 if(w!=tvWorld96){BTWSkills_TrapShutdown96();tvWorld96=w;tvPoll96=now;}
 unsigned localWorld=tvWorldHash96(&owner);
 if(localWorld!=tvCellWorld131){BTWCombat_TrapClear96();memset(tv96,0,sizeof(tv96));tvCellWorld131=localWorld;tvRev96=0;}
 int ep=0,rev=0,probe=0,worldHash=0;if(!global("btw_t96_epoch",&ep)||ep<1)return;
 if(!global("btw_t96_world",&worldHash)||(unsigned)worldHash!=localWorld){BTWCombat_TrapClear96();memset(tv96,0,sizeof(tv96));tvRev96=0;return;}
 if(ep!=tvEpoch96){BTWCombat_TrapClear96();tvSoundReset131();memset(tv96,0,sizeof(tv96));tvEpoch96=ep;tvRev96=tvProbe96=0;tvRetry96=0;}
 if(global("btw_t96_probe",&probe)&&probe>0&&(probe!=tvProbe96||now>=tvRetry96)){
  unsigned v[20];float p[3];if(BTWCombat_TrapWeapons96(&owner,v)&&sf_ptr_position(&owner,p)){
   /* Ray is only a ground support hint. Server fixes X/Y to its own player
    * coordinates and bounds Z; no client-chosen arbitrary trap location.
    * sf_ptr_position reports combat center (+64), not the reference floor. */
   p[2]-=64.f;
   float from[3]={p[0],p[1],p[2]+48},to[3]={p[0],p[1],p[2]-160};BtwN44Ray hit;memset(&hit,0,sizeof(hit));
   if(sf_n53_physics_ray(w,from,to,&hit)&&hit.normal[2]>=.35f&&hit.point[2]>=p[2]-160&&hit.point[2]<=p[2]+48)p[2]=hit.point[2];
   char cmd[512];_snprintf(cmd,sizeof(cmd),"/btwtrap96 weapons %d %d %d %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u",ep,probe,(int)p[2],v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8],v[9],v[10],v[11],v[12],v[13],v[14],v[15],v[16],v[17],v[18],v[19]);
   if(send_command(cmd)){tvProbe96=probe;tvRetry96=now+300;}
  }
 }
 tvReport96(ep,&owner,now);
 if(global("btw_t96_rev",&rev)&&rev!=tvRev96){
  int count;if(!global("btw_t96_count",&count)||count<0||count>32)return;TrapView96 incoming[32];memset(incoming,0,sizeof(incoming));
  unsigned audio[32]={0};int used=0;
  for(int i=0;i<count;i++){
   int token,kind,level,pulse,x,y,z,left;if(!tvKey96(i+1,"t",&token)||!tvKey96(i+1,"k",&kind)||!tvKey96(i+1,"l",&level)||!tvKey96(i+1,"p",&pulse)||!tvKey96(i+1,"x",&x)||!tvKey96(i+1,"y",&y)||!tvKey96(i+1,"z",&z)||!tvKey96(i+1,"left",&left)||token<1||token>8388607||kind<1||kind>3||level<1||level>10||pulse<0||left<1||left>45000||x< -8000000||x>8000000||y< -8000000||y>8000000||z< -8000000||z>8000000)return;
   int repeated=0;for(int j=0;j<used;j++)if(incoming[j].token==(unsigned)token){repeated=1;break;}
   if(repeated)continue;
   int sound=0;if(tvKey96(i+1,"sound",&sound)&&sound>=0&&sound<=3)audio[used]=(unsigned)sound;
   incoming[used++]=(TrapView96){(unsigned)token,(unsigned)kind,(unsigned)level,(unsigned)pulse,{(float)x,(float)y,(float)z},now+(unsigned)left};
  }
  int checkRev;if(!global("btw_t96_rev",&checkRev)||checkRev!=rev)return;
  float listener[3];int haveListener=sf_ptr_position(&owner,listener);if(haveListener)listener[2]-=64.f;
  for(int i=0;i<used;i++)tvSoundUpdate131(incoming+i,haveListener?listener:0,audio[i],tvRev96!=0,(unsigned)tvProbe96,now);
  for(unsigned i=0;i<32;i++)if(tv96[i].token!=incoming[i].token)BTWCombat_Trap96(i,0,0,0,0,0,0);
  memcpy(tv96,incoming,sizeof(tv96));tvRev96=rev;
 }
 for(unsigned i=0;i<32;i++){TrapView96*v=tv96+i;if(v->token&&now<v->expires)BTWCombat_Trap96(i,v->token,v->kind,v->level,v->pos,v->pulse,w);else if(v->token){BTWCombat_Trap96(i,0,0,0,0,0,0);memset(v,0,sizeof(*v));}}
}
#endif
