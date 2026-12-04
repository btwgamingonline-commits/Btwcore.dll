#ifndef BTW_SHIELD_DAMAGE68_H
#define BTW_SHIELD_DAMAGE68_H
/* Include after combat_forge_runtime49.h. Only actual local shield input can
 * opt into protection. Native block retains facing/readiness, shield wear,
 * fatigue and state. This is not a generic setHealth clamp. */
#ifndef SHIELD_NPC_DEFEND85
#define SHIELD_NPC_DEFEND85(v,a,d,w,out) 0
#define SHIELD_NPC_EQUIPPED85(v,w,inv) 0
#define SHIELD_NPC_READY85(v) 0
#define SHIELD_NPC_MAGIC85(v,a,e,m,l,out) 0
#endif
#define SHIELD_PACKET_DEPTH68 8u
typedef struct{PtrABI attacker,victim,source;float damage;DWORD thread;unsigned seen,blocked;}ShieldReceipt68;
static ShieldReceipt68 shieldReceipt68,shieldReceiptStack68[SHIELD_PACKET_DEPTH68];
static unsigned shieldPacketDepth68,shieldPacketOverflow68,shieldCalling68;
static void shield_packet_begin68(void){
 if(GetCurrentThreadId()!=gGameplayThread)return;
 if(shieldPacketDepth68>=SHIELD_PACKET_DEPTH68){shieldPacketOverflow68++;return;}
 shieldReceiptStack68[shieldPacketDepth68++]=shieldReceipt68;memset(&shieldReceipt68,0,sizeof(shieldReceipt68));
}
static void shield_packet_end68(void){
 if(GetCurrentThreadId()!=gGameplayThread)return;
 if(shieldPacketOverflow68){shieldPacketOverflow68--;return;}
 if(!shieldPacketDepth68){memset(&shieldReceipt68,0,sizeof(shieldReceipt68));return;}
 shieldReceipt68=shieldReceiptStack68[--shieldPacketDepth68];
}
static int shield_ptr_equal68(const PtrABI*a,const PtrABI*b){
 return a&&b&&a->mRef==b->mRef&&a->mCell==b->mCell&&a->mContainerStore==b->mContainerStore;
}
static int shield_damage_finite68(float damage){return damage>0.f&&damage<1.e30f;}
/* A receipt is valid for one exact processAttack call, including its failure.
 * Consuming it before inspecting inventory protects the hit that broke a
 * shield, without accidentally protecting the next hit after unequip. */
static void shield_note_native_block68(const PtrABI*a,const PtrABI*b,const PtrABI*w,float damage,unsigned blocked){
 if(!shieldPacketDepth68||shieldPacketOverflow68||GetCurrentThreadId()!=gGameplayThread)return;
 memset(&shieldReceipt68,0,sizeof(shieldReceipt68));
 if(!readable(a,sizeof(*a))||!readable(b,sizeof(*b))||!readable(w,sizeof(*w))||!shield_damage_finite68(damage))return;
 PtrABI local;
 if(!gInstalled||!gEnableShieldBlock||!gShieldHeld||!gLocalPlayer||
    !player_inventory(gLocalPlayer,&local)||!shield_ptr_equal68(b,&local))return;
 shieldReceipt68.attacker=*a;shieldReceipt68.victim=*b;shieldReceipt68.source=*w;
 shieldReceipt68.damage=damage;shieldReceipt68.thread=GetCurrentThreadId();
 shieldReceipt68.seen=1;shieldReceipt68.blocked=blocked!=0;
}
static int shield_actor68(const PtrABI*p,int alive){
 if(!readable(p,sizeof(*p))||!p->mRef||p->mContainerStore||!readable(p->mRef,16))return 0;
 void*cl=*(void**)((char*)p->mRef+8);if(!readable(cl,8))return 0;
 void*vt=*(void**)cl;
 if(vt!=(void*)(gHost+0x7bd2c0u)&&vt!=(void*)(gHost+0x7bcd40u))return 0;
 if(!alive)return 1;
 void*stats=((void*(*)(void*,const PtrABI*))(*(void***)cl)[6])(cl,p);
 return readable(stats,0x74u)&&*(float*)((char*)stats+0x70u)>0.f;
}
static int shield_local_shield68(const PtrABI*v,PtrABI*out,void**inventory){
 if(!gInstalled||!gHost||!gEnableShieldBlock||!gShieldHeld||!gLocalPlayer||
    GetCurrentThreadId()!=gGameplayThread||!shield_actor68(v,1)||!player_shield_block_ready(gLocalPlayer))return 0;
 PtrABI local,shield;void*inv=player_inventory(gLocalPlayer,&local);
 if(!inv||!shield_ptr_equal68(v,&local)||!ptr_draws_weapon(v)||!left_armor_info(inv,0)||
    !slot_ptr(inv,SLOT_LEFT,&shield)||!readable(shield.mRef,16))return 0;
 void*cl=*(void**)((char*)shield.mRef+8);if(!readable(cl,8))return 0;
 void**vt=*(void***)cl;
 if(!readable(vt,13u*sizeof(void*))||vt[12]!=(void*)(gHost+0x447e10u))return 0;
 /* Class::getItemHealth resolves the default charge -1 to base health. */
 if(((int(*)(void*,const PtrABI*))vt[12])(cl,&shield)<=0)return 0;
 if(out)*out=shield;if(inventory)*inventory=inv;return 1;
}
static int shield_local_ready68(const PtrABI*v){return shield_local_shield68(v,0,0);}

float BTWCombat_DefendHit68(const void*victim,const void*attacker,float damage,const void*source){
 const PtrABI*v=(const PtrABI*)victim,*a=(const PtrABI*)attacker;
 PtrABI empty={0};const PtrABI*w=source?(const PtrABI*)source:&empty;
 if(!shield_damage_finite68(damage)||GetCurrentThreadId()!=gGameplayThread||
    !readable(v,sizeof(*v))||!readable(a,sizeof(*a))||!readable(w,sizeof(*w)))return damage;
 float npc85=damage;if(SHIELD_NPC_DEFEND85(v,a,damage,w,&npc85))return npc85;
 if(shieldPacketDepth68&&!shieldPacketOverflow68&&shieldReceipt68.seen&&
    shieldReceipt68.thread==GetCurrentThreadId()&&shieldReceipt68.damage==damage&&
    shield_ptr_equal68(v,&shieldReceipt68.victim)&&shield_ptr_equal68(a,&shieldReceipt68.attacker)&&
    shield_ptr_equal68(w,&shieldReceipt68.source)){
  unsigned blocked=shieldReceipt68.blocked;shieldReceipt68.seen=0;return blocked?0.f:damage;
 }
 if(shieldCalling68||!forgeBlock49||!shield_local_ready68(v)||!shield_actor68(a,0)||shield_ptr_equal68(a,v))return damage;
 BrutalDefense225 brutalDefense225={0};
 brutal_defense_begin225(&brutalDefense225,a,v,w,damage);
 shieldCalling68=1;unsigned blocked=forgeBlock49(a,v,w,damage,1.f);shieldCalling68=0;
 brutal_defense_finish225(&brutalDefense225,blocked);
 return blocked?0.f:damage;
}

/* Actual post-resistance/frame-scaled damage retains fractional wear. Fixed
 * storage prevents per-frame scene allocations and per-tick memory growth. */
typedef struct{uintptr_t actor,cell,shield;double fraction;unsigned serial;}ShieldWear68;
#define SHIELD_WEAR_CAP68 64u
static ShieldWear68 shieldWear68[SHIELD_WEAR_CAP68];
static unsigned shieldWearSerial68;
static ShieldWear68*shield_wear_slot68(const PtrABI*v,const PtrABI*w){
 ShieldWear68*slot=0,*old=&shieldWear68[0];
 for(unsigned i=0;i<SHIELD_WEAR_CAP68;i++){
  ShieldWear68*s=shieldWear68+i;
  if(s->actor==(uintptr_t)v->mRef&&s->cell==(uintptr_t)v->mCell&&s->shield==(uintptr_t)w->mRef){s->serial=++shieldWearSerial68;return s;}
  if(!s->actor&&!slot)slot=s;if(s->serial<old->serial)old=s;
 }
 if(!slot)slot=old;memset(slot,0,sizeof(*slot));slot->actor=(uintptr_t)v->mRef;
 slot->cell=(uintptr_t)v->mCell;slot->shield=(uintptr_t)w->mRef;slot->serial=++shieldWearSerial68;return slot;
}
static int shield_effect_health68(int effect){return effect==14||effect==15||effect==16||effect==23||effect==27||effect==86;}
int BTWCombat_ShieldEffectReady68(const void*victim){
 const PtrABI*v=(const PtrABI*)victim;if(SHIELD_NPC_READY85(v))return 1;if(!shield_local_ready68(v))return 0;
 void*cl=*(void**)((char*)v->mRef+8);
 void*stats=((void*(*)(void*,const PtrABI*))(*(void***)cl)[6])(cl,v);
 return !((unsigned char(*)(const void*))(gHost+0x367c70u))(stats)&&
        !((unsigned char(*)(const void*))(gHost+0x367c60u))(stats)&&
        !((unsigned char(*)(const void*))(gHost+0x367df0u))(stats);
}
static int shield_apply_wear68(const PtrABI*v,double damage){
 if(!(damage>0.&&damage<1.e40))return 0;
 PtrABI shield;void*inv=0;
 if(!SHIELD_NPC_EQUIPPED85(v,&shield,&inv)&&(!BTWCombat_ShieldEffectReady68(v)||!shield_local_shield68(v,&shield,&inv)))return 0;
 void*cl=*(void**)((char*)shield.mRef+8);
 int health=((int(*)(void*,const PtrABI*))(*(void***)cl)[12])(cl,&shield);if(health<=0)return 0;
 float term=((float(*)(const PtrABI*))(gHost+0x39b900u))(v);if(!(term>=0.f&&term<=1.f))return 0;
 double loss=damage*(double)(1.f-.8f*term);
 int debit;
 if(durabilityReady191)debit=durability_item191(&shield,loss,health);
 else{
  ShieldWear68*s=shield_wear_slot68(v,&shield);
  double amount=s->fraction+loss;
  debit=amount>=(double)health?health:(int)amount;
  s->fraction=debit>=health?0.:amount-(double)debit;
 }
 if(debit>0){
  void*cell=((void*(*)(const PtrABI*))(gHost+0x28f4b0u))(&shield);
  ((void(*)(void*,int))(gHost+0x300d00u))(cell,health-debit);
  if(debit>=health){unsigned char out[0x100]={0};
   ((void*(*)(void*,void*,const PtrABI*,const PtrABI*))(gHost+0x2ab700u))(inv,out,&shield,v);
  }
 }
 return 1;
}
int BTWCombat_BlockEffectTick68(const void*victim,const void*effectKey,float magnitude){
 if(!shield_damage_finite68(magnitude)||!readable(effectKey,8)||!shield_effect_health68(*(const int*)effectKey))return 0;
 if(!BTWCombat_ShieldEffectReady68(victim))return 0;
 return shield_apply_wear68((const PtrABI*)victim,(double)magnitude);
}

/* A shield broken by the first effect still protects the remainder of that
 * exact cast. A subsequent cast receives a fresh live-inventory check. */
typedef struct{PtrABI victim;DWORD thread;unsigned active,eligible,blocked;}ShieldMagicContext68;
#define SHIELD_MAGIC_DEPTH68 8u
static ShieldMagicContext68 shieldMagicContexts68[SHIELD_MAGIC_DEPTH68];
static unsigned shieldMagicDepth68;
unsigned BTWCombat_ShieldMagicEnter68(const void*victim){
 if(!gGameplayThread||GetCurrentThreadId()!=gGameplayThread)return 0;
 unsigned token=++shieldMagicDepth68;if(token>SHIELD_MAGIC_DEPTH68)return token;
 ShieldMagicContext68*s=shieldMagicContexts68+token-1;memset(s,0,sizeof(*s));
 if(readable(victim,sizeof(PtrABI))){s->victim=*(const PtrABI*)victim;s->active=1;
  s->thread=GetCurrentThreadId();s->eligible=BTWCombat_ShieldEffectReady68(victim)!=0;}
 return token;
}
void BTWCombat_ShieldMagicLeave68(unsigned token){
 if(!token||GetCurrentThreadId()!=gGameplayThread)return;
 if(token==shieldMagicDepth68){
  if(token<=SHIELD_MAGIC_DEPTH68)memset(shieldMagicContexts68+token-1,0,sizeof(ShieldMagicContext68));
  --shieldMagicDepth68;
 }else{shieldMagicDepth68=0;memset(shieldMagicContexts68,0,sizeof(shieldMagicContexts68));}
}
typedef struct __attribute__((packed)){short id;signed char skill,attribute;int range,area,duration,minimum,maximum;}ShieldMagicEnam68;
_Static_assert(sizeof(ShieldMagicEnam68)==24,"native ENAM ABI");
float BTWCombat_DodgeMagnitude77(const void*,const void*,float);
float BTWCombat_FilterMagicMagnitude68(const void*victim,const void*caster,const void*effect,float magnitude){
 magnitude=BTWCombat_DodgeMagnitude77(victim,effect,magnitude);
 (void)caster;const PtrABI*v=(const PtrABI*)victim;const ShieldMagicEnam68*e=(const ShieldMagicEnam68*)effect;
 if(GetCurrentThreadId()!=gGameplayThread||!shield_damage_finite68(magnitude)||
    !readable(v,sizeof(*v))||!readable(e,sizeof(*e))||
    (e->id!=18&&e->id!=135&&!shield_effect_health68(e->id))||shieldMagicDepth68>SHIELD_MAGIC_DEPTH68)return magnitude;
 ShieldMagicContext68*s=shieldMagicDepth68?shieldMagicContexts68+shieldMagicDepth68-1:0;
 int scoped=s&&s->active&&s->thread==GetCurrentThreadId()&&shield_ptr_equal68(v,&s->victim);
 int eligible=scoped&&s->eligible,latched=scoped&&s->blocked;
 float npc85=magnitude;if(SHIELD_NPC_MAGIC85(v,(const PtrABI*)caster,e,magnitude,latched,&npc85)){if(scoped&&npc85==0.f)s->blocked=1;return npc85;}
 if(!eligible&&!latched&&!BTWCombat_ShieldEffectReady68(v))return magnitude;
 if(e->id!=18){
  double total=(double)magnitude*(double)(e->duration>0?e->duration:1);
  if(!shield_apply_wear68(v,total)&&!eligible&&!latched)return magnitude;
 }
 /* DrainHealth18 changes max HP, not damage; do not invent shield HP wear.
    Absorb86 is zeroed BEFORE native linked caster healing is constructed. */
 if(scoped)s->blocked=1;return 0.f;
}

extern void BTWCombat_ShieldMagnitudeThunk68(void);
static unsigned shieldMagnitudeInstalled68;
static int shield_install68(void){
 if(shieldMagnitudeInstalled68)return 1;
 static const unsigned char multiply[]={0xf3,0x0f,0x59,0xf7},replay[]={0x49,0x8b,0x0f,0x48,0x85,0xc9};
 unsigned char*site=gHost+0x39593du;
 if(!readable(gHost+0x395939u,10)||memcmp(gHost+0x395939u,multiply,4)||memcmp(site,replay,6))return 0;
 unsigned char*relay=alloc_relay_near(site,(void*)BTWCombat_ShieldMagnitudeThunk68);if(!relay)return 0;
 intptr_t distance=(intptr_t)relay-(intptr_t)(site+5);
 if(distance<(-2147483647LL-1LL)||distance>2147483647LL){VirtualFree(relay,0,0x8000u);return 0;}
 DWORD old=0;if(!VirtualProtect(relay,0x1000,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,0x8000u);return 0;}
 unsigned char replacement[]={0xe8,0,0,0,0,0x90};int32_t relative=(int32_t)distance;memcpy(replacement+1,&relative,4);
 if(!patch_bytes(site,replacement,6)){VirtualFree(relay,0,0x8000u);return 0;}
 shieldMagnitudeInstalled68=1;return 1;
}
#endif
