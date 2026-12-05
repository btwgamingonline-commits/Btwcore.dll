#include "BTWBrutalCombat.h"

/* Independent C implementation of the combat/stamina ideas evaluated in
 * Brutal Morrowind v0.3.4. ClassicGrid supplies executed stroke strength, not
 * its newer quick/charge state. A < 0.5 native stroke is treated as light.
 * Fees are a FLOOR of native spending, never a refund of native spending.
 * This deliberately preserves Morrowind GMSTs and BTW class effects. */

#define BRUTAL_SERIES_MS225 UINT64_C(1500)
#define BRUTAL_GUARD_MS225 UINT64_C(500)
#define BRUTAL_FATIGUE_LIMIT225 1.0e20f
#define BRUTAL_RECOVERY225 0.15f

static float low225(float a, float b) { return a < b ? a : b; }
static float high225(float a, float b) { return a > b ? a : b; }
static float clamp225(float v, float low, float high) { return low225(high225(v, low), high); }

static int fatigue_valid225(float base, float current)
{
    /* Ordered comparisons reject NaN/Inf as well as invalid native values. */
    return base > 0.f && base < BRUTAL_FATIGUE_LIMIT225 &&
        current > -BRUTAL_FATIGUE_LIMIT225 && current < BRUTAL_FATIGUE_LIMIT225;
}

int btw_brutal_session_valid225(BtwBrutalSession225 s)
{
    return s.epoch && s.epoch <= UINT32_C(1999999999) &&
        s.marker && s.marker <= UINT32_C(2147483647) &&
        s.challenge && s.challenge <= UINT32_C(2147483647);
}

int btw_brutal_session_equal225(BtwBrutalSession225 a, BtwBrutalSession225 b)
{
    return a.epoch == b.epoch && a.marker == b.marker && a.challenge == b.challenge;
}

void btw_brutal_reset225(BtwBrutalState225 *s)
{
    if (!s) return;
    /* Retain the sequence across reset, so a stale receipt cannot become live. */
    const uint32_t previous = s->serial;
    *s = (BtwBrutalState225){0};
    s->serial = previous;
}

void btw_brutal_activity225(BtwBrutalState225 *s, uint64_t now)
{
    if (!s || !btw_brutal_session_valid225(s->session)) return;
    if (!s->hasActivity || now < s->lastActivity || now - s->lastActivity > BRUTAL_SERIES_MS225) {
        s->lightSeries = 0;
        s->blockSeries = 0;
    }
    s->hasActivity = 1;
    s->lastActivity = now;
}

static void observe_exhaustion225(BtwBrutalState225 *s, float base, float current)
{
    if (!fatigue_valid225(base, current)) return;
    if (current <= 0.f) s->exhausted = 1;
    else if (current >= BRUTAL_RECOVERY225 * base) s->exhausted = 0;
}

void btw_brutal_observe225(BtwBrutalState225 *s, BtwBrutalSession225 session,
    float base, float current)
{
    if (!s || s->activeSerial) return;
    if (!btw_brutal_session_valid225(session)) {
        btw_brutal_reset225(s);
        return;
    }
    if (!btw_brutal_session_equal225(s->session, session)) {
        btw_brutal_reset225(s);
        s->session = session;
    }
    observe_exhaustion225(s, base, current);
}

int btw_brutal_begin225(BtwBrutalState225 *s, BtwBrutalStrike225 *hit,
    BtwBrutalSession225 session, uint64_t now, float base, float current,
    float weight, float strength)
{
    if (!s || !hit || s->activeSerial) return 0;
    *hit = (BtwBrutalStrike225){0};
    if (!btw_brutal_session_valid225(session)) {
        btw_brutal_reset225(s);
        return 0;
    }
    if (!btw_brutal_session_equal225(s->session, session)) {
        btw_brutal_reset225(s);
        s->session = session;
    }
    if (!fatigue_valid225(base, current) || !(weight >= 0.f && weight <= 1.e6f) ||
        !(strength >= 0.f && strength <= 1.f)) return 0;

    btw_brutal_activity225(s, now);
    observe_exhaustion225(s, base, current);
    const unsigned light = strength < .5f;
    float ratio = clamp225(.012f + .0006f * weight, .015f, .04f);
    if (light) {
        if (s->lightSeries < 12u) ++s->lightSeries;
        unsigned extra = s->lightSeries > 4u ? s->lightSeries - 4u : 0u;
        ratio *= low225(1.6f, 1.f + .08f * (float)extra);
    } else {
        ratio *= 1.f + .75f * strength;
    }
    if (++s->serial == 0) ++s->serial;
    s->activeSerial = s->serial;
    hit->serial = s->serial;
    hit->session = session;
    hit->before = current;
    hit->maximum = base;
    hit->minimumCost = base * low225(.045f, ratio);
    hit->light = light;
    hit->weak = s->exhausted;
    return 1;
}

int btw_brutal_live_strike225(const BtwBrutalState225 *s, const BtwBrutalStrike225 *hit)
{
    return s && hit && hit->serial && s->activeSerial == hit->serial &&
        btw_brutal_session_equal225(s->session, hit->session);
}

static float extra225(BtwBrutalStrike225 *hit, float target, float current)
{
    if (current <= 0.f) return 0.f;
    float additional = low225(current, high225(0.f, target - hit->paid));
    hit->paid += additional;
    return additional;
}

float btw_brutal_ordinary_extra225(BtwBrutalState225 *s, BtwBrutalStrike225 *hit, float current)
{
    if (!btw_brutal_live_strike225(s, hit) || hit->ordinaryDone ||
        !fatigue_valid225(hit->maximum, current)) return 0.f;
    hit->ordinaryDone = 1;
    /* Sample the native fee only at the native swing's first suitable point,
     * not again after on-strike enchantments or on repeated block callbacks. */
    hit->paid = high225(0.f, hit->before - current);
    return extra225(hit, hit->minimumCost, current);
}

float btw_brutal_block_extra225(BtwBrutalState225 *s, BtwBrutalStrike225 *hit, float current)
{
    if (!btw_brutal_live_strike225(s, hit) || !hit->ordinaryDone || hit->blockDone ||
        !fatigue_valid225(hit->maximum, current)) return 0.f;
    hit->blockDone = 1;
    if (hit->weak) return 0.f;

    float ratio = 1.f / 3.f;
    if (hit->light) {
        if (s->blockSeries < 6u) ++s->blockSeries;
        ratio = clamp225(.05f * (float)(s->blockSeries - 1u), .05f, .25f);
    }
    /* A blocked swing replaces the minimum total bill with a guard bill.
     * It never adds both full prices, even if a sweep contacts two guards. */
    return extra225(hit, hit->maximum * ratio, current);
}

void btw_brutal_finish225(BtwBrutalState225 *s, BtwBrutalStrike225 *hit, float base, float current)
{
    if (!btw_brutal_live_strike225(s, hit)) return;
    observe_exhaustion225(s, base, current);
    s->activeSerial = 0;
    hit->serial = 0;
}

float btw_brutal_damage225(const BtwBrutalState225 *s, const BtwBrutalStrike225 *hit,
    float damage, int health)
{
    if (!btw_brutal_live_strike225(s, hit) || !hit->weak ||
        !(damage > 0.f && damage < 1.e30f)) return damage;
    return health ? damage * .25f : 0.f;
}

void btw_brutal_guard_input225(BtwBrutalState225 *s, uint64_t now, int down, int eligible)
{
    if (!s) return;
    if (!down) {
        s->guardDown = s->guardFresh = 0;
        s->guardOpenedAt = 0;
        return;
    }
    if (!s->guardDown) {
        s->guardDown = 1;
        s->guardFresh = eligible && !s->exhausted && btw_brutal_session_valid225(s->session);
        s->guardOpenedAt = s->guardFresh ? now : 0;
    } else if (!eligible) {
        btw_brutal_guard_cancel225(s);
    }
}

void btw_brutal_guard_cancel225(BtwBrutalState225 *s)
{
    if (!s) return;
    /* Keep guardDown until a real release. Camera/weapon changes are not
     * a second physical press and must not create another parry. */
    s->guardFresh = 0;
    s->guardOpenedAt = 0;
}

int btw_brutal_guard_ready225(const BtwBrutalState225 *s, BtwBrutalSession225 session, uint64_t now)
{
    return s && s->guardDown && s->guardFresh && !s->exhausted &&
        btw_brutal_session_valid225(session) && btw_brutal_session_equal225(s->session, session) &&
        now >= s->guardOpenedAt && now - s->guardOpenedAt <= BRUTAL_GUARD_MS225;
}

int btw_brutal_guard_claim225(BtwBrutalState225 *s, BtwBrutalSession225 session, uint64_t now)
{
    if (!btw_brutal_guard_ready225(s, session, now)) return 0;
    btw_brutal_guard_cancel225(s);
    return 1;
}

float btw_brutal_defense_refund225(float before, float after, float retained)
{
    if (!(before > -BRUTAL_FATIGUE_LIMIT225 && before < BRUTAL_FATIGUE_LIMIT225 &&
          after > -BRUTAL_FATIGUE_LIMIT225 && after < BRUTAL_FATIGUE_LIMIT225 &&
          retained >= 0.f && retained <= 1.f && after < before)) return 0.f;
    return (before - after) * (1.f - retained);
}

/* Same contact thresholds as the Engine 231 native path. The Windows
 * adapter calls this with damage already resolved by armor and difficulty. */
float btw_finisher_damage231(float damage, float health, float maximum, float fatigue, float fatigueMaximum)
{
    if (damage > 0.f && damage < 1.e6f && health > 0.f &&
        maximum > 0.f && maximum < 1.e9f && health <= maximum * .15f &&
        damage >= health * .65f && fatigueMaximum > 0.f && fatigueMaximum < 1.e9f &&
        fatigue >= fatigueMaximum * .20f && fatigue <= fatigueMaximum)
        return high225(damage, health);
    return damage;
}
