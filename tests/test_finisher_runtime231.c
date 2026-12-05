#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../source/brutalcombat/BTWBrutalCombat.h"

typedef struct {void *mRef,*mCell,*mContainerStore;} PtrABI;
typedef struct {float base,modified,currentModified,current;} ForgeStat49;
typedef struct {
    ForgeStat49 health,fatigue;
    unsigned dead,down,paralyzed,essential,ground,swim,fly,animated,hostile,local,player;
} Actor231;
typedef struct {void *unused,*klass; Actor231 *stats;} Ref231;

static unsigned char *gHost;
static int hasGrant=1;
static BtwBrutalSession225 currentSession={42,11,21};
static int readable(const void *ptr,size_t size){return ptr&&size;}
static int brutal_game_thread225(void){return 1;}
static int live_ref_is_player(void *ref){return ((Ref231 *)ref)->stats->player;}
static void *forge_stats49(const PtrABI *ptr){return ((Ref231 *)ptr->mRef)->stats;}
static void *local_attack(const PtrABI *ptr){
    Actor231 *actor=forge_stats49(ptr);
    return actor->local?actor:0;
}
static int forge_same49(const PtrABI *a,const PtrABI *b){
    return a&&b&&a->mRef==b->mRef&&a->mCell==b->mCell&&a->mContainerStore==b->mContainerStore;
}
static const ForgeStat49 *fake_fatigue(const void *stats){return &((const Actor231 *)stats)->fatigue;}
static const ForgeStat49 *(*forgeFatigue49)(const void *)=fake_fatigue;
static int weapon_info(const PtrABI *weapon,short *type,void *name){
    (void)name;
    if(!weapon||!weapon->mRef)return 0;
    *type=*(short *)weapon->mRef;
    return 1;
}
static unsigned char *alloc_relay_near(unsigned char *site,void *hook){(void)site;(void)hook;return 0;}
static int patch_bytes(void *at,const void *data,size_t size){(void)at;(void)data;(void)size;return 0;}
static int VirtualFree(void *where,size_t size,unsigned type){(void)where;(void)size;(void)type;return 0;}
int BTWSkills_NativeFinisherSession231(BtwBrutalSession225 *session){
    *session=hasGrant?currentSession:(BtwBrutalSession225){0};
    return hasGrant;
}
#include "../source/skills/finisher_runtime231.h"

static const ForgeStat49 *fake_health(const void *stats){return &((const Actor231 *)stats)->health;}
static void *fake_sequence(void *stats){return stats;}
static unsigned char fake_fighting(const void *seq,const PtrABI *actor){return actor&&((const Actor231 *)seq)->hostile;}
static unsigned char fake_dead(const void *stats){return ((const Actor231 *)stats)->dead;}
static unsigned char fake_down(const void *stats){return ((const Actor231 *)stats)->down;}
static unsigned char fake_paralyzed(const void *stats){return ((const Actor231 *)stats)->paralyzed;}
static unsigned char fake_essential(void *unused,const PtrABI *actor){(void)unused;return ((Actor231 *)forge_stats49(actor))->essential;}
static unsigned char fake_ground(void *unused,const PtrABI *actor){(void)unused;return ((Actor231 *)forge_stats49(actor))->ground;}
static unsigned char fake_swim(void *unused,const PtrABI *actor){(void)unused;return ((Actor231 *)forge_stats49(actor))->swim;}
static unsigned char fake_fly(void *unused,const PtrABI *actor){(void)unused;return ((Actor231 *)forge_stats49(actor))->fly;}
static void *fake_animation(void *unused,const PtrABI *actor){
    (void)unused;
    Actor231 *stats=forge_stats49(actor);
    return stats->animated?stats:0;
}
static float armorFactor=.5f;
static unsigned scales,hitCount;
static float fake_scale(float damage,const PtrABI *attacker,const PtrABI *victim){
    assert(attacker&&victim);
    ++scales;
    return damage*armorFactor;
}

static float primary,repeat,nested;
static int revokeOnContact,checkNested,changeOwner;
static void fake_dispatch(FinisherHit231 fn,void *self,const PtrABI *victim,float damage,
    unsigned char health,const PtrABI *weapon,const PtrABI *attacker,const float *position,
    unsigned char success)
{
    (void)fn;(void)self;(void)weapon;(void)position;
    ++hitCount;
    if(revokeOnContact)++currentSession.epoch;
    if(changeOwner)((Actor231 *)forge_stats49(victim))->local=0;
    if(!health||!success)return;
    if(checkNested){
        FinisherContact231 *before=finisherContact231;
        checkNested=0;
        finisher_invoke231(fake_dispatch,0,(uintptr_t)gHost+BTW_FINISHER_MELEE_RETURN,
            0,victim,damage,health,weapon,attacker,0,1);
        nested=primary;
        assert(finisherContact231==before);
    }
    primary=finisher_scale231(damage,attacker,victim);
    repeat=finisher_scale231(damage,attacker,victim);
}

static void invoke(const PtrABI *victim,const PtrABI *attacker,const PtrABI *weapon,
    unsigned caller,unsigned success,float expected)
{
    primary=repeat=-1;
    finisher_invoke231(fake_dispatch,0,(uintptr_t)gHost+caller,0,
        victim,200.f,1,weapon,attacker,0,(unsigned char)success);
    assert(finisherContact231==0);
    assert(primary==expected&&repeat==(success?200.f*armorFactor:-1.f));
}

int main(void)
{
    gHost=calloc(1,0x990000);
    assert(gHost&&!finisher_install231());
    void *npcVtable=gHost+BTW_FINISHER_NPC_VTABLE;
    void *worldVtable=gHost+0x7b7268u,*world=&worldVtable,*environment=&world;
    memcpy(gHost+0x98a010u,&environment,sizeof(environment));
    finisherNative231.scale=fake_scale;
    finisherNative231.health=fake_health;
    finisherNative231.sequence=fake_sequence;
    finisherNative231.fighting=fake_fighting;
    finisherNative231.dead=fake_dead;
    finisherNative231.down=fake_down;
    finisherNative231.paralyzed=fake_paralyzed;
    finisherNative231.essential=fake_essential;
    finisherNative231.ground=fake_ground;
    finisherNative231.swim=fake_swim;
    finisherNative231.fly=fake_fly;
    finisherNative231.animation=fake_animation;
    finisherReady231=1;

    Actor231 attackerStats={.fatigue={1000,1000,0,200},.ground=1,.animated=1,.local=1,.player=1};
    Actor231 victimStats={.health={1000,1000,0,150},.down=1,.ground=1,.animated=1,.hostile=1,.local=1};
    Ref231 attackerRef={0,&npcVtable,&attackerStats},victimRef={0,&npcVtable,&victimStats};
    int cell=1,other=2;
    short weaponType=1;
    PtrABI attacker={&attackerRef,&cell,0},victim={&victimRef,&cell,0},weapon={&weaponType,0,0};
    invoke(&victim,&attacker,&weapon,BTW_FINISHER_MELEE_RETURN,1,150.f);
    invoke(&victim,&attacker,&weapon,BTW_FINISHER_MELEE_RETURN,0,-1.f);
    invoke(&victim,&attacker,&weapon,BTW_FINISHER_MELEE_RETURN+1,1,100.f);
    weaponType=10;invoke(&victim,&attacker,&weapon,BTW_FINISHER_MELEE_RETURN,1,100.f);weaponType=1;
    armorFactor=.25f;invoke(&victim,&attacker,&weapon,BTW_FINISHER_MELEE_RETURN,1,50.f);armorFactor=.5f;
    hasGrant=0;invoke(&victim,&attacker,&weapon,BTW_FINISHER_MELEE_RETURN,1,100.f);hasGrant=1;
    victimStats.essential=1;invoke(&victim,&attacker,&weapon,BTW_FINISHER_MELEE_RETURN,1,100.f);victimStats.essential=0;
    victimStats.down=0;invoke(&victim,&attacker,&weapon,BTW_FINISHER_MELEE_RETURN,1,100.f);victimStats.down=1;
    victimStats.swim=1;invoke(&victim,&attacker,&weapon,BTW_FINISHER_MELEE_RETURN,1,100.f);victimStats.swim=0;
    victimStats.hostile=0;invoke(&victim,&attacker,&weapon,BTW_FINISHER_MELEE_RETURN,1,100.f);victimStats.hostile=1;
    victimStats.player=1;invoke(&victim,&attacker,&weapon,BTW_FINISHER_MELEE_RETURN,1,100.f);victimStats.player=0;
    victim.mCell=&other;invoke(&victim,&attacker,&weapon,BTW_FINISHER_MELEE_RETURN,1,100.f);victim.mCell=&cell;
    changeOwner=1;invoke(&victim,&attacker,&weapon,BTW_FINISHER_MELEE_RETURN,1,100.f);changeOwner=0;victimStats.local=1;
    revokeOnContact=1;invoke(&victim,&attacker,&weapon,BTW_FINISHER_MELEE_RETURN,1,100.f);revokeOnContact=0;
    checkNested=1;invoke(&victim,&attacker,&weapon,BTW_FINISHER_MELEE_RETURN,1,150.f);assert(nested==100.f);
    assert(hitCount==16&&scales==30);
    puts("PASS ClassicGrid finisher: post-armor damage, one application, scope, session, authority and NPC eligibility");
    free(gHost);
    return 0;
}
