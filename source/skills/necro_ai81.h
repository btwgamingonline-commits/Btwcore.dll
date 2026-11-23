#ifndef BTW_NECRO_AI81_H
#define BTW_NECRO_AI81_H
/* Native AI keeps target selection, charge/follow timing, range, fatigue,
 * enchantments and Attack packets. Every armed NPC alternates real hands;
 * one native hit per text key, including Creature::hit, never two fake hits.
 * Fixed UID/value state; no borrowed actor/controller/scene pointer is kept. */
#define NECRO_AI_CAP81 64u
typedef struct{unsigned ref,mp,next,hand,armed;ULONGLONG stamp,report;unsigned used;}NecroAI81;
static NecroAI81 necroAI81[NECRO_AI_CAP81];
static void*necroUpdateCC81;
int BTWSkills_SendServerCommand(const char*);
int BTWSkills_CriticalProfile68(const void*,int*,int*,int*);
#ifndef NECRO81_NATIVE
#define NECRO81_NATIVE(T,R) ((T)(gHost+(R)))
#endif
static int necro_uid81(const PtrABI*a,unsigned*r,unsigned*m){
 if(!readable(a,sizeof(*a))||!a->mRef||a->mContainerStore||!readable(a->mRef,0x28u))return 0;
 *r=*(unsigned*)((char*)a->mRef+0x18u);*m=*(unsigned*)((char*)a->mRef+0x20u);return *r||*m;
}
static NecroAI81*necro_state81(const PtrABI*a,int create){
 unsigned r,m;if(!necro_uid81(a,&r,&m))return 0;NecroAI81*free=0,*old=necroAI81;
 for(unsigned i=0;i<NECRO_AI_CAP81;i++){
  NecroAI81*s=necroAI81+i;if(s->used&&s->ref==r&&s->mp==m)return s;
  if(!s->used&&!free)free=s;if(s->stamp<old->stamp)old=s;
 }
 if(!create)return 0;if(!free)free=old;memset(free,0,sizeof(*free));
 free->used=1;free->ref=r;free->mp=m;free->next=1;return free;
}
static int necro_pair_items81(const PtrABI*a,void**inventory){
 void*inv=actor_inventory(a);PtrABI l,r;
 if(!inv||!slot_ptr(inv,SLOT_LEFT,&l)||!slot_ptr(inv,SLOT_RIGHT,&r)||l.mRef==r.mRef||
    !eligible_offhand_ptr(&l)||!eligible_offhand_ptr(&r)||!BTWCombat_ActorAlive(a))return 0;
 if(inventory)*inventory=inv;return 1;
}
static int necro_pair81(const PtrABI*a,void**inventory){
 return combat_npc82(a)&&necro_pair_items81(a,inventory);
}
static void necro_report81(const PtrABI*a,NecroAI81*s){
 if(!s||!local_attack(a)||!BTWSkills_SummonDual81(a))return;
 ULONGLONG now=GetTickCount64();if(s->report&&now-s->report<2000u)return;
 PtrABI item;short type=-1;const NativeString*id=0;void*inv=actor_inventory(a);
 if(!inv||!slot_ptr(inv,SLOT_RIGHT,&item)||!weapon_info(&item,&type,&id)||type<0||type>8||!id||id->size<1||id->size>192u)return;
 const char*text=ns_data(id);if(!text)return;
 static const char hex[]="0123456789abcdef";char encoded[385],command[480];
 for(size_t i=0;i<id->size;i++){unsigned c=(unsigned char)text[i];encoded[2*i]=hex[c>>4];encoded[2*i+1]=hex[c&15];}encoded[2*id->size]=0;
 _snprintf(command,sizeof(command),"/btwnecrogear81 %u %u %d %s",s->ref,s->mp,(int)type,encoded);
 /* Global edge budget: 64 actors loading together cannot create a burst. */
 static ULONGLONG budgetAt;static unsigned budget;
 if(now-budgetAt>=1000u){budgetAt=now;budget=0;}
 if(budget>=8u)return;
 if(BTWSkills_SendServerCommand(command)){s->report=now;budget++;}
}
static int combat_summon_hit81(const PtrABI*a,void**inventory){
 if(GetCurrentThreadId()!=gGameplayThread||!local_attack(a)||!necro_pair81(a,inventory))return 0;
 NecroAI81*s=necro_state81(a,0);
 return s&&s->hand&&GetTickCount64()-s->stamp<1000u?(int)s->hand:0;
}
static int combat_summon_update81(void*cc,void*idle,unsigned char*out){
 const PtrABI*a=(const PtrABI*)((char*)cc+CC_PTR_OFF);
 if(GetCurrentThreadId()!=gGameplayThread||!combat_npc82(a))return 0;
 int pair=necro_pair_items81(a,0);
 if(!pair&&!BTWSkills_SummonDual81(a))return 0;
 if(!local_attack(a))return 0;
 NecroAI81*s=necro_state81(a,1);if(!s)return 0;s->stamp=GetTickCount64();
 if(!pair){
  s->hand=0;necro_report81(a,s);
  if(!necro_restore_equipment81(a)||!necro_pair_items81(a,0))return 0;
 }
 void*anim=*(void**)((char*)cc+CC_ANIM_OFF);
 if(!s->report)necro_report81(a,s); /* confirm copy even if a prior left item exists */
 if(!anim||!controller_melee(cc)||!gCombatFPHasOriginal){s->hand=0;return 0;}
 NativeString left;ns_borrow_c(&left,"cbleftattack");
 if(!gCombatFPHasOriginal(anim,&left)){s->hand=0;return 0;} /* native fallback */
 int st=*(int*)((char*)cc+CC_UPPER_STATE_OFF);
 if(st==3){
  if(*(unsigned char*)((char*)cc+CC_ATTACKING_OFF)){
   if(s->armed)s->armed=0;else{s->hand=s->next;s->next=s->next==1?2:1;}
  }
  else s->hand=0;
 }else if(st<4||st>8)s->hand=0;
 NativeString*cur=(NativeString*)((char*)cc+CC_CURRENT_WEAPON_OFF),saved;
 ns_make_sso(&saved,"");int mapped=s->hand==2&&ns_data(cur);
 if(mapped){ns_assign(&saved,ns_data(cur));ns_assign(cur,"cbleftattack");}
 void*previous=necroUpdateCC81;necroUpdateCC81=cc;
 void*oldCC=gRemoteRenderCC;int oldHand=gRemoteRenderHand,oldPair=gRemoteRenderPaired;
 if(mapped){gRemoteRenderCC=cc;gRemoteRenderHand=2;gRemoteRenderPaired=0;}
 *out=remote_native_update(cc,idle);
 gRemoteRenderCC=oldCC;gRemoteRenderHand=oldHand;gRemoteRenderPaired=oldPair;
 necroUpdateCC81=previous;
 if(mapped&&ns_equal_c(cur,"cbleftattack"))ns_assign(cur,ns_data(&saved));
 ns_destroy(&saved);return 1;
}
static void combat_summon_tag81(void*anim,const char*key){
 if(!necroUpdateCC81||anim!=*(void**)((char*)necroUpdateCC81+CC_ANIM_OFF)||!key)return;
 const PtrABI*a=(const PtrABI*)((char*)necroUpdateCC81+CC_PTR_OFF);NecroAI81*s=necro_state81(a,0);
 if(s&&s->hand)mark_attack(a,(int)s->hand,0,key);
}
static void boss_throw_arm83(const PtrABI*,void*);
static NpcHitFn necroCreatureHitOriginal81;
typedef void(*NecroAIStart81)(void*,const PtrABI*,void*,const void*,unsigned char);
static NecroAIStart81 necroStartOriginal81;
static void boss_throw_cue83(void*,const PtrABI*,const void*);
static void combat_summon_add_attack81(void*list,const PtrABI*a,const void*attack){
 boss_throw_cue83(list,a,attack);
 /* AiCombat sends a pressed packet immediately, before CharacterController
    update. Tag THAT first packet, so other clients start with the same hand. */
 if(GetCurrentThreadId()==gGameplayThread&&readable(attack,ATTACK_SIZE)&&
    *((const unsigned char*)attack+ATTACK_TYPE)==0&&ptr_draws_weapon(a)&&
    local_attack(a)==attack&&necro_pair81(a,0)){
  NecroAI81*s=necro_state81(a,1);
  if(s&&s->armed){s->stamp=GetTickCount64();
   const char*kind=ns_data((const NativeString*)((const char*)attack+ATTACK_ANIM));
   char k[16];unsigned i=0;if(kind)while(kind[i]&&i+1<sizeof(k)){k[i]=kind[i];i++;}k[i]=0;mark_attack(a,(int)s->hand,0,k);
  }
 }
 NECRO81_NATIVE(void(*)(void*,const PtrABI*,const void*),0x3e56f0u)(list,a,attack);
}
static void combat_summon_start81(void*storage,const PtrABI*a,void*cc,const void*weapon,unsigned char distant){
 if(!necroStartOriginal81)return;
 /* No extra idle delay for native combat actors. readyToStartAttack still
    owns windup/hit/follow, and AiCombat owns target, LOS, range and fleeing.
    No repeated hit calls and no borrowed state survives this invocation. */
 int npc=GetCurrentThreadId()==gGameplayThread&&combat_npc82(a)&&local_attack(a)&&
  BTWCombat_ActorAlive(a)&&readable(storage,0x58u);
 if(npc){
  *(float*)((char*)storage+8)=0.f;
  if(distant&&*((unsigned char*)storage+0x1cu)&&NECRO81_NATIVE(unsigned char(*)(void*),0x4585d0u)(cc))boss_throw_arm83(a,cc);
  if(!distant&&*((unsigned char*)storage+0x1cu)&&
     NECRO81_NATIVE(unsigned char(*)(void*),0x4585d0u)(cc)&&necro_pair81(a,0)){
   void*anim=*(void**)((char*)cc+CC_ANIM_OFF);NativeString group;ns_borrow_c(&group,"cbleftattack");
   NecroAI81*s=necro_state81(a,1);
   if(s&&anim&&gCombatFPHasOriginal&&gCombatFPHasOriginal(anim,&group)){
    s->hand=s->next;s->next=s->next==1?2:1;s->armed=1;s->stamp=GetTickCount64();
    PtrABI item;void*inv=actor_inventory(a);
    if(slot_ptr(inv,s->hand==2?SLOT_LEFT:SLOT_RIGHT,&item)){
     const void*base=combat_weapon_base82(&item);if(base)weapon=base;
    }
   }
  }
 }
 necroStartOriginal81(storage,a,cc,weapon,distant);
 if(npc)*(float*)((char*)storage+8)=0.f;
}
static void combat_creature_hit81(void*self,const PtrABI*a,float strength,int type){
 if(!necroCreatureHitOriginal81)return;
 void*inv=0;int hand=combat_summon_hit81(a,&inv);
 void*oldInv=necroHitInventory81;int oldHand=necroHitHand81;
 if(hand){necroHitInventory81=inv;necroHitHand81=hand;mark_attack(a,hand,0,type==1?"slash":type==2?"thrust":"chop");}
 combat_forge_invoke83(necroCreatureHitOriginal81,self,a,strength,type);
 necroHitInventory81=oldInv;necroHitHand81=oldHand;
}
static int combat_summon_install81(void){
 static const unsigned char pro[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x20,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
 static const unsigned char aiPro[]={0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0x6c,0x24,0xe9};
 static const unsigned char addCall[]={0xe8,0xea,0xb7,0x05,0x00};
 unsigned char*t=gHost+0x333320u,*ai=gHost+0x389bf0u,*call=gHost+0x389f01u;
 if(!readable(t,sizeof(pro))||memcmp(t,pro,sizeof(pro))||!readable(ai,sizeof(aiPro))||memcmp(ai,aiPro,sizeof(aiPro))||!readable(call,5)||memcmp(call,addCall,5))return 0;
 necroCreatureHitOriginal81=(NpcHitFn)make_trampoline(t,sizeof(pro));
 necroStartOriginal81=(NecroAIStart81)make_trampoline(ai,sizeof(aiPro));
 unsigned char*relay=alloc_relay_near(call,(void*)combat_summon_add_attack81);
 if(!necroCreatureHitOriginal81||!necroStartOriginal81||!relay)return 0;
 intptr_t rel=(intptr_t)relay-(intptr_t)(call+5);if(rel<(-2147483647LL-1LL)||rel>2147483647LL)return 0;
 unsigned char patch[]={0xe8,0,0,0,0};int32_t displacement=(int32_t)rel;memcpy(patch+1,&displacement,4);
 if(!patch_abs_jump(t,sizeof(pro),(void*)combat_creature_hit81))return 0;
 if(!patch_abs_jump(ai,sizeof(aiPro),(void*)combat_summon_start81)){patch_bytes(t,pro,sizeof(pro));return 0;}
 if(!patch_bytes(call,patch,5)){patch_bytes(ai,aiPro,sizeof(aiPro));patch_bytes(t,pro,sizeof(pro));return 0;}
 return 1;
}
#endif
