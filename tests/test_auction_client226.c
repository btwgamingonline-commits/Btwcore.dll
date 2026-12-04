#include "../source/auction/client/BTWAuction.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned sends;
static uint64_t now;
static int logged=1;
static char last[128];
static uint64_t clockFn(void*u){(void)u;return now;}
static int loggedFn(void*u){(void)u;return logged;}
static int sendFn(void*u,const char*s){(void)u;++sends;snprintf(last,sizeof(last),"%s",s);return 1;}
static void renderFn(void*u,const BAFrame*f){(void)u;(void)f;}
static void modalFn(void*u,int v){(void)u;(void)v;}
static int resolveFn(void*u,BAItem*i){(void)u;(void)i;return 0;}
static void shutdownFn(void*u){(void)u;}

int main(void)
{
    BAHost host={sizeof(host),BA_ABI,0,clockFn,loggedFn,sendFn,renderFn,modalFn,resolveFn,shutdownFn};
    assert(BTWAuction_Initialize(&host));
    for(unsigned i=0;i<6;i++){
        BTWAuction_Tick();assert(sends==i+1);
        assert(!strcmp(last,i<3?"/btwauctionready 3":"/btwauctionready 2"));
        now+=2000;
    }
    for(unsigned i=0;i<10;i++){BTWAuction_Tick();now+=2000;}
    assert(sends==6);
    logged=0;BTWAuction_Tick();logged=1;BTWAuction_Tick();
    assert(sends==7&&!strcmp(last,"/btwauctionready 3"));
    const char*version="@BA2|0|0|V|2";
    assert(BTWAuction_ServerMessage(version,strlen(version)));
    now+=10000;BTWAuction_Tick();assert(sends==7);
    assert(BTWAuction_InventoryFailed(1));assert(sends==8);
    assert(BTWAuction_InventoryApplied(1));assert(sends==12);
    logged=0;assert(!BTWAuction_InventoryApplied(1));
    BTWAuction_Shutdown();
    puts("PASS bounded client negotiation, backward compatibility, confirmation and failure reporting");
    return 0;
}
