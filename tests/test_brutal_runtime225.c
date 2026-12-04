#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Only the verified ClassicGrid ABI boundary is mocked. The exact production
 * adapter and independent module are compiled and exercised together. */
typedef uint64_t ULONGLONG;
typedef struct { void *mRef, *mCell, *mContainerStore; } PtrABI;
typedef struct { const char *text; } NativeString;
typedef struct { float base, modified, currentModified, current; } ForgeStat49;
typedef void (*NpcHitFn)(void *, const PtrABI *, float, int);

static unsigned gInstalled = 1, forgeStatus49 = 1, gGameplayThread = 1, thread = 1;
static int gDualDamageHand, gDualStrike, gOffhandStrikeActive;
static int gShieldHeld, shieldReady, npcAuthority;
static int logged = 1, authorized = 1, alive = 1, drawn = 1, rightPresent = 1, leftPresent = 1;
static unsigned epoch = 5, marker = 10, challenge = 500;
static ULONGLONG clockMs = 100;
static int playerRef, npcRef, cell, inv, writes, natives, sessionReads, statsReads;
static ForgeStat49 fatigue = {1000, 1000, 1000, 1000};
static ForgeStat49 npcFatigue = {1000, 1000, 1000, 1000};
static PtrABI local = {&playerRef, &cell, 0}, npc = {&npcRef, &cell, 0};
static _Alignas(void *) unsigned char rightLive[0x238], leftLive[0x238];
static struct { float weight; short type; } rightRecord = {10, 0}, leftRecord = {30, 2};
static PtrABI right = {rightLive, 0, &inv}, left = {leftLive, 0, &inv}, empty = {0};
static NativeString idRight = {"test_blade"}, idLeft = {"test_axe"};
enum {SLOT_RIGHT = 16, SLOT_LEFT = 17};

static unsigned GetCurrentThreadId(void) { return thread; }
static ULONGLONG GetTickCount64(void) { return clockMs; }
static int readable(const void *p, size_t n) { (void)n; return p != 0; }
static int live_ref_is_player(const void *p) { return p == &playerRef; }
static int forge_same49(const PtrABI *a, const PtrABI *b)
{ return a && b && a->mRef == b->mRef && a->mCell == b->mCell && a->mContainerStore == b->mContainerStore; }
static int BTWCombat_ActorAlive(const void *p) { (void)p; return alive; }
static int ptr_draws_weapon(const PtrABI *p) { (void)p; return drawn; }
static void *local_attack(const PtrABI *p) { return p->mRef == &playerRef ? &playerRef : p->mRef == &npcRef && npcAuthority ? &npcRef : 0; }
static int combat_npc82(const PtrABI *p) { return p && p->mRef == &npcRef && !p->mContainerStore; }
static void *actor_inventory(const PtrABI *p) { return p && p->mRef == &playerRef ? &inv : 0; }
static void *player_inventory(void *p, PtrABI *out) { if(p!=&playerRef)return 0;*out=local;return &inv; }
static int player_shield_block_ready(void *p) { return p==&playerRef && shieldReady && leftPresent; }
static void *forge_stats49(const PtrABI *p) { ++statsReads;return p->mRef == &playerRef ? &fatigue : &npcFatigue; }
static const ForgeStat49 *get_fatigue(const void *p) { return p; }
static void set_fatigue(void *p, const ForgeStat49 *value) { ++writes; *(ForgeStat49 *)p = *value; }
static const ForgeStat49 *(*forgeFatigue49)(const void *) = get_fatigue;
static void (*forgeSetFatigue49)(void *, const ForgeStat49 *) = set_fatigue;
static int slot_ptr(void *p, int slot, PtrABI *out)
{
    assert(p == &inv);
    if (slot == SLOT_RIGHT && rightPresent) { *out = right; return 1; }
    if (slot == SLOT_LEFT && leftPresent) { *out = left; return 1; }
    *out = empty; return 0;
}
static int weapon_info(const PtrABI *p, short *type, const NativeString **id)
{
    if (p->mRef != rightLive && p->mRef != leftLive) return 0;
    *type = p->mRef == rightLive ? rightRecord.type : leftRecord.type;
    *id = p->mRef == rightLive ? &idRight : &idLeft;
    return 1;
}
static const char *ns_data(const NativeString *s) { return s ? s->text : 0; }
static int ns_prefix(const NativeString *s, const char *p) { return s && strncmp(s->text, p, strlen(p)) == 0; }
static void *ptr_live(const PtrABI *p) { return p->mRef; }

#include "../source/skills/combat_brutal_runtime225.h"

int BTWSkills_IsLocalConsumptionActor(const void *p)
{ return logged && forge_same49(p, &local); }
int BTWSkills_BrutalSession225(BtwBrutalSession225 *out)
{
    ++sessionReads;
    *out = authorized && logged ? (BtwBrutalSession225){epoch, marker, challenge} : (BtwBrutalSession225){0};
    return btw_brutal_session_valid225(*out);
}

static unsigned checks;
#define CHECK(x) do { ++checks; assert(x); } while (0)
static void near(float a, float b) { CHECK(fabsf(a - b) < .001f); }

static int scenario, blocked, restoreDuringStrike;
static float result, otherDamage, magicDamage, beforeMagic, afterMagic, nativeFee = 4.f;

static void native_hit(void *self, const PtrABI *actor, float strength, int type)
{
    (void)self; (void)strength; (void)type;
    ++natives;
    ForgeStat49 *stat = forge_stats49(actor);
    stat->current = fmaxf(0.f, stat->current - nativeFee);
    if (actor->mRef != &playerRef) {
        float foreign = 100; brutal_adjust_weapon225(&foreign, &right, actor); otherDamage = foreign; return;
    }
    if (scenario == 1) return; // actual native miss, no target/adjust callback
    const PtrABI *weapon = gDualDamageHand == 2 || (!gDualStrike && gOffhandStrikeActive) ? &left : &right;
    if (!rightPresent && weapon == &right) weapon = &empty;
    result = 100;
    if (weapon->mRef) {
        brutal_adjust_weapon225(&result, weapon, actor);
        float wrong = 100; brutal_adjust_weapon225(&wrong, weapon == &right ? &left : &right, actor);
        near(wrong, 100);
        beforeMagic = fatigue.current;
        brutal_block225(actor, &empty, 100, 1); // magic shield probe inside on-strike enchantment
        magicDamage = brutal_unarmed225(actor, &empty, 100, 1, 1);
        afterMagic = fatigue.current;
        if (restoreDuringStrike) fatigue.current += 7;
        brutal_invoke225(native_hit, 0, &npc, .2f, 0);
        brutal_block225(actor, weapon, result, blocked);
        brutal_block225(actor, weapon, result, blocked); // same contact delivered twice
    } else {
        if (blocked) brutal_block225(actor, &empty, 100, 1);
        result = brutal_unarmed225(actor, &empty, result, scenario != 2, 1);
    }
}

static void reset(void)
{
    btw_brutal_reset225(&brutalState225); brutalGuardShield225 = brutalGuardReplay225 = 0;
    fatigue = npcFatigue = (ForgeStat49){1000,1000,1000,1000}; writes = natives = sessionReads = statsReads = 0;
    rightPresent = leftPresent = authorized = alive = drawn = logged = gInstalled = forgeStatus49 = 1;
    gDualDamageHand = gDualStrike = gOffhandStrikeActive = scenario = blocked = restoreDuringStrike = 0;
    gShieldHeld=0;shieldReady=npcAuthority=1;
    nativeFee = 4; thread = gGameplayThread = 1;
    rightRecord.type = 0; idRight.text = "test_blade";
    clockMs += 2000;
    memcpy(rightLive + 0x230u, &(void *){&rightRecord}, sizeof(void *));
    memcpy(leftLive + 0x230u, &(void *){&leftRecord}, sizeof(void *));
}

static void sync_session(void)
{
    BtwBrutalSession225 s = {0};
    BTWSkills_BrutalSession225(&s);
    BTWCombat_BrutalSync225(s,&local);
}

static void raise_guard(void)
{
    gShieldHeld=1;brutal_guard_input225(&playerRef,1);
}
static void lower_guard(void)
{
    gShieldHeld=0;brutal_guard_input225(&playerRef,0);
}

static void test_actual_defense(void)
{
    BrutalDefense225 d={0};
    reset();sync_session();raise_guard();clockMs+=100;
    CHECK(brutalState225.guardFresh && brutalGuardShield225==(uintptr_t)left.mRef);
    brutal_defense_begin225(&d,&npc,&local,&right,100);
    CHECK(d.mode==BRUTAL_DEFENSE_PARRY225);
    fatigue.current-=100;brutal_defense_finish225(&d,1);
    near(fatigue.current,1000);CHECK(writes==1 && !d.mode && !brutalState225.guardFresh);
    brutal_defense_finish225(&d,1);CHECK(writes==1);
    brutal_guard_input225(&playerRef,1); // repeat while shield held
    brutal_defense_begin225(&d,&npc,&local,&right,100);
    CHECK(!d.mode);
    lower_guard();raise_guard();clockMs+=501;
    brutal_defense_begin225(&d,&npc,&local,&right,100);CHECK(!d.mode);
    lower_guard();raise_guard();
    brutal_defense_begin225(&d,&npc,&local,&right,100);CHECK(d.mode==BRUTAL_DEFENSE_PARRY225);
    brutal_defense_finish225(&d,0);CHECK(!d.mode && brutalState225.guardFresh);
    brutal_defense_finish225(&d,1);CHECK(writes==1);
    brutal_defense_begin225(&d,&npc,&local,&right,100);fatigue.current-=40;brutal_defense_finish225(&d,1);
    near(fatigue.current,1000);CHECK(writes==2);

    reset();sync_session();raise_guard();brutal_guard_cancel225();
    brutalGuardReplay225=1;raise_guard();brutalGuardReplay225=0;
    brutal_defense_begin225(&d,&npc,&local,&right,100);CHECK(!d.mode);
    lower_guard();raise_guard();leftPresent=0;
    brutal_defense_begin225(&d,&npc,&local,&right,100);CHECK(!d.mode && !brutalState225.guardFresh);
    reset();sync_session();raise_guard();rightRecord.type=9;
    brutal_defense_begin225(&d,&npc,&local,&right,100);CHECK(!d.mode); // bow
    brutal_defense_begin225(&d,&npc,&local,&empty,0);CHECK(!d.mode); // magic probe
    rightRecord.type=0;authorized=0;
    brutal_defense_begin225(&d,&npc,&local,&right,100);CHECK(!d.mode && !writes);

    reset();sync_session();
    brutal_defense_begin225(&d,&local,&npc,&right,100);CHECK(d.mode==BRUTAL_DEFENSE_NPC225);
    npcFatigue.current-=100;brutal_defense_finish225(&d,1);near(npcFatigue.current,915);CHECK(writes==1);
    npcAuthority=0;brutal_defense_begin225(&d,&local,&npc,&right,100);CHECK(!d.mode);
    npcAuthority=1;brutal_defense_begin225(&d,&local,&npc,&right,100);
    npcFatigue.current-=100;npcFatigue.modified+=100;brutal_defense_finish225(&d,1);
    near(npcFatigue.current,815);CHECK(writes==1); // don't roll back unrelated stat changes

    reset();fatigue.current=0;sync_session();
    BrutalScope225 stroke={0};CHECK(brutal_open225(&stroke,&local,.2f,0));brutalScope225=&stroke;
    CHECK(stroke.stroke.weak);
    brutal_defense_begin225(&d,&local,&npc,&right,25);CHECK(d.mode==BRUTAL_DEFENSE_WEAK225);
    npcFatigue.current-=40;brutal_defense_finish225(&d,1);near(npcFatigue.current,1000);
    brutalScope225=0;brutal_close225(&stroke);
    CHECK(!brutalState225.activeSerial && writes==1);

    reset();sync_session();raise_guard();
    brutal_defense_begin225(&d,&npc,&local,&right,100);fatigue.current-=40;++epoch;++challenge;
    brutal_defense_finish225(&d,1);near(fatigue.current,960);CHECK(!writes);
    sync_session();CHECK(!brutalGuardShield225&&!brutalState225.guardFresh);

    reset();authorized=0;sync_session();int before=statsReads,reads=sessionReads;
    for(unsigned i=0;i<1000;++i){++clockMs;brutal_frame225(&local,1);}
    CHECK(statsReads==before && sessionReads==reads && !writes);
}

int main(void)
{
    reset(); blocked = 1;
    brutal_invoke225(native_hit, 0, &local, .2f, 0);
    CHECK(natives == 2); // one actual local call + the simulated nested foreign hit
    CHECK(writes == 2 && brutalScope225 == 0 && !brutalState225.activeSerial);
    near(fatigue.current, 950); near(result, 100); near(otherDamage, 100);
    near(magicDamage, 100); near(beforeMagic, afterMagic);
    near(npcFatigue.current, 996);

    reset(); restoreDuringStrike = 1;
    brutal_invoke225(native_hit, 0, &local, .2f, 0);
    near(fatigue.current, 989); CHECK(writes == 1); // 18 swing fee, +7 enchantment unchanged

    reset(); scenario = 1;
    brutal_invoke225(native_hit, 0, &local, .2f, 0);
    near(fatigue.current, 982); CHECK(natives == 1 && writes == 1);

    reset(); scenario = 1; gDualStrike = 1; gDualDamageHand = 1;
    brutal_invoke225(native_hit, 0, &local, .2f, 0);
    gDualDamageHand = 2;
    brutal_invoke225(native_hit, 0, &local, .2f, 0);
    near(fatigue.current, 952); CHECK(natives == 2 && writes == 2 && brutalState225.lightSeries == 2);

    reset(); fatigue.current = 1;
    brutal_invoke225(native_hit, 0, &local, .2f, 0);
    near(result, 100); near(fatigue.current, 0); CHECK(brutalState225.exhausted);
    fatigue.current = 20;
    brutal_invoke225(native_hit, 0, &local, .2f, 0);
    near(result, 25); CHECK(brutalState225.exhausted); near(magicDamage, 100);
    fatigue.current = 150; clockMs += 1000; sync_session();
    CHECK(!brutalState225.exhausted);
    int probes = sessionReads; clockMs += 50; brutal_frame225(&local, 0);
    CHECK(sessionReads == probes); // frame path has no auth polling
    fatigue.current = 80;
    brutal_invoke225(native_hit, 0, &local, .2f, 0); near(result, 100);

    reset(); rightPresent = 0; fatigue.current = 0; scenario = 2;
    brutal_invoke225(native_hit, 0, &local, .2f, 0); near(result, 0);
    fatigue.current = 20; scenario = 0;
    brutal_invoke225(native_hit, 0, &local, .2f, 0); near(result, 25);

    reset();rightPresent=0;blocked=1;
    brutal_invoke225(native_hit,0,&local,.2f,0);near(fatigue.current,950);
    CHECK(writes==2 && brutalState225.blockSeries==1);

    reset(); authorized = 0; scenario = 1;
    brutal_invoke225(native_hit, 0, &local, .2f, 0);
    near(fatigue.current, 996); CHECK(writes == 0 && !brutalState225.session.epoch);
    reset(); scenario = 1; logged = 0;
    brutal_invoke225(native_hit, 0, &local, .2f, 0); near(fatigue.current, 996); CHECK(!writes);
    reset(); scenario = 1; alive = 0;
    brutal_invoke225(native_hit, 0, &local, .2f, 0); near(fatigue.current, 996); CHECK(!writes);
    reset(); scenario = 1; drawn = 0;
    brutal_invoke225(native_hit, 0, &local, .2f, 0); near(fatigue.current, 996); CHECK(!writes);
    reset(); brutal_invoke225(native_hit, 0, &npc, .2f, 0);
    near(npcFatigue.current, 996); CHECK(!writes && !sessionReads);
    reset(); forgeStatus49 = 0; scenario = 1;
    brutal_invoke225(native_hit, 0, &local, .2f, 0); near(fatigue.current, 996); CHECK(!writes);
    reset(); rightRecord.type = 11; scenario = 1;
    brutal_invoke225(native_hit, 0, &local, .2f, 0); near(fatigue.current, 996); CHECK(!writes);
    reset(); rightRecord.type = 9; scenario = 1;
    brutal_invoke225(native_hit, 0, &local, .2f, 0); near(fatigue.current, 996); CHECK(!writes);
    reset(); idRight.text = "dwr_tool"; scenario = 1;
    brutal_invoke225(native_hit, 0, &local, .2f, 0); near(fatigue.current, 996); CHECK(!writes);
    reset(); thread = 2; scenario = 1;
    brutal_invoke225(native_hit, 0, &local, .2f, 0); near(fatigue.current, 996); CHECK(!writes);
    reset(); gDualDamageHand = 2; leftPresent = 0; scenario = 1;
    brutal_invoke225(native_hit, 0, &local, .2f, 0); near(fatigue.current, 996); CHECK(!writes);

    // Login replacement resets exhaustion, even if the actor pointer is reused.
    reset(); scenario = 1; fatigue.current = 0;
    brutal_invoke225(native_hit, 0, &local, .2f, 0); CHECK(brutalState225.exhausted);
    ++epoch; ++challenge; fatigue.current = 100; clockMs += 1000;
    sync_session(); CHECK(!brutalState225.exhausted);
    test_actual_defense();
    printf("PASS %u production BrutalCombat adapter checks (mock native boundary)\n", checks);
    return 0;
}
