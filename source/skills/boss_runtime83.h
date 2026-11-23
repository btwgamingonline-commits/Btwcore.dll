#ifndef BTW_BOSS_RUNTIME83_H
#define BTW_BOSS_RUNTIME83_H
/* Included after generic NPC stats access in Skills. Only UID/actor IDs and
 * owned bounded strings survive frames. No inventory/equipment writes. */
#include "boss_policy83.h"
#define BOSS83_CAP 128u
typedef struct{unsigned ref,mp,used,hand,next,level,encounter;int actorId;ULONGLONG stamp,check,castAt;char pair[2][192];size_t spellCount;int pairRange;}Boss83State;
static Boss83State boss83States[BOSS83_CAP];
static void*boss83World;static uintptr_t boss83Cell;static ULONGLONG boss83FrameAt,boss83SoundAt;static wchar_t boss83Sound[MAX_PATH];
#ifndef BOSS83_NATIVE
#define BOSS83_NATIVE(T,R) ((T)(host+(R)))
#endif
static int boss_uid83(const SfPtr*a,unsigned*r,unsigned*m){
 if(!readable(a,sizeof(*a))||!a->mRef||a->mContainerStore||!readable(a->mRef,0x48))return 0;
 *r=*(unsigned*)((char*)a->mRef+0x18);*m=*(unsigned*)((char*)a->mRef+0x20);return *r||*m;
}
static int boss_level_for178(const void*ptr,int smith){
 const SfPtr*a=ptr;if(!host||!readable(a,sizeof(*a))||!a->mRef||a->mContainerStore||!readable(a->mRef,0x48))return 0;
 const NativeString*id=(const NativeString*)((char*)a->mRef+0x28);const char*s=sf_native_string_data(id);
 if(!s||!id->size||id->size>192||!readable(s,(size_t)id->size))return 0;
 unsigned rank=smith?boss_ability_rank178(s,(unsigned)id->size):boss_rank83(s,(unsigned)id->size);if(!rank)return 0;
 SfPtr local={0};if(sf_world_player_ptr(&local)&&local.mRef==a->mRef)return 0;
 if(BOSS83_NATIVE(unsigned char(*)(const SfPtr*),0x3df000u)(a)||!sf_n44_actor_stats(a))return 0;
 return(int)boss_level83(rank);
}
int BTWBoss_Level83(const void*ptr){return boss_level_for178(ptr,0);}
int BTWBoss_SmithLevel178(const void*ptr){return boss_level_for178(ptr,1);}
static Boss83State*boss_state83(const SfPtr*a,int create){
 unsigned r,m;if(!boss_uid83(a,&r,&m))return 0;Boss83State*empty=0,*old=0;
 for(unsigned i=0;i<BOSS83_CAP;i++){
  Boss83State*s=boss83States+i;if(s->used&&s->ref==r&&s->mp==m)return s;
  if(!s->used&&!empty)empty=s;if(!s->encounter&&(!old||s->stamp<old->stamp))old=s;
 }
 if(!create||(!empty&&!old))return 0;Boss83State*s=empty?empty:old;memset(s,0,sizeof(*s));s->used=1;s->ref=r;s->mp=m;s->next=1;s->pairRange=-1;return s;
}
static void*boss_spells83(const SfPtr*a){void*stats=sf_n44_actor_stats(a);return stats?BOSS83_NATIVE(void*(*)(void*),0xe0450u)(stats):0;}
static void*boss_record83(const char*id){
 void*w=current_world();if(!w||!id||!id[0])return 0;NativeString key=borrowed(id);
 return BOSS83_NATIVE(void*(*)(void*,const NativeString*),0x2f55b0u)((char*)w+0x768,&key);
}
static int boss_spell_range83(void*record){
 if(!readable(record,0x68)||*(int*)record!=0)return -1;
 const SfEffectList*f=(const SfEffectList*)((char*)record+0x50);uintptr_t b=(uintptr_t)f->begin,e=(uintptr_t)f->end;
 if(!b||e<=b||(e-b)%sizeof(SfEnam)||(e-b)/sizeof(SfEnam)>64||!readable((void*)b,e-b))return -1;
 int range=f->begin[0].range;if(range<1||range>2)return -1;
 int hostile=0;for(const SfEnam*x=f->begin;x<f->end;x++){short id=x->effectId;if((id>=14&&id<=37)||id==7||id==45||id==46||id==47||(id>=85&&id<=89))hostile=1;}
 return hostile?range:-1;
}
/* Read-only MSVC map. Native Spells::hasSpell pins head+10/key+20. Never
 * rewrite the map or add/copy an offensive spell into an NPC. */
static int boss_pair83(void*spells,int range,Boss83State*s){
 if(!readable(spells,0x20)||range<1||range>2)return 0;
 size_t count=*(size_t*)((char*)spells+0x18);if(count>512)return 0;
 if(s->spellCount==count&&s->pairRange==range&&s->pair[1][0]){
  if(boss_record83(s->pair[0])&&boss_record83(s->pair[1])){NativeString a=borrowed(s->pair[0]),b=borrowed(s->pair[1]);if(BOSS83_NATIVE(unsigned char(*)(void*,const NativeString*),0x36d1c0u)(spells,&a)&&BOSS83_NATIVE(unsigned char(*)(void*,const NativeString*),0x36d1c0u)(spells,&b))return 1;}
 }
 void*head=*(void**)((char*)spells+0x10);if(!readable(head,0x20))return 0;
 void*node=*(void**)head;char pair[2][192]={{0},{0}};unsigned visited=0;
 while(node&&node!=head&&visited++<512){
  if(!readable(node,0x28)||*((unsigned char*)node+0x19))return 0;
  void*record=*(void**)((char*)node+0x20);
  if(boss_spell_range83(record)==range){
   const NativeString*id=(const NativeString*)((char*)record+0x10);const char*t=sf_native_string_data(id);
   if(t&&id->size&&id->size<192&&readable(t,(size_t)id->size)&&(!pair[0][0]||_stricmp(t,pair[0])<0)){
    memcpy(pair[1],pair[0],192);sf_copy_text(pair[0],192,t);
   }else if(t&&id->size&&id->size<192&&_stricmp(t,pair[0])&&(!pair[1][0]||_stricmp(t,pair[1])<0))sf_copy_text(pair[1],192,t);
  }
  void*right=*(void**)((char*)node+0x10);
  if(!readable(right,0x20))return 0;
  if(!*((unsigned char*)right+0x19)){
   node=right;for(unsigned k=0;k<512;k++){void*l=*(void**)node;if(!readable(l,0x20))return 0;if(*((unsigned char*)l+0x19))break;node=l;if(k==511)return 0;}
  }else{
   void*parent=*(void**)((char*)node+8);unsigned k=0;
   while(parent!=head){if(!readable(parent,0x20)||++k>512)return 0;if(node!=*(void**)((char*)parent+0x10))break;node=parent;parent=*(void**)((char*)parent+8);}node=parent;
  }
 }
 if(node!=head||visited!=count)return 0;
 memcpy(s->pair,pair,sizeof(pair));s->spellCount=count;s->pairRange=range;return pair[1][0]!=0;
}
void*BTWBoss_SelectSpell83(const void*ptr,void*spells,void*out){
 BOSS83_NATIVE(void*(*)(void*,void*),0x1e4860u)(spells,out);
 const SfPtr*a=ptr;int level=BTWBoss_Level83(a);
 if(!level||!uiThread||uiThread!=GetCurrentThreadId()||!BOSS83_NATIVE(void*(*)(const SfPtr*),0x40fb20u)(a))return out;
 NativeString*selected=out;const char*id=sf_native_string_data(selected);void*record=id?boss_record83(id):0;
 int range=boss_spell_range83(record);Boss83State*s=boss_state83(a,1);
 if(s&&boss_pair83(spells,range,s)){
  unsigned h=s->next==2?1u:0u;NativeString chosen=borrowed(s->pair[h]);
  /* Preserve real mana/chance restrictions. If a hand's spell cannot be cast,
     try the other; if both fail, retain the AI's original selected spell. */
  float chance=BOSS83_NATIVE(float(*)(const NativeString*,const SfPtr*,int*,unsigned char,unsigned char),0x3bf8d0u)(&chosen,a,0,1,1);
  if(!(chance>0.f)){h=1u-h;chosen=borrowed(s->pair[h]);chance=BOSS83_NATIVE(float(*)(const NativeString*,const SfPtr*,int*,unsigned char,unsigned char),0x3bf8d0u)(&chosen,a,0,1,1);if(!(chance>0.f))return out;}
  BOSS83_NATIVE(void(*)(void*,const NativeString*),0x36ef10u)(spells,&chosen);
  sf_assign_native(selected,s->pair[h]);s->hand=h+1;s->next=h?1:2;s->castAt=s->stamp=GetTickCount64();
 }
 return out;
}
void BTWBoss_ReceiveCast83(const void*ptr,const char*id){
 const SfPtr*a=ptr;if(!BTWBoss_Level83(a)||!id)return;Boss83State*s=boss_state83(a,1);void*record=boss_record83(id);
 if(s&&boss_pair83(boss_spells83(a),boss_spell_range83(record),s)){
  s->hand=!_stricmp(id,s->pair[1])?2:1;s->castAt=s->stamp=GetTickCount64();
 }
}
int BTWBoss_Hand83(const void*ptr){
 Boss83State*s=boss_state83(ptr,0);return s&&s->hand&&GetTickCount64()-s->castAt<10000?(int)s->hand:1;
}
void BTWAudio119_Play(int);
static void boss_sound83(void){
 ULONGLONG now=GetTickCount64();if(boss83SoundAt&&now-boss83SoundAt<1800)return;boss83SoundAt=now;
 BTWAudio119_Play(13);
}
void BTWBoss_Shutdown83(void){memset(boss83States,0,sizeof(boss83States));boss83World=0;boss83Cell=0;boss83FrameAt=boss83SoundAt=0;BetterCombat_Boss83(0);}
static int boss_scope83(SfPtr*player){
 void*w=current_world();if(!w||!sf_world_player_ptr(player)||!player->mCell){BTWBoss_Shutdown83();return 0;}
 if(w!=boss83World||(uintptr_t)player->mCell!=boss83Cell){BTWBoss_Shutdown83();boss83World=w;boss83Cell=(uintptr_t)player->mCell;}return 1;
}
static int boss_owned83(const SfPtr*player,int actorId){
 int ids[BTW_N44_MAX_OWNED];unsigned n=sf_n44_owned_ids(sf_n44_actor_stats(player),ids);
 for(unsigned i=0;i<n;i++)if(ids[i]==actorId)return 1;return 0;
}
void BTWBoss_Observe83(const void*ptr){
 const SfPtr*a=ptr;int level=BTWBoss_Level83(a);if(!level||!uiThread||uiThread!=GetCurrentThreadId())return;
 SfPtr player={0};if(!boss_scope83(&player))return;Boss83State*s=boss_state83(a,1);if(!s)return;
 ULONGLONG now=GetTickCount64();s->stamp=now;s->level=level;void*stats=sf_n44_actor_stats(a);if(!stats)return;
 int actorId=*(int*)((char*)stats+0x208);if(s->actorId&&s->actorId!=actorId){s->encounter=0;s->hand=0;s->next=1;s->castAt=0;s->pair[0][0]=s->pair[1][0]=0;s->spellCount=0;}s->actorId=actorId;
 if(!BTWCombat_ActorAlive(a)){s->encounter=0;return;}
 if(s->check&&now-s->check<500)return;s->check=now;int owned=boss_owned83(&player,s->actorId);if(owned)s->encounter=0;
 /* Safe instance-only addSpell. Never Spells::add (which changes the shared
    base SpellList), never native inventory/equipment or generated WEAP. */
 void*spells=boss_spells83(a);char id[40];_snprintf(id,sizeof(id),"btw_boss83_%d",level);void*record=boss_record83(id);
 if(record&&readable(record,0x68)&&*(int*)record==1&&spells){NativeString key=borrowed(id);
  if(!BOSS83_NATIVE(unsigned char(*)(void*,const NativeString*),0x36d1c0u)(spells,&key))BOSS83_NATIVE(void(*)(void*,const void*),0x36cb80u)(spells,record);
 }
 float p[3],b[3];if(!owned&&!s->encounter&&sf_ptr_position(&player,p)&&sf_ptr_position(a,b)){
  float d=0;for(int i=0;i<3;i++){float x=p[i]-b[i];d+=x*x;}
  if(d<=1800.f*1800.f&&BOSS83_NATIVE(unsigned char(*)(void*,const SfPtr*,const SfPtr*),0x269fe0u)(boss83World,&player,a)){
   s->encounter=1;boss_sound83();
  }
 }
}
void BTWBoss_Frame83(void){
 if(!host||!BTWCore_IsReady()||!uiThread||uiThread!=GetCurrentThreadId())return;
 SfPtr player={0};if(!boss_scope83(&player))return;ULONGLONG now=GetTickCount64();if(now-boss83FrameAt<250)return;boss83FrameAt=now;
 unsigned highest=0;
 for(unsigned i=0;i<BOSS83_CAP;i++){
  Boss83State*s=boss83States+i;if(!s->used||!s->encounter)continue;
  if(boss_owned83(&player,s->actorId)){s->encounter=0;continue;}
  SfPtr a={0};BOSS83_NATIVE(void*(*)(void*,SfPtr*,int),0x271720u)(boss83World,&a,s->actorId);
  if(!a.mRef&&now-s->stamp>2000u){s->encounter=0;continue;}
  unsigned r=0,m=0;if(a.mRef&&(!boss_uid83(&a,&r,&m)||r!=s->ref||m!=s->mp||!BTWCombat_ActorAlive(&a))){s->encounter=0;continue;}
  if(s->level>highest)highest=s->level;
 }
 BetterCombat_Boss83(highest);
}
#endif
