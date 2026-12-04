#ifndef BTW_ENTITY_SYNC107_H
#define BTW_ENTITY_SYNC107_H
/* Finite cosmetic events, server-scoped observers. No damage, spawn, permanent
 * scene references or persistent player JSON. Ordinary SFP7 stays native. */
void BTWSkills_MagicCritSound107(void);
void BTWCombat_EntityVisual107(const void*,unsigned,unsigned,unsigned,const float*);
static int esEpoch107,esRevision107;static unsigned esSeen107[8];
static ULONGLONG esPoll107;
static const char*esKinds107[]={"","fxc","fxs","fxt","fxi","fxb","fxm","fxg","fxend"};
int BTWSkills_EntitySend107(const void*actor,int hand,const char*kind){
 if(!host||!enabled||!actor||GetCurrentThreadId()!=uiThread||hand<1||hand>2||!kind)return 0;
 unsigned k=0;for(unsigned i=1;i<=8;i++)if(!strcmp(kind,esKinds107[i])){k=i;break;}if(!k)return 0;
 SfPtr owner={0};unsigned r,m,p;
 if(!sf_world_player_ptr(&owner)||!smithIdentity102(actor,&r,&m,&p) )return 0;
 /* Both origin and victim authority can report a cosmetic on a loaded player;
  * the server deduplicates and checks shared cell, equipment and rate. */
 char command[160];_snprintf(command,sizeof(command),"/btwentity107 %u %u %u %u %d",r,m,p,k,hand);
 return send_command(command);
}
static int esRead107(unsigned slot,const char*key,int*out){char name[64];_snprintf(name,sizeof(name),"btw_es107_%u%s",slot,key);return global(name,out);}
void BTWSkills_EntityFrame107(void){
 if(!host||!enabled||!BTWCore_IsReady()||GetCurrentThreadId()!=uiThread)return;
 ULONGLONG now=GetTickCount64();if(esPoll107&&now-esPoll107<50)return;esPoll107=now;
 SfPtr owner={0};if(!sf_world_player_ptr(&owner)){esEpoch107=esRevision107=0;memset(esSeen107,0,sizeof(esSeen107));return;}
 int epoch,revision;if(!global("btw_es107_epoch",&epoch)||!global("btw_es107_rev",&revision)||epoch<1)return;
 if(epoch==esEpoch107&&revision==esRevision107)return;
 if(epoch!=esEpoch107){memset(esSeen107,0,sizeof(esSeen107));esEpoch107=epoch;}
 esRevision107=revision;SfPtr*b=0,*e=0;int collected=0;float center[3];if(!sf_ptr_position(&owner,center))return;
 for(unsigned slot=1;slot<=8;slot++){
  int seq;if(!esRead107(slot,"seq",&seq)||seq<1||(unsigned)seq==esSeen107[slot-1])continue;
  esSeen107[slot-1]=(unsigned)seq;
  const char*keys[]={"r","m","p","k","h","level","x","y","z","world"};int v[10];unsigned j;
  for(j=0;j<10;j++)if(!esRead107(slot,keys[j],v+j))break;
  if(j!=10||v[0]<0||v[1]<0||(v[2]!=0&&v[2]!=1)||v[3]<1||v[3]>9||v[4]<1||v[4]>2||v[5]<0||v[5]>10||(unsigned)v[9]!=tvWorldHash96(&owner))continue;
  int valid=1;for(j=6;j<9;j++)if(v[j]<-8000000||v[j]>8000000)valid=0;if(!valid)continue;
  if(!collected){collected=1;if(!sf_collect_actors(center,8192.f,&b,&e,0))break;}
  for(SfPtr*a=b;a<e;a++){
   unsigned r,m,p;if(!smithIdentity102(a,&r,&m,&p)||p!=(unsigned)v[2]||r!=(unsigned)v[0]||m!=(unsigned)v[1]||a->mRef==owner.mRef)continue;
   float at[3]={(float)v[6],(float)v[7],(float)v[8]};
   BTWCombat_EntityVisual107(a,(unsigned)v[3],(unsigned)v[4],(unsigned)v[5],at);break;
  }
 }
}
void BTWAudio119_MagicCritical124(void);
void BTWSkills_MagicCritSound107(void){BTWAudio119_MagicCritical124();}
#endif
