#ifndef BTW_CRITICAL_PROFILE68_H
#define BTW_CRITICAL_PROFILE68_H
/* Stable identity, including werewolves/disguises: BasePlayer::npc.mName.
 * RefNum/mpNum identify non-player actors. Only server globals grant perks. */
#ifndef CRIT68_NATIVE
#define CRIT68_NATIVE(T,R) ((T)(host+(R)))
#endif
#ifndef CRIT_LOCAL101
#define CRIT_LOCAL101(a,c,p,s) 0
#endif
static int sf_critical_profile_abi68(void){
 static const unsigned char dedicated[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x83,0x39,0};
 static const unsigned char get[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x6c,0x24,0x18,0x56,0x57,0x41,0x56};
 static const unsigned char main[]={0x48,0x8b,0x05,0x31,0xc6,0x51,0,0xc3},local[]={0x48,0x8b,0x41,0x10,0xc3};
 return sf_n44_signature(0x3df000u,dedicated,sizeof(dedicated))&&sf_n44_signature(0x3deb30u,get,sizeof(get))&&
  sf_n44_signature(0x46e760u,main,sizeof(main))&&sf_n44_signature(0x2ad480u,local,sizeof(local));
}
static int sf_critical_name_key68(void*player,char suffix[64]){
 const NativeString*n=player?(const NativeString*)((char*)player+0x490u):0;
 if(!readable(n,sizeof(*n))||!n->size||n->size>192u||n->capacity<n->size)return 0;
 const unsigned char*t=(const unsigned char*)(n->capacity>15u?n->data.heap:n->data.small);
 if(!readable(t,(size_t)n->size))return 0;uint64_t a=1,b=7;
 for(size_t i=0;i<n->size;i++){if(!t[i])return 0;a=(a*131u+t[i])%2147483647u;b=(b*137u+t[i])%2147483647u;}
 _snprintf(suffix,64,"p%u_%u",(unsigned)a,(unsigned)b);return 1;
}
static int sf_combat_value205(const SfPtr *a,const char *prefix,int *actorKind){
 if(actorKind)*actorKind=0;
 if(!host||!enabled||!uiThread||uiThread!=GetCurrentThreadId()||!readable(a,sizeof(*a))||
    !a->mRef||a->mContainerStore||!readable(a->mRef,0x28u)||!sf_critical_profile_abi68())return 0;
 char suffix[64],key[96];int epoch=0,version=0,value=0;
 if(!global("btw_ce68",&epoch)||epoch<=0||epoch>8388607)return 0;
 if(CRIT68_NATIVE(unsigned char(*)(const SfPtr*),0x3df000u)(a)){
  if(!sf_critical_name_key68(CRIT68_NATIVE(void*(*)(const SfPtr*),0x3deb30u)(a),suffix))return 0;
 }else{
  unsigned r=*(unsigned*)((char*)a->mRef+0x18u),m=*(unsigned*)((char*)a->mRef+0x20u);
  if(!m||!sf_n44_actor_stats(a))return 0;
  _snprintf(suffix,sizeof(suffix),"a%u_%u",r,m);
  if(actorKind)*actorKind=1;
 }
 _snprintf(key,sizeof(key),"btw_cv68_%s",suffix);
 if(!global(key,&version)||version!=epoch)return 0;
 _snprintf(key,sizeof(key),"%s%s",prefix,suffix);
 return global(key,&value)?value:0;
}
int BTWSkills_Spirit205(const void*ptr,int *summon){
 int value=0;
 if(summon)*summon=0;
 if(!enabled||!uiThread||uiThread!=GetCurrentThreadId())return 0;
 if(BTWSkills_IsLocalConsumptionActor(ptr)){
  int epoch=0,version=0;
  if(!global("btw_ce68",&epoch)||epoch<=0||!global("btw_critver101",&version)||version!=epoch||
     !global("btw_spirit205",&value))return 0;
 }else value=sf_combat_value205(ptr,"btw_cs95_",summon);
 return value>=0&&value<=50?value:0;
}
unsigned BTWSkills_Offense205(const void*ptr){
 if(!enabled||!uiThread||uiThread!=GetCurrentThreadId())return 0;
 if(BTWSkills_IsLocalConsumptionActor(ptr)){
  int c=equipment_class();
  if(c==6)return (unsigned)(equipment_rank205(6,1)+16*equipment_rank205(6,17));
  if(c==9)return (unsigned)(256*equipment_rank205(9,4));
  if(c==8)return (unsigned)(4096*equipment_rank205(8,18));
  return 0;
 }
 int value=sf_combat_value205(ptr,"btw_cw95_",0);
 if(value<0||value>43690)return 0;
 for(unsigned i=0;i<4;i++)if(((value>>(i*4))&15)>10)return 0;
 return (unsigned)value;
}
int BTWSkills_SummonBlood216(const void *ptr){
 int summon=0,value=sf_combat_value205(ptr,"btw_ci216_",&summon);
 return summon&&value>0&&value<=8388607?value:0;
}
int BTWSkills_GuardStats216(const void *stats){
 SfPtr player={0};
 if(equipment_class()!=5||!sf_world_player_ptr(&player)||sf_n44_actor_stats(&player)!=stats)return 0;
 return equipment_rank205(5,5);
}
int BTWSkills_SummonCrit215(const void *ptr){
 if(!ptr||BTWSkills_IsLocalConsumptionActor(ptr))return 0;
 int summon=0,value=sf_combat_value205(ptr,"btw_cp68_",&summon);
 return summon&&value>=8192&&value<=16383;
}
int BTWSkills_CriticalProfile68(const void*ptr,int*chance,int*power,int*attackSpeed){
 if(chance)*chance=0;if(power)*power=0;if(attackSpeed)*attackSpeed=0;
 /* Actor grants have their own epoch/version. A closed, never-opened or timed
    out Skills menu must not disable an authenticated summon combat profile. */
 if(!ptr||!host||!enabled||!uiThread||uiThread!=GetCurrentThreadId()||
    !readable(ptr,sizeof(SfPtr))||!sf_critical_profile_abi68())return 0;
 const SfPtr*a=(const SfPtr*)ptr;
 if(!a->mRef||a->mContainerStore||!readable(a->mRef,0x28u)||!sf_n44_actor_stats(a))return 0;
 if(CRIT_LOCAL101(a,chance,power,attackSpeed))return 1;
 int boss=BTWBoss_Level83(ptr);if(boss){if(chance)*chance=boss;if(power)*power=boss;if(attackSpeed)*attackSpeed=boss;return 1;}
 char suffix[64];SfPtr local={0};int playerKind=0;void*player=0;
 if(sf_world_player_ptr(&local)&&local.mRef==a->mRef){
  void*m=CRIT68_NATIVE(void*(*)(void),0x46e760u)();if(m)player=CRIT68_NATIVE(void*(*)(void*),0x2ad480u)(m);playerKind=1;
 }else if(CRIT68_NATIVE(unsigned char(*)(const SfPtr*),0x3df000u)(a)){
  player=CRIT68_NATIVE(void*(*)(const SfPtr*),0x3deb30u)(a);playerKind=1;
 }
 if(playerKind){if(!sf_critical_name_key68(player,suffix))return 0;}
 else{unsigned r=*(unsigned*)((char*)a->mRef+0x18u),m=*(unsigned*)((char*)a->mRef+0x20u);
  if(!r&&!m)return 0;_snprintf(suffix,sizeof(suffix),"a%u_%u",r,m);}
 char key[96];int epoch=0,version=0,packed=0;
 if(!global("btw_ce68",&epoch)||epoch<=0||epoch>8388607)return 0;
 _snprintf(key,sizeof(key),"btw_cv68_%s",suffix);if(!global(key,&version)||version!=epoch)return 0;
 _snprintf(key,sizeof(key),"btw_cp68_%s",suffix);if(!global(key,&packed)||packed<0||(packed&~16383))return 0;
 int c=packed&15,p=(packed>>4)&15,s=(packed>>8)&15;
 if(c>10||p>10||s>10||(playerKind&&(s||(packed&4096))))return 0;
 if(chance)*chance=c;if(power)*power=p;if(attackSpeed)*attackSpeed=s;return 1;
}
/* Same authenticated actor namespace, independent from the Skills menu and
 * from the observing player's class. No public export is added. */
int BTWSkills_SummonDual81(const void*ptr){
 const SfPtr*a=ptr;
 if(!host||!enabled||!uiThread||uiThread!=GetCurrentThreadId()||
    !readable(a,sizeof(*a))||!a->mRef||a->mContainerStore||!readable(a->mRef,0x28u))return 0;
 unsigned r=*(unsigned*)((char*)a->mRef+0x18u),m=*(unsigned*)((char*)a->mRef+0x20u);
 /* TES3MP summons are dynamically spawned ActorList entries with an mpNum.
    Skip the player, boss and full actor-profile route for static NPCs. */
 if(!m)return 0;
 int value=0,epoch=0,version=0;char k[64];
 _snprintf(k,sizeof(k),"btw_cp68_a%u_%u",r,m);
 if(!global(k,&value)||value<0||value>16383||!(value&4096)||
    (value&15)>10||((value>>4)&15)>10||((value>>8)&15)>10)return 0;
 _snprintf(k,sizeof(k),"btw_cv68_a%u_%u",r,m);
 if(!global("btw_ce68",&epoch)||epoch<=0||epoch>8388607||!global(k,&version)||version!=epoch||
    !sf_critical_profile_abi68()||!sf_n44_actor_stats(a))return 0;
 SfPtr local={0};
 return !(sf_world_player_ptr(&local)&&local.mRef==a->mRef)&&!CRIT68_NATIVE(unsigned char(*)(const SfPtr*),0x3df000u)(a);
}
#endif
