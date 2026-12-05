#ifndef BTW_BRUTAL_RUNTIME225_H
#define BTW_BRUTAL_RUNTIME225_H

#include "../brutalcombat/BTWBrutalCombat.h"

/* Adapter to the existing, ClassicGrid-verified Forge and Combat hooks.
 * Read the actual striking slot, never manufacture a hit or change a slot.
 * Only the local, authenticated player owns the policy; replicas and NPCs
 * retain the existing damage/animation pipeline. */
int BTWSkills_BrutalSession225(BtwBrutalSession225 *out);
int BTWSkills_IsLocalConsumptionActor(const void *actor);
#ifdef BTW_CORE_PRIVATE
void BTWCore_Log(const char *);
#endif

typedef struct {
    PtrABI actor, weapon;
    BtwBrutalStrike225 stroke;
    float strength;
    unsigned armed;
} BrutalScope225;

static BtwBrutalState225 brutalState225;
static BrutalScope225 *brutalScope225;
static uintptr_t brutalGuardShield225;
static unsigned brutalGuardReplay225;

enum { BRUTAL_DEFENSE_NONE225, BRUTAL_DEFENSE_PARRY225,
       BRUTAL_DEFENSE_NPC225, BRUTAL_DEFENSE_WEAK225 };
typedef struct {
    PtrABI victim;
    BtwBrutalSession225 session;
    ForgeStat49 before;
    ULONGLONG contactAt;
    unsigned mode;
} BrutalDefense225;

int BTWCombat_BrutalAvailable225(void)
{
    return gInstalled && (forgeStatus49 & 1u) && forgeFatigue49 && forgeSetFatigue49;
}

static int brutal_game_thread225(void)
{
    return gGameplayThread && GetCurrentThreadId() == gGameplayThread;
}

static int brutal_local_candidate225(const PtrABI *actor)
{
    return BTWCombat_BrutalAvailable225() && brutal_game_thread225() &&
        readable(actor, sizeof(*actor)) && actor->mRef && !actor->mContainerStore &&
        live_ref_is_player(actor->mRef);
}

static int brutal_local225(const PtrABI *actor)
{
    return brutal_local_candidate225(actor) && BTWSkills_IsLocalConsumptionActor(actor);
}

static int brutal_stat225(const PtrABI *actor, void **statsOut, ForgeStat49 *out)
{
    void *stats = forge_stats49(actor);
    const ForgeStat49 *fatigue = stats ? forgeFatigue49(stats) : 0;
    if (!readable(fatigue, sizeof(*fatigue))) return 0;
    *out = *fatigue;
    if (!(out->base > 0.f && out->base < 1.e20f &&
          out->current > -1.e20f && out->current < 1.e20f)) return 0;
    *statsOut = stats;
    return 1;
}

static int brutal_fatigue225(const PtrABI *actor, void **statsOut, ForgeStat49 *out)
{
    return brutal_local225(actor) && brutal_stat225(actor, statsOut, out);
}

static void brutal_clear225(void)
{
#ifdef BTW_CORE_PRIVATE
    if (brutalState225.session.epoch) BTWCore_Log("Brutal226 session ended; baseline combat restored.");
#endif
    if (brutalState225.session.epoch || brutalState225.guardDown || brutalState225.activeSerial)
        btw_brutal_reset225(&brutalState225);
    brutalGuardShield225 = 0;
}

/* Piggyback on the existing Spellforge state sync. No second polling timer,
 * no read of actor stats for disabled sessions, no NPC scan. */
void BTWCombat_BrutalSync225(BtwBrutalSession225 session, const void *actor)
{
    if (!brutal_game_thread225() || brutalScope225) return;
    if (!BTWCombat_BrutalAvailable225() || !btw_brutal_session_valid225(session)) {
        brutal_clear225(); return;
    }
    void *stats = 0;
    ForgeStat49 fatigue;
    if (!brutal_fatigue225((const PtrABI *)actor, &stats, &fatigue)) {
        brutal_clear225(); return;
    }
    int changed=!btw_brutal_session_equal225(brutalState225.session, session);
    if (changed)
        brutalGuardShield225 = 0;
    btw_brutal_observe225(&brutalState225, session, fatigue.base, fatigue.current);
#ifdef BTW_CORE_PRIVATE
    if (changed && brutalState225.session.epoch) BTWCore_Log("Brutal226 authenticated 225 fatigue/guard policy active.");
#endif
}

static void brutal_guard_cancel225(void)
{
    if (brutalState225.guardFresh) btw_brutal_guard_cancel225(&brutalState225);
    brutalGuardShield225 = 0;
}

static void brutal_guard_input225(void *player, int down)
{
    if (!brutal_game_thread225()) return;
    if (!down) {
        if (brutalState225.guardDown) btw_brutal_guard_input225(&brutalState225, 0, 0, 0);
        brutalGuardShield225 = 0; return;
    }
    if (brutalGuardReplay225) { brutal_guard_cancel225(); return; }
    if (brutalState225.guardDown) return; /* a held input is not a new press */
    BtwBrutalSession225 session = {0};
    if (!BTWCombat_BrutalAvailable225() || !gShieldHeld || !player ||
        !BTWSkills_BrutalSession225(&session)) return;
    PtrABI actor = {0}, shield = {0};
    void *inv = player_inventory(player, &actor), *stats = 0;
    ForgeStat49 fatigue;
    if (!inv || !player_shield_block_ready(player) || !slot_ptr(inv, SLOT_LEFT, &shield) ||
        !brutal_fatigue225(&actor, &stats, &fatigue)) return;
    if (!btw_brutal_session_equal225(brutalState225.session, session))
        brutalGuardShield225 = 0;
    btw_brutal_observe225(&brutalState225, session, fatigue.base, fatigue.current);
    btw_brutal_guard_input225(&brutalState225, GetTickCount64(), 1, 1);
    if (brutalState225.guardFresh) brutalGuardShield225 = (uintptr_t)shield.mRef;
}

static int brutal_same225(const PtrABI *a, const PtrABI *b)
{
    return readable(a, sizeof(*a)) && readable(b, sizeof(*b)) && forge_same49(a, b);
}

static int brutal_open225(BrutalScope225 *scope, const PtrABI *actor, float strength, int type)
{
    if (!brutal_local_candidate225(actor) || type < 0 || type > 2) return 0;
    BtwBrutalSession225 session = {0};
    if (!BTWSkills_BrutalSession225(&session)) {
        brutal_clear225();
        return 0;
    }
    if (!BTWSkills_IsLocalConsumptionActor(actor) || !BTWCombat_ActorAlive(actor) ||
        !ptr_draws_weapon(actor) || !local_attack(actor)) return 0;
    void *inventory = actor_inventory(actor);
    if (!inventory) return 0;
    const int hand = gDualDamageHand == 2 || (!gDualStrike && gOffhandStrikeActive) ? 2 : 1;
    PtrABI item = {0};
    float weight = 0.f;
    int armed = slot_ptr(inventory, hand == 2 ? SLOT_LEFT : SLOT_RIGHT, &item);
    if (armed) {
        short weaponType = -1;
        const NativeString *id = 0;
        if (!weapon_info(&item, &weaponType, &id) || weaponType < 0 || weaponType > 8 ||
            !ns_data(id) || ns_prefix(id, "dwr_")) return 0;
        /* WEAP.WPDT layout validated by the existing weapon_info classifier.
         * mWeight is the first float in that same record; no new native calls. */
        void *live = ptr_live(&item);
        if (!readable(live, 0x238u)) return 0;
        const void *base = *(void **)((char *)live + 0x230u);
        if (!readable(base, sizeof(weight))) return 0;
        memcpy(&weight, base, sizeof(weight));
    } else if (hand != 1) {
        /* A disappeared offhand is a cancelled strike, never bare hands. */
        return 0;
    }
    void *stats = 0;
    ForgeStat49 fatigue;
    if (!brutal_fatigue225(actor, &stats, &fatigue)) return 0;
    if (!btw_brutal_session_equal225(brutalState225.session, session))
        brutalGuardShield225 = 0;
    if (!btw_brutal_begin225(&brutalState225, &scope->stroke, session, GetTickCount64(),
            fatigue.base, fatigue.current, weight, strength)) return 0;
    scope->actor = *actor;
    scope->weapon = item;
    scope->strength = strength;
    scope->armed = armed != 0;
    return 1;
}

static BrutalScope225 *brutal_match225(const PtrABI *actor, const PtrABI *weapon, int armed)
{
    if (!brutal_game_thread225()) return 0;
    BrutalScope225 *scope = brutalScope225;
    if (!scope || scope->armed != (unsigned)armed || !brutal_same225(actor, &scope->actor) ||
        !btw_brutal_live_strike225(&brutalState225, &scope->stroke)) return 0;
    if (armed) return brutal_same225(weapon, &scope->weapon) ? scope : 0;
    return (!weapon || (readable(weapon, sizeof(*weapon)) && !weapon->mRef)) ? scope : 0;
}

static BrutalScope225 *brutal_melee_scope225(const PtrABI *actor, const PtrABI *weapon)
{
    if (!brutalScope225) return 0;
    if (!weapon || (readable(weapon, sizeof(*weapon)) && !weapon->mRef))
        return brutal_match225(actor, weapon, 0);
    return brutal_match225(actor, weapon, 1);
}

static void brutal_settle225(BrutalScope225 *scope, int blocked)
{
    if (!scope || (blocked ? scope->stroke.blockDone : scope->stroke.ordinaryDone)) return;
    void *stats = 0;
    ForgeStat49 fatigue;
    if (!brutal_fatigue225(&scope->actor, &stats, &fatigue)) return;
    float extra = blocked ? btw_brutal_block_extra225(&brutalState225, &scope->stroke, fatigue.current) :
        btw_brutal_ordinary_extra225(&brutalState225, &scope->stroke, fatigue.current);
    if (extra > 0.f && extra <= fatigue.current) {
        fatigue.current -= extra;
        forgeSetFatigue49(stats, &fatigue);
    }
}

static void brutal_close225(BrutalScope225 *scope)
{
    if (!scope->stroke.serial) return;
    /* A miss also spent native fatigue. No separate synthetic attack packet. */
    brutal_settle225(scope, 0);
    void *stats = 0;
    ForgeStat49 fatigue = {0};
    (void)brutal_fatigue225(&scope->actor, &stats, &fatigue);
    btw_brutal_finish225(&brutalState225, &scope->stroke, fatigue.base, fatigue.current);
}

static void brutal_invoke225(NpcHitFn native, void *self, const PtrABI *actor, float strength, int type)
{
    if (!native) return;
    if (!brutal_game_thread225()) { native(self, actor, strength, type); return; }
    BrutalScope225 *parent = brutalScope225;
    BrutalScope225 scope = {0};
    /* A reentrant native hit (enchantment/other actor) must not inherit the
     * outer physical stroke. Two real paired-hand invocations are sequential. */
    if (!parent && !brutal_open225(&scope, actor, strength, type)) {
        native(self, actor, strength, type);
        return;
    }
    brutalScope225 = parent ? 0 : &scope;
#if defined(_WIN32)
    int completed = 0;
    __try {
        native(self, actor, strength, type);
        completed = 1;
    } __finally {
        /* Windows x64 unwind cleanup, same compiler/SEH ABI as the current
         * EnchantmentFix. Never leave a pointer to a departed stack frame. */
        brutalScope225 = parent;
        if (!parent) {
            if (completed) {
                __try {
                    brutal_close225(&scope);
                } __finally {
                    /* A failure while reading/writing the final native stat
                     * must not strand the active serial after this call. */
                    if (brutalState225.activeSerial) brutal_clear225();
                }
            } else brutal_clear225();
        }
    }
#else
    native(self, actor, strength, type);
    brutalScope225 = parent;
    if (!parent) brutal_close225(&scope);
#endif
}

static void brutal_adjust_weapon225(float *damage, const PtrABI *weapon, const PtrABI *actor)
{
    if (!damage) return;
    BrutalScope225 *scope = brutal_match225(actor, weapon, 1);
    if (!scope) return;
    /* Native Npc::hit already paid its GMST fatigue, and its on-strike
     * enchantment has not run yet. Do not undo fatigue restored by magic. */
    brutal_settle225(scope, 0);
    *damage = btw_brutal_damage225(&brutalState225, &scope->stroke, *damage, 1);
}

static void brutal_block225(const PtrABI *actor, const PtrABI *weapon, float damage, unsigned blocked)
{
    if (!blocked || !(damage > 0.f && damage < 1.e30f)) return;
    BrutalScope225 *scope = brutal_melee_scope225(actor, weapon);
    /* A real unarmed contact has no adjustWeaponDamage callback. Settle its
     * ordinary fee at the first positive native block, before the guard fee.
     * Empty-weapon zero-damage magic shield probes still cannot match. */
    if (scope) { brutal_settle225(scope, 0); brutal_settle225(scope, 1); }
}

static float brutal_unarmed225(const PtrABI *actor, const PtrABI *weapon, float damage,
    unsigned health, unsigned successful)
{
    if (!successful) return damage;
    BrutalScope225 *scope = brutal_match225(actor, weapon, 0);
    if (!scope) return damage;
    brutal_settle225(scope, 0);
    return btw_brutal_damage225(&brutalState225, &scope->stroke, damage, health != 0);
}

/* Only refund actual costs for a successful NATIVE melee block. The normal
 * block chance, facing, shield durability, packets and existing Forge ranks
 * are unchanged. NPC defense may be written only by its native owner. */
static void brutal_defense_begin225(BrutalDefense225 *receipt, const PtrABI *attacker,
    const PtrABI *victim, const PtrABI *weapon, float damage)
{
    if (!receipt) return;
    *receipt = (BrutalDefense225){0};
    if (!brutalState225.session.epoch || !brutal_game_thread225() ||
        !(damage > 0.f && damage < 1.e30f) || !readable(attacker, sizeof(*attacker)) ||
        !readable(victim, sizeof(*victim)) || !attacker->mRef || !victim->mRef ||
        brutal_same225(attacker, victim)) return;
    const int local = live_ref_is_player(victim->mRef);
    if (local) {
        if (!gShieldHeld || !brutalGuardShield225 || !brutalState225.guardFresh) return;
    } else if (!combat_npc82(victim) || !local_attack(victim)) return;
    BrutalScope225 *scope = brutal_melee_scope225(attacker, weapon);
    if (!scope) {
        short type = -1; const NativeString *id = 0;
        if (!readable(weapon, sizeof(*weapon)) || !weapon->mRef ||
            !weapon_info(weapon, &type, &id) || type < 0 || type > 8 ||
            !ns_data(id) || ns_prefix(id, "dwr_")) return;
    }
    BtwBrutalSession225 session = {0};
    if (!BTWCombat_BrutalAvailable225() || !BTWSkills_BrutalSession225(&session) ||
        !btw_brutal_session_equal225(brutalState225.session, session)) return;
    unsigned mode = BRUTAL_DEFENSE_NONE225;
    ULONGLONG now = GetTickCount64();
    if (local) {
        if (!brutal_local225(victim) ||
            !btw_brutal_guard_ready225(&brutalState225, session, now)) return;
        void *inv = actor_inventory(victim); PtrABI shield = {0};
        if (!inv || !slot_ptr(inv, SLOT_LEFT, &shield) ||
            (uintptr_t)shield.mRef != brutalGuardShield225) {
            brutal_guard_cancel225(); return;
        }
        mode = BRUTAL_DEFENSE_PARRY225;
    } else {
        mode = scope && scope->stroke.weak ? BRUTAL_DEFENSE_WEAK225 : BRUTAL_DEFENSE_NPC225;
    }
    void *stats = 0;
    ForgeStat49 fatigue;
    if (!BTWCombat_ActorAlive(victim) || !brutal_stat225(victim, &stats, &fatigue)) return;
    receipt->victim = *victim; receipt->session = session; receipt->before = fatigue;
    receipt->contactAt = now; receipt->mode = mode;
}

static void brutal_defense_finish225(BrutalDefense225 *receipt, unsigned blocked)
{
    if (!receipt || !receipt->mode) return;
    unsigned mode = receipt->mode; receipt->mode = BRUTAL_DEFENSE_NONE225;
    if (!blocked) return;
    BtwBrutalSession225 session = {0};
    if (!brutal_game_thread225() || !BTWSkills_BrutalSession225(&session) ||
        !btw_brutal_session_equal225(session, receipt->session)) return;
    if (mode == BRUTAL_DEFENSE_PARRY225) {
        if (!brutal_local225(&receipt->victim) ||
            !btw_brutal_guard_claim225(&brutalState225, session, receipt->contactAt)) return;
        brutalGuardShield225 = 0;
    } else if (!combat_npc82(&receipt->victim) || !local_attack(&receipt->victim)) return;
    void *stats = 0; ForgeStat49 after;
    if (!BTWCombat_ActorAlive(&receipt->victim) ||
        !brutal_stat225(&receipt->victim, &stats, &after)) return;
    /* A contemporaneous stat modifier is not a native block cost. */
    if (after.base != receipt->before.base || after.modified != receipt->before.modified ||
        after.currentModified != receipt->before.currentModified) return;
    float refund = btw_brutal_defense_refund225(receipt->before.current, after.current,
        mode == BRUTAL_DEFENSE_NPC225 ? .85f : 0.f);
    if (refund > 0.f) {
        after.current += refund;
        if (after.current > receipt->before.current) after.current = receipt->before.current;
        forgeSetFatigue49(stats, &after);
    }
}

static void brutal_frame225(const PtrABI *actor, int active)
{
    (void)actor;
    /* No global or native stat lookup here. The old 4 Hz/1 Hz probe is gone. */
    if (!brutalState225.session.epoch || !brutal_game_thread225() || brutalScope225) return;
    if (!gShieldHeld && brutalGuardShield225) brutal_guard_cancel225();
    if (active) btw_brutal_activity225(&brutalState225, GetTickCount64());
}

#endif
