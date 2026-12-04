#ifndef BTW_BOSS_RESOURCES_COMBAT84_H
#define BTW_BOSS_RESOURCES_COMBAT84_H
typedef int(*BossRemove84)(void*,const PtrABI*,int,const PtrABI*,unsigned char,unsigned char);
typedef void(*BossWear84)(float,unsigned char,PtrABI*,const PtrABI*);
typedef float(*BossChance84)(const void*,const PtrABI*,int*,unsigned char,unsigned char);
static BossRemove84 bossRemoveOriginal84;
static BossWear84 bossWearOriginal84;
static BossChance84 bossChanceOriginal84;
typedef unsigned char(*BossDisintegrate84)(const PtrABI*,int,float);
static BossDisintegrate84 bossDisintegrateOriginal84;
static int durabilityReady191;
int BTWSkills_LocalRank205(const void*,int,int);
int BTWSkills_IsLocalConsumptionActor(const void*);
#define CELLREF_WEAR_REMAINDER_191 0xc8u
static int boss_remove_at84(void*inv,const PtrABI*item,int count,const PtrABI*actor,unsigned char equip,unsigned char resolve,uintptr_t caller){
 /* Only releaseArrow's thrown branch. Last-stack removal never executes,
    so the existing item stays equipped; no copy/refill/removal packet. */
 if(caller==0x72dadu&&count==1&&BTWBoss_Resources84(actor)&&eligible_thrown_ptr(item))return 0;
 return bossRemoveOriginal84(inv,item,count,actor,equip,resolve);
}
static int boss_remove84(void*inv,const PtrABI*item,int count,const PtrABI*actor,unsigned char equip,unsigned char resolve){
 uintptr_t caller=(uintptr_t)__builtin_return_address(0)-(uintptr_t)gHost;
 return boss_remove_at84(inv,item,count,actor,equip,resolve,caller);
}
int BTWCombat_ThrownExtra205(const void *actorV,const void *itemV,int spend){
 const PtrABI *actor=actorV,*item=itemV;
 if(!bossRemoveOriginal84||GetCurrentThreadId()!=gGameplayThread||
    !readable(actor,sizeof(*actor))||!readable(item,sizeof(*item))||!eligible_thrown_ptr(item)||
    !BTWSkills_IsLocalConsumptionActor(actor)||!readable(item->mRef,0x1e8u))return 0;
 void *inv=actor_inventory(actor);
 /* The original releaseArrow consumes the first knife after launch. Never
    remove the last item from this stack inside ProjectileManager. */
 if(!inv||item->mContainerStore!=inv||*(const int*)((const char*)item->mRef+0x1e4u)<2)return 0;
 return !spend||bossRemoveOriginal84(inv,item,1,actor,0,1)==1;
}
static double smith_wear_factor205(const PtrABI *actor){
 int rank=BTWSkills_LocalRank205(actor,6,8);
 return rank>=5?0.:1.-.2*rank;
}
int BTWBoss_ArmorDamage84(const PtrABI*,const PtrABI*,int);
static void boss_wear84(float damage,unsigned char hit,PtrABI*weapon,const PtrABI*actor){
 if(!BTWBoss_ArmorDamage84(actor,weapon,1))return;
 bossWearOriginal84(damage,hit,weapon,actor);
}
static float boss_chance84(const void*spell,const PtrABI*actor,int*school,unsigned char cap,unsigned char mana){
 /* Original fills effectiveSchool and handles non-spell records/powers. */
 float original=bossChanceOriginal84(spell,actor,school,cap,mana);
 return readable(spell,4)&&*(const int*)spell==0&&BTWBoss_Resources84(actor)?100.f:original;
}
static unsigned char boss_disintegrate84(const PtrABI*actor,int slot,float amount){
 if(BTWBoss_Resources84(actor)){
  if(slot!=SLOT_LEFT||!left_armor_info(actor_inventory(actor),0))return 1;
 }
 if(!durabilityReady191)return bossDisintegrateOriginal84(actor,slot,amount);
 double factor=smith_wear_factor205(actor);
 return factor==0.?1:bossDisintegrateOriginal84(actor,slot,(float)(amount*.1*factor));
}
int BTWBoss_ArmorDamage84(const PtrABI*actor,const PtrABI*armor,int loss){
 if(loss<=0||!readable(armor,sizeof(*armor))||!BTWBoss_Resources84(actor))return loss;
 PtrABI shield={0};void*inv=actor_inventory(actor);
 if(inv&&left_armor_info(inv,0)&&slot_ptr(inv,SLOT_LEFT,&shield)&&shield.mRef==armor->mRef)return loss;
 return 0;
}
static int durability_debit191(float *remainder,double loss,int health){
 if(!(loss>0.)||health<=0)return 0;
 double previous=*remainder;
 if(!(previous>=0.&&previous<=1.))previous=0.;
 double accumulated=previous+loss*.1;
 /* The engine stores the fraction as float32. Correct only rounding at a
    whole unit, such as ten one-point losses accumulating to 0.99999998. */
 double rounded=accumulated+0.00000015;
 if(rounded>=(double)health){*remainder=0.f;return health;}
 int whole=(int)rounded;
 double fraction=accumulated-(double)whole;
 *remainder=fraction>0.?(float)fraction:0.f;
 return whole;
}
static int durability_item191(const PtrABI *item,double loss,int health){
 /* The checked native call sites already dereference this live item and
    use its CellRef. Reuse its own fractional wear, with no global cache. */
 if(!item||!item->mRef)return 0;
 if(item->mContainerStore&&gLocalPlayer&&GetCurrentThreadId()==gGameplayThread){
  PtrABI own={0};
  if(player_inventory(gLocalPlayer,&own)==item->mContainerStore)
   loss*=smith_wear_factor205(&own);
 }
 float *remainder=(float*)((unsigned char*)item->mRef+0x10u+CELLREF_WEAR_REMAINDER_191);
 return durability_debit191(remainder,loss,health);
}
int BTWCombat_ItemWear191(const PtrABI *item,int loss,int health){
 return durabilityReady191?durability_item191(item,loss,health):loss;
}
int BTWBoss_ArmorWear191(const PtrABI *actor,const PtrABI *item,int loss,int health){
 return BTWCombat_ItemWear191(item,BTWBoss_ArmorDamage84(actor,item,loss),health);
}
void BTWBoss_ArmorThunk84(void);
void BTWCombat_WeaponWearThunk191(void);
void BTWCombat_ShieldWearThunk191(void);
static int combat_install_durability191(void){
 /* Whole arithmetic instructions before the original CellRef::setCharge.
    Read signatures for both wear sites and the native CellRef layout. */
 static const unsigned char weapon[]={0xf3,0x0f,0x2c,0xc6,0x3b,0xf0,0x0f,0x4c,0xc6,0x2b,0xf0};
 static const unsigned char shield[]={0xf3,0x0f,0x2c,0xce,0x8b,0xd0,0x3b,0xc8,0x0f,0x4c,0xd1,0x2b,0xda};
 static const unsigned char remainderRead[]={0xf3,0x0f,0x58,0xb1,0xc8,0,0,0};
 static const unsigned char remainderWrite[]={0xf3,0x0f,0x11,0xb1,0xc8,0,0,0};
 static const unsigned char cellRef[]={0x48,0x8b,0x01,0x48,0x83,0xc0,0x10,0xc3};
 static const unsigned char shieldItem[]={
  0x48,0x8d,0x95,0xa8,0,0,0,0x48,0x8b,0xcf,0xff,0xd3,0x8b,0xd8
 };
 static const unsigned char weaponItem[]={0x4d,0x8b,0xf1,0x49,0x8b,0xf8};
 struct WearSite191 {
  unsigned rva;
  const unsigned char *bytes;
  size_t size;
  void *thunk;
  unsigned char *relay;
  unsigned char patch[sizeof(shield)];
 } sites[]={
  {0x39e5b1u,weapon,sizeof(weapon),(void*)BTWCombat_WeaponWearThunk191,0,{0}},
  {0x39b161u,shield,sizeof(shield),(void*)BTWCombat_ShieldWearThunk191,0,{0}}
 };
 if(!readable(gHost+0x300a18u,sizeof(remainderRead))||memcmp(gHost+0x300a18u,remainderRead,sizeof(remainderRead))||
    !readable(gHost+0x300a27u,sizeof(remainderWrite))||memcmp(gHost+0x300a27u,remainderWrite,sizeof(remainderWrite))||
    !readable(gHost+0x28f4b0u,sizeof(cellRef))||memcmp(gHost+0x28f4b0u,cellRef,sizeof(cellRef))||
    !readable(gHost+0x39b153u,sizeof(shieldItem))||memcmp(gHost+0x39b153u,shieldItem,sizeof(shieldItem))||
    !readable(gHost+0x39e3fcu,sizeof(weaponItem))||memcmp(gHost+0x39e3fcu,weaponItem,sizeof(weaponItem)))return 0;
 for(unsigned i=0;i<2;i++){
  struct WearSite191 *site=sites+i;
  unsigned char *target=gHost+site->rva;
  if(!readable(target,site->size)||memcmp(target,site->bytes,site->size))return 0;
 }
 unsigned patched=0;
 for(unsigned i=0;i<2;i++){
  struct WearSite191 *site=sites+i;
  unsigned char *target=gHost+site->rva;
  site->relay=alloc_relay_near(target,site->thunk);
  if(!site->relay)goto fail;
  int32_t displacement=(int32_t)((intptr_t)site->relay-(intptr_t)(target+5));
  memset(site->patch,0x90,site->size);
  site->patch[0]=0xe8;
  memcpy(site->patch+1,&displacement,4);
 }
 for(;patched<2;patched++){
  struct WearSite191 *site=sites+patched;
  if(!patch_bytes(gHost+site->rva,site->patch,site->size))goto fail;
 }
 durabilityReady191=1;
 return 1;
 fail:
 for(unsigned i=0;i<2;i++){
  struct WearSite191 *site=sites+i;
  /* Keep a referenced relay if restoring the original couldn't be confirmed.
     It will do the original subtraction with durabilityReady191 still clear. */
  if(site->relay&&(i>=patched||patch_bytes(gHost+site->rva,site->bytes,site->size)))
   VirtualFree(site->relay,0,0x8000u);
 }
 return 0;
}
static int boss_resources_install84(void){
 /* Whole instructions with no relative operands in each stolen prologue. */
 static const unsigned char remove[]={0x40,0x53,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x81,0xec,0xe8,0,0,0};
 static const unsigned char wear[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x56,0x57,0x41,0x56,0x48,0x81,0xec,0x20,0x01,0,0};
 static const unsigned char chance[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x18,0x48,0x89,0x74,0x24,0x20,0x57,0x48,0x83,0xec,0x70};
 static const unsigned char disintegrate[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x18,0x48,0x89,0x70,0x20,0x55,0x48,0x8d,0xa8,0x58,0xff,0xff,0xff,0x48,0x81,0xec,0xa0,0x01,0,0};
 static const unsigned char armor[]={0x8b,0x44,0x24,0x70,0x3b,0xd8,0x0f,0x4c,0xc3,0x2b,0xd8};
 struct Site84{unsigned rva;const unsigned char*bytes;size_t size;void*fn;}s[]={
  {0x2aaed0u,remove,sizeof(remove),(void*)boss_remove84},
  {0x39e3d0u,wear,sizeof(wear),(void*)boss_wear84},
  {0x3bf960u,chance,sizeof(chance),(void*)boss_chance84},
  {0x3bfc50u,disintegrate,sizeof(disintegrate),(void*)boss_disintegrate84},
 };
 BTWBoss_ResourcesReady84(0);
 for(unsigned i=0;i<4;i++)if(!readable(gHost+s[i].rva,s[i].size)||memcmp(gHost+s[i].rva,s[i].bytes,s[i].size))return 0;
 if(!readable(gHost+0x33f2e8u,sizeof(armor))||memcmp(gHost+0x33f2e8u,armor,sizeof(armor)))return 0;
 void*original[4];for(unsigned i=0;i<4;i++)if(!(original[i]=make_trampoline(gHost+s[i].rva,s[i].size)))return 0;
 unsigned char*relay=alloc_relay_near(gHost+0x33f2e8u,(void*)BTWBoss_ArmorThunk84);if(!relay)return 0;
 intptr_t delta=(intptr_t)relay-(intptr_t)(gHost+0x33f2edu);if(delta<(-2147483647LL-1LL)||delta>2147483647LL)return 0;
 bossRemoveOriginal84=(BossRemove84)original[0];bossWearOriginal84=(BossWear84)original[1];bossChanceOriginal84=(BossChance84)original[2];bossDisintegrateOriginal84=(BossDisintegrate84)original[3];
 for(unsigned i=0;i<4;i++)if(!patch_abs_jump(gHost+s[i].rva,s[i].size,s[i].fn))goto rollback;
 unsigned char patched[sizeof(armor)];memset(patched,0x90,sizeof(patched));patched[0]=0xe8;int32_t d=(int32_t)delta;memcpy(patched+1,&d,4);
 if(!patch_bytes(gHost+0x33f2e8u,patched,sizeof(patched)))goto rollback;
 BTWBoss_ResourcesReady84(1);return 1;
 rollback:
 for(unsigned i=0;i<4;i++)patch_bytes(gHost+s[i].rva,s[i].bytes,s[i].size);
 patch_bytes(gHost+0x33f2e8u,armor,sizeof(armor));return 0;
}
#endif
