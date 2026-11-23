#ifdef BTW_NECRO_TEST
#include <stdio.h>
#include <string.h>
#define _snprintf snprintf
#else
#include "../skills/win_min.h"
#endif
#include "BTWNecromancer.h"

static BtwNecroHost ncHost;
static unsigned ncReady,ncButtons,ncConsumed,ncSequence,ncCell,ncRevision;
static int ncHaveRevision,ncWasActive,ncInhibit,ncMarker,ncAttack,ncMarkerEdge,ncRetry;
static unsigned long long ncAttackRefresh,ncSyncAt;
static float ncPoint[3];

static int nc_active(void){return ncReady&&ncHost.eligible()&&ncHost.alive();}
static int nc_finite(float n){return n==n&&n>=-1000000000.f&&n<=1000000000.f;}
static unsigned nc_sequence(void){
    if(++ncSequence>2000000000u||!ncSequence)ncSequence=1;
    return ncSequence;
}
static int nc_send(const char *action,int point){
    char command[160];int n;
    if(point)n=_snprintf(command,sizeof(command),"/btwnec %s %u %.3f %.3f %.3f",action,nc_sequence(),
                         (double)ncPoint[0],(double)ncPoint[1],(double)ncPoint[2]);
    else n=_snprintf(command,sizeof(command),"/btwnec %s %u",action,nc_sequence());
    if(n<=0||(unsigned)n>=sizeof(command))return 0;
    return ncHost.sendCommand(command)!=0;
}
static void nc_hide(void){
    if(ncMarker&&ncHost.showMarker)ncHost.showMarker(ncPoint,0);
    ncMarker=0;
}
static void nc_reset(int send,int inhibit){
    if(ncHost.resetLocalAI)ncHost.resetLocalAI();
    if(send&&ncReady&&(ncMarker||ncAttack))nc_send("clear",0);
    nc_hide();ncAttack=0;ncMarkerEdge=0;ncRetry=0;
    if(inhibit&&(ncButtons&BTW_NECRO_RMB))ncInhibit=1;
}
int BTWNecromancer_Initialize(const BtwNecroHost *host){
    if(!host||host->abi!=BTW_NECRO_ABI||host->size<sizeof(BtwNecroHost)||
       !host->eligible||!host->alive||!host->cellSerial||!host->aimPoint||
       !host->sendCommand||!host->resetLocalAI||!host->readResetRevision||!host->nowMs)return 0;
    BTWNecromancer_Shutdown();ncHost=*host;ncReady=1;
    /* A randomized starting nonce avoids collisions across an ordinary client
     * reconnect; the server resets the session on authentication as well. */
    ncSequence=(unsigned)(ncHost.nowMs()%1000000000ull)+1;
    return 1;
}
int BTWNecromancer_Input(unsigned button,int down){
    if(!ncReady||(button!=BTW_NECRO_LMB&&button!=BTW_NECRO_RMB))return 0;
    unsigned before=ncButtons;
    if(down)ncButtons|=button;else ncButtons&=~button;
    int consumed=(ncConsumed&button)!=0;
    if(!down){ncConsumed&=~button;if(button==BTW_NECRO_RMB)ncInhibit=0;}
    if(!nc_active())return consumed;
    if(button==BTW_NECRO_RMB||(ncButtons&BTW_NECRO_RMB)||ncAttack){
        consumed=1;if(down)ncConsumed|=button;
    }
    if(button==BTW_NECRO_RMB&&down&&!(before&BTW_NECRO_RMB))ncMarkerEdge=1;
    /* Execute rising edges immediately, then service held input at 20 Hz. */
    BTWNecromancer_Tick();
    return consumed;
}
void BTWNecromancer_Tick(void){
    if(!ncReady)return;
    /* No command intent: no native actor/cell/stat/global reads. In
     * particular every other class used to pay for these at 20 Hz plus input.
     * Prime the current server revision afresh before the next gesture. */
    if(!ncMarker&&!ncAttack&&!ncRetry&&!ncMarkerEdge&&!(ncButtons&BTW_NECRO_RMB)){
        ncWasActive=0;ncHaveRevision=0;return;
    }
    unsigned long long now=ncHost.nowMs();
    int active=nc_active();
    if(!active&&!ncWasActive&&!ncMarker&&!ncAttack&&!ncRetry){ncMarkerEdge=0;ncHaveRevision=0;return;}
    unsigned cell=ncHost.cellSerial();
    if(ncWasActive&&(!active||cell!=ncCell))nc_reset(1,1);
    ncWasActive=active;ncCell=cell;
    /* Global reads are cached once per 100 ms; no actor scan takes place until
     * a real marker/death/reset edge asks the native bridge to clear AI. */
    if(now>=ncSyncAt){
        unsigned revision=0;ncSyncAt=now+100;
        if(ncHost.readResetRevision(&revision)){
            if(ncHaveRevision&&revision!=ncRevision){
                /* Server-confirmed death clears combat immediately. Keeping
                 * both buttons down expresses the same area intent: retry
                 * that cached point after one second, without a fresh ray. */
                int retry=active&&!ncInhibit&&(ncAttack||ncRetry)&&
                    ncButtons==(BTW_NECRO_RMB|BTW_NECRO_LMB);
                nc_reset(0,!retry);
                if(retry){ncRetry=1;ncAttackRefresh=now+1000;}
            }
            ncRevision=revision;ncHaveRevision=1;
        }
    }
    if(!active||ncInhibit){ncMarkerEdge=0;return;}
    if(!(ncButtons&BTW_NECRO_RMB)){
        /* A placed move marker remains an order after a click. A released
         * attack chord explicitly cancels aggression on every client. */
        if(ncAttack||ncRetry)nc_reset(1,0);
        ncMarkerEdge=0;return;
    }
    if(ncMarkerEdge){
        /* The ray is sampled once per RMB gesture, including a miss. A held
         * button must never turn an empty sky ray into a per-frame allocation. */
        ncMarkerEdge=0;ncRetry=0;
        int hadOrder=ncMarker||ncAttack;
        nc_hide();ncAttack=0;ncHost.resetLocalAI();
        float point[3];
        if(!ncHost.aimPoint(point)||!nc_finite(point[0])||!nc_finite(point[1])||!nc_finite(point[2])){
            if(hadOrder)nc_send("clear",0);
            return;
        }
        memcpy(ncPoint,point,sizeof(ncPoint));
        if(!nc_send("marker",1))return;
        ncMarker=1;ncAttackRefresh=now;
        if(ncHost.showMarker)ncHost.showMarker(ncPoint,1);
    }
    if(ncRetry){
        if(ncButtons!=(BTW_NECRO_RMB|BTW_NECRO_LMB)){nc_reset(0,1);return;}
        if(now<ncAttackRefresh)return;
        ncAttackRefresh=now+1000;
        if(!nc_send("marker",1))return;
        ncRetry=0;ncMarker=1;ncAttackRefresh=now;
        if(ncHost.showMarker)ncHost.showMarker(ncPoint,1);
    }
    if(!ncMarker)return;
    if(ncButtons&BTW_NECRO_LMB){
        if(now>=ncAttackRefresh){
            ncAttackRefresh=now+1000;
            if(nc_send("attack",1))ncAttack=1;
        }
    }else if(ncAttack){
        nc_reset(1,1);
    }
}
void BTWNecromancer_Shutdown(void){
    if(ncReady)nc_hide();
    memset(&ncHost,0,sizeof(ncHost));ncReady=ncButtons=ncConsumed=ncSequence=ncCell=ncRevision=0;
    ncHaveRevision=ncWasActive=ncInhibit=ncMarker=ncAttack=ncMarkerEdge=ncRetry=0;
    ncAttackRefresh=ncSyncAt=0;memset(ncPoint,0,sizeof(ncPoint));
}
