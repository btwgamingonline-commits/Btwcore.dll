#ifndef BTW_BRUTAL_RUNTIME225_H
#define BTW_BRUTAL_RUNTIME225_H

#include "../brutalcombat/BTWBrutalCombat.h"

/* Adapter to the existing, ClassicGrid-verified Forge and Combat hooks.
 * Read the actual striking slot, never manufacture a hit or change a slot.
 * Only the local, authenticated player owns the policy; replicas and NPCs
 * retain the existing damage/animation pipeline. */
int BTWSkills_BrutalSession225(BtwBrutalSession225 *out);
int BTWSkills_IsLocalConsumptionActor(const void *actor);

typedef struct {
    PtrABI actor, weapon;
    BtwBrutalStrike225 stroke;
    unsigned armed;
} BrutalScope225;

static BtwBrutalState225 brutalState225;
static BrutalScope225 *brutalScope225;
static ULONGLONG brutalProbeAt225;

int BTWCombat_BrutalAvailable225(void)
{
    return gInstalled && (forgeStatus49 & 1u) && forgeFatigue49 && forgeSetFatigue49;
}

static int brutal_game_thread225(void)
{
    return gGameplayThread && GetCurrentThreadId() == gGameplayThread;
}

static int brutal_local225(const PtrABI *actor)
{
    return BTWCombat_BrutalAvailable225() && brutal_game_thread225() &&
        readable(actor, sizeof(*actor)) && actor->mRef && !actor->mContainerStore &&
        live_ref_is_player(actor->mRef) && BTWSkills_IsLocalConsumptionActor(actor);
}

static int brutal_fatigue225(const PtrABI *actor, void **statsOut, ForgeStat49 *out)
{
    if (!brutal_local225(actor)) return 0;
    void *stats = forge_stats49(actor);
    const ForgeStat49 *fatigue = stats ? forgeFatigue49(stats) : 0;
    if (!readable(fatigue, sizeof(*fatigue))) return 0;
    *out = *fatigue;
    if (!(out->base > 0.f && out->base < 1.e20f &&
          out->current > -1.e20f && out->current < 1.e20f)) return 0;
    *statsOut = stats;
    return 1;
}

static int brutal_same225(const PtrABI *a, const PtrABI *b)
{
    return readable(a, sizeof(*a)) && readable(b, sizeof(*b)) && forge_same49(a, b);
}

static int brutal_open225(BrutalScope225 *scope, const PtrABI *actor, float strength, int type)
{
    if (!brutal_local225(actor) || type < 0 || type > 2 || !BTWCombat_ActorAlive(actor) ||
        !ptr_draws_weapon(actor) || !local_attack(actor)) return 0;
    BtwBrutalSession225 session = {0};
    if (!BTWSkills_BrutalSession225(&session)) {
        btw_brutal_reset225(&brutalState225);
        return 0;
    }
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
    if (!btw_brutal_begin225(&brutalState225, &scope->stroke, session, GetTickCount64(),
            fatigue.base, fatigue.current, weight, strength)) return 0;
    scope->actor = *actor;
    scope->weapon = item;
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
            if (completed) brutal_close225(&scope);
            else btw_brutal_reset225(&brutalState225);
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
    BrutalScope225 *scope = brutal_match225(actor, weapon, 1);
    /* Require the exact armed stroke and completed native ordinary fee.
     * Empty-weapon magic shield probes cannot be billed as melee blocks. */
    if (scope && scope->stroke.ordinaryDone) brutal_settle225(scope, 1);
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

static void brutal_frame225(const PtrABI *actor, int active)
{
    if (!BTWCombat_BrutalAvailable225() || !brutal_game_thread225() || brutalScope225) return;
    ULONGLONG now = GetTickCount64();
    if (active && btw_brutal_session_valid225(brutalState225.session))
        btw_brutal_activity225(&brutalState225, now);
    const unsigned interval = brutalState225.session.epoch ? 250u : 1000u;
    if (brutalProbeAt225 && now >= brutalProbeAt225 && now - brutalProbeAt225 < interval) return;
    brutalProbeAt225 = now;
    BtwBrutalSession225 session = {0};
    if (!BTWSkills_BrutalSession225(&session)) { btw_brutal_reset225(&brutalState225); return; }
    void *stats = 0;
    ForgeStat49 fatigue;
    if (brutal_fatigue225(actor, &stats, &fatigue))
        btw_brutal_observe225(&brutalState225, session, fatigue.base, fatigue.current);
}

#endif
