#ifndef BTW_REANIMATE_RUNTIME73_H
#define BTW_REANIMATE_RUNTIME73_H
/* Server grants only. No NPC templates, inventory changes, duration decisions
 * or ownership originate in this renderer. All work is on the gameplay thread. */
#define R73_CAP 64
extern int BTWCombat_ReanimateBegin73(void*,int);
extern int BTWCombat_ReanimateAdvance73(void*,int,int);
extern void BTWCombat_ReanimateAura73(void*,int);
typedef struct {
 unsigned token,ref,mp;int stage,death,authority,group,finished,aura;
 void *anim,*root;ULONGLONG began,nextAura,lastAck;
} ReanimateView73;
static ReanimateView73 r73Views[R73_CAP];
static int r73Epoch,r73Revision,r73Self=-1,r73Probe;
static ULONGLONG r73Poll,r73ProbeAt;
static unsigned r73ProbeRef,r73ProbeMp,r73ProbeFlags;
static int r73Key(int slot,const char*field,int*out){char key[64];_snprintf(key,sizeof(key),"btw_r73_%d%s",slot,field);return global(key,out);}
/* #include "reanimate_ash77.h" */
static int r73ProbeNpc(unsigned *ref,unsigned*mp,unsigned*flags){
 *ref=*mp=*flags=0;SfPtr owner={0};float pos[3];
 if(!sf_world_player_ptr(&owner)||!sf_ptr_position(&owner,pos))return 0;
 /* NPC base offset/flags are pinned to the supported EXE, not inferred from
    an arbitrary vtable or an inventory item with a matching record name. */
 static const unsigned char baseSig[]={0x49,0x8b,0x8e,0x30,0x02,0,0};
 static const unsigned char idSig[]={0x48,0x81,0xc2,0xb0,0,0,0};
 static const unsigned char flagsSig[]={0xf6,0x41,0x3c,0x04};
 if(memcmp(host+0x3378e3,baseSig,sizeof(baseSig))||memcmp(host+0x34012a,flagsSig,sizeof(flagsSig))||memcmp(host+0x3378ce,idSig,sizeof(idSig)))return 0;
 SfPtr *b=0,*e=0;if(!sf_collect_actors(pos,724.f,&b,&e,0))return 0;
 float best=660.f*660.f;int found=0;
 for(SfPtr *a=b;a<e;a++){
  if(!a->mRef||a->mRef==owner.mRef||!readable(a->mRef,0x238))continue;
  void*cl=*(void**)((char*)a->mRef+8);
  if(!readable(cl,8)||*(void**)cl!=host+0x7bd2c0)continue;
  void*stats=sf_n44_actor_stats(a);if(!stats||!((unsigned char(*)(void*))(host+0x367dd0))(stats))continue;
  float p[3];if(!sf_ptr_position(a,p))continue;
  float dx=p[0]-pos[0],dy=p[1]-pos[1],dz=p[2]-pos[2],d=dx*dx+dy*dy+dz*dz;
  if(d>best)continue;
  void*base=*(void**)((char*)a->mRef+0x230);if(!readable(base,0xd0))continue;
  const char*id=sf_native_string_data((const NativeString*)((char*)base+0xb0));
  if(id&&strstr(id,"_btw_reanimate73"))continue;
  /* mFlags is ONE byte; +0x3d is mPersistent, not part of flags. */
  unsigned f=*(unsigned char*)((char*)base+0x3c);
  unsigned r=*(unsigned*)((char*)a->mRef+0x18),m=*(unsigned*)((char*)a->mRef+0x20);if(!(r|m))continue;
  best=d;*ref=r;*mp=m;*flags=f;found=1;
 }
 /* return r77ProbeAsh(best,ref,mp,flags,found); */
 return found;
}
static void r73SendProbe(void){
 char command[160];_snprintf(command,sizeof(command),"/btwreanimate73 %d %d probe %u %u %u",r73Epoch,r73Probe,r73ProbeRef,r73ProbeMp,r73ProbeFlags);
 if(send_command(command))r73ProbeAt=GetTickCount64();
}
void BTWSkills_ReanimateFrame73(void){
 if(!host||!BTWCore_IsReady()||!current_world())return;
 ULONGLONG now=GetTickCount64();if(now-r73Poll<200)return;r73Poll=now;
 int ep=0,rev=0,self=0,probe=0,count=0;
 if(!global("btw_r73_epoch",&ep)||ep<=0||ep>8388607||!global("btw_r73_rev",&rev)||
    !global("btw_r73_self",&self)||self<0||!global("btw_r73_probe",&probe))return;
 if(ep!=r73Epoch){memset(r73Views,0,sizeof(r73Views));r73Epoch=ep;r73Revision=0;r73Probe=0;}
 r73Self=self;
 if(probe!=r73Probe){r73Probe=probe;r73ProbeAt=0;r73ProbeRef=r73ProbeMp=r73ProbeFlags=0;
  if(probe>0&&probe<=8388607){r73ProbeNpc(&r73ProbeRef,&r73ProbeMp,&r73ProbeFlags);r73SendProbe();}
 }else if(probe>0&&now-r73ProbeAt>=1000){
  if(!(r73ProbeRef|r73ProbeMp))r73ProbeNpc(&r73ProbeRef,&r73ProbeMp,&r73ProbeFlags);
  r73SendProbe();
 }
 if(rev==r73Revision)return;
 if(!global("btw_r73_count",&count)||count<0||count>R73_CAP)return;
 ReanimateView73 incoming[R73_CAP];memset(incoming,0,sizeof(incoming));
 for(int i=0;i<count;i++){
  int t,rl,rh,ml,mh,stage,death,authority;
  if(!r73Key(i+1,"t",&t)||!r73Key(i+1,"rl",&rl)||!r73Key(i+1,"rh",&rh)||
     !r73Key(i+1,"ml",&ml)||!r73Key(i+1,"mh",&mh)||!r73Key(i+1,"s",&stage)||
     !r73Key(i+1,"d",&death)||!r73Key(i+1,"a",&authority)||t<=0||t>8388607||
     rl<0||rl>65535||rh<0||rh>65535||ml<0||ml>65535||mh<0||mh>65535||(stage!=1&&stage!=2)||authority<0)return;
  ReanimateView73 *v=incoming+i;v->token=t;v->ref=(unsigned)rl|((unsigned)rh<<16);v->mp=(unsigned)ml|((unsigned)mh<<16);
  if(!(v->ref|v->mp))return;v->stage=stage;v->death=death;v->authority=authority;
  for(int j=0;j<R73_CAP;j++)if(r73Views[j].token==v->token&&r73Views[j].ref==v->ref&&r73Views[j].mp==v->mp){
   ReanimateView73 previous=r73Views[j];previous.stage=stage;previous.authority=authority;*v=previous;break;
  }
 }
 /* Retain revoked views until their next validated live Animation callback:
    removal never dereferences an old or unloaded skeleton pointer. */
 for(int j=0;j<R73_CAP;j++)if(r73Views[j].token){int kept=0;
  for(int i=0;i<count;i++)if(incoming[i].token==r73Views[j].token&&incoming[i].ref==r73Views[j].ref&&incoming[i].mp==r73Views[j].mp)kept=1;
  if(!kept&&count<R73_CAP){incoming[count]=r73Views[j];incoming[count++].stage=0;}
 }
 memcpy(r73Views,incoming,sizeof(incoming));r73Revision=rev;
}
void BTWSkills_ReanimateAnimation73(void*anim,void*root,unsigned ref,unsigned mp,int alive){
 if(!anim||!root||!r73Epoch)return;
 ULONGLONG now=GetTickCount64();
 for(int i=0;i<R73_CAP;i++){
  ReanimateView73*v=r73Views+i;if(!v->token||v->ref!=ref||v->mp!=mp)continue;
  if(v->anim!=anim||v->root!=root){v->anim=anim;v->root=root;v->group=0;v->finished=0;v->aura=0;v->nextAura=0;v->began=now;}
  if(!v->stage||!alive){if(v->group)BTWCombat_ReanimateAdvance73(anim,v->group,1);
   if(v->aura)BTWCombat_ReanimateAura73(anim,0);memset(v,0,sizeof(*v));return;}
  if(v->stage==1&&!v->finished){
   if(!v->group)v->group=BTWCombat_ReanimateBegin73(anim,v->death);
   if(v->group&&BTWCombat_ReanimateAdvance73(anim,v->group,0)){v->finished=1;v->group=0;}
   /* Missing death groups/timeouts never claim successful birth; server rolls
      the empty clone back and restores the untouched original corpse. */
   if(now-v->began>10000&&!v->finished){if(v->group)BTWCombat_ReanimateAdvance73(anim,v->group,1);v->group=0;return;}
  }else if(v->stage==2&&v->group){BTWCombat_ReanimateAdvance73(anim,v->group,1);v->group=0;v->finished=1;}
  if(!v->nextAura||now>=v->nextAura){BTWCombat_ReanimateAura73(anim,1);v->aura=1;v->nextAura=now+2000;}
  if(v->stage==1&&v->finished&&v->authority==r73Self&&now-v->lastAck>=1000){
   char cmd[160];_snprintf(cmd,sizeof(cmd),"/btwreanimate73 %d %u born %u %u",r73Epoch,v->token,ref,mp);
   if(send_command(cmd))v->lastAck=now;
  }
  return;
 }
}
void BTWSkills_ReanimateShutdown73(void){
 /* GUI shutdown precedes destruction of the world. Do not follow cached raw
    Animation pointers: each effect is engine-owned, finite, and lasts <=2s. */
 memset(r73Views,0,sizeof(r73Views));r73Epoch=r73Revision=r73Probe=0;r73Self=-1;r73Poll=0;
}
#endif
