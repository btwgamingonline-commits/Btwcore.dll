#ifndef BTW_NPC_SHIELD85_H
#define BTW_NPC_SHIELD85_H
#ifndef NPC85_NATIVE
#define NPC85_NATIVE(T,R) ((T)(gHost+(R)))
#endif
#define NPC85_CAP 128u
typedef struct{unsigned ref,mp,used,active,presented,fx;uintptr_t cell,shield,anim,root;ULONGLONG check,recent,stamp,fxAt,levelAt;unsigned level;}NpcShield85;
static NpcShield85 npcShields85[NPC85_CAP];
static unsigned npcShieldForced85;
static int npcShieldReady85;
static int npc_player85(const PtrABI*a){return readable(a,sizeof(*a))&&a->mRef&&!a->mContainerStore&&
 (live_ref_is_player(a->mRef)||NPC85_NATIVE(unsigned char(*)(const PtrABI*),0x3df000u)(a));}
static int npc_shield_item85(const PtrABI*a,PtrABI*out){
 if(!npcShieldReady85||GetCurrentThreadId()!=gGameplayThread||!combat_npc82(a))return 0;
 int draw=ptr_draw_state(a);if(draw!=1&&draw!=2)return 0;
 void*inv=actor_inventory(a);PtrABI item={0},right={0};short type=-1;
 if(!inv||!left_armor_info(inv,0)||!slot_ptr(inv,SLOT_LEFT,&item)||!readable(item.mRef,16))return 0;
 if(!shield_actor68(a,1))return 0;
 if(slot_ptr(inv,SLOT_RIGHT,&right)){if(!weapon_info(&right,&type,0)||!is_onehand(type))return 0;}
 else if(draw!=2)return 0;
 void*cl=*(void**)((char*)item.mRef+8);if(!readable(cl,8)||!readable(*(void**)cl,13*sizeof(void*)))return 0;
 void**vt=*(void***)cl;if(vt[12]!=(void*)(gHost+0x447e10u))return 0;
 if(NPC85_NATIVE(int(*)(void*,const PtrABI*),0x447e10u)(cl,&item)<=0)return 0;
 void*stats=forge_stats49(a);if(!stats||NPC85_NATIVE(unsigned char(*)(const void*),0x367c70u)(stats)||
   NPC85_NATIVE(unsigned char(*)(const void*),0x367c60u)(stats)||NPC85_NATIVE(unsigned char(*)(const void*),0x367df0u)(stats))return 0;
 if(out)*out=item;return 1;
}
static NpcShield85*npc_shield_state85(const PtrABI*a,int create){
 unsigned r,m;if(!necro_uid81(a,&r,&m))return 0;NpcShield85*empty=0,*old=npcShields85;
 for(unsigned i=0;i<NPC85_CAP;i++){NpcShield85*s=npcShields85+i;
  if(s->used&&s->ref==r&&s->mp==m){if(s->cell!=(uintptr_t)a->mCell){memset(s,0,sizeof(*s));s->used=1;s->ref=r;s->mp=m;s->cell=(uintptr_t)a->mCell;}return s;}
  if(!s->used&&!empty)empty=s;if(s->stamp<old->stamp)old=s;
 }
 if(!create)return 0;NpcShield85*s=empty?empty:old;memset(s,0,sizeof(*s));s->used=1;s->ref=r;s->mp=m;s->cell=(uintptr_t)a->mCell;return s;
}
static int npc_shield_combat85(const PtrABI*a){
 /* Read only the CURRENT first AI package, like AiSequence::getCombatTarget.
    Native getTarget returns an owned-by-world Ptr value; none survives a frame. */
 void*stats=forge_stats49(a);void*seq=stats?NPC85_NATIVE(void*(*)(const void*),0x3677a0u)(stats):0;
 if(!readable(seq,0x18))return 0;void*head=*(void**)((char*)seq+8);if(!readable(head,0x18))return 0;
 void*node=*(void**)head;if(node==head||!readable(node,0x18))return 0;
 void*pkg=*(void**)((char*)node+0x10);if(!readable(pkg,0xa0)||*(int*)((char*)pkg+8)!=5)return 0;
 void**vt=*(void***)pkg;if(!readable(vt,6*sizeof(void*))||vt[5]!=(void*)(gHost+0x37c040u))return 0;
 PtrABI target={0};NPC85_NATIVE(void*(*)(void*,PtrABI*),0x37c040u)(pkg,&target);
 if(!npc_player85(&target)||!BTWCombat_ActorAlive(&target))return 0;
 const float*pa=NPC85_NATIVE(const float*(*)(void*),0x24d560u)(NPC85_NATIVE(void*(*)(const PtrABI*),0x2ad490u)(a));
 const float*pb=NPC85_NATIVE(const float*(*)(void*),0x24d560u)(NPC85_NATIVE(void*(*)(const PtrABI*),0x2ad490u)(&target));
 if(!readable(pa,12)||!readable(pb,12))return 0;
 float d=0;for(unsigned i=0;i<3;i++){float x=pa[i]-pb[i];d+=x*x;}if(!(d<=5000.f*5000.f))return 0;
 void*env=NPC85_NATIVE(void*(*)(void),0x3c87c0u)();void*w=env?NPC85_NATIVE(void*(*)(void*),0x8bf70u)(env):0;
 return w&&NPC85_NATIVE(unsigned char(*)(void*,const PtrABI*,const PtrABI*),0x269fe0u)(w,a,&target);
}
static int npc_shield_prepare85(const PtrABI*attacker,const PtrABI*victim){
 if(!npcShieldReady85||GetCurrentThreadId()!=gGameplayThread||!npc_player85(attacker)||!combat_npc82(victim))return -1;
 return npc_shield_item85(victim,0)?1:0;
}
static unsigned npc_shield_begin85(int force){unsigned old=npcShieldForced85;npcShieldForced85=force!=0;return old;}
static void npc_shield_end85(unsigned old){npcShieldForced85=old;}
static int npc_shield_roll85(int sides,void*rng){
 if(npcShieldReady85&&npcShieldForced85&&GetCurrentThreadId()==gGameplayThread&&sides==100)return -1;
 return NPC85_NATIVE(int(*)(int,void*),0x4fa080u)(sides,rng);
}
static void npc_shield_note85(const PtrABI*attacker,const PtrABI*victim,unsigned blocked){
 if(blocked&&npcShieldReady85&&npc_player85(attacker)&&combat_npc82(victim)&&GetCurrentThreadId()==gGameplayThread){
  NpcShield85*s=npc_shield_state85(victim,1);if(s){s->recent=GetTickCount64()+1500;s->stamp=GetTickCount64();}
 }
}
static int npc_shield_present85(void*anim,const PtrABI*a){
 if(!combat_npc82(a))return 0;if(!npcShieldReady85||GetCurrentThreadId()!=gGameplayThread||!anim||!gAnimPlayOriginal||!gAnimGetInfoOriginal)return 1;
 PtrABI shield={0};int ready=npc_shield_item85(a,&shield);NpcShield85*s=npc_shield_state85(a,ready);
 NativeString group;ns_borrow_c(&group,"shieldraise");
 if(!s){if(gAnimGetInfoOriginal(anim,&group,0,0))NPC85_NATIVE(void(*)(void*,const NativeString*),0x4d3f0u)(anim,&group);return 1;}
 ULONGLONG now=GetTickCount64();s->stamp=now;
 if(s->shield!=(uintptr_t)shield.mRef){if(s->shield)s->recent=0;s->shield=(uintptr_t)shield.mRef;s->check=0;}
 if(!ready)s->active=0;
 else if(!s->check||now-s->check>=250){s->active=npc_shield_combat85(a);s->check=now;}
 int active=ready&&(s->active||s->recent>now);uintptr_t root=readable((char*)anim+0x48,8)?*(uintptr_t*)((char*)anim+0x48):0;
 if(active&&gCombatFPHasOriginal&&gCombatFPHasOriginal(anim,&group)){
  if(!s->presented||s->anim!=(uintptr_t)anim||s->root!=root||!gAnimGetInfoOriginal(anim,&group,0,0))shield_block_play(anim,1);
  s->presented=1;
 }else{if(s->presented||gAnimGetInfoOriginal(anim,&group,0,0))shield_block_play(anim,0);s->presented=0;}
 s->anim=(uintptr_t)anim;s->root=root;
 int level=active?npc_shield_level85(a):0;const ForgeStat49*fat=level&&forgeFatigue49?forgeFatigue49(forge_stats49(a)):0;
 if(active&&level&&readable(fat,sizeof(*fat))&&forge49_guard_ready(level,fat->current,fat->modified)){if(!s->fx||now-s->fxAt>=1000){forge_event49(a,2,0,1);s->fxAt=now;}s->fx=1;}
 else if(s->fx){forge_event49(a,2,0,0);s->fx=0;}
 return 1;
}
static int npc_shield_level85(const PtrABI*a){
 if(!npcShieldReady85||GetCurrentThreadId()!=gGameplayThread||!combat_npc82(a))return 0;
 NpcShield85*s=npc_shield_state85(a,1);if(!s)return 0;ULONGLONG now=GetTickCount64();
 if(!s->levelAt||now-s->levelAt>=500){int l=BTWSkills_NPCGuardLevel85(a);s->level=l>0&&l<=10?(unsigned)l:0;s->levelAt=now;}
 return (int)s->level;
}
static int npc_shield_equipped85(const PtrABI*a,PtrABI*item,void**inv){
 if(!npc_shield_item85(a,item))return 0;if(inv)*inv=actor_inventory(a);return 1;
}
static int npc_shield_magic_ready85(const PtrABI*a){
 if(!forgeFatigue49||!npc_shield_item85(a,0))return 0;int l=npc_shield_level85(a);if(!l)return 0;
 const ForgeStat49*f=forgeFatigue49(forge_stats49(a));NpcShield85*s=npc_shield_state85(a,0);
 return readable(f,sizeof(*f))&&forge49_guard_ready(l,f->current,f->modified)&&s&&(s->presented||s->recent>GetTickCount64());
}
static int npc_shield_magic85(const PtrABI*v,const PtrABI*a,const void*enam,float magnitude,int latched,float*out){
 if(!npcShieldReady85||!combat_npc82(v))return 0;
 *out=magnitude;if(!npc_player85(a))return 1;
 if(latched){*out=0.f;return 1;}
 int level=npc_shield_level85(v);if(!forgeBlock49||!forgeFatigue49||!level||!npc_shield_item85(v,0))return 1;
 const ForgeStat49*f=forgeFatigue49(forge_stats49(v));if(!readable(f,sizeof(*f))||!forge49_guard_ready(level,f->current,f->modified))return 1;
 PtrABI empty={0};unsigned char*attack=local_attack(a);unsigned char saved=attack?attack[0x106]:0;
 unsigned blocked=forge_block49(a,v,&empty,0.f,1.f);if(attack)attack[0x106]=saved;
 if(!blocked)return 1;
 const ShieldMagicEnam68*e=enam;if(e->id!=18){double wear=(double)magnitude*(double)(e->duration>0?e->duration:1);shield_apply_wear68(v,wear);}
 *out=0.f;return 1;
}
static int npc_shield_defend85(const PtrABI*v,const PtrABI*a,float damage,const PtrABI*weapon,float*out){
 if(!forgeBlock49||npc_shield_prepare85(a,v)<0)return 0;
 *out=forge_block49(a,v,weapon,damage,1.f)?0.f:damage;return 1;
}
static int npc_shield_install85(void){
 static const unsigned char call[]={0xe8,0xab,0xef,0x15,0x00};
 static const unsigned char seq[]={0x48,0x8d,0x81,0x78,0x01,0,0,0xc3};
 static const unsigned char target[]={0x44,0x8b,0x83,0x98,0,0,0};
 if(!readable(gHost+0x39b0d0u,5)||memcmp(gHost+0x39b0d0u,call,5)||
    !readable(gHost+0x3677a0u,8)||memcmp(gHost+0x3677a0u,seq,8)||
    !readable(gHost+0x37c06du,7)||memcmp(gHost+0x37c06du,target,7))return 0;
 unsigned char*relay=alloc_relay_near(gHost+0x39b0d0u,(void*)npc_shield_roll85);if(!relay)return 0;
 intptr_t rel=(intptr_t)relay-(intptr_t)(gHost+0x39b0d5u);if(rel<(-2147483647LL-1LL)||rel>2147483647LL)return 0;
 unsigned char p[5]={0xe8};int32_t d=(int32_t)rel;memcpy(p+1,&d,4);
 if(!patch_bytes(gHost+0x39b0d0u,p,5)){patch_bytes(gHost+0x39b0d0u,call,5);return 0;}
 npcShieldReady85=1;return 1;
}
#endif
