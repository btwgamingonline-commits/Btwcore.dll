#ifndef BTW_MOVEMENT_RUNTIME228_H
#define BTW_MOVEMENT_RUNTIME228_H

/* CharacterController::update(float) advances existing movement and animation.
 * The wrappers alter its real getCurrentSpeed result and its existing landing
 * contact. Both original calls still run for actors without a local grant. */
int BTWSkills_NativeMovementSession228(BtwBrutalSession225 *);

typedef void (*MoveUpdate228)(void *,float);
typedef float (*MoveValue228)(const void *,const PtrABI *);
typedef const float *(*MoveInput228)(const void *,const PtrABI *);
typedef unsigned char (*MoveStance228)(const void *,int);
typedef void (*MoveKnockdown228)(void *,unsigned char);
typedef unsigned char (*MoveWorldMode228)(const void *);

static MoveUpdate228 moveNativeUpdate228;
static int moveReady228;
static struct {
    PtrABI actor;
    BtwBrutalSession225 session;
    ULONGLONG secondTapUntil;
    unsigned down, blocked, sprinting, exhausted;
} moveState228;
static struct {
    void *controller;
    BtwBrutalSession225 session;
    float duration;
} moveFrame228;

static void move_update228(void *cc,float duration)
{
    BtwBrutalSession225 session={0};
    if(cc!=gPlayerController||!moveReady228||!brutal_game_thread225()){
        moveNativeUpdate228(cc,duration);
        return;
    }
    if(!BTWSkills_NativeMovementSession228(&session)){
        moveState228.session=(BtwBrutalSession225){0};
        moveNativeUpdate228(cc,duration);
        return;
    }
    if(moveFrame228.controller){
        moveNativeUpdate228(cc,duration);
        return;
    }
    moveFrame228.controller=cc;
    moveFrame228.duration=duration;
    moveFrame228.session=session;
#ifdef _WIN32
    __try {
        moveNativeUpdate228(cc,duration);
    } __finally {
        moveFrame228.controller=0;
    }
#else
    moveNativeUpdate228(cc,duration);
    moveFrame228.controller=0;
#endif
}

static int move_gesture228(const PtrABI *actor,float input,int allowed)
{
    const unsigned down=input>=(moveState228.down?.35f:.85f);
    if(!forge_same49(actor,&moveState228.actor)||
       !btw_brutal_session_equal225(moveState228.session,moveFrame228.session)){
        memset(&moveState228,0,sizeof(moveState228));
        moveState228.actor=*actor;
        moveState228.session=moveFrame228.session;
        moveState228.down=moveState228.blocked=down;
        return 0;
    }
    if(!allowed){
        moveState228.down=moveState228.blocked=down;
        moveState228.sprinting=moveState228.exhausted=0;
        moveState228.secondTapUntil=0;
        return 0;
    }
    if(!down){
        moveState228.down=moveState228.blocked=moveState228.sprinting=moveState228.exhausted=0;
        return 0;
    }
    if(!moveState228.down&&!moveState228.blocked){
        const ULONGLONG now=GetTickCount64();
        moveState228.sprinting=now<moveState228.secondTapUntil;
        moveState228.secondTapUntil=moveState228.sprinting?0:now+330u;
    }
    moveState228.down=1;
    return moveState228.sprinting&&!moveState228.exhausted;
}

static int move_is_owned228(const PtrABI *actor)
{
    return moveFrame228.controller&&brutal_game_thread225()&&
        actor==(const PtrABI *)((const char *)moveFrame228.controller+CC_PTR_OFF)&&
        actor->mRef==gControllerRef&&actor->mCell&&!actor->mContainerStore;
}

/* -1 outside ordinary physics, 0 airborne, 1 standing on the ground. */
static int move_ground_state228(const PtrABI *actor)
{
    const void *env=*(void **)(gHost+0x98a010u);
    void *world=readable(env,sizeof(void *))?*(void *const *)env:0;
    if(!readable(world,sizeof(void *))||*(void **)world!=gHost+0x7b7268u)return -1;
    void *const *table=*(void *const *const *)world;
    if(((FinisherWorldFlag231)table[0x400u/8u])(world,actor)||
       ((FinisherWorldFlag231)table[0x408u/8u])(world,actor)||
       !((FinisherWorldFlag231)table[0x330u/8u])(world,actor)||
       ((MoveWorldMode228)table[0x5b0u/8u])(world))return -1;
    return ((FinisherWorldFlag231)table[0x430u/8u])(world,actor)!=0;
}

static int move_ground_valid228(const PtrABI *actor)
{
    return move_ground_state228(actor)>0;
}

static float move_speed228(const void *self,const PtrABI *actor)
{
    void *const *vtable=*(void *const *const *)self;
    const float speed=((MoveValue228)vtable[0x108u/8u])(self,actor);
    if(!move_is_owned228(actor))return speed;

    const float *input=((MoveInput228)vtable[0x118u/8u])(self,actor);
    const float duration=moveFrame228.duration;
    const int hasInput=readable(input,3*sizeof(float));
    const float forward=hasInput?input[1]:0.f;
    const char *cc=moveFrame228.controller;
    if(parry228.deadline&&GetTickCount64()>=parry228.deadline)parry_cancel228();
#ifdef BRUTAL_JUMP44
    BRUTAL_JUMP44(self,actor,input,duration,hasInput&&combat_gameplay_input());
#endif
    const int allowed=hasInput&&input[2]==0.f&&duration>=0.f&&duration<=.25f&&
        *(const int *)(cc+0xecu)==0&&*(const int *)(cc+0x130u)==0&&
        *(const int *)(cc+CC_UPPER_STATE_OFF)<=3&&!(unsigned char)cc[CC_ATTACKING_OFF]&&
        !gPrimaryAttack&&!gSecondaryAttack&&!gShieldHeld&&!gOffhandHeld&&!gMixedSpellHeld&&
        !parry228.deadline&&combat_gameplay_input();
#ifdef BRUTAL_SLIDE44
    const float slide=BRUTAL_SLIDE44(self,actor,input,duration,allowed);
    if(slide>0.f){
        (void)move_gesture228(actor,forward,0);
        return slide;
    }
#endif
    if(!move_gesture228(actor,forward,allowed)||!(duration>0.f&&speed>0.f&&speed<1.e6f))return speed;

    if(!move_ground_valid228(actor)){
        (void)move_gesture228(actor,forward,0);
        return speed;
    }
    void *stats=forge_stats49(actor);
    const MoveStance228 stance=(MoveStance228)(gHost+0x367d10u);
    if(!readable(stats,0x1b4u)||!stance(stats,0)||stance(stats,1)||
       ((FinisherStatsFlag231)(gHost+0x367df0u))(stats)){
        (void)move_gesture228(actor,forward,0);
        return speed;
    }
    const ForgeStat49 *fatigue=forgeFatigue49(stats);
    if(!readable(fatigue,sizeof(*fatigue))||!(fatigue->modified>0.f&&fatigue->modified<1.e9f)||
       !(fatigue->current>=0.f&&fatigue->current<1.e9f))return speed;

    float encumbrance=((MoveValue228)vtable[0x150u/8u])(self,actor);
    if(!(encumbrance>=0.f))return speed;
    if(encumbrance>1.f)encumbrance=1.f;
    const float cost=fatigue->modified*(.04f+.02f*encumbrance)*duration;
    if(fatigue->current<fatigue->modified*.12f+cost){moveState228.exhausted=1;return speed;}
    ForgeStat49 after=*fatigue;
    after.current-=cost;
    forgeSetFatigue49(stats,&after);
    return speed*1.30f;
}

static void move_landing228(void *self,const PtrABI *actor,float damage,unsigned char health,
    const PtrABI *object,const PtrABI *attacker,const float *point,unsigned char success)
{
    void *const *vtable=*(void *const *const *)self;
    FinisherHit231 original=(FinisherHit231)vtable[0x80u/8u];
    original(self,actor,damage,health,object,attacker,point,success);
    if(!move_is_owned228(actor)||!health||!success||!(damage>0.f&&damage<1.e6f)||
       object->mRef||attacker->mRef)return;
    void *stats=forge_stats49(actor);
    if(!readable(stats,0x1b0u)||((FinisherStatsFlag231)(gHost+0x367dd0u))(stats))return;
    const ForgeStat49 *maximum=((FinisherHealth231)(gHost+0x367c40u))(stats);
    const ForgeStat49 *fatigue=forgeFatigue49(stats);
    if(!readable(maximum,sizeof(*maximum))||!readable(fatigue,sizeof(*fatigue))||
       !(maximum->modified>0.f&&maximum->modified<1.e9f)||
       !(fatigue->modified>0.f&&fatigue->modified<1.e9f)||
       !(fatigue->current>=0.f&&fatigue->current<1.e9f))return;

    const float severity=damage/maximum->modified;
    if(severity<.08f)return;
    const int knockdown=severity>=.20f||(severity>=.10f&&fatigue->current<fatigue->modified*.25f);
    const float scaled=severity*.35f;
    const float cost=fatigue->modified*(scaled<.18f?scaled:.18f);
    ForgeStat49 after=*fatigue;
    after.current=after.current>cost?after.current-cost:0.f;
    forgeSetFatigue49(stats,&after);
    if(knockdown)((MoveKnockdown228)(gHost+0x368e90u))(stats,1);
}

static int movement_install228(void)
{
    struct Site {
        unsigned rva,size;
        const char *signature;
        void *replacement;
        unsigned char *relay;
    } sites[]={
        {0x468c27u,5,"\xe8\xc4\x40\xff\xff",(void *)move_update228,0},
        {0x468ddcu,5,"\xe8\x0f\x3f\xff\xff",(void *)move_update228,0},
        {0x45dfb5u,6,"\xff\x90\x08\x01\x00\x00",(void *)move_speed228,0},
        {0x45e788u,6,"\xff\x90\x80\x00\x00\x00",(void *)move_landing228,0}
    };
    if(!(forgeStatus49&1u)||!finisherReady231||!parryNative228.setBlock||
       !readable(gHost+0x367d10u,16)||memcmp(gHost+0x367d10u,"\x85\xd2\x74\x13\x83\xfa\x01\x75\x1c",9)||
       !readable(gHost+0x368e90u,16)||memcmp(gHost+0x368e90u,"\x88\x91\xab\x01\x00\x00\x84\xd2",8))return 0;
    for(unsigned i=0;i<sizeof(sites)/sizeof(sites[0]);++i){
        const struct Site *s=sites+i;
        if(!readable(gHost+s->rva,s->size)||memcmp(gHost+s->rva,s->signature,s->size))return 0;
    }
    moveNativeUpdate228=(MoveUpdate228)(gHost+0x45ccf0u);
    unsigned prepared=0,applied=0;
    for(;prepared<sizeof(sites)/sizeof(sites[0]);++prepared){
        struct Site *s=sites+prepared;
        s->relay=alloc_relay_near(gHost+s->rva,s->replacement);
        if(!s->relay)goto failed;
    }
    for(;applied<prepared;++applied){
        const struct Site *s=sites+applied;
        unsigned char *at=gHost+s->rva;
        const int32_t delta=(int32_t)((intptr_t)s->relay-(intptr_t)(at+5));
        unsigned char call[6]={0xe8,0,0,0,0,0x90};
        memcpy(call+1,&delta,sizeof(delta));
        if(!patch_bytes(at,call,s->size))goto failed;
    }
    moveReady228=1;
    return 1;

failed:
    while(applied){
        const struct Site *s=sites+--applied;
        (void)patch_bytes(gHost+s->rva,s->signature,s->size);
    }
    for(unsigned i=0;i<prepared;++i){
        /* A relay with unconfirmed rollback has to remain live. Its wrapper
         * falls back to the original because moveReady228 is still zero. */
        const struct Site *s=sites+i;
        if(memcmp(gHost+s->rva,s->signature,s->size))continue;
        VirtualFree(s->relay,0,0x8000u);
    }
    return 0;
}
#endif
