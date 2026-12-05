#ifndef BTW_FINISHER_RUNTIME231_H
#define BTW_FINISHER_RUNTIME231_H

/* The deployed ClassicGrid's successful Npc::hit -> Npc::onHit path.
 * Adjust the result of that onHit's post-armor scaleDamage call. Both the
 * native health change and its ObjectHit notification use the same result. */
#define BTW_FINISHER_MELEE_RETURN 0x33e21du
#define BTW_FINISHER_SCALE_CALL 0x33ed4au
#define BTW_FINISHER_SCALE_DAMAGE 0x3a1220u
#define BTW_FINISHER_NPC_VTABLE 0x7bd2c0u

int BTWSkills_NativeFinisherSession231(BtwBrutalSession225 *);

typedef float (*FinisherScale231)(float,const PtrABI *,const PtrABI *);
typedef void (*FinisherHit231)(void *,const PtrABI *,float,unsigned char,
    const PtrABI *,const PtrABI *,const float *,unsigned char);
typedef void (*FinisherDispatch231)(FinisherHit231,void *,const PtrABI *,float,unsigned char,
    const PtrABI *,const PtrABI *,const float *,unsigned char);
typedef unsigned char (*FinisherStatsFlag231)(const void *);
typedef unsigned char (*FinisherWorldFlag231)(void *,const PtrABI *);
typedef const ForgeStat49 *(*FinisherHealth231)(const void *);
typedef void *(*FinisherAnimation231)(void *,const PtrABI *);
typedef void *(*FinisherSequence231)(void *);
typedef unsigned char (*FinisherFighting231)(const void *,const PtrABI *);

typedef struct {
    PtrABI attacker, victim;
    BtwBrutalSession225 session;
    void *attackerStats, *victimStats;
    unsigned eligible;
} FinisherContact231;

static struct {
    FinisherScale231 scale;
    FinisherHealth231 health;
    FinisherSequence231 sequence;
    FinisherFighting231 fighting;
    FinisherStatsFlag231 dead, down, paralyzed;
    FinisherWorldFlag231 essential, ground, swim, fly;
    FinisherAnimation231 animation;
} finisherNative231;
static FinisherContact231 *finisherContact231;
static int finisherReady231;

static void *finisher_npc_class231(const PtrABI *actor)
{
    if(!readable(actor,sizeof(*actor))||!actor->mCell||actor->mContainerStore||
       !readable(actor->mRef,16))return 0;
    void *klass=*(void **)((char *)actor->mRef+8);
    return readable(klass,sizeof(void *))&&*(void **)klass==gHost+BTW_FINISHER_NPC_VTABLE?klass:0;
}

static int finisher_grounded231(void *world,const PtrABI *actor)
{
    return finisherNative231.ground(world,actor)&&!finisherNative231.swim(world,actor)&&
       !finisherNative231.fly(world,actor)&&finisherNative231.animation(world,actor);
}

static int finisher_begin231(FinisherContact231 *contact,const PtrABI *victim,
    const PtrABI *attacker,const PtrABI *weapon)
{
    void *victimClass=finisher_npc_class231(victim);
    if(!victimClass||!finisher_npc_class231(attacker)||victim->mRef==attacker->mRef||
       victim->mCell!=attacker->mCell||live_ref_is_player(victim->mRef)||
       !local_attack(victim)||!local_attack(attacker))return 0;

    short type=-1;
    if(!weapon_info(weapon,&type,0)||type<0||type>8||
       !BTWSkills_NativeFinisherSession231(&contact->session))return 0;

    void *victimStats=forge_stats49(victim),*attackerStats=forge_stats49(attacker);
    if(!readable(victimStats,0x1acu)||!readable(attackerStats,0x1acu))return 0;
    const ForgeStat49 *health=finisherNative231.health(victimStats);
    if(!readable(health,sizeof(*health))||!(health->current>0.f&&health->current<=health->modified*.15f)||
       finisherNative231.dead(victimStats)||finisherNative231.dead(attackerStats)||
       !finisherNative231.down(victimStats)||finisherNative231.down(attackerStats)||
       finisherNative231.paralyzed(victimStats)||finisherNative231.paralyzed(attackerStats)||
       finisherNative231.essential(victimClass,victim))return 0;

    void *sequence=finisherNative231.sequence(victimStats);
    if(!readable(sequence,8)||!finisherNative231.fighting(sequence,attacker))return 0;

    void *env=*(void **)(gHost+0x98a010u);
    void *world=readable(env,sizeof(void *))?*(void **)env:0;
    if(!readable(world,sizeof(void *))||*(void **)world!=gHost+0x7b7268u||
       !finisher_grounded231(world,attacker)||!finisher_grounded231(world,victim))return 0;

    contact->attacker=*attacker;
    contact->victim=*victim;
    contact->attackerStats=attackerStats;
    contact->victimStats=victimStats;
    return 1;
}

static float finisher_scale231(float damage,const PtrABI *attacker,const PtrABI *victim)
{
    float resolved=finisherNative231.scale(damage,attacker,victim);
    if(!brutal_game_thread225())return resolved;
#ifdef FINISHER_SCALE44
    const float charged=FINISHER_SCALE44(attacker,victim,resolved);
    if(charged>resolved)return charged;
#endif
    FinisherContact231 *contact=finisherContact231;
    if(!contact||!contact->eligible||!forge_same49(attacker,&contact->attacker)||
       !forge_same49(victim,&contact->victim))return resolved;
    contact->eligible=0;
    BtwBrutalSession225 session={0};
    if(!BTWSkills_NativeFinisherSession231(&session)||
       !btw_brutal_session_equal225(session,contact->session)||
       !local_attack(attacker)||!local_attack(victim)||
       forge_stats49(attacker)!=contact->attackerStats||forge_stats49(victim)!=contact->victimStats||
       !finisherNative231.down(contact->victimStats))return resolved;

    const ForgeStat49 *health=finisherNative231.health(contact->victimStats);
    const ForgeStat49 *fatigue=forgeFatigue49(contact->attackerStats);
    if(!readable(health,sizeof(*health))||!readable(fatigue,sizeof(*fatigue)))return resolved;
    return btw_finisher_damage231(resolved,health->current,health->modified,
        fatigue->current,fatigue->modified);
}

static void finisher_invoke231(FinisherDispatch231 dispatch,FinisherHit231 original,
    uintptr_t caller,void *self,const PtrABI *victim,float damage,unsigned char health,
    const PtrABI *weapon,const PtrABI *attacker,const float *position,unsigned char success)
{
    if(!finisherReady231||!brutal_game_thread225()){
        dispatch(original,self,victim,damage,health,weapon,attacker,position,success);
        return;
    }
    FinisherContact231 *previous=finisherContact231, contact={0};
    if(!previous&&health&&success&&damage>0.f&&damage<1.e6f&&forgeFatigue49&&
       caller==(uintptr_t)gHost+BTW_FINISHER_MELEE_RETURN)
        contact.eligible=finisher_begin231(&contact,victim,attacker,weapon);
    finisherContact231=contact.eligible?&contact:0;
#ifdef _WIN32
    __try {
        dispatch(original,self,victim,damage,health,weapon,attacker,position,success);
    } __finally {
        finisherContact231=previous;
    }
#else
    dispatch(original,self,victim,damage,health,weapon,attacker,position,success);
    finisherContact231=previous;
#endif
}

static int finisher_install231(void)
{
    static const struct { unsigned rva; size_t size; const char *bytes; } entries[]={
        {BTW_FINISHER_MELEE_RETURN-6u,6,"\xff\x90\x80\x00\x00\x00"},
        {BTW_FINISHER_SCALE_CALL,11,"\xe8\xd1\x24\x06\x00\xf3\x0f\x11\x44\x24\x40"},
        {BTW_FINISHER_SCALE_DAMAGE,16,"\x48\x8b\xc4\x48\x89\x58\x08\x48\x89\x70\x10\x48\x89\x78\x18\x55"},
        {0x33e670u,16,"\x48\x83\xec\x28\x48\x8b\xca\xe8\x24\x7d\xd4\xff\x48\x8b\x88\x30"},
        {0x3677a0u,8,"\x48\x8d\x81\x78\x01\x00\x00\xc3"},
        {0x37ade0u,16,"\x48\x89\x5c\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xec\x40\x48"},
        {0x367c40u,5,"\x48\x8d\x41\x64\xc3"},
        {0x367dd0u,8,"\x0f\xb6\x81\xa0\x01\x00\x00\xc3"},
        {0x367c70u,8,"\x0f\xb6\x81\xab\x01\x00\x00\xc3"},
        {0x367df0u,19,"\x48\x83\xec\x28\x48\x81\xc1\x38\x01\x00\x00\xc7\x44\x24\x30\x2d\x00\x00\x00"},
        {0x26ef90u,12,"\x48\x8b\x89\x60\x0b\x00\x00\xe9\x44\x17\xdd\xff"},
        {0x26bf30u,16,"\x40\x53\x48\x83\xec\x40\x48\x8b\x0a\x48\x8b\xda\x48\x85\xc9\x74"},
        {0x26c1a0u,16,"\x48\x89\x5c\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xec\x40\x48"},
        {0x25f980u,16,"\x48\x89\x5c\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xec\x60\x48"}
    };
    for(unsigned i=0;i<sizeof(entries)/sizeof(entries[0]);++i){
        const unsigned char *at=gHost+entries[i].rva;
        if(!readable(at,entries[i].size)||memcmp(at,entries[i].bytes,entries[i].size))return 0;
    }
    if(!readable(gHost+0x98a010u,sizeof(void *)))return 0;
    unsigned char *site=gHost+BTW_FINISHER_SCALE_CALL;
    unsigned char *relay=alloc_relay_near(site,(void *)finisher_scale231);
    if(!relay)return 0;
    const int32_t delta=(int32_t)((intptr_t)relay-(intptr_t)(site+5));
    unsigned char call[5]={0xe8};
    memcpy(call+1,&delta,sizeof(delta));
    finisherNative231.scale=(FinisherScale231)(gHost+BTW_FINISHER_SCALE_DAMAGE);
    finisherNative231.health=(FinisherHealth231)(gHost+0x367c40u);
    finisherNative231.sequence=(FinisherSequence231)(gHost+0x3677a0u);
    finisherNative231.fighting=(FinisherFighting231)(gHost+0x37ade0u);
    finisherNative231.dead=(FinisherStatsFlag231)(gHost+0x367dd0u);
    finisherNative231.down=(FinisherStatsFlag231)(gHost+0x367c70u);
    finisherNative231.paralyzed=(FinisherStatsFlag231)(gHost+0x367df0u);
    finisherNative231.essential=(FinisherWorldFlag231)(gHost+0x33e670u);
    finisherNative231.ground=(FinisherWorldFlag231)(gHost+0x26c1a0u);
    finisherNative231.swim=(FinisherWorldFlag231)(gHost+0x26bf30u);
    finisherNative231.fly=(FinisherWorldFlag231)(gHost+0x26ef90u);
    finisherNative231.animation=(FinisherAnimation231)(gHost+0x25f980u);
    if(patch_bytes(site,call,sizeof(call))){
        finisherReady231=1;
        return 1;
    }
    VirtualFree(relay,0,0x8000u);
    return 0;
}

#endif
