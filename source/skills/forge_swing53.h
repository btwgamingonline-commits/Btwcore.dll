#ifndef BTW_FORGE_SWING53_H
#define BTW_FORGE_SWING53_H
/* Cosmetic swing ownership is independent of the paid native hit scope.
 * One accepted START owns one hand/weapon until impact or cancellation. */
static int combat_forge_start53(const PtrABI*a,int hand,int type){
 if(hand<1||hand>2||type<0||type>2||!forge_local49(a)||!forge_actor_level83(a,0)||
    !BTWCombat_ActorAlive(a)||!ptr_draws_weapon(a))return 0;
 PtrABI weapon;short wt=-1;const NativeString*id=0;void*inv=actor_inventory(a);
 if(!slot_ptr(inv,hand==2?SLOT_LEFT:SLOT_RIGHT,&weapon)||!weapon_info(&weapon,&wt,&id)||
    wt<0||wt>8||ns_prefix(id,"dwr_"))return 0;
 ForgeActor49*s=forge_actor49(a,1);if(!s)return 0;unsigned h=hand==2;
 if(s->swordActive[h]&&s->swordWeapon[h]==(uintptr_t)weapon.mRef&&s->type[h]==(unsigned)type)return 0;
 s->swordActive[h]=1;s->swordWeapon[h]=(uintptr_t)weapon.mRef;
 forge_send49(a,hand,type,-1,ns_data(id));return 1;
}
/* Called only after native Animation::play accepted the requested group. */
static void combat_forge_play53(const PtrABI*a,const char*key,unsigned hands,int accepted){
 if(!accepted||!key)return;
 int type=!strcmp(key,"chop start")?0:!strcmp(key,"slash start")?1:!strcmp(key,"thrust start")?2:-1;
 if(type<0)return;
 for(unsigned h=0;h<2;h++)if(hands&(1u<<h))combat_forge_start53(a,(int)h+1,type);
}
static void combat_forge_cancel53(const PtrABI*a,int hand){
 if(hand<1||hand>2)return;ForgeActor49*s=forge_actor49(a,0);if(!s)return;unsigned h=hand==2;
 if(!s->swordActive[h]&&!s->swordVisible[h])return;
 if(s->type[h]>=3&&s->swordVisible[h]&&GetTickCount64()-s->swordStamp[h]<1650u)return;
 s->swordActive[h]=s->swordVisible[h]=0;s->serial[h]++;if(!s->serial[h])s->serial[h]=1;
 s->stamp=s->swordStamp[h]=GetTickCount64();
}
static void forge_sword_tick53(const PtrABI*a){
 ForgeActor49*s=forge_actor49(a,0);if(!s)return;
 ULONGLONG now=GetTickCount64();
 for(unsigned h=0;h<2;h++)if(s->swordVisible[h]&&now-s->swordStamp[h]>(s->type[h]>=3?1650u:1000u)){s->swordVisible[h]=0;s->serial[h]++;if(!s->serial[h])s->serial[h]=1;}
 if(!(s->swordActive[0]||s->swordActive[1]||s->swordVisible[0]||s->swordVisible[1]))return;
 int valid=BTWCombat_ActorAlive(a)&&ptr_draws_weapon(a);void*inv=actor_inventory(a);
 for(unsigned h=0;h<2;h++)if((s->swordActive[h]||s->swordVisible[h])&&s->type[h]!=7){
  PtrABI weapon;short wt=-1;const NativeString*id=0;
  if(!valid||(!forge_actor_level83(a,0)&&s->type[h]<3)||!slot_ptr(inv,h?SLOT_LEFT:SLOT_RIGHT,&weapon)||!weapon_info(&weapon,&wt,&id)||
     wt<0||(wt>8&&s->type[h]<3)||ns_prefix(id,"dwr_")||(s->swordWeapon[h]&&s->swordWeapon[h]!=(uintptr_t)weapon.mRef))
   combat_forge_cancel53(a,(int)h+1);
 }
}
#endif
