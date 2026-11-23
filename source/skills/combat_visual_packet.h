#ifndef BTW_COMBAT_VISUAL_PACKET_H
#define BTW_COMBAT_VISUAL_PACKET_H
/* Cosmetic CB5 packets never borrow gameplay flags from the shared Attack.
   send() serializes synchronously, after which every original byte (including
   owned strings and shouldSend) is restored.  No string destructor runs on
   the temporary, stack-backed descriptor. */
extern int BTWSkills_EntitySend107(const void*,int,const char*);
static int combat_send_visual(const PtrABI *actor,int hand,int paired,const char *kind,const char *itemId){
 if(actor&&BTWSkills_EntitySend107(actor,hand,kind))return 1;
 if(!gNetReady||!actor||!kind||!itemId||!itemId[0]||strlen(itemId)>255)return 0;
 unsigned char *attack=local_attack(actor);if(!attack)return 0;
 char descriptor[336];_snprintf(descriptor,sizeof(descriptor),"cb5:%c:%s:%s",
  paired?(hand==2?'l':'r'):(hand==2?'L':'R'),kind,itemId);descriptor[sizeof(descriptor)-1]=0;
 CombatTag tag;if(combat_parse_tag(descriptor,&tag)!=1)return 0;
 unsigned char saved[ATTACK_SIZE];memcpy(saved,attack,sizeof(saved));memset(attack,0,ATTACK_SIZE);
 /* Exact MSVC Attack string members, verified against processAttack's
    destructor tail at 4111d1..4111ff in the supported EXE. */
 static const unsigned strings[]={0x08u,0x30u,0x68u,0x88u,0xa8u};
 for(unsigned i=0;i<5;i++)ns_make_sso((NativeString*)(attack+strings[i]),"");
 ns_borrow_c((NativeString*)(attack+ATTACK_ANIM),descriptor);
 attack[ATTACK_TYPE]=0;attack[ATTACK_SEND]=1;
 int ok=flush_attack_packet(actor);memcpy(attack,saved,sizeof(saved));return ok;
}
static void combat_destroy_attack_copy(void *attack){
 static const unsigned strings[]={0xa8u,0x88u,0x68u,0x30u,0x08u};
 for(unsigned i=0;i<5;i++)ns_destroy((NativeString*)((char*)attack+strings[i]));
}
static int combat_visual_attack_clean(const void *attack){
 const unsigned char *a=(const unsigned char*)attack;
 /* PacketPlayerAttack only serializes damage/block/enchantment fields when
    isHit=true. Their previous values can legitimately remain in a dedicated
    player's shared receive object; validate only the fields on this wire. */
 return a&&a[ATTACK_TYPE]==0&&!a[ATTACK_HIT]&&!a[0x105u]&&!a[ATTACK_PRESSED];
}

/* PacketPlayerAttack deserializes into DedicatedPlayer::attack BEFORE our
   by-value processAttack hook. Keep a bounded VALUE snapshot of real packets
   so a cosmetic packet cannot replace the native controller's attack kind.
   String pointers in bytes[] are never copied back or dereferenced. */
#define COMBAT_ATTACK_SHADOW_CAP 128u
#define COMBAT_ATTACK_SHADOW_STRING_CAP 384u
typedef struct {
 uintptr_t ref,cell,store;ULONGLONG stamp;unsigned used;
 unsigned char bytes[ATTACK_SIZE];char strings[5][COMBAT_ATTACK_SHADOW_STRING_CAP];
} CombatAttackShadow;
static CombatAttackShadow gCombatAttackShadows[COMBAT_ATTACK_SHADOW_CAP];
static CombatAttackShadow *combat_attack_shadow_slot(const PtrABI *actor,int create){
 if(!actor||!actor->mRef)return 0;CombatAttackShadow *freeSlot=0,*oldest=&gCombatAttackShadows[0];
 for(unsigned i=0;i<COMBAT_ATTACK_SHADOW_CAP;i++){
  CombatAttackShadow *s=&gCombatAttackShadows[i];
  if(s->used&&s->ref==(uintptr_t)actor->mRef&&s->cell==(uintptr_t)actor->mCell&&s->store==(uintptr_t)actor->mContainerStore)return s;
  if(!s->used&&!freeSlot)freeSlot=s;if(s->stamp<oldest->stamp)oldest=s;
 }
 if(!create)return 0;if(!freeSlot)freeSlot=oldest;memset(freeSlot,0,sizeof(*freeSlot));
 freeSlot->ref=(uintptr_t)actor->mRef;freeSlot->cell=(uintptr_t)actor->mCell;freeSlot->store=(uintptr_t)actor->mContainerStore;
 freeSlot->used=1;return freeSlot;
}
static void combat_attack_shadow_capture(const PtrABI *actor,const void *attack){
 static const unsigned offsets[]={0x08u,0x30u,0x68u,0x88u,0xa8u};
 const char *text[5];size_t length[5];if(!readable(attack,ATTACK_SIZE))return;
 for(unsigned i=0;i<5;i++){
  const NativeString *str=(const NativeString*)((const char*)attack+offsets[i]);text[i]=ns_data(str);length[i]=str->size;
  if(!text[i]||length[i]>=COMBAT_ATTACK_SHADOW_STRING_CAP)return;
 }
 CombatAttackShadow *s=combat_attack_shadow_slot(actor,1);if(!s)return;
 memcpy(s->bytes,attack,ATTACK_SIZE);
 for(unsigned i=0;i<5;i++)memcpy(s->strings[i],text[i],length[i]+1);
 s->stamp=GetTickCount64();
}
#ifndef COMBAT_DEDICATED_ATTACK
static void *combat_dedicated_attack(const PtrABI *actor){
 void *a=((void*(*)(const PtrABI*))(gHost+0x40f260u))(actor);return readable(a,ATTACK_SIZE)?a:0;
}
#define COMBAT_DEDICATED_ATTACK combat_dedicated_attack
#endif
static void combat_attack_shadow_restore(const PtrABI *actor,const void *copy){
 unsigned char *shared=COMBAT_DEDICATED_ATTACK(actor);if(!shared||shared==copy)return;
 CombatAttackShadow *s=combat_attack_shadow_slot(actor,0);
 if(!s||GetTickCount64()-s->stamp>30000u){
  shared[ATTACK_TYPE]=0;shared[ATTACK_PRESSED]=shared[ATTACK_HIT]=shared[0x105u]=0;
  ns_assign((NativeString*)(shared+ATTACK_ANIM),"chop");return;
 }
 static const unsigned offsets[]={0x08u,0x30u,0x68u,0x88u,0xa8u};
 unsigned at=0;
 for(unsigned i=0;i<5;i++){
  if(offsets[i]>at)memcpy(shared+at,s->bytes+at,offsets[i]-at);
  ns_assign((NativeString*)(shared+offsets[i]),s->strings[i]);at=offsets[i]+sizeof(NativeString);
 }
 memcpy(shared+at,s->bytes+at,ATTACK_SIZE-at);
}
#endif
