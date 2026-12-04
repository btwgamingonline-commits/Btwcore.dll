#include "skills/win_min.h"
#include "netsync/BTWNetSyncBridge.h"
/* BTWNetSync is linked into BTWCore.dll.
   Core itself is process-resident, so installed NetSync IAT/vtable hooks cannot outlive their code.
   Never add a second runtime BTWNetSync.dll beside this Core build. */
void BTWCore_Log(const char*);
unsigned BTWNetSync_GetBridgeABI(void);
unsigned BTWNetSync_GetVersion(void);
unsigned BTWNetSync_GetBuild(void);
int BTWNetSync_Initialize(void);
int BTWNetSync_IsInstalled(void);
int BTWNetSync_IsPoseInstalled(void);
void BTWNetSync_Tick(void);
static int syncAttempted, syncReady;
int BTWCore_NetSyncInitialize(void){
 if(syncAttempted)return syncReady;
 syncAttempted=1;
 if(BTWNetSync_GetBridgeABI()!=BTWNETSYNC_BRIDGE_ABI||BTWNetSync_GetVersion()!=BTWNETSYNC_VERSION||BTWNetSync_GetBuild()!=BTWNETSYNC_BUILD){
  BTWCore_Log("NETSYNC REFUSED: embedded module identity differs from its shared bridge contract.");return 0;
 }
 if(!BTWNetSync_Initialize()||!BTWNetSync_IsInstalled()){
  BTWCore_Log("NETSYNC REFUSED: initialization/EXE validation failed; Core continues without NetSync effects.");return 0;
 }
 syncReady=1;
 BTWCore_Log(BTWNetSync_IsPoseInstalled()?"NETSYNC READY: dedicated receiver + render-only remote movement and live pose bridge installed.":"NETSYNC READY: dedicated receiver + render-only remote movement; pose bridge unavailable/refused.");
 return 1;
}
void BTWCore_NetSyncTick(void){if(syncReady)BTWNetSync_Tick();}
