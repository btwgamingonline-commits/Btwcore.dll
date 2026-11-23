#ifndef BTW_BOSS_COMBAT83_H
#define BTW_BOSS_COMBAT83_H
static void*bossCC83;
#define BOSS_THROW83_CAP 64u
typedef struct{unsigned ref,mp,used,next,hand,cue;ULONGLONG stamp;}BossThrow83;
static BossThrow83 bossThrows83[BOSS_THROW83_CAP];
static BossThrow83*boss_throw_state83(const PtrABI*a,int create){
 unsigned r,m;if(!necro_uid81(a,&r,&m))return 0;BossThrow83*empty=0,*old=bossThrows83;
 for(unsigned i=0;i<BOSS_THROW83_CAP;i++){BossThrow83*s=bossThrows83+i;if(s->used&&s->ref==r&&s->mp==m)return s;if(!s->used&&!empty)empty=s;if(s->stamp<old->stamp)old=s;}
 if(!create)return 0;if(!empty)empty=old;memset(empty,0,sizeof(*empty));empty->used=1;empty->ref=r;empty->mp=m;empty->next=1;return empty;
}
static int boss_throw_pair83(const PtrABI*a){
 PtrABI l,r;void*inv=actor_inventory(a);return inv&&slot_ptr(inv,SLOT_LEFT,&l)&&slot_ptr(inv,SLOT_RIGHT,&r)&&l.mRef!=r.mRef&&eligible_thrown_ptr(&l)&&eligible_thrown_ptr(&r);
}
static void boss_throw_arm83(const PtrABI*a,void*cc){
 if(*(int*)((char*)cc+0x158)!=11||!BTWBoss_Level83(a)||!local_attack(a)||!boss_throw_pair83(a))return;
 void*anim=*(void**)((char*)cc+CC_ANIM_OFF);NativeString group;ns_borrow_c(&group,"cbthrowleft");
 if(!anim||!gCombatFPHasOriginal||!gCombatFPHasOriginal(anim,&group)||!combat_throw_bridge_ready()){BossThrow83*s=boss_throw_state83(a,0);if(s){s->hand=0;s->next=1;}return;}
 BossThrow83*s=boss_throw_state83(a,1);if(s){s->hand=s->next;s->next=s->next==1?2:1;s->stamp=GetTickCount64();}
}
static unsigned boss_throw_hand83(const PtrABI*a){BossThrow83*s=boss_throw_state83(a,0);return s&&s->hand&&GetTickCount64()-s->stamp<10000?s->hand:1;}
static int boss_throw_release83(void*wa,const PtrABI*a,float strength){
 if(!gThrowReleaseOriginal||GetCurrentThreadId()!=gGameplayThread||!BTWBoss_Level83(a)||!boss_throw_pair83(a))return 0;
 int hand=(int)boss_throw_hand83(a);if(hand!=2)return 0;void*anim=(char*)wa-0x1c0u;
 if(!combat_throw_left_attachment_set(anim,1)||!combat_throw_left_mesh_ready(anim))return 1;
 void*oldAnim=gAsyncRemoteReleaseAnim,*oldInv=gAsyncRemoteReleaseInventory;int oldHand=gAsyncRemoteReleaseHand;
 gAsyncRemoteReleaseAnim=anim;gAsyncRemoteReleaseInventory=actor_inventory(a);gAsyncRemoteReleaseHand=2;
 /* Existing exact releaseArrow queries choose LEFT and consume that real
    stack once; its rendered carrier supplies the physical projectile origin. */
 gThrowReleaseOriginal(wa,(void*)a,strength);
 gAsyncRemoteReleaseAnim=oldAnim;gAsyncRemoteReleaseInventory=oldInv;gAsyncRemoteReleaseHand=oldHand;return 1;
}
static NativeString*boss_selected83(void*spells,NativeString*out){
 if(bossCC83)return BTWBoss_SelectSpell83((char*)bossCC83+CC_PTR_OFF,spells,out);
 return ((NativeString*(*)(void*,NativeString*))(gHost+0x1e4860u))(spells,out);
}
static int boss_combat_install83(void){
 struct Site{unsigned rva;unsigned char expected[5];void*fn;}sites[]={
  {0x4652fau,{0xe8,0x61,0xf5,0xd7,0xff},(void*)boss_selected83},
  {0x4657c0u,{0xe8,0x6b,0x86,0xbe,0xff},(void*)BTWBoss_Node83},
  {0x465940u,{0xe8,0xeb,0x84,0xbe,0xff},(void*)BTWBoss_Node83},
  {0x267b29u,{0xe8,0x02,0x63,0xde,0xff},(void*)BTWBoss_Node83},
  {0x267bd6u,{0xe8,0x55,0x62,0xde,0xff},(void*)BTWBoss_Node83}
 };
 unsigned char changes[5][5];
 for(unsigned i=0;i<5;i++)if(!readable(gHost+sites[i].rva,5)||memcmp(gHost+sites[i].rva,sites[i].expected,5))return 0;
 for(unsigned i=0;i<5;i++){
  unsigned char*t=gHost+sites[i].rva;
  unsigned char*relay=alloc_relay_near(t,sites[i].fn);if(!relay)return 0;
  intptr_t rel=(intptr_t)relay-(intptr_t)(t+5);if(rel<(-2147483647LL-1LL)||rel>2147483647LL)return 0;
  changes[i][0]=0xe8;int32_t d=(int32_t)rel;memcpy(changes[i]+1,&d,4);
 }
 for(unsigned i=0;i<5;i++)if(!patch_bytes(gHost+sites[i].rva,changes[i],5)){
  for(unsigned j=0;j<=i;j++)patch_bytes(gHost+sites[j].rva,sites[j].expected,5);return 0;
 }
 return 1;
}
static unsigned char boss_remote_update83(void*cc,void*idle,unsigned char(*body)(void*,void*)){
 const PtrABI*a=(const PtrABI*)((char*)cc+CC_PTR_OFF);int level=BTWBoss_Level83(a);void*oldCC=bossCC83;
 if(level){bossCC83=cc;BTWBoss_Observe83(a);boss_guard_tick83(a);}
 NativeString saved;ns_make_sso(&saved,"");NativeString*cur=(NativeString*)((char*)cc+CC_CURRENT_WEAPON_OFF);
 int mapped=level&&*(int*)((char*)cc+0x158)==11&&boss_throw_pair83(a)&&boss_throw_hand83(a)==2;
 if(mapped){ns_assign(&saved,ns_data(cur));ns_assign(cur,"cbthrowleft");}
 unsigned char result=body(cc,idle);
 if(mapped&&ns_equal_c(cur,"cbthrowleft"))ns_assign(cur,ns_data(&saved));ns_destroy(&saved);bossCC83=oldCC;return result;
}
/* AiCombat already sends this ActorList immediately. Add one zero-damage
 * MELEE cosmetic row before its real RANGED row, retaining native packet count
 * and exact hand identity even when both equipped record IDs are identical. */
static void boss_throw_cue83(void*list,const PtrABI*a,const void*attack){
 if(!readable(attack,ATTACK_SIZE)||*((const unsigned char*)attack+ATTACK_TYPE)!=1||
    !*((const unsigned char*)attack+ATTACK_PRESSED)||!BTWBoss_Level83(a)||!local_attack(a))return;
 BossThrow83*s=boss_throw_state83(a,0);if(!s||!s->hand||GetTickCount64()-s->stamp>1000)return;
 PtrABI item;const NativeString*id=0;if(!slot_ptr(actor_inventory(a),s->hand==2?SLOT_LEFT:SLOT_RIGHT,&item)||!weapon_info(&item,0,&id)||!ns_data(id)||id->size>255)return;
 char text[300];_snprintf(text,sizeof(text),"cb5:%c:b83throw:%s",s->hand==2?'L':'R',ns_data(id));
 unsigned char clean[ATTACK_SIZE];memset(clean,0,sizeof(clean));static const unsigned offsets[]={8,0x30,0x68,0x88,0xa8};
 for(unsigned i=0;i<5;i++)ns_make_sso((NativeString*)(clean+offsets[i]),"");ns_borrow_c((NativeString*)(clean+ATTACK_ANIM),text);
 NECRO81_NATIVE(void(*)(void*,const PtrABI*,const void*),0x3e56f0u)(list,a,clean);
}
static int boss_throw_accept83(const PtrABI*a,const CombatTag*t){
 if(!t||t->paired||!BTWBoss_Level83(a)||!boss_throw_pair83(a)||!network_throw_matches(actor_inventory(a),t))return 0;
 BossThrow83*s=boss_throw_state83(a,1);if(!s)return 0;s->hand=t->hand;s->next=s->hand==2?1:2;s->cue=1;s->stamp=GetTickCount64();return 1;
}
/* Native RANGED weapon ID identifies the real equipped stack. Equal record IDs
 * use the transmitted world origin projected on the actor's right axis. */
static void boss_throw_receive83(const PtrABI*a,const void*attack){
 if(!BTWBoss_Level83(a)||!readable(attack,ATTACK_SIZE)||*((const unsigned char*)attack+ATTACK_TYPE)!=1||!boss_throw_pair83(a))return;
 BossThrow83*s=boss_throw_state83(a,1);if(!s)return;
 if(*((const unsigned char*)attack+ATTACK_HIT))return;
 if(*((const unsigned char*)attack+ATTACK_PRESSED)){if(s->cue&&GetTickCount64()-s->stamp<1000)s->cue=0;else{s->hand=s->next;s->next=s->next==1?2:1;}}
 else{
  const NativeString*id=(const NativeString*)((const char*)attack+0x88);PtrABI l,r;void*inv=actor_inventory(a);const NativeString*li=0,*ri=0;
  if(slot_ptr(inv,SLOT_LEFT,&l)&&slot_ptr(inv,SLOT_RIGHT,&r)&&weapon_info(&l,0,&li)&&weapon_info(&r,0,&ri)){
   int lm=ns_data(id)&&ns_equal_c(li,ns_data(id)),rm=ns_data(id)&&ns_equal_c(ri,ns_data(id));
   if(lm!=rm)s->hand=lm?2:1;
   /* For identical records keep the pressed-edge parity. The real projectile
      still uses the exact transmitted origin, never a generated right throw. */
  }
  s->next=s->hand==2?1:2;
 }
 s->stamp=GetTickCount64();
}
#endif
