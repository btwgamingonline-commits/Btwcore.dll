/* Compile this file into BTWcore.dll; no link-time import library required.
 * These three integration calls are explicit; merely placing a DLL on disk
 * does not load it into stock TES3MP. See README_RU.md. */
#include "../native/win_min.h"
#include "BTWQuestLoader.h"
HMODULE LoadLibraryW(const wchar_t*);
BOOL FreeLibrary(HMODULE);
static HMODULE library;
static int started;
static int (__cdecl *initialize)(void), (__cdecl *activate)(void), (__cdecl *shutdownModule)(unsigned);
static void (__cdecl *tick)(void);
static unsigned (__cdecl *abi)(void);
static int (__cdecl *openAdventures)(unsigned);
int BTWQuestBridge_Start(void){
 if(started)return 1;if(library)return 0;
 wchar_t path[1024];DWORD n=GetModuleFileNameW(0,path,1024);if(!n||n>=990)return 0;
 wchar_t*slash=wcsrchr(path,'\\');if(!slash)return 0;slash[1]=0;wcscat(path,L"BTWQuest.dll");
 library=LoadLibraryW(path);if(!library)return 0;
#define GET(v,s) (*(FARPROC*)&v=GetProcAddress(library,s))
 GET(initialize,"BTWQuest_Initialize");GET(activate,"BTWQuest_Activate");
 GET(tick,"BTWQuest_Tick");GET(shutdownModule,"BTWQuest_Shutdown");GET(abi,"BTWQuest_GetABI");
 GET(openAdventures,"BTWQuest_OpenAdventureBoard");
#undef GET
 if(!initialize||!activate||!tick||!shutdownModule||!abi||abi()!=1){
  FreeLibrary(library);library=0;return 0;
 }
 if(!initialize()||!activate()){
  if(shutdownModule(1)){FreeLibrary(library);library=0;}return 0;
 }
 started=1;return 1;
}
void BTWQuestBridge_Frame(void){if(started)tick();}
int BTWQuestBridge_OpenAdventures(unsigned activeOnly){return started&&openAdventures?openAdventures(activeOnly):0;}
int BTWQuestBridge_Stop(unsigned flags){
 if(!library)return 1;
 if(!shutdownModule||!shutdownModule(flags))return 0;
 if(!FreeLibrary(library))return 0;library=0;started=0;return 1;
}
