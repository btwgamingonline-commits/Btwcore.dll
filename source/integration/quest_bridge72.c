#include "../skills/win_min.h"
#include "../quest/source/native/BTWQuest.h"
#include "quest_bridge72.h"
void BTWCore_Log(const char*);
static DWORD owner72;
static int active72,retained72;
int BTWQuestCore_Start72(void){
 if(owner72&&owner72!=GetCurrentThreadId())return 0;
 if(active72)return 1;if(retained72)return 0;
 owner72=GetCurrentThreadId();
 if(BTWQuest_Initialize()&&BTWQuest_Activate()){
  active72=1;
  BTWCore_Log((BTWQuest_GetNifStatus()&1u)?"Quest74: NIF marker adapter ready; local VFS models, bounded per-path retries.":"Quest74: NIF marker adapter refused initialization; inspect EXE/OSG ABI and QuestHead settings.");
  BTWCore_Log("Quest72: embedded Quest0.7.4 active; Oblivion owns confirmed inventory drops.");return 1;
 }
 if(!BTWQuest_Shutdown(1u))retained72=1;
 BTWCore_Log("Quest72: native activation refused; no standalone DLL loaded. Check the exact EXE and hook ownership.");return 0;
}
void BTWQuestCore_Frame72(void){
 if(active72&&owner72==GetCurrentThreadId())BTWQuest_Tick();
}
int BTWQuestCore_Stop72(void){
 if(owner72&&owner72!=GetCurrentThreadId())return 0;
 if(!owner72)return 1;
 if(!BTWQuest_Shutdown(1u)){retained72=1;return 0;}
 active72=retained72=0;owner72=0;return 1;
}
