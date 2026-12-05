#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "../source/brutalcombat/BTWBrutalCombat.h"

typedef uint64_t ULONGLONG;
typedef struct {void *mRef,*mCell,*mContainerStore;} PtrABI;
typedef char NativeString;
typedef struct {float base,modified,currentModified,current;} ForgeStat49;
typedef unsigned char (*FinisherStatsFlag231)(const void *);
typedef unsigned char (*FinisherWorldFlag231)(void *,const PtrABI *);
typedef const ForgeStat49 *(*FinisherHealth231)(const void *);
typedef void (*FinisherHit231)(void *,const PtrABI *,float,unsigned char,const PtrABI *,
    const PtrABI *,const float *,unsigned char);

#define CC_UPPER_STATE_OFF 0x110u
#define CC_ATTACKING_OFF 0x1d0u
#define CC_PTR_OFF 8u
#define SLOT_RIGHT 16
#define ATTACK_TYPE 0x60u
#define RVA_WEAPON_VTABLE 0x7bd968u

typedef struct {short type; void *klass; int condition;} Weapon228;
typedef struct {
    unsigned char nativeFlags[0x1b4];
    unsigned char attack[0x110];
    ForgeStat49 fatigue;
    float position[6];
    unsigned local, shield;
    Weapon228 *weapon;
} Actor228;

static Actor228 player, npc;
static const PtrABI livePlayer={&player,(void *)1,0};
static unsigned char hostImage[1];
static unsigned char *gHost=hostImage;
static int controllerState[128]={[CC_UPPER_STATE_OFF/4]=3};
static void *gControllerRef=&player,*gPlayerController=controllerState,*gControllerAnim=controllerState;
static unsigned brutalGuardReplay225,forgeStatus49=1;
static unsigned gPrimaryAttack,gSecondaryAttack,gShieldHeld,gOffhandHeld,gMixedSpellHeld;
static unsigned finisherReady231=1,rights=1,gameplay=1,hitWear;
static void *bossWearOriginal84=hostImage;
static ULONGLONG clockMs;
static BtwBrutalSession225 session={13,24,35};

static int readable(const void *p,size_t n){return p&&n;}
static int brutal_game_thread225(void){return 1;}
static int combat_gameplay_input(void){return gameplay;}
static ULONGLONG GetTickCount64(void){return clockMs;}
static int live_ref_is_player(void *p){return p==&player;}
static int ptr_draws_weapon(const PtrABI *p){return p&&p->mRef;}
static void *actor_inventory(const PtrABI *p){return p->mRef;}
static void *player_inventory(void *p,PtrABI *out){*out=livePlayer;return p;}
static void *forge_stats49(const PtrABI *p){return p->mRef;}
static void *local_attack(const PtrABI *p){Actor228 *a=p->mRef;return a->local?a->attack:0;}
static int forge_same49(const PtrABI *a,const PtrABI *b){
    return a->mRef==b->mRef&&a->mCell==b->mCell&&a->mContainerStore==b->mContainerStore;
}
static int left_armor_info(void *inventory,const NativeString **id){(void)id;return ((Actor228 *)inventory)->shield;}
static int slot_ptr(void *inventory,int slot,PtrABI *out){
    Weapon228 *item=((Actor228 *)inventory)->weapon;
    if(slot!=SLOT_RIGHT||!item)return 0;
    *out=(PtrABI){item,0,inventory};return 1;
}
static int weapon_info(const PtrABI *p,short *type,const NativeString **id){
    (void)id;if(!p||!p->mRef)return 0;*type=((Weapon228 *)p->mRef)->type;return 1;
}
static int fake_condition(const void *klass,const PtrABI *p){(void)klass;return ((Weapon228 *)p->mRef)->condition;}
static const ForgeStat49 *forgeFatigue49(const void *s){return &((const Actor228 *)s)->fatigue;}
static void forgeSetFatigue49(void *s,const ForgeStat49 *f){((Actor228 *)s)->fatigue=*f;}
static void boss_wear84(float damage,unsigned char hit,PtrABI *w,const PtrABI *a){
    assert(damage>0.f&&hit&&w->mRef&&a->mRef==&player);
    ++hitWear;
}
static int BTWCombat_BrutalAvailable225(void){return 1;}
int BTWSkills_NativeCombatSession227(BtwBrutalSession225 *out){
    *out=rights?session:(BtwBrutalSession225){0};return rights;
}
int BTWSkills_NativeMovementSession228(BtwBrutalSession225 *out){return BTWSkills_NativeCombatSession227(out);}
static unsigned char *alloc_relay_near(unsigned char *at,void *hook){(void)at;(void)hook;return 0;}
static int patch_bytes(unsigned char *at,const void *bytes,size_t size){(void)at;(void)bytes;(void)size;return 0;}
static void VirtualFree(void *p,size_t size,unsigned type){(void)p;(void)size;(void)type;}

#include "../source/skills/parry_runtime228.h"
#include "../source/skills/movement_runtime228.h"

static void *fake_ref(const PtrABI *p){return p->mRef;}
static const float *fake_pos(const void *ref){return ((const Actor228 *)ref)->position;}
static unsigned char clear_flag(const void *s){(void)s;return 0;}
static void fake_set_block(void *s,unsigned char block){((Actor228 *)s)->nativeFlags[0x1af]=block;}

static int press(void)
{
    (void)parry_edge228(0);
    player.nativeFlags[0x1af]=0;
    return parry_aim228(&player,parry_edge228(1));
}

int main(void)
{
    (void)&parry_install228;
    (void)&movement_install228;
    parryNative228.refData=fake_ref;
    parryNative228.position=fake_pos;
    parryNative228.dead=parryNative228.down=parryNative228.recoil=parryNative228.paralyzed=clear_flag;
    parryNative228.condition=fake_condition;
    parryNative228.setBlock=fake_set_block;
    Weapon228 blade={0,0,30},replacement={1,0,20},incoming={8,0,40};
    PtrABI attacker={&npc,(void *)1,0},weapon={&incoming,0,&npc};
    const uintptr_t npcReturn=(uintptr_t)gHost+BTW_PARRY_NPC_RETURN;
    const uintptr_t projectileReturn=(uintptr_t)gHost+0x4110a9u;
    player.weapon=&blade;
    player.local=npc.local=1;
    player.fatigue.modified=player.fatigue.current=100.f;
    npc.position[1]=80.f;

    rights=0;assert(!press());rights=1;
    blade.condition=0;assert(!press());blade.condition=30;
    player.shield=1;assert(!press());player.shield=0;
    assert(press());
    assert(!parry_contact228(&attacker,&livePlayer,&weapon,50.f,projectileReturn));
    npc.local=0;
    assert(!parry_contact228(&attacker,&livePlayer,&weapon,50.f,npcReturn));
    npc.local=1;
    npc.position[1]=-80.f;
    assert(!parry_contact228(&attacker,&livePlayer,&weapon,50.f,npcReturn));
    npc.position[1]=80.f;
    assert(parry_contact228(&attacker,&livePlayer,&weapon,50.f,npcReturn));
    assert(player.fatigue.current==92.f&&npc.attack[BTW_PARRY_ATTACK_BLOCK]&&hitWear==1);
    assert(!parry_contact228(&attacker,&livePlayer,&weapon,50.f,npcReturn));
    assert(parry_aim228(&player,parry_edge228(1))&&!parry228.deadline);

    assert(press());
    player.weapon=&replacement;
    assert(!parry_contact228(&attacker,&livePlayer,&weapon,50.f,npcReturn));
    player.weapon=&blade;
    assert(!parry_contact228(&attacker,&livePlayer,&weapon,50.f,npcReturn));
    assert(press());
    clockMs+=BTW_PARRY_WINDOW_MS;
    assert(!parry_contact228(&attacker,&livePlayer,&weapon,50.f,npcReturn));
    assert(press());
    ++session.epoch;
    assert(!parry_contact228(&attacker,&livePlayer,&weapon,50.f,npcReturn));
    assert(press());
    player.fatigue.current=1.f;
    assert(!parry_contact228(&attacker,&livePlayer,&weapon,50.f,npcReturn));
    assert(player.fatigue.current==1.f&&hitWear==1);

    moveFrame228.session=session;
    assert(!move_gesture228(&livePlayer,0.f,1));
    assert(!move_gesture228(&livePlayer,1.f,1));
    assert(!move_gesture228(&livePlayer,0.f,1));
    clockMs+=200;
    assert(move_gesture228(&livePlayer,1.f,1));
    assert(!move_gesture228(&livePlayer,1.f,0));
    assert(!move_gesture228(&livePlayer,1.f,1));
    assert(!move_gesture228(&livePlayer,0.f,1));
    assert(!move_gesture228(&livePlayer,1.f,1));
    assert(!move_gesture228(&livePlayer,0.f,1));
    clockMs+=330;
    assert(!move_gesture228(&livePlayer,1.f,1));
    puts("PASS ClassicGrid parry routing, ownership, replay, wear and sprint gesture");
    return 0;
}
