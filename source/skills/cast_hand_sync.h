#include "../integration/module_api.h"
#ifndef BTW_CAST_HAND_SYNC_H
#define BTW_CAST_HAND_SYNC_H

/* Cosmetic cast hand transitions over the existing SFC7 envelope.  Damage,
   magicka, targets, and native Cast ownership remain entirely local/native.

   H30 is an event transport, not a pose stream.  A remote begin/release/
   cancel is queued once and dispatched through the patched Animation::play
   entry.  The sf_animplay_hook direct branch below calls the native trampoline
   exactly once, with the authored hand/range clip and its speed.  No network
   timestamp, bone matrix, or client-side interpolation is used. */
#include "cast_hand_sync_codec.h"

#define BTW_CAST_HAND_SYNC_REMOTE_CAP 128u
#define BTW_CAST_HAND_SYNC_QUEUE_CAP 16u
#define BTW_CAST_HAND_SYNC_EXPIRE_MS 8000u

typedef struct {
    SfPtr actor;
    ULONGLONG stamp;
    uint32_t sequence;
    uint32_t presented;
    BtwCastHandSyncFrame frame; /* latest accepted frame, retained for diagnostics */
    unsigned used;
    BtwCastHandSyncFrame queue[BTW_CAST_HAND_SYNC_QUEUE_CAP];
    ULONGLONG queueStamp[BTW_CAST_HAND_SYNC_QUEUE_CAP];
    unsigned queueHead,queueCount;
    unsigned activeHands;
    ULONGLONG handStamp[2];
} BtwCastHandRemote;

static BtwCastHandRemote btwCastHandRemote[BTW_CAST_HAND_SYNC_REMOTE_CAP];
static void *btwCastHandWorld;
static uint32_t btwCastHandSequence;

/* Set only while a queued H30 event invokes the patched Animation::play entry.
   sf_animplay_hook consumes this context and invokes sfAnimPlayOriginal once. */
static void *btwCastHandDirectAnim;
static unsigned btwCastHandDirectDepth;
int BTWCombat_ActorAlive(const void *actor);

static int btw_cast_hand_actor_equal(const SfPtr *a,const SfPtr *b){
    return a&&b&&a->mRef==b->mRef&&a->mCell==b->mCell&&a->mContainerStore==b->mContainerStore;
}
static int btw_cast_hand_sequence_newer(uint32_t incoming,uint32_t previous){
    if(!previous)return incoming!=0;
    if(incoming>previous)return 1;
    /* The sender deliberately wraps at the bounded codec maximum. */
    return previous>=BTW_CAST_HAND_SYNC_SEQ_MAX-1024u&&incoming<=1024u;
}
static void btw_cast_hand_reset(void){
    memset(btwCastHandRemote,0,sizeof(btwCastHandRemote));
    btwCastHandSequence=0;btwCastHandDirectAnim=0;btwCastHandDirectDepth=0;
}
static int btw_cast_hand_scope(void){
    void *world=current_world();
    if(world!=btwCastHandWorld){btw_cast_hand_reset();btwCastHandWorld=world;}
    if(!sfNetReplication){memset(btwCastHandRemote,0,sizeof(btwCastHandRemote));return 0;}
    return world!=0;
}
static BtwCastHandRemote *btw_cast_hand_slot(const SfPtr *actor,int create){
    if(!actor||!actor->mRef)return 0;BtwCastHandRemote *freeSlot=0,*oldest=&btwCastHandRemote[0];
    for(unsigned i=0;i<BTW_CAST_HAND_SYNC_REMOTE_CAP;i++){
        BtwCastHandRemote *s=&btwCastHandRemote[i];
        if(s->used&&btw_cast_hand_actor_equal(&s->actor,actor))return s;
        if(!s->used&&!freeSlot)freeSlot=s;if(s->stamp<oldest->stamp)oldest=s;
    }
    if(!create)return 0;if(!freeSlot)freeSlot=oldest;memset(freeSlot,0,sizeof(*freeSlot));
    freeSlot->used=1;freeSlot->actor=*actor;return freeSlot;
}
static void btw_cast_hand_queue_push(BtwCastHandRemote *slot,const BtwCastHandSyncFrame *frame,ULONGLONG now){
    if(!slot||!frame)return;
    /* Keep the newest bounded event stream.  Overflow drops only the oldest
       queued presentation; gameplay state is never derived from this queue. */
    if(slot->queueCount>=BTW_CAST_HAND_SYNC_QUEUE_CAP){
        slot->queueHead=(slot->queueHead+1u)%BTW_CAST_HAND_SYNC_QUEUE_CAP;
        slot->queueCount--;
    }
    unsigned tail=(slot->queueHead+slot->queueCount)%BTW_CAST_HAND_SYNC_QUEUE_CAP;
    slot->queue[tail]=*frame;slot->queueStamp[tail]=now;slot->queueCount++;
}

/* Return one for every H30-looking descriptor so processCast consumes malformed
   cosmetic input instead of feeding it into the ordinary SFC7 gameplay path. */
static int btw_cast_hand_receive(const SfCastLayout *cast,const void *caster){
    if(!cast)return 0;
    const char *text=sf_native_string_data(&cast->spellId);
    uint64_t rawLength=cast->spellId.size;
    if(!text||rawLength<BTW_CAST_HAND_SYNC_PREFIX_LEN)return 0;
    /* Check the prefix before applying the H30 bound.  Long ordinary SFC7
       metadata must continue through its normal parser. */
    if(!readable(text,BTW_CAST_HAND_SYNC_PREFIX_LEN))return 1;
    for(unsigned i=0;i<BTW_CAST_HAND_SYNC_PREFIX_LEN;i++)if(text[i]!=BTW_CAST_HAND_SYNC_PREFIX[i])return 0;
    /* NativeString::size is the packet-owned bound; never use strlen on an
       untrusted descriptor received through processCast. */
    if(rawLength>=BTW_CAST_HAND_SYNC_TEXT_MAX)return 1;
    size_t length=(size_t)rawLength;
    if(!readable(text,length))return 1;
    if(!btw_cast_hand_scope()||!caster||!readable(caster,sizeof(SfPtr)))return 1;
    if(cast->type!=0||cast->hasProjectile||cast->pressed||cast->success||!cast->instant)return 1;
    const SfPtr *actor=(const SfPtr *)caster;BtwCastHandSyncFrame f;
    if(!btw_cast_hand_sync_decode(text,length,&f))return 1;
    BtwCastHandRemote *slot=btw_cast_hand_slot(actor,1);if(!slot)return 1;
    ULONGLONG now=GetTickCount64();
    if(slot->sequence&&!btw_cast_hand_sequence_newer(f.sequence,slot->sequence)&&now-slot->stamp<=BTW_CAST_HAND_SYNC_EXPIRE_MS)return 1;
    slot->actor=*actor;slot->frame=f;slot->sequence=f.sequence;slot->stamp=now;
    btw_cast_hand_queue_push(slot,&f,now);
    return 1;
}

/* Save and restore all native Cast bytes around the packet serializer.  A
   pending native cast therefore survives a cosmetic send byte-for-byte. */
static int btw_cast_hand_send(const void *actor,int hand,int range,int speed,int phase){
    if(!btw_cast_hand_scope()||!actor||!readable(actor,sizeof(SfPtr)))return 0;
    void *player=sf_local_player();if(!player)return 0;
    SfPtr local={0};if(!sf_world_player_ptr(&local))return 0;
    if(!btw_cast_hand_actor_equal(&local,(const SfPtr *)actor))return 0;
    if(speed<100) speed=100;if(speed>300) speed=300;
    BtwCastHandSyncFrame frame={(uint8_t)(hand?1:0),(uint8_t)range,(uint16_t)speed,(uint8_t)phase,0};
    /* The sender's sequence is transition-scoped, never frame-scoped. */
    if(btwCastHandSequence>=BTW_CAST_HAND_SYNC_SEQ_MAX)btwCastHandSequence=1;else ++btwCastHandSequence;
    frame.sequence=btwCastHandSequence;if(!btw_cast_hand_sync_valid(&frame))return 0;
    char descriptor[BTW_CAST_HAND_SYNC_TEXT_MAX];if(!btw_cast_hand_sync_encode(descriptor,&frame))return 0;
    SfCastLayout *cast=(SfCastLayout *)((char *)player+SF_LOCAL_CAST_OFFSET);
    if(!readable(cast,sizeof(*cast)))return 0;
    /* H30 is cosmetic only.  A valid packed SFC7 marker lets the existing
       processCast hook recognize and consume it before native damage. */
    unsigned packed=sf_net_pack_adv(1,100,0,0,0,0,100);SfCastLayout saved;memcpy(&saved,cast,sizeof(saved));
    cast->target.isPlayer=0;cast->target.refNum=SF_TAG_CONFIG;cast->target.mpNum=packed;
    cast->type=0;cast->spellId=borrowed(descriptor);cast->hasProjectile=0;cast->pressed=0;
    cast->success=0;cast->instant=1;cast->shouldSend=0;
    int ok=sf_send_cast_packet(player);memcpy(cast,&saved,sizeof(saved));
    return ok;
}

/* Called by the Combat bridge after a local begin/release/cancel transition. */
static void btw_cast_hand_notify(const void *actor,int hand,int range,int speed,int phase){
    if(hand<0||hand>1||range<0||range>2||phase<BTW_CAST_HAND_PHASE_BEGIN||phase>BTW_CAST_HAND_PHASE_CANCEL)return;
    (void)btw_cast_hand_send(actor,hand,range,speed,phase);
}

/* Consume exactly one remote transition.  A FIFO is required because a
   begin/release pair can arrive before the next animation observer tick; a
   single last-frame slot silently lost one hand's lifecycle. */
static int btw_cast_hand_take(const SfPtr *actor,BtwCastHandSyncFrame *out){
    if(!out||!btw_cast_hand_scope()||!actor)return 0;BtwCastHandRemote *slot=btw_cast_hand_slot(actor,0);
    if(!slot)return 0;ULONGLONG now=GetTickCount64();
    while(slot->queueCount){
        unsigned at=slot->queueHead;BtwCastHandSyncFrame f=slot->queue[at];ULONGLONG stamp=slot->queueStamp[at];
        slot->queueHead=(slot->queueHead+1u)%BTW_CAST_HAND_SYNC_QUEUE_CAP;slot->queueCount--;
        if(now-stamp>BTW_CAST_HAND_SYNC_EXPIRE_MS)continue;
        *out=f;slot->presented=f.sequence;return 1;
    }
    if(now-slot->stamp>BTW_CAST_HAND_SYNC_EXPIRE_MS)memset(slot,0,sizeof(*slot));
    return 0;
}

static int btw_cast_hand_is_local(const SfPtr *actor){
    SfPtr local={0};return sf_world_player_ptr(&local)&&btw_cast_hand_actor_equal(actor,&local);
}

/* sf_animplay_hook calls this while a queued H30 dispatch is active.  It is
   deliberately the only path that reaches the original native Animation::play
   for a remote H30 event: one packet transition -> one native play call. */
static int btw_cast_hand_direct_override(void *anim,const NativeString *group,const void *priority,int blendMask,unsigned char autodisable,float speedmult,const NativeString *start,const NativeString *stop,float startpoint,size_t loops,unsigned char loopfallback){
    if(!btwCastHandDirectDepth||anim!=btwCastHandDirectAnim||!sfAnimPlayOriginal)return 0;
    sfAnimPlayOriginal(anim,group,priority,blendMask,autodisable,speedmult,start,stop,startpoint,loops,loopfallback);
    return 1;
}
static int boss_cleanup83(void*,const SfPtr*);
static void btw_cast_hand_cleanup(void *anim,const SfPtr *actor){
    if(boss_cleanup83(anim,actor))return;
    if(!anim||!actor||btw_cast_hand_is_local(actor))return;
    BtwCastHandRemote *slot=btw_cast_hand_slot(actor,0);ULONGLONG now=GetTickCount64();
    typedef unsigned char (*AnimInfoFn)(void*,const NativeString*,float*,float*);
    for(int h=0;h<2;h++){
        NativeString group=borrowed(h?"cbcastleft":"cbcastright");
        if(!((AnimInfoFn)(host+0x4d590u))(anim,&group,0,0)){if(slot)slot->activeHands&=~(1u<<h);continue;}
        if(slot&&(slot->activeHands&(1u<<h))&&now-slot->handStamp[h]<=BTW_CAST_HAND_SYNC_EXPIRE_MS)continue;
        ((void(*)(void*,const NativeString *))(host+0x4d3f0u))(anim,&group);
        if(slot)slot->activeHands&=~(1u<<h);
    }
}

/* Build and dispatch one event through the patched entry.  The hook's direct
   branch above bypasses palette observers, combat speed multipliers, and any
   NetSync animation filter, so H30 remains a discrete native transition. */
static int btw_cast_hand_dispatch(void *anim,const SfPtr *actor){
    if(!anim||!actor||!sfAnimPlayOriginal||!sfAnimHookReady||btwCastHandDirectDepth)return 0;
    int scoped=btw_cast_hand_scope();
    btw_cast_hand_cleanup(anim,actor);
    if(!scoped)return 0;
    if(!BTWCombat_ActorAlive(actor)){
        BtwCastHandRemote *dead=btw_cast_hand_slot(actor,0);if(dead){dead->queueCount=dead->activeHands=0;}
        typedef unsigned char (*AnimInfoFn)(void*,const NativeString*,float*,float*);
        for(int h=0;h<2;h++){
            NativeString group=borrowed(h?"cbcastleft":"cbcastright");
            if(((AnimInfoFn)(host+0x4d590u))(anim,&group,0,0))((void(*)(void*,const NativeString *))(host+0x4d3f0u))(anim,&group);
        }
        return 0;
    }
    BtwCastHandSyncFrame f;if(!btw_cast_hand_take(actor,&f))return 0;
    if(btw_cast_hand_is_local(actor))return 0;
    int hand=f.hand?1:0;const char *groupName=hand?"cbcastleft":"cbcastright";
    const char *rangeName=f.range==BTW_CAST_HAND_RANGE_SELF?"self":f.range==BTW_CAST_HAND_RANGE_TOUCH?"touch":"target";
    NativeString group=borrowed(groupName),start=borrowed("start"),stop=borrowed("stop");
    char startText[32],stopText[32];
    BtwCastHandRemote *slot=btw_cast_hand_slot(actor,0);
    if(f.phase==BTW_CAST_HAND_PHASE_CANCEL){
        ((void(*)(void*,const NativeString *))(host+0x4d3f0u))(anim,&group);
        if(slot)slot->activeHands&=~(1u<<hand);return 1;
    }
    _snprintf(startText,sizeof(startText),"%s %s",rangeName,f.phase==BTW_CAST_HAND_PHASE_RELEASE?"release":"start");
    _snprintf(stopText,sizeof(stopText),"%s %s",rangeName,f.phase==BTW_CAST_HAND_PHASE_RELEASE?"stop":"release");
    start=borrowed(startText);stop=borrowed(stopText);int priority[4]={1,7,hand?8:0,hand?0:8};
    int view=readable(anim,0x4cc)&&*(unsigned *)((char *)anim+0x4c8)!=0;
    int mask=view?(hand?4:8):(hand?6:10);float speed=(float)f.speed*.01f;
    if(speed<.1f||speed>3.f)speed=1.f;
    btwCastHandDirectAnim=anim;btwCastHandDirectDepth++;
    if(slot){slot->activeHands|=1u<<hand;slot->handStamp[hand]=GetTickCount64();}
    /* BEGIN holds until release/cancel; RELEASE ends itself at its stop key.
       The local hand controller already disables its follow at this point. */
    ((SfAnimPlayFn)(host+SF_ANIM_PLAY_RVA))(anim,&group,priority,mask,f.phase==BTW_CAST_HAND_PHASE_RELEASE,speed,&start,&stop,0.f,0,0);
    btwCastHandDirectDepth--;if(!btwCastHandDirectDepth)btwCastHandDirectAnim=0;
    return 1;
}

/* Called before the native animation run, with the live Animation pointer.
   This is intentionally not an AfterRun presentation or a pose timeline. */
BTW_MODULE_API int BTWSkills_CastBeforeRun(void *anim){
    SfPtr actor={0};if(!anim||!readable((char *)anim+0xe0,sizeof(actor)))return 0;
    memcpy(&actor,(char *)anim+0xe0,sizeof(actor));if(!actor.mRef)return 0;
    return btw_cast_hand_dispatch(anim,&actor);
}

/* Return true for a remote cast group so the NetSync pose bridge can pass the
   native sampled matrices through unchanged while the group is active. */
BTW_MODULE_API int BTWSkills_CastPoseDirect(void *anim){
    if(!anim||!readable((char *)anim+0xe0,sizeof(SfPtr)))return 0;
    SfPtr actor={0};memcpy(&actor,(char *)anim+0xe0,sizeof(actor));
    if(!actor.mRef||btw_cast_hand_is_local(&actor)||!sfAnimPlayOriginal)return 0;
    typedef unsigned char (*AnimInfoFn)(void*,const NativeString*,float*,float*);
    for(int h=0;h<2;h++){
        NativeString group=borrowed(h?"cbcastleft":"cbcastright");float complete=0.f;
        if(((AnimInfoFn)(host+0x4d590u))(anim,&group,&complete,0))return 1;
    }
    return 0;
}

/* Exported from Skills so the embedded Combat translation unit can notify the
   already-installed SFC7 transport without linking against Skills statics. */
BTW_MODULE_API void BTWSkills_NotifyCastVisual(const void *actor,int hand,int range,int speed,int phase){
    btw_cast_hand_notify(actor,hand,range,speed,phase);
}

#endif
