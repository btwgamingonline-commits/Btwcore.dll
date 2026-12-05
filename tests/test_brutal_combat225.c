#include <assert.h>
#include <math.h>
#include <stdio.h>

#include "../source/brutalcombat/BTWBrutalCombat.h"

static unsigned checks;
#define CHECK(x) do { ++checks; assert(x); } while (0)
static void near(float a, float b) { CHECK(fabsf(a - b) < .001f); }
static const BtwBrutalSession225 session = {1, 21, 10020};

static void test_fee_and_guard(void)
{
    BtwBrutalState225 s = {0}; BtwBrutalStrike225 hit;
    CHECK(btw_brutal_begin225(&s, &hit, session, 100, 1000, 1000, 10, .2f));
    near(hit.minimumCost, 18);
    near(btw_brutal_ordinary_extra225(&s, &hit, 996), 14);
    near(btw_brutal_ordinary_extra225(&s, &hit, 982), 0);
    near(btw_brutal_block_extra225(&s, &hit, 982), 32);
    near(btw_brutal_block_extra225(&s, &hit, 950), 0);
    near(hit.paid, 50);
    CHECK(s.blockSeries == 1 && s.lightSeries == 1);
    btw_brutal_finish225(&s, &hit, 1000, 950);
    near(btw_brutal_ordinary_extra225(&s, &hit, 950), 0);
    const float fees[] = {50, 100, 150, 200, 250, 250};
    for (unsigned i = 0; i < 6; ++i) {
        CHECK(btw_brutal_begin225(&s, &hit, session, 200 + i * 100, 1000, 1000, 10, .2f));
        float usual = btw_brutal_ordinary_extra225(&s, &hit, 1000);
        float guard = btw_brutal_block_extra225(&s, &hit, 1000 - usual);
        near(usual + guard, fees[i]);
        CHECK(s.blockSeries <= 6);
        btw_brutal_finish225(&s, &hit, 1000, 1000 - usual - guard);
    }
    CHECK(btw_brutal_begin225(&s, &hit, session, 900, 1000, 1000, 0, .1f));
    // A native fee above the policy is left intact; extra is never negative.
    near(btw_brutal_ordinary_extra225(&s, &hit, 700), 0);
    near(btw_brutal_block_extra225(&s, &hit, 700), 0);
    btw_brutal_finish225(&s, &hit, 1000, 700);
    CHECK(btw_brutal_begin225(&s, &hit, session, 1000, 1000, 1000, 400, 1));
    near(hit.minimumCost, 45);
    near(btw_brutal_ordinary_extra225(&s, &hit, 980), 25);
    near(btw_brutal_block_extra225(&s, &hit, 955), 1000.f / 3.f - 45.f);
    CHECK(s.lightSeries == 8); // charged strike did not increase light series
    btw_brutal_finish225(&s, &hit, 1000, 100);
    CHECK(btw_brutal_begin225(&s, &hit, session, 2501, 1000, 1000, 0, .1f));
    CHECK(s.lightSeries == 1 && s.blockSeries == 0);
    near(hit.minimumCost, 15);
    // An ordinary miss: settle with no guard callback.
    near(btw_brutal_ordinary_extra225(&s, &hit, 999), 14);
    btw_brutal_finish225(&s, &hit, 1000, 985);
    // Continuous melee motion retains the series across a long held charge.
    btw_brutal_activity225(&s, 3000);
    btw_brutal_activity225(&s, 4400);
    btw_brutal_activity225(&s, 5800);
    CHECK(btw_brutal_begin225(&s, &hit, session, 6000, 1000, 1000, 0, .2f));
    CHECK(s.lightSeries == 2);
    btw_brutal_finish225(&s, &hit, 1000, 985);
}

static void test_exhaustion(void)
{
    BtwBrutalState225 s = {0}; BtwBrutalStrike225 hit;
    CHECK(btw_brutal_begin225(&s, &hit, session, 1, 1000, 10, 5, 1));
    CHECK(!hit.weak);
    near(btw_brutal_ordinary_extra225(&s, &hit, 8), 8);
    near(btw_brutal_damage225(&s, &hit, 200, 1), 200);
    btw_brutal_finish225(&s, &hit, 1000, 0);
    CHECK(s.exhausted);
    CHECK(btw_brutal_begin225(&s, &hit, session, 2, 1000, 100, 0, .1f));
    CHECK(hit.weak);
    near(btw_brutal_damage225(&s, &hit, 200, 1), 50);
    near(btw_brutal_damage225(&s, &hit, 200, 0), 0);
    near(btw_brutal_ordinary_extra225(&s, &hit, 99), 14);
    near(btw_brutal_block_extra225(&s, &hit, 85), 0);
    CHECK(!s.blockSeries);
    btw_brutal_finish225(&s, &hit, 1000, 85);
    btw_brutal_observe225(&s, session, 1000, 149);
    CHECK(s.exhausted);
    btw_brutal_observe225(&s, session, 1000, 150);
    CHECK(!s.exhausted);
    // Spending down from a recovered episode without reaching zero is strong.
    CHECK(btw_brutal_begin225(&s, &hit, session, 3, 1000, 25, 0, .1f));
    CHECK(!hit.weak);
    btw_brutal_finish225(&s, &hit, 1000, 10);
    // New depletion can be observed outside melee, e.g. sprinting.
    btw_brutal_observe225(&s, session, 1000, -5);
    CHECK(s.exhausted);
    CHECK(btw_brutal_begin225(&s, &hit, session, 4, 1000, -1, 0, .1f));
    CHECK(hit.weak);
    near(btw_brutal_ordinary_extra225(&s, &hit, -2), 0);
    btw_brutal_finish225(&s, &hit, 1000, -2);
}

static void test_session_and_inputs(void)
{
    BtwBrutalState225 s = {0}; BtwBrutalStrike225 hit, nested, stale;
    CHECK(!btw_brutal_begin225(&s, &hit, (BtwBrutalSession225){0}, 0, 1000, 1000, 0, 1));
    CHECK(!btw_brutal_begin225(&s, &hit, session, 1, NAN, 10, 0, 1));
    CHECK(!btw_brutal_begin225(&s, &hit, session, 1, 0, 10, 0, 1));
    CHECK(!btw_brutal_begin225(&s, &hit, session, 1, 100, INFINITY, 0, 1));
    CHECK(!btw_brutal_begin225(&s, &hit, session, 1, 100, 100, -1, 1));
    CHECK(!btw_brutal_begin225(&s, &hit, session, 1, 100, 100, 0, NAN));
    CHECK(!btw_brutal_begin225(&s, &hit, session, 1, 100, 100, 0, 1.01f));
    CHECK(btw_brutal_begin225(&s, &hit, session, 1000, 1000, 0, 0, 0));
    stale = hit;
    CHECK(!btw_brutal_begin225(&s, &nested, session, 1001, 1000, 0, 0, 0));
    near(btw_brutal_block_extra225(&s, &hit, 0), 0); // no ordinary receipt yet
    near(btw_brutal_damage225(&s, &hit, 100, 1), 25);
    btw_brutal_reset225(&s);
    CHECK(!btw_brutal_live_strike225(&s, &stale));
    BtwBrutalSession225 next = {2, 22, 10021};
    CHECK(btw_brutal_begin225(&s, &hit, next, 10, 1000, 100, 0, 0));
    CHECK(!hit.weak && hit.serial != stale.serial);
    near(btw_brutal_damage225(&s, &stale, 100, 1), 100);
    near(btw_brutal_ordinary_extra225(&s, &stale, 100), 0);
    btw_brutal_finish225(&s, &hit, 1000, 85);
    // A clock regression ends the series, but does not underflow time.
    CHECK(btw_brutal_begin225(&s, &hit, next, 5, 1000, 100, 0, 0));
    CHECK(s.lightSeries == 1 && s.blockSeries == 0);
    btw_brutal_finish225(&s, &hit, 1000, 85);
    btw_brutal_observe225(&s, (BtwBrutalSession225){0}, 1000, 0);
    CHECK(!btw_brutal_session_valid225(s.session) && !s.exhausted);
}

static void test_perfect_guard_and_refunds(void)
{
    BtwBrutalState225 s = {0};
    btw_brutal_observe225(&s, session, 1000, 1000);
    btw_brutal_guard_input225(&s, 100, 1, 1);
    CHECK(btw_brutal_guard_ready225(&s, session, 100));
    CHECK(btw_brutal_guard_ready225(&s, session, 600));
    CHECK(!btw_brutal_guard_ready225(&s, session, 601));
    CHECK(!btw_brutal_guard_ready225(&s, session, 99));
    btw_brutal_guard_input225(&s, 499, 1, 1);
    CHECK(!btw_brutal_guard_ready225(&s, session, 700)); // key repeat is not a new window
    CHECK(btw_brutal_guard_claim225(&s, session, 590));
    CHECK(!btw_brutal_guard_claim225(&s, session, 591));
    btw_brutal_guard_input225(&s, 600, 1, 1);
    CHECK(!btw_brutal_guard_ready225(&s, session, 600));
    btw_brutal_guard_input225(&s, 601, 0, 0);
    btw_brutal_guard_input225(&s, 602, 1, 1);
    CHECK(btw_brutal_guard_ready225(&s, session, 700));
    btw_brutal_guard_cancel225(&s); // unequip or animation/controller rebuild
    btw_brutal_guard_input225(&s, 710, 1, 1);
    CHECK(!btw_brutal_guard_ready225(&s, session, 710));
    btw_brutal_guard_input225(&s, 711, 0, 0);
    btw_brutal_observe225(&s, session, 1000, 0);
    btw_brutal_guard_input225(&s, 712, 1, 1);
    CHECK(!btw_brutal_guard_ready225(&s, session, 712));
    btw_brutal_observe225(&s, session, 1000, 900);
    CHECK(!btw_brutal_guard_ready225(&s, session, 713));
    btw_brutal_guard_input225(&s, 714, 0, 0);
    btw_brutal_guard_input225(&s, 715, 1, 1);
    CHECK(btw_brutal_guard_ready225(&s, session, 716));
    BtwBrutalSession225 other = {2, 22, 10021};
    CHECK(!btw_brutal_guard_claim225(&s, other, 716));
    btw_brutal_observe225(&s, other, 1000, 900);
    CHECK(!s.guardDown && !s.guardFresh);
    near(btw_brutal_defense_refund225(1000, 900, .85f), 15);
    near(btw_brutal_defense_refund225(1000, 900, 0), 100);
    near(btw_brutal_defense_refund225(1000, 900, 1), 0);
    near(btw_brutal_defense_refund225(900, 1000, 0), 0);
    near(btw_brutal_defense_refund225(-10, -20, .5f), 5);
    near(btw_brutal_defense_refund225(NAN, 1, 0), 0);
    near(btw_brutal_defense_refund225(1, INFINITY, 0), 0);
    near(btw_brutal_defense_refund225(10, 0, -1), 0);
    near(btw_brutal_defense_refund225(10, 0, 2), 0);
}

static void test_finisher_after_armor(void)
{
    near(btw_finisher_damage231(97.5f,150.f,1000.f,200.f,1000.f),150.f);
    near(btw_finisher_damage231(97.4f,150.f,1000.f,200.f,1000.f),97.4f);
    near(btw_finisher_damage231(120.f,151.f,1000.f,200.f,1000.f),120.f);
    near(btw_finisher_damage231(120.f,150.f,1000.f,199.f,1000.f),120.f);
    near(btw_finisher_damage231(160.f,150.f,1000.f,200.f,1000.f),160.f);
    near(btw_finisher_damage231(0.f,150.f,1000.f,200.f,1000.f),0.f);
    near(btw_finisher_damage231(90.f,0.f,1000.f,200.f,1000.f),90.f);
    near(btw_finisher_damage231(120.f,150.f,NAN,200.f,1000.f),120.f);
    near(btw_finisher_damage231(120.f,150.f,1000.f,200.f,INFINITY),120.f);
}

int main(void)
{
    test_fee_and_guard();
    test_exhaustion();
    test_session_and_inputs();
    test_perfect_guard_and_refunds();
    test_finisher_after_armor();
    printf("PASS %u BrutalCombat policy checks\n", checks);
    return 0;
}
