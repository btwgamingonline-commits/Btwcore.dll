#ifndef BTW_BRUTAL_COMBAT_225_H
#define BTW_BRUTAL_COMBAT_225_H

#include <stdint.h>

/* Embedded gameplay policy, independent of the engine ABI.
 * One transient state per LOCAL player. No owned engine pointers, storage,
 * threads, input hooks, packets or class/skill IDs. The server opts in. */
typedef struct {
    uint32_t epoch, marker, challenge;
} BtwBrutalSession225;

typedef struct {
    BtwBrutalSession225 session;
    uint64_t lastActivity, guardOpenedAt;
    uint32_t serial, activeSerial;
    unsigned hasActivity, lightSeries, blockSeries, exhausted;
    unsigned guardDown, guardFresh;
} BtwBrutalState225;

typedef struct {
    BtwBrutalSession225 session;
    uint32_t serial;
    float before, maximum, minimumCost, paid;
    unsigned light, weak, ordinaryDone, blockDone;
} BtwBrutalStrike225;

int btw_brutal_session_valid225(BtwBrutalSession225 session);
int btw_brutal_session_equal225(BtwBrutalSession225 a, BtwBrutalSession225 b);
void btw_brutal_reset225(BtwBrutalState225 *state);
void btw_brutal_activity225(BtwBrutalState225 *state, uint64_t now);
void btw_brutal_observe225(BtwBrutalState225 *state, BtwBrutalSession225 session,
    float base, float current);
int btw_brutal_begin225(BtwBrutalState225 *state, BtwBrutalStrike225 *strike,
    BtwBrutalSession225 session, uint64_t now, float base, float current,
    float weaponWeight, float strength);
int btw_brutal_live_strike225(const BtwBrutalState225 *state, const BtwBrutalStrike225 *strike);
float btw_brutal_ordinary_extra225(BtwBrutalState225 *state, BtwBrutalStrike225 *strike,
    float current);
float btw_brutal_block_extra225(BtwBrutalState225 *state, BtwBrutalStrike225 *strike,
    float current);
void btw_brutal_finish225(BtwBrutalState225 *state, BtwBrutalStrike225 *strike,
    float base, float current);
float btw_brutal_damage225(const BtwBrutalState225 *state,
    const BtwBrutalStrike225 *strike, float damage, int health);

/* One real block may consume the 500 ms window. Repeated input, a controller
 * replacement or an equipped-item change cannot renew a held window. */
void btw_brutal_guard_input225(BtwBrutalState225 *state, uint64_t now,
    int down, int eligible);
void btw_brutal_guard_cancel225(BtwBrutalState225 *state);
int btw_brutal_guard_ready225(const BtwBrutalState225 *state,
    BtwBrutalSession225 session, uint64_t now);
int btw_brutal_guard_claim225(BtwBrutalState225 *state,
    BtwBrutalSession225 session, uint64_t now);

/* Apply a fraction of an actually observed native defensive cost. The
 * returned refund can never exceed that cost or undo a positive restoration. */
float btw_brutal_defense_refund225(float before, float after, float retained);

float btw_finisher_damage231(float damage, float health, float maximum, float fatigue, float fatigueMaximum);

#endif
