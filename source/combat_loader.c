#include "integration/module_api.h"
#ifdef BTW_COMBAT_EMBEDDED
#include "skills/BTWCombat_embedded.c"
#else
#include "skills/win_min.h"
/* Core owns load order: Skills verifies host hash and installs its hooks first.
   Combat.dll has no attach-time patches. Exactly one Combat implementation runs. */
static HMODULE combatModule;
static int (*combatInit)(void);
static void (*combatTick)(void);
static unsigned (*combatVersion)(void),(*combatBuild)(void),(*combatStatus)(void);
static int (*combatInstalled)(void),(*combatActive)(void);
static const char *(*combatGroup)(void);
static const char *(*combatStart)(void);
__declspec(dllimport) HMODULE WINAPI LoadLibraryW(const wchar_t*);
void BTWCore_Log(const char*);
BTW_MODULE_API int BTWCombat_Initialize(void){
 if(combatInit)return combatInit();
 wchar_t path[MAX_PATH];DWORD n=GetModuleFileNameW(0,path,MAX_PATH);
 if(!n||n>=MAX_PATH)return 0;wchar_t *p=wcsrchr(path,L'\\');if(!p||p-path>MAX_PATH-20)return 0;
 wcscpy(p+1,L"Combat.dll");combatModule=LoadLibraryW(path);
 if(!combatModule){BTWCore_Log("COMBAT ERROR: Combat.dll not found beside EXE.");return 0;}
 combatVersion=(unsigned(*)(void))GetProcAddress(combatModule,"BTWCombat_GetVersion");
 combatBuild=(unsigned(*)(void))GetProcAddress(combatModule,"BTWCombat_GetBuild");
 if(!combatVersion||combatVersion()!=0x00020100u){BTWCore_Log("COMBAT ERROR: incompatible Combat.dll ABI; require 0x00020100.");return 0;}
 if(!combatBuild||combatBuild()<0x00020200u){BTWCore_Log("COMBAT ERROR: Combat.dll build is older than 2.2.0 RC5; require >= 0x00020200.");return 0;}
 combatTick=(void(*)(void))GetProcAddress(combatModule,"BTWCombat_Tick");
 combatStatus=(unsigned(*)(void))GetProcAddress(combatModule,"BTWCombat_GetStatusFlags");
 combatInstalled=(int(*)(void))GetProcAddress(combatModule,"BTWCombat_IsInstalled");
 combatActive=(int(*)(void))GetProcAddress(combatModule,"BTWCombat_IsOffhandActive");
 combatGroup=(const char*(*)(void))GetProcAddress(combatModule,"BTWCombat_GetLastAnimationGroup");
 combatStart=(const char*(*)(void))GetProcAddress(combatModule,"BTWCombat_GetLastAnimationStart");
 combatInit=(int(*)(void))GetProcAddress(combatModule,"BTWCombat_Initialize");
 return combatInit?combatInit():0;
}
void BTWCombat_Tick(void){if(combatTick)combatTick();}
BTW_MODULE_API unsigned BTWCombat_GetVersion(void){return combatVersion?combatVersion():0;}
BTW_MODULE_API unsigned BTWCombat_GetBuild(void){return combatBuild?combatBuild():0;}
BTW_MODULE_API unsigned BTWCombat_GetStatusFlags(void){return combatStatus?combatStatus():0;}
BTW_MODULE_API int BTWCombat_IsInstalled(void){return combatInstalled?combatInstalled():0;}
BTW_MODULE_API int BTWCombat_IsOffhandActive(void){return combatActive?combatActive():0;}
BTW_MODULE_API int BTWCombat_IsDwrId(const char *s){return s&&s[0]=='d'&&s[1]=='w'&&s[2]=='r'&&s[3]=='_';}
BTW_MODULE_API const char *BTWCombat_GetLastAnimationGroup(void){return combatGroup?combatGroup():"";}
BTW_MODULE_API const char *BTWCombat_GetLastAnimationStart(void){return combatStart?combatStart():"";}
BTW_MODULE_API int BTWCombat_Shutdown(void){return 0;}

#endif
