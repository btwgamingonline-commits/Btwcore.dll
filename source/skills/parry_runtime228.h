#ifndef BTW_PARRY_RUNTIME228_H
#define BTW_PARRY_RUNTIME228_H

/* Weapon parry from the BTWEngine 228 combat policy. The existing native
 * block call owns both zeroing the hit and sending its block result. */
#define BTW_PARRY_CREATURE_RETURN 0x333da7u
#define BTW_PARRY_NPC_RETURN 0x33e139u
#define BTW_PARRY_ATTACK_BLOCK 0x106u
#define BTW_PARRY_WINDOW_MS 450u

int BTWSkills_NativeCombatSession227(BtwBrutalSession225 *);
double sin(double);
double cos(double);
double sqrt(double);

static struct {
    void *(*refData)(const PtrABI *);
    const float *(*position)(const void *);
    FinisherStatsFlag231 dead, down, recoil, paralyzed;
    int (*condition)(const void *,const PtrABI *);
    void (*setBlock)(void *,unsigned char);
} parryNative228;

static struct {
    PtrABI actor, weapon;
    BtwBrutalSession225 session;
    ULONGLONG deadline;
    unsigned held, reserved;
} parry228;

static void parry_cancel228(void)
{
    parry228.deadline=0;
}

static int parry_edge228(unsigned char down)
{
    if(!parryNative228.setBlock||!brutal_game_thread225()||brutalGuardReplay225)return 0;
    if(!down){
        memset(&parry228,0,sizeof(parry228));
        return 0;
    }
    if(parry228.held)return 0;
    parry228.held=1;
    return 1;
}

static int parry_weapon228(void *inventory,PtrABI *weapon)
{
    short type=-1;
    if(!inventory||left_armor_info(inventory,0)||!slot_ptr(inventory,SLOT_RIGHT,weapon)||
       !weapon_info(weapon,&type,0)||type<0||type>8)return 0;
    const void *klass=*(void *const *)((const char *)weapon->mRef+8);
    /* weapon_info has already confirmed that class and vtable. */
    return parryNative228.condition(klass,weapon)>0;
}

static void *parry_stats228(const PtrABI *actor)
{
    if(!actor->mCell||actor->mContainerStore||actor->mRef!=gControllerRef||
       !gControllerAnim||!live_ref_is_player(actor->mRef)||!ptr_draws_weapon(actor)||
       !readable(gPlayerController,CC_UPPER_STATE_OFF+sizeof(int))||
       *(const int *)((const char *)gPlayerController+CC_UPPER_STATE_OFF)!=3||
       gPrimaryAttack||gSecondaryAttack||gShieldHeld||gOffhandHeld||gMixedSpellHeld)return 0;
    void *stats=forge_stats49(actor);
    if(!readable(stats,0x1b0u)||parryNative228.dead(stats)||parryNative228.down(stats)||
       parryNative228.recoil(stats)||parryNative228.paralyzed(stats)||
       *((const unsigned char *)stats+0x1afu))return 0;
    return stats;
}

static int parry_aim228(void *player,int edge)
{
    if(!parryNative228.setBlock||!brutal_game_thread225()||brutalGuardReplay225)return 0;
    if(parry228.reserved)return 1;
    if(!edge||!BTWCombat_BrutalAvailable225())return 0;
    BtwBrutalSession225 session={0};
    if(!BTWSkills_NativeCombatSession227(&session))return 0;
    PtrABI actor={0},weapon={0};
    if(!parry_weapon228(player_inventory(player,&actor),&weapon)||!parry_stats228(&actor))return 0;
    parry228.actor=actor;
    parry228.weapon=weapon;
    parry228.session=session;
    parry228.deadline=GetTickCount64()+BTW_PARRY_WINDOW_MS;
    parry228.reserved=1;
    return 1;
}

static int parry_front228(const PtrABI *attacker,const PtrABI *defender)
{
    const float *a=parryNative228.position(parryNative228.refData(attacker));
    const float *b=parryNative228.position(parryNative228.refData(defender));
    if(!readable(a,2*sizeof(float))||!readable(b,6*sizeof(float)))return 0;
    const double dx=(double)a[0]-b[0],dy=(double)a[1]-b[1];
    const double lengthSquared=dx*dx+dy*dy,yaw=b[5];
    if(!(lengthSquared>=1.e-6&&lengthSquared<1.e12&&yaw>=-6.284&&yaw<=6.284))return 0;
    /* OpenMW's pawn rotates around -Z. */
    return dx*sin(yaw)+dy*cos(yaw)>=.5*sqrt(lengthSquared);
}

static int parry_contact228(const PtrABI *attacker,const PtrABI *defender,const PtrABI *incoming,
    float damage,uintptr_t caller)
{
    if(!brutal_game_thread225()||!parry228.deadline||
       (caller!=(uintptr_t)gHost+BTW_PARRY_NPC_RETURN&&caller!=(uintptr_t)gHost+BTW_PARRY_CREATURE_RETURN))return 0;
    if(GetTickCount64()>=parry228.deadline){parry_cancel228();return 0;}
    if(!readable(attacker,sizeof(*attacker))||!readable(defender,sizeof(*defender))||
       !forge_same49(defender,&parry228.actor)||!attacker->mRef||attacker->mContainerStore||
       attacker->mCell!=defender->mCell||attacker->mRef==defender->mRef||
       !(damage>0.f&&damage<1.e6f))return 0;

    short type=-1;
    if(!weapon_info(incoming,&type,0)||type<0||type>8)return 0;
    unsigned char *attack=local_attack(attacker);
    if(!attack||attack[ATTACK_TYPE]!=0||!local_attack(defender))return 0;

    BtwBrutalSession225 session={0};
    PtrABI weapon={0};
    if(!combat_gameplay_input()||!BTWSkills_NativeCombatSession227(&session)||
       !btw_brutal_session_equal225(session,parry228.session)||
       !parry_weapon228(actor_inventory(defender),&weapon)||!forge_same49(&weapon,&parry228.weapon)){
        parry_cancel228();
        return 0;
    }
    void *stats=parry_stats228(defender);
    if(!stats){parry_cancel228();return 0;}
    if(!parry_front228(attacker,defender))return 0;
    const ForgeStat49 *fatigue=forgeFatigue49(stats);
    if(!readable(fatigue,sizeof(*fatigue))||!(fatigue->modified>0.f&&fatigue->modified<1.e9f)||
       !(fatigue->current>=0.f&&fatigue->current<1.e9f))return 0;
    const float cap=fatigue->modified*.08f,charge=fatigue->modified*.025f+damage*.12f;
    const float cost=charge<cap?charge:cap;
    if(fatigue->current<cost)return 0;

    parry_cancel228(); /* Consume before calling engine code. */
    ForgeStat49 after=*fatigue;
    after.current-=cost;
    forgeSetFatigue49(stats,&after);
    boss_wear84(damage,1,&weapon,defender);
    parryNative228.setBlock(stats,1);
    attack[BTW_PARRY_ATTACK_BLOCK]=1;
    return 1;
}

static int parry_install228(void)
{
    static const struct { unsigned rva; size_t size; const char *bytes; } entries[]={
        {0x2ad490u,10,"\x48\x8b\x01\x48\x05\x88\x01\x00\x00\xc3"},
        {0x24d560u,5,"\x48\x8d\x41\x60\xc3"},
        {0x367dd0u,8,"\x0f\xb6\x81\xa0\x01\x00\x00\xc3"},
        {0x367c70u,8,"\x0f\xb6\x81\xab\x01\x00\x00\xc3"},
        {0x367c60u,8,"\x0f\xb6\x81\xae\x01\x00\x00\xc3"},
        {0x367df0u,11,"\x48\x83\xec\x28\x48\x81\xc1\x38\x01\x00\x00"},
        {0x368ce0u,7,"\x88\x91\xaf\x01\x00\x00\xc3"},
        {0x39b0e2u,7,"\xc6\x83\x06\x01\x00\x00\x01"}
    };
    if(!(forgeStatus49&1u)||!bossWearOriginal84)return 0;
    if(!readable(gHost+RVA_WEAPON_VTABLE+0x60u,sizeof(void *))||
       *(void **)(gHost+RVA_WEAPON_VTABLE+0x60u)!=gHost+0x447e10u)return 0;
    for(unsigned i=0;i<sizeof(entries)/sizeof(entries[0]);++i){
        const unsigned char *at=gHost+entries[i].rva;
        if(!readable(at,entries[i].size)||memcmp(at,entries[i].bytes,entries[i].size))return 0;
    }
    parryNative228.refData=(void *(*)(const PtrABI *))(gHost+0x2ad490u);
    parryNative228.position=(const float *(*)(const void *))(gHost+0x24d560u);
    parryNative228.dead=(FinisherStatsFlag231)(gHost+0x367dd0u);
    parryNative228.down=(FinisherStatsFlag231)(gHost+0x367c70u);
    parryNative228.recoil=(FinisherStatsFlag231)(gHost+0x367c60u);
    parryNative228.paralyzed=(FinisherStatsFlag231)(gHost+0x367df0u);
    parryNative228.condition=(int (*)(const void *,const PtrABI *))(gHost+0x447e10u);
    parryNative228.setBlock=(void (*)(void *,unsigned char))(gHost+0x368ce0u);
    return 1;
}

#endif
