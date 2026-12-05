#ifndef BTW_COMBAT_ASYNC_RUNTIME_H
#define BTW_COMBAT_ASYNC_RUNTIME_H
/* RC45. Independent physical hands use existing authored motion under neutral
   text-key aliases. Each impact enters the native paid hit/release once. */
typedef struct{unsigned phase,type,hidden,consumed;float speed,strength;PtrABI weapon;void *inventory;char id[256];ULONGLONG retry;}CombatAsyncHand;
static CombatAsyncHand gAsyncHands[2];static unsigned gAsyncSequence;
static int combat_async_active_mask(void){return(gAsyncHands[0].phase?1:0)|(gAsyncHands[1].phase?2:0);}
static int combat_async_action_mode(void){return(gAsyncHands[0].phase&&gAsyncHands[0].type==3)||(gAsyncHands[1].phase&&gAsyncHands[1].type==3)?2:0;}
static const char*combat_async_group(int h,unsigned t){return t==3?(h?"cbthrowl":"cbthrowr"):(h?"cbmeleel":"cbmeleer");}
static int combat_async_keys(unsigned t,unsigned p,float strength,const char **a,const char **b){
 static const char *const starts[3][5]={{"chop start","chop min attack","chop max attack","chop min hit","chop large follow start"},{"slash start","slash min attack","slash max attack","slash min hit","slash large follow start"},{"thrust start","thrust min attack","thrust max attack","thrust min hit","thrust large follow start"}};
 static const char *const stops[3][5]={{"chop min attack","chop max attack","chop min hit","chop impact","chop large follow stop"},{"slash min attack","slash max attack","slash min hit","slash impact","slash large follow stop"},{"thrust min attack","thrust max attack","thrust min hit","thrust impact","thrust large follow stop"}};
 static const char *const followA[3][2]={{"chop small follow start","chop medium follow start"},{"slash small follow start","slash medium follow start"},{"thrust small follow start","thrust medium follow start"}};
 static const char *const followB[3][2]={{"chop small follow stop","chop medium follow stop"},{"slash small follow stop","slash medium follow stop"},{"thrust small follow stop","thrust medium follow stop"}};
 if(t>3||p<1||p>5)return 0;if(t==3)return combat_throw_visual_keys(p,a,b);
 *a=starts[t][p-1];*b=stops[t][p-1];if(p==5&&strength<1.f){unsigned i=strength<.5f?0:1;*a=followA[t][i];*b=followB[t][i];}return 1;
}
static unsigned combat_async_next_sequence(void){unsigned n=(++gAsyncSequence)&65535u;return n?n:(++gAsyncSequence)&65535u;}
static void combat_async_notify(const PtrABI*actor,int h,const CombatAsyncHand*s,unsigned phase,float point){
 if(!s->id[0])return;char kind[32];unsigned pct=(unsigned)(s->speed*100.f+.5f),p=(unsigned)(point*1000.f+.5f);
 if(p>1000)p=1000;if(pct<1)pct=1;if(pct>10000)pct=10000;
 _snprintf(kind,sizeof(kind),"ap%u.%u@%u@%u@%u",s->type,phase,pct,p,combat_async_next_sequence());(void)combat_send_visual(actor,h+1,0,kind,s->id);
}
static int combat_async_play(void*anim,int h,CombatAsyncHand*s,unsigned phase,float point){
 const char*a,*b;if(!combat_async_keys(s->type,phase,s->strength,&a,&b))return 0;
 NativeString group,start,stop;ns_borrow_c(&group,combat_async_group(h,s->type));ns_borrow_c(&start,a);ns_borrow_c(&stop,b);
 int pri[4]={1,7,h?8:0,h?0:8};((AnimDisableFn)(gHost+0x4d3f0u))(anim,&group);
 gAnimPlayOriginal(anim,&group,pri,combat_arm_mask(anim,h,1),0,s->speed,&start,&stop,point,0,0);
 if(!gAnimGetInfoOriginal(anim,&group,0,0))return 0;
 if(phase==1&&s->type<3)combat_forge_start53((const PtrABI*)((char*)anim+0xe0u),h+1,(int)s->type);
 s->phase=phase;return 1;
}
static int combat_async_same(int h,const CombatAsyncHand*s){PtrABI p,item;void*inv=player_inventory(gLocalPlayer,&p);return inv&&inv==s->inventory&&slot_ptr(inv,h?SLOT_LEFT:SLOT_RIGHT,&item)&&item.mRef==s->weapon.mRef&&(s->type==3?eligible_thrown_ptr(&item):eligible_offhand_ptr(&item));}
static int combat_async_exhausted(int h,const CombatAsyncHand*s){PtrABI p,item;void*inv=player_inventory(gLocalPlayer,&p);return s->type==3&&s->consumed&&inv==s->inventory&&!slot_ptr(inv,h?SLOT_LEFT:SLOT_RIGHT,&item);}
static void combat_async_show(void*anim,int h,int show){if(h){if(gShowLeftOriginal)gShowLeftOriginal(anim,(unsigned char)show);}else if(gThrowShowWeaponOriginal)gThrowShowWeaponOriginal((char*)anim+0x1c0u,(unsigned char)show);}
static void combat_async_cancel_hand(void*cc,int h,int notify){
 CombatAsyncHand*s=&gAsyncHands[h];void*anim=cc?*(void**)((char*)cc+CC_ANIM_OFF):0;
 if(s->phase&&cc){if(s->type<3)combat_forge_cancel53((const PtrABI*)((char*)cc+CC_PTR_OFF),h+1);NativeString group;ns_borrow_c(&group,combat_async_group(h,s->type));if(notify)combat_async_notify((const PtrABI*)((char*)cc+CC_PTR_OFF),h,s,7,0.f);
  ((AnimDisableFn)(gHost+0x4d3f0u))(anim,&group);if(s->hidden&&combat_async_same(h,s))combat_async_show(anim,h,1);}
 memset(s,0,sizeof(*s));
}
static void combat_async_cancel(void*cc){for(int h=0;h<2;h++)combat_async_cancel_hand(cc,h,1);gAsyncOwned=0;gAsyncQueued=gAsyncPhysicalHeld=0;}
static int combat_async_pair_ready(void*player){
 if(!gEnableOffhand||!player||!gAnimPlayOriginal||!gNpcHitOriginal)return 0;
 PtrABI p,l,r;void*inv=player_inventory(player,&p);short lt=-1,rt=-1;
 if(!inv||!ptr_draws_weapon(&p)||!slot_ptr(inv,SLOT_LEFT,&l)||!slot_ptr(inv,SLOT_RIGHT,&r)||l.mRef==r.mRef||!weapon_info(&l,&lt,0)||!weapon_info(&r,&rt,0))return 0;
 int leftThrow=eligible_thrown_ptr(&l),rightThrow=eligible_thrown_ptr(&r);
 if((!leftThrow&&!eligible_offhand_ptr(&l))||(!rightThrow&&!eligible_offhand_ptr(&r)))return 0;
 int lk=combat_item_kind(&l,0),rk=combat_item_kind(&r,0);
 if(!btw_pair_weapon_allowed(spellforge_weapon_unlock(),(leftThrow||rightThrow)&&spellforge_thrown_unlock(),rk,lk))return 0;
 return !(leftThrow||rightThrow)||(gThrowReleaseOriginal&&combat_throw_bridge_ready());
}
static int combat_async_mode(void*cc){return gLocalPlayer&&actor_draws_weapon(cc)&&combat_async_pair_ready(gLocalPlayer);}
/* All inventory substitutions are exact native callsite-scoped and restored
   synchronously. No item is copied into another slot. */
static int combat_async_impact(void*cc,int h,CombatAsyncHand*s){
 if(s->consumed||!combat_async_same(h,s))return 0;const PtrABI*actor=(const PtrABI*)((char*)cc+CC_PTR_OFF);void*anim=*(void**)((char*)cc+CC_ANIM_OFF);
 if(!flush_attack_packet(actor))return 0;unsigned char*attack=local_attack(actor);if(!attack)return 0;clear_second_hit_packet(actor);s->consumed=1;
 if(s->type==3){CombatHandCycle old=gHandCycle;void*oldRef=gThrowWeaponRef,*oldInv=gThrowInventory;int oldVisible=gThrowLeftVisible,oldNative=gAsyncNativeHand;
  gHandCycle.mode=2;gHandCycle.active=h+1;gThrowWeaponRef=h?s->weapon.mRef:0;gThrowInventory=s->inventory;gAsyncNativeHand=h+1;attack[ATTACK_TYPE]=1;attack[ATTACK_PRESSED]=0;
  gThrowReleaseOriginal((char*)anim+0x1c0u,(void*)actor,archer_thrown_strength(actor,s->strength));
  gAsyncNativeHand=oldNative;gHandCycle=old;gThrowWeaponRef=oldRef;gThrowInventory=oldInv;gThrowLeftVisible=oldVisible;s->hidden=1;
 }else{CombatInput oldInput=gInput;PtrABI oldStrike=gStrikeWeapon;int oldDual=gDualStrike,oldDamage=gDualDamageHand,oldActive=gOffhandStrikeActive;void*oldPlayer=gOffhandPlayer;
  gInput.active=h+1;gStrikeWeapon=s->weapon;gDualStrike=0;gDualDamageHand=h+1;gOffhandStrikeActive=h;gOffhandPlayer=gLocalPlayer;attack[ATTACK_TYPE]=0;attack[ATTACK_PRESSED]=0;
  const char*kind=s->type==1?"slash":s->type==2?"thrust":"chop";mark_attack(actor,h+1,0,kind);char desc[300];_snprintf(desc,sizeof(desc),"cb5:%c:%s!:%s",h?'L':'R',kind,s->id);ns_assign((NativeString*)(attack+ATTACK_ANIM),desc);
  void*cls=*(void**)((char*)actor->mRef+8);combat_forge_hit(cls,actor,s->strength,(int)s->type);attack[ATTACK_PRESSED]=0;
  gInput=oldInput;gStrikeWeapon=oldStrike;gDualStrike=oldDual;gDualDamageHand=oldDamage;gOffhandStrikeActive=oldActive;gOffhandPlayer=oldPlayer;
 }
 (void)flush_attack_packet(actor);return 1;/* performed native action is never retried */
}
static void combat_async_break_invisibility(const PtrABI*actor){void*env=((void*(*)(void))(gHost+0x3c87c0u))();void*world=env?((void*(*)(void*))(gHost+0x8bf70u))(env):0;if(world)((void(*)(void*,const PtrABI*))(gHost+0x25f6e0u))(world,actor);}
static unsigned combat_async_attack_type(void*cc,const PtrABI*item){
#ifdef BTW_CORE_PRIVATE
 int directional=brutal_direction_type44((const PtrABI*)((char*)cc+CC_PTR_OFF));
 if(directional>=0)return (unsigned)directional;
#endif
 if(btw_best_unlocked82(BTWSkills_BestAttackLevel82())){int best=combat_best_item82(item);if(best>=0)return(unsigned)best;}
 /* Shipped native update 4661ce calls 45bfa0 unconditionally. The helper's
    only output is CC+1b0; scope it to retain the other hand's chosen type. */
 NativeString*type=(NativeString*)((char*)cc+0x1b0u),saved;const char*old=ns_data(type);if(!old)return 0;
 ns_make_sso(&saved,"");ns_assign(&saved,old);((void(*)(void*))(gHost+0x45bfa0u))(cc);const char*chosen=ns_data(type);
 unsigned result=chosen&&!strcmp(chosen,"slash")?1u:chosen&&!strcmp(chosen,"thrust")?2u:0u;ns_assign(type,ns_data(&saved));ns_destroy(&saved);return result;
}
static void combat_async_update(void*cc,int enabled){
 int st=*(int*)((char*)cc+CC_UPPER_STATE_OFF),hit=*(int*)((char*)cc+0xecu);
 if(!actor_draws_weapon(cc)||st!=3||(hit!=0&&hit!=0x36)||!combat_gameplay_input()||!BTWCombat_ActorAlive((char*)cc+CC_PTR_OFF)){combat_async_cancel(cc);return;}
 gAsyncOwned=enabled||combat_async_active_mask();void*anim=*(void**)((char*)cc+CC_ANIM_OFF);const PtrABI*actor=(const PtrABI*)((char*)cc+CC_PTR_OFF);ULONGLONG now=GetTickCount64();
 unsigned held=(gPrimaryAttack?1u:0u)|((gSecondaryAttack||gOffhandHeld||(gInput.held&2u))?2u:0u);
 for(int h=0;h<2;h++){CombatAsyncHand*s=&gAsyncHands[h];int pressed=(held&(1u<<h))!=0;
  if(s->phase){if(!combat_async_same(h,s)&&!combat_async_exhausted(h,s)){combat_async_cancel_hand(cc,h,1);continue;}
   NativeString group;ns_borrow_c(&group,combat_async_group(h,s->type));float complete=0.f;
   if(!gAnimGetInfoOriginal(anim,&group,&complete,0)){combat_async_cancel_hand(cc,h,1);s->retry=now+500;continue;}if(complete<0.f)complete=0.f;if(complete>1.f)complete=1.f;
   if(s->type==3&&s->phase==5&&s->hidden&&complete>=.727273f&&combat_async_same(h,s)){combat_async_show(anim,h,1);s->hidden=0;}
   unsigned next=0;float point=0.f;
   if(s->phase==2&&(!pressed||complete>=1.f)){s->strength=complete;next=3;point=1.f-complete;}
   else if(complete>=1.f){if(s->phase==1){s->strength=0.f;next=pressed?2:3;point=pressed?0.f:1.f;}else if(s->phase==3)next=4;
    else if(s->phase==4){if(!combat_async_impact(cc,h,s)){combat_async_cancel_hand(cc,h,1);s->retry=now+100;continue;}next=5;}
    else if(s->phase==5){combat_async_notify(actor,h,s,8,0.f);((AnimDisableFn)(gHost+0x4d3f0u))(anim,&group);if(s->hidden&&combat_async_same(h,s))combat_async_show(anim,h,1);memset(s,0,sizeof(*s));continue;}}
   if(next){if(next==3&&s->type!=3)((void(*)(void*,float))(gHost+0x4582c0u))(cc,s->strength);
    if(!combat_async_play(anim,h,s,next,point)){combat_async_cancel_hand(cc,h,1);s->retry=now+500;}else combat_async_notify(actor,h,s,next,point);}continue;
  }
  if(!enabled||(!pressed&&!(gAsyncQueued&(1u<<h)))||now<s->retry)continue;
  PtrABI p,item;short type=-1;const NativeString*id=0;void*inv=player_inventory(gLocalPlayer,&p);
  if(!inv||!slot_ptr(inv,h?SLOT_LEFT:SLOT_RIGHT,&item)||!weapon_info(&item,&type,&id)||!ns_data(id)||id->size>255u)continue;
  memset(s,0,sizeof(*s));s->weapon=item;s->inventory=inv;s->speed=weapon_speed(&item);s->type=type==11?3u:combat_async_attack_type(cc,&item);memcpy(s->id,ns_data(id),id->size+1);
  if(s->speed<.01f)s->speed=1.f;if(s->speed>20.f)s->speed=20.f;
  const char*key=s->type==3?"shoot start":s->type==1?"slash start":s->type==2?"thrust start":"chop start";
  void*oldScope=gLocalUpdateCC;gLocalUpdateCC=cc;apply_class_attack_speed(anim,key,&s->speed);gLocalUpdateCC=oldScope;
  if(h&&s->type==3&&(!combat_throw_left_attachment_set(anim,1)||!combat_throw_left_mesh_ready(anim))){s->retry=now+500;continue;}
  if(!combat_async_play(anim,h,s,1,0.f)){s->retry=now+1000;continue;}gAsyncQueued&=~(1u<<h);
  if(s->type==3)combat_async_show(anim,h,1);combat_async_break_invisibility(actor);combat_async_notify(actor,h,s,1,0.f);
 }
 gAsyncOwned=enabled||combat_async_active_mask();if(!gAsyncOwned)gAsyncQueued=gAsyncPhysicalHeld=0;
}

#define COMBAT_ASYNC_REMOTE_CAP 128u
#define COMBAT_ASYNC_PROJECTILE_CAP 8u
typedef struct{unsigned char bytes[0x110];char strings[5][384];ULONGLONG stamp;unsigned used,hand,sequence;}CombatAsyncProjectile;
typedef struct{
 uintptr_t ref,cell,store,anim,root,weapon[2];ULONGLONG stamp;CombatTag cue[2];CombatThrowQueue queue[2];
 unsigned active[2],hidden[2],type[2],phase[2];float strength[2];CombatAsyncProjectile projectiles[COMBAT_ASYNC_PROJECTILE_CAP];
}CombatAsyncRemote;
static CombatAsyncRemote gAsyncRemote[COMBAT_ASYNC_REMOTE_CAP];
static unsigned gAsyncRemoteCount;
static CombatAsyncRemote*combat_async_remote_slot(const PtrABI*actor,int create){
 if(!actor||!actor->mRef)return 0;
 for(unsigned i=0;i<gAsyncRemoteCount;i++){
  CombatAsyncRemote*s=&gAsyncRemote[i];
  if(s->ref==(uintptr_t)actor->mRef&&s->cell==(uintptr_t)actor->mCell&&s->store==(uintptr_t)actor->mContainerStore)return s;
 }
 if(!create)return 0;
 CombatAsyncRemote*s=&gAsyncRemote[0];
 if(gAsyncRemoteCount<COMBAT_ASYNC_REMOTE_CAP)s=&gAsyncRemote[gAsyncRemoteCount++];
 else for(unsigned i=1;i<gAsyncRemoteCount;i++)if(gAsyncRemote[i].stamp<s->stamp)s=&gAsyncRemote[i];
 memset(s,0,sizeof(*s));s->ref=(uintptr_t)actor->mRef;s->cell=(uintptr_t)actor->mCell;s->store=(uintptr_t)actor->mContainerStore;
 return s;
}
static int combat_async_remote_ranged_record(const PtrABI*actor,const void*attack){
 CombatAsyncRemote*s=combat_async_remote_slot(actor,0);if(!s||!readable(attack,0x110))return 0;const unsigned char*a=attack;
 if(a[ATTACK_TYPE]!=1||a[0x104]||a[ATTACK_PRESSED])return 0;const char*weapon=ns_data((const NativeString*)(a+0x88u));if(!weapon||strlen(weapon)>255)return 0;
 int owned=0;for(unsigned h=0;h<2;h++)if(s->cue[h].asyncType==3&&s->cue[h].asyncPhase>=1&&s->cue[h].asyncPhase<=4&&GetTickCount64()-s->queue[h].received<=10000u&&!strcmp(s->cue[h].weapon,weapon))owned=1;if(!owned)return 0;
 static const unsigned offsets[]={0x08u,0x30u,0x68u,0x88u,0xa8u};const char*text[5];for(unsigned i=0;i<5;i++){text[i]=ns_data((const NativeString*)(a+offsets[i]));if(!text[i]||strlen(text[i])>=384u)return 0;}
 CombatAsyncProjectile*target=0;ULONGLONG now=GetTickCount64();for(unsigned i=0;i<COMBAT_ASYNC_PROJECTILE_CAP;i++){if(s->projectiles[i].used&&now-s->projectiles[i].stamp>1000u)s->projectiles[i].used=0;if(!s->projectiles[i].used&&!target)target=&s->projectiles[i];}if(!target)return 0;
 memcpy(target->bytes,a,0x110);for(unsigned i=0;i<5;i++)memcpy(target->strings[i],text[i],strlen(text[i])+1u);target->stamp=now;target->used=1;target->hand=target->sequence=0;return 1;
}
static void combat_async_remote_record(const PtrABI*actor,const CombatTag*tag){
 CombatAsyncRemote*s=combat_async_remote_slot(actor,1);if(!s||tag->hand<1||tag->hand>2||tag->paired)return;unsigned h=(unsigned)tag->hand-1;
 if(strcmp(s->cue[h].weapon,tag->weapon)&&tag->asyncPhase!=1)return;CombatThrowEvent e={tag->asyncPhase,tag->speedPercent,tag->throwPoint,tag->throwSequence};if(!combat_throw_queue_push(&s->queue[h],&e,GetTickCount64()))return;
 /* Native RANGED has no hand. Its immediately following ordered FOLLOW cue
    binds the real packet to an arm, including equal record IDs. */
 if(tag->asyncType==3&&tag->asyncPhase==5){CombatAsyncProjectile*pending=0;for(unsigned i=0;i<COMBAT_ASYNC_PROJECTILE_CAP;i++){CombatAsyncProjectile*p=&s->projectiles[i];if(p->used==1&&GetTickCount64()-p->stamp<=1000u&&!strcmp(p->strings[3],tag->weapon)&&(!pending||p->stamp<pending->stamp))pending=p;}if(pending){pending->used=2;pending->hand=h+1;pending->sequence=tag->throwSequence;}}
 s->cue[h]=*tag;s->stamp=GetTickCount64();
}
static void combat_async_remote_launch(void*anim,const PtrABI*actor,CombatAsyncProjectile*p){
 if(p->used!=2||p->hand<1||p->hand>2)return;int h=(int)p->hand-1;p->used=0;void*inv=actor_inventory(actor);PtrABI item;CombatTag tag={0};tag.hand=h+1;memcpy(tag.weapon,p->strings[3],strlen(p->strings[3])+1);
 if(gGameplayThread!=GetCurrentThreadId()||!gThrowReleaseOriginal||!combat_throw_bridge_ready()||!network_throw_matches(inv,&tag)||!slot_ptr(inv,h?SLOT_LEFT:SLOT_RIGHT,&item)||!eligible_thrown_ptr(&item))return;
 if(h&&(!combat_throw_left_attachment_set(anim,1)||!combat_throw_left_mesh_ready(anim)))return;
 unsigned char*dedicated=combat_dedicated_attack(actor);if(!dedicated)return;unsigned char saved[0x110];memcpy(saved,dedicated,sizeof(saved));memcpy(dedicated,p->bytes,0x110);
 static const unsigned offsets[]={0x08u,0x30u,0x68u,0x88u,0xa8u};for(unsigned i=0;i<5;i++)ns_borrow_c((NativeString*)(dedicated+offsets[i]),p->strings[i]);
 void*oldAnim=gAsyncRemoteReleaseAnim,*oldInv=gAsyncRemoteReleaseInventory;int oldHand=gAsyncRemoteReleaseHand;gAsyncRemoteReleaseAnim=anim;gAsyncRemoteReleaseInventory=inv;gAsyncRemoteReleaseHand=h+1;
 gThrowReleaseOriginal((char*)anim+0x1c0u,(void*)actor,*(float*)(p->bytes+0x64u));gAsyncRemoteReleaseAnim=oldAnim;gAsyncRemoteReleaseInventory=oldInv;gAsyncRemoteReleaseHand=oldHand;memcpy(dedicated,saved,sizeof(saved));
}
static int combat_async_remote_present(void*anim,const PtrABI*actor,int upper,int hit){
 CombatAsyncRemote*s=combat_async_remote_slot(actor,0);if(!s)return 0;uintptr_t root=(uintptr_t)*(void**)((char*)anim+0x48u);int valid=ptr_draws_weapon(actor)&&BTWCombat_ActorAlive(actor)&&upper>=3&&upper<=8&&(hit==0||hit==0x36);
 /* Buffered real projectiles survive a newer START dropping old poses. */
 if(valid)for(unsigned i=0;i<COMBAT_ASYNC_PROJECTILE_CAP;i++){CombatAsyncProjectile*p=&s->projectiles[i];if(p->used==2&&GetTickCount64()-p->stamp<=1000u)combat_async_remote_launch(anim,actor,p);}
 for(int h=0;h<2;h++){NativeString group;ns_borrow_c(&group,combat_async_group(h,s->type[h]));void*inv=actor_inventory(actor);PtrABI current;int exists=inv&&slot_ptr(inv,h?SLOT_LEFT:SLOT_RIGHT,&current);
  int restarting=s->queue[h].count&&s->queue[h].events[s->queue[h].head].phase==1;int recovery=!exists&&s->type[h]==3&&s->phase[h]>=4;
  int equipment=!s->active[h]||restarting||recovery||(exists&&network_weapon_matches(inv,&s->cue[h])&&s->weapon[h]==(uintptr_t)current.mRef);
  if(!valid||!equipment||GetTickCount64()-s->queue[h].received>10000u||(s->anim&&((uintptr_t)anim!=s->anim||root!=s->root))){if(s->active[h])((AnimDisableFn)(gHost+0x4d3f0u))(anim,&group);if(s->hidden[h]&&network_weapon_matches(inv,&s->cue[h]))combat_async_show(anim,h,1);s->active[h]=s->hidden[h]=0;s->queue[h].count=0;continue;}
  if(s->active[h]&&s->type[h]==3&&s->phase[h]==5&&s->hidden[h]){float complete=0.f;if(gAnimGetInfoOriginal(anim,&group,&complete,0)&&complete>=.727273f&&network_weapon_matches(inv,&s->cue[h])){combat_async_show(anim,h,1);s->hidden[h]=0;}}
  CombatThrowEvent e;if(!combat_throw_queue_pop(&s->queue[h],&e))continue;if(e.phase>=7){if(s->cue[h].asyncType<3)combat_forge_cancel53(actor,h+1);((AnimDisableFn)(gHost+0x4d3f0u))(anim,&group);s->active[h]=0;if(s->hidden[h]&&network_weapon_matches(inv,&s->cue[h]))combat_async_show(anim,h,1);s->hidden[h]=0;continue;}
  PtrABI item;int hasItem=slot_ptr(inv,h?SLOT_LEFT:SLOT_RIGHT,&item);int emptyFollow=!hasItem&&s->cue[h].asyncType==3&&e.phase==5&&s->active[h];
  if(!emptyFollow&&(!network_weapon_matches(inv,&s->cue[h])||!hasItem||(s->cue[h].asyncType==3?!eligible_thrown_ptr(&item):!eligible_offhand_ptr(&item))))continue;
  unsigned type=s->cue[h].asyncType;if(s->active[h]&&type!=s->type[h])((AnimDisableFn)(gHost+0x4d3f0u))(anim,&group);s->type[h]=type;CombatAsyncHand visual={0};visual.type=type;visual.speed=(float)e.speed*.01f;
  if(e.phase==1&&hasItem)s->weapon[h]=(uintptr_t)item.mRef;if(e.phase==3)s->strength[h]=1.f-(float)e.point*.001f;visual.strength=s->strength[h];
  if(type==3&&h)combat_throw_left_attachment_set(anim,1);if(type==3&&e.phase==1){combat_async_show(anim,h,1);s->hidden[h]=0;}if(type==3&&e.phase==5){combat_async_show(anim,h,0);s->hidden[h]=1;}
  s->active[h]=combat_async_play(anim,h,&visual,e.phase,(float)e.point*.001f);s->phase[h]=e.phase;
 }s->anim=(uintptr_t)anim;s->root=root;
 return (s->active[0]?1:0)|(s->active[1]?2:0);
}
static int combat_async_remote_active_mask(const PtrABI*actor){CombatAsyncRemote*s=combat_async_remote_slot(actor,0);return s?(s->active[0]?1:0)|(s->active[1]?2:0):0;}
static int combat_async_left_hidden(void*anim){if(anim==gControllerAnim)return gAsyncHands[1].hidden!=0;if(!readable((char*)anim+0xe0u,sizeof(PtrABI)))return 0;CombatAsyncRemote*s=combat_async_remote_slot((const PtrABI*)((char*)anim+0xe0u),0);return s&&s->active[1]&&s->hidden[1];}
#endif
