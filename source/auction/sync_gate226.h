#ifndef BTW_AUCTION_SYNC_GATE226_H
#define BTW_AUCTION_SYNC_GATE226_H
#include <stdint.h>

/* Main-thread, login-scoped reconciliation state. A failed readback after
 * entering an engine mutation is not a request to repeat that mutation. */
enum BA226Decision { BA226_IGNORE, BA226_APPLY, BA226_ACK, BA226_FAIL };
enum BA226State { BA226_DEFERRED, BA226_VERIFIED, BA226_UNCERTAIN };
typedef struct {
    uint32_t token;
    unsigned attempts;
    enum BA226State state;
} BA226Gate;

static void ba226Reset(BA226Gate *g)
{
    g->token=0;g->attempts=0;g->state=BA226_DEFERRED;
}

static enum BA226Decision ba226Begin(BA226Gate *g,uint32_t token)
{
    if(!token || token>2147483647u || token<g->token) return BA226_IGNORE;
    if(g->state==BA226_UNCERTAIN) return BA226_FAIL;
    if(token==g->token && g->state==BA226_VERIFIED) return BA226_ACK;
    if(token!=g->token) {
        g->token=token;g->attempts=0;g->state=BA226_DEFERRED;
    }
    if(g->attempts>=4) {g->state=BA226_UNCERTAIN;return BA226_FAIL;}
    ++g->attempts;
    return BA226_APPLY;
}

static enum BA226Decision ba226Finish(BA226Gate *g,int verified,int enteredMutation)
{
    if(verified) {g->state=BA226_VERIFIED;return BA226_ACK;}
    if(enteredMutation || g->attempts>=4) {
        g->state=BA226_UNCERTAIN;
        return BA226_FAIL;
    }
    return BA226_IGNORE;
}
#endif
