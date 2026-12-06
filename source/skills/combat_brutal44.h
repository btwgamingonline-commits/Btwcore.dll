#ifndef BTW_COMBAT_BRUTAL44_H
#define BTW_COMBAT_BRUTAL44_H

#include "../brutalcombat/BTWBrutal44.h"

int BTWSkills_Brutal44Session(BtwBrutalSession225 *);

static struct {
    PtrABI player;
    BtwBrutalSession225 session;
    BtwAdrenaline44 meter;
    uint32_t lastStrike;
} adrenaline44;

typedef struct {
    PtrABI victim,attacker;
    void *victimStats;
    float before,maximum,strength,scaled;
    uint32_t strike;
    unsigned outgoing,canSpend,powered;
} BrutalContact44;

static BrutalContact44 *brutalContact44;

static int brutal_direction_type44(const PtrABI *actor)
{
    BtwBrutalSession225 session={0};
    if(!brutal_game_thread225()||!readable(actor,sizeof(*actor))||actor->mRef!=gControllerRef||
       !actor->mCell||!BTWSkills_Brutal44Session(&session))return -1;
    const void *klass=finisher_npc_class231(actor);
    if(!klass)return -1;
    void *const *table=*(void *const *const *)klass;
    const float *movement=((MoveInput228)table[0x118u/8u])(klass,actor);
    return readable(movement,2*sizeof(float))?btw_brutal_direction44(movement[0],movement[1]):-1;
}

static struct {
    PtrABI actor;
    BtwBrutalSession225 session;
    BtwSlide44 policy;
    float x,y,elapsed,speed;
    unsigned sampled;
} slide44;

static struct {
    PtrABI actor;
    BtwBrutalSession225 session;
    BtwJumpStart44 start;
} jump44;

static void brutal_jump44(const void *klass,const PtrABI *actor,const float *input,float dt,int allowed)
{
    BtwBrutalSession225 session={0};
    if(!allowed||!BTWSkills_Brutal44Session(&session)){
        jump44.start.pending=0;
        return;
    }
    if(!btw_brutal_session_equal225(session,jump44.session)||!forge_same49(actor,&jump44.actor)){
        memset(&jump44,0,sizeof(jump44));
        jump44.actor=*actor;
        jump44.session=session;
    }
    const void *stats=forge_stats49(actor);
    const MoveStance228 stance=(MoveStance228)(gHost+0x367d10u);
    const float *position=parryNative228.position(parryNative228.refData(actor));
    if(!readable(stats,0x1b4u)||!readable(position,3*sizeof(float))||
       parryNative228.dead(stats)||parryNative228.paralyzed(stats)||parryNative228.down(stats)||
       stance(stats,1)){
        jump44.start.pending=0;
        return;
    }
    if(!btw_jump_started44(&jump44.start,move_ground_state228(actor),input[2]>.5f,position[2],dt))return;
    const ForgeStat49 *fatigue=forgeFatigue49(stats);
    if(!readable(fatigue,sizeof(*fatigue)))return;
    void *const *table=*(void *const *const *)klass;
    const float encumbrance=((MoveValue228)table[0x150u/8u])(klass,actor);
    /* This ClassicGrid adapter has verified encumbrance. The portable engine
     * also reads the real Acrobatics skill and applies its multiplier. */
    const float cost=btw_jump_fatigue_cost44(fatigue->current,fatigue->modified,50.f,encumbrance);
    if(cost>0.f){
        ForgeStat49 after=*fatigue;
        after.current-=cost;
        forgeSetFatigue49((void *)stats,&after);
    }
}

static float brutal_slide44(const void *klass,const PtrABI *actor,const float *input,float dt,int allowed)
{
    BtwBrutalSession225 session={0};
    if(!BTWSkills_Brutal44Session(&session)){
        if(slide44.session.epoch)memset(&slide44,0,sizeof(slide44));
        return 0.f;
    }
    if(!btw_brutal_session_equal225(session,slide44.session)||!forge_same49(actor,&slide44.actor)){
        memset(&slide44,0,sizeof(slide44));
        slide44.actor=*actor;slide44.session=session;
        slide44.policy.sneak=1; /* A held crouch cannot start a slide on entry. */
    }
    if(!allowed||!(dt>0.f&&input[1]>=.85f&&input[1]<=1.01f&&input[0]>=-.3f&&input[0]<=.3f)||
       (!moveState228.sprinting&&!slide44.policy.active&&!slide44.policy.runUp)){
        slide44.policy.active=0;slide44.policy.runUp=0.f;
        slide44.sampled=0;slide44.elapsed=slide44.speed=0.f;
        return 0.f;
    }
    if(!move_ground_valid228(actor)){
        slide44.policy.active=0;slide44.policy.runUp=0.f;slide44.sampled=0;
        return 0.f;
    }
    void *stats=forge_stats49(actor);
    if(!readable(stats,0x1b4u)||parryNative228.dead(stats)||parryNative228.paralyzed(stats)||
       parryNative228.down(stats)||parryNative228.recoil(stats))return 0.f;
    const MoveStance228 stance=(MoveStance228)(gHost+0x367d10u);
    const int sneak=stance(stats,1);
    const int sprint=moveState228.sprinting&&!moveState228.exhausted&&stance(stats,0);
    const float *position=parryNative228.position(parryNative228.refData(actor));
    if(!readable(position,6*sizeof(float))||!(position[5]>=-6.284f&&position[5]<=6.284f))return 0.f;
    if(!slide44.sampled){
        slide44.x=position[0];slide44.y=position[1];slide44.sampled=1;
        slide44.elapsed=slide44.speed=0.f;
    }else if((slide44.elapsed+=dt)>=.06f){
        const float dx=position[0]-slide44.x,dy=position[1]-slide44.y;
        if(!(dx*dx+dy*dy<300.f*300.f)){
            slide44.policy.active=0;slide44.policy.runUp=0.f;slide44.sampled=0;return 0.f;
        }
        slide44.speed=(float)((dx*sin(position[5])+dy*cos(position[5]))/slide44.elapsed);
        slide44.x=position[0];slide44.y=position[1];slide44.elapsed=0.f;
    }
    void *const *table=*(void *const *const *)klass;
    const float runningSpeed=((MoveValue228)table[0xf0u/8u])(klass,actor);
    const ForgeStat49 *fatigue=forgeFatigue49(stats);
    if(!readable(fatigue,sizeof(*fatigue)))return 0.f;
    const BtwSlideStep44 step=btw_slide_step44(&slide44.policy,dt,1,sprint,sneak,slide44.speed,
        runningSpeed,fatigue->current,fatigue->modified);
    if(step.cost>0.f){
        ForgeStat49 after=*fatigue;
        after.current-=step.cost;
        forgeSetFatigue49(stats,&after);
    }
    return step.speed;
}

static int adrenaline_bind44(const PtrABI *player)
{
    BtwBrutalSession225 session={0};
    if(!finisherReady231||!BTWSkills_Brutal44Session(&session)||!player->mCell||
       player->mRef!=gControllerRef||!BTWCombat_ActorAlive(player)){
        if(adrenaline44.session.epoch)memset(&adrenaline44,0,sizeof(adrenaline44));
        return 0;
    }
    if(!btw_brutal_session_equal225(session,adrenaline44.session)||!forge_same49(player,&adrenaline44.player)){
        memset(&adrenaline44,0,sizeof(adrenaline44));
        adrenaline44.session=session;
        adrenaline44.player=*player;
    }
    return 1;
}

static void adrenaline_frame44(const PtrABI *actor,int action)
{
    if(!adrenaline44.meter.exchanged||!adrenaline_bind44(actor))return;
    const ULONGLONG now=GetTickCount64();
    const ULONGLONG recent=now-adrenaline44.meter.exchangeAt;
    /* Fight activity expires when the authenticated client stops exchanging
     * hits. A held wind-up can extend the window only for a bounded time. */
    btw_adrenaline_step44(&adrenaline44.meter,now,recent<=5000u||(action&&recent<=20000u),action);
}

/* Single read for the existing HUD poll. Values are local presentation. */
int BTWCombat_Adrenaline44(void)
{
    BtwBrutalSession225 session={0};
    if(!brutal_game_thread225()||!finisherReady231||!BTWSkills_Brutal44Session(&session))return -1;
    return btw_brutal_session_equal225(session,adrenaline44.session)?(int)adrenaline44.meter.points:0;
}

/* The engine already serializes the four Float32 ProjectileOrigin fields
 * set by WeaponAnimation::releaseArrow. Update that same native launch
 * receipt so dedicated clients see the same angle without a new packet. */
int BTWCombat_ThrowAngle44(const void *owner,const void *item,const double orientation[4],
    float speed,float strength,double corrected[4])
{
    const PtrABI *actor=owner;
    BtwBrutalSession225 session={0};
    short type=-1;
    if(!brutal_game_thread225()||!readable(actor,sizeof(*actor))||actor->mRef!=gControllerRef||
       !actor->mCell||!readable(orientation,4*sizeof(double))||
       !BTWSkills_Brutal44Session(&session)||!weapon_info(item,&type,0)||type!=11)return 0;
    unsigned char *attack=local_attack(actor);
    if(!attack||attack[ATTACK_TYPE]!=1)return 0;
    float *wire=(float *)(attack+0xecu);
    for(unsigned i=0;i<4;i++){
        const double difference=orientation[i]-wire[i];
        if(!(difference>=-.00002&&difference<=.00002))return 0;
    }
    if(!btw_throw_orientation44(orientation,speed,strength,corrected))return 0;
    for(unsigned i=0;i<4;i++){
        wire[i]=(float)corrected[i];
        corrected[i]=wire[i]; /* Launch with the same quantized angle as peers. */
    }
    return 1;
}

static int adrenaline_contact44(BrutalContact44 *contact,const PtrABI *victim,
    const PtrABI *attacker,const PtrABI *weapon)
{
    if(!readable(attacker,sizeof(*attacker))||!readable(victim,sizeof(*victim))||
       !attacker->mRef||!victim->mRef||!victim->mCell||victim->mCell!=attacker->mCell||
       attacker->mRef==victim->mRef||attacker->mContainerStore||victim->mContainerStore)return 0;
    const int outgoing=attacker->mRef==gControllerRef;
    const PtrABI *own=outgoing?attacker:victim;
    if(own->mRef!=gControllerRef||!adrenaline_bind44(own))return 0;
    if(outgoing){
        BrutalScope225 *strike=brutal_match225(attacker,weapon,1);
        if(!strike||adrenaline44.lastStrike==strike->stroke.serial||!combat_npc82(victim)||
           !local_attack(victim))return 0;
        contact->strike=strike->stroke.serial;
        contact->strength=strike->strength;
    }
    void *stats=forge_stats49(victim);
    if(!readable(stats,0x1b0u)||finisherNative231.dead(stats))return 0;
    const ForgeStat49 *hp=finisherNative231.health(stats);
    if(!readable(hp,sizeof(*hp))||!(hp->current>0.f&&hp->current<1.e9f&&hp->modified>0.f&&hp->modified<1.e9f))return 0;
    if(outgoing){
        void *sequence=finisherNative231.sequence(stats);
        if(!readable(sequence,8)||!finisherNative231.fighting(sequence,attacker))return 0;
        void *klass=finisher_npc_class231(victim);
        contact->canSpend=contact->strength>=.80f&&adrenaline44.meter.points>=100.f&&
            klass&&!BTWBoss_Level83(victim)&&!finisherNative231.essential(klass,victim);
    }
    contact->outgoing=outgoing;
    contact->before=hp->current;
    contact->maximum=hp->modified;
    contact->victimStats=stats;
    contact->victim=*victim;
    contact->attacker=*attacker;
    return 1;
}

static float brutal_scale44(float damage,const PtrABI *attacker,const PtrABI *victim)
{
    BrutalContact44 *contact=brutalContact44;
    if(!contact||!contact->outgoing||contact->scaled||!(damage>0.f&&damage<1.e7f)||
       !brutal_same225(attacker,&contact->attacker)||!brutal_same225(victim,&contact->victim))return damage;
    contact->scaled=damage;
    if(!contact->canSpend)return damage;
    const float result=btw_adrenaline_damage_bonus44(damage,contact->before,contact->maximum);
    contact->powered=result>damage;
    return result;
}

static void adrenaline_finish44(const BrutalContact44 *contact)
{
    if(!adrenaline_bind44(contact->outgoing?&contact->attacker:&contact->victim)||
       forge_stats49(&contact->victim)!=contact->victimStats)return;
    const ForgeStat49 *hp=finisherNative231.health(contact->victimStats);
    if(!readable(hp,sizeof(*hp))||!(hp->current>=-1.e9f&&hp->current<1.e9f))return;
    const float remaining=hp->current>0.f?hp->current:0.f;
    const float loss=contact->before-remaining;
    if(!(loss>0.f&&loss<1.e7f))return;
    const ULONGLONG now=GetTickCount64();
    if(!contact->outgoing){
        btw_adrenaline_damage44(&adrenaline44.meter,now,loss,contact->maximum);
        return;
    }
    if(!(contact->scaled>0.f))return; /* Melee contact must reach native post-armour scaling. */
    adrenaline44.lastStrike=contact->strike;
    if(contact->powered){
        adrenaline44.meter.points=0.f;
        adrenaline44.meter.exchangeAt=adrenaline44.meter.updateAt=now;
        return;
    }
    const void *actorStats=forge_stats49(&contact->attacker);
    const ForgeStat49 *own=readable(actorStats,0x1b0u)?finisherNative231.health(actorStats):0;
    if(readable(own,sizeof(*own)))
        btw_adrenaline_hit44(&adrenaline44.meter,now,btw_brutal_min44(loss,contact->scaled),
            contact->maximum,own->current,own->modified,contact->strength);
}

static void brutal_commit44(FinisherHit231 original,void *self,const PtrABI *victim,float damage,
    unsigned char health,const PtrABI *weapon,const PtrABI *attacker,const float *point,unsigned char success)
{
    if(!brutal_game_thread225()){
        original(self,victim,damage,health,weapon,attacker,point,success);
        return;
    }
    BrutalContact44 contact={0},*parent=brutalContact44;
    if(!parent&&(!finisherReady231||!gControllerRef||!health||!success||!(damage>0.f&&damage<1.e7f)||
       !adrenaline_contact44(&contact,victim,attacker,weapon))){
        original(self,victim,damage,health,weapon,attacker,point,success);
        return;
    }
    brutalContact44=parent?0:&contact;
#ifdef _WIN32
    __try {
        original(self,victim,damage,health,weapon,attacker,point,success);
    } __finally {
        brutalContact44=parent;
    }
#else
    original(self,victim,damage,health,weapon,attacker,point,success);
    brutalContact44=parent;
#endif
    if(!parent)adrenaline_finish44(&contact);
}
#endif
