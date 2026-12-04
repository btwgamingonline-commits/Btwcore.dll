#include "integration/module_api.h"
#include "integration/build_version.h"
#include "skills/win_min.h"
int BTWIntegration_Initialize(void);
int BTWSkills_Initialize(void);
int BTWCore_NetSyncInitialize(void);
void BTWCore_NetSyncTick(void);
int BetterCombat_Initialize(void);
int BTWSpellforge_InitTimeVisual(void);
int BetterCombat_EnsureGameplay68(void);
int BTWShop_Initialize(HINSTANCE);
int BTWPartyHUD_Initialize(void);
void BTWPartyHUD_Tick(void);
int BTWPartyRules_Initialize(void);
int BTWSummonHUD_Initialize(void);
void BTWSummonHUD_Tick(void);
int BTWAnimatedPickup_Initialize(void);
void BTWAnimatedPickup_Tick(void);
void BTWCombat_Tick(void);
void BTWRings_CoreTick60(void);
int BTWCombat_Initialize(void);
int BTWCombat_BrutalAvailable225(void);
int BTWOblivion_Initialize(void);
void BTWOblivion_Tick(void);
int BTWSkills_NecromancerInitialize(void);
void BTWSkills_NecromancerTick(void);
static volatile LONG coreReady=0,coreAttachClaim=0;
static unsigned moduleStatus=0;
void BTWCore_SetModuleBit(unsigned bit){__atomic_fetch_or(&moduleStatus,bit,__ATOMIC_RELEASE);}
static DWORD tickThread=0;
static wchar_t coreIni[MAX_PATH],coreLog[MAX_PATH];
static void core_log(const char *text){ (void)text; /* RC92: non-auction diagnostics disabled. */ }
void BTWAuction_Log92(const char*);
static int core_prefix92(const char*s,const char*p){while(*p){if(*s++!=*p++)return 0;}return 1;}
void BTWCore_Log(const char *text){
 if(text&&(core_prefix92(text,"Auction")||core_prefix92(text,"AUCTION")||core_prefix92(text,"BTWAuction")))BTWAuction_Log92(text);
}
int BTWCore_CombatEnabled(void){return GetPrivateProfileIntW(L"Modules",L"Combat",1,coreIni)!=0;}

BTW_MODULE_API int BTWCore_IsReady(void){return __atomic_load_n(&coreReady,__ATOMIC_ACQUIRE)==1;}
BTW_MODULE_API unsigned BTWCore_GetModuleStatus(void){return BTWCore_IsReady()?moduleStatus:0;}
BTW_MODULE_API unsigned BTWCore_GetVersion(void){return BTW_CORE_VERSION;}
void BTWCore_Tick(void){
 if(!BTWCore_IsReady())return;
 if(tickThread&&tickThread!=GetCurrentThreadId())return;
 tickThread=GetCurrentThreadId();
 if(moduleStatus&64)BTWCore_NetSyncTick();
 BTWCombat_Tick();
 BTWRings_CoreTick60();
 if(moduleStatus&256)BTWOblivion_Tick();
 if(moduleStatus&4)BTWPartyHUD_Tick();
 if(moduleStatus&32)BTWSummonHUD_Tick();
 if(moduleStatus&8)BTWAnimatedPickup_Tick();
 if(moduleStatus&512)BTWSkills_NecromancerTick();
}
HMODULE WINAPI LoadLibraryW(const wchar_t *);
BOOL WINAPI FreeLibrary(HMODULE);
static HMODULE core_load_companion(HMODULE self,const wchar_t *name)
{
    wchar_t path[MAX_PATH];
    DWORD length = GetModuleFileNameW(self, path, MAX_PATH);
    if (!length || length >= MAX_PATH)
        return 0;
    wchar_t *directory = wcsrchr(path, L'\\');
    if (!directory || (size_t)(directory + 1 - path) + wcslen(name) >= MAX_PATH)
        return 0;
    wcscpy(directory + 1, name);
    return LoadLibraryW(path);
}

static int core_load_enchantment_fix(HMODULE self)
{
    HMODULE module=core_load_companion(self,L"BTWEnchantmentFix.dll");
    if(!module)return 0;
    typedef int (*Initialize)(HMODULE);
    Initialize initialize=(Initialize)GetProcAddress(module,"BTWEnchantmentFix_Initialize");
    if(initialize&&initialize(self))return 1;
    FreeLibrary(module);
    return 0;
}

static int core_load_door_preview(HMODULE self)
{
    unsigned options=(GetPrivateProfileIntW(L"Doors",L"Preview",1,coreIni)!=0)
        | ((GetPrivateProfileIntW(L"Doors",L"Easing",1,coreIni)!=0)<<1);
    if(!options)return 0;
    HMODULE module=core_load_companion(self,L"BTWDoorPreview.dll");
    if (!module)
        return 0;
    typedef unsigned (*DoorInitialize)(HMODULE, unsigned);
    DoorInitialize initialize = (DoorInitialize)GetProcAddress(module, "BTWDoorPreview_Initialize");
    if (initialize && initialize(self, options))
        return 1; /* Installed callbacks retain the module for this session. */
    FreeLibrary(module);
    return 0;
}
static DWORD WINAPI core_worker(void *self){
 DWORD n=GetModuleFileNameW(0,coreIni,MAX_PATH);if(!n||n>=MAX_PATH)return 0;
 wchar_t *sep=wcsrchr(coreIni,L'\\');if(!sep)return 0;sep[1]=0;if(wcslen(coreIni)>MAX_PATH-32)return 0;
 wcscpy(coreLog,coreIni);wcscat(coreLog,L"BTWCore.log");wcscat(coreIni,L"BTWCore.ini");
 core_log("BOOT BTWCore 225: Spellforge 224 plus optional BrutalCombat.");
 /* One worker; no concurrent IAT rewrites. Skills validates exact EXE and MyGUI first. */
 if(!BTWSkills_Initialize()){core_log("REFUSED Skills ABI/hash check; no other module will initialize.");__atomic_store_n(&coreReady,-1,__ATOMIC_RELEASE);return 0;}
 moduleStatus=1;
 if(BTWCombat_BrutalAvailable225())moduleStatus|=131072u;
 if(core_load_enchantment_fix((HMODULE)self))moduleStatus|=32768u;
 if(core_load_door_preview((HMODULE)self))moduleStatus|=65536u;
 if(GetPrivateProfileIntW(L"Modules",L"NetSync",1,coreIni)&&BTWCore_NetSyncInitialize())moduleStatus|=64;
 if(GetPrivateProfileIntW(L"Modules",L"BetterCombat",1,coreIni)&&BetterCombat_Initialize())moduleStatus|=128;
 BTWSpellforge_InitTimeVisual();
 if(!BetterCombat_EnsureGameplay68())core_log("WARNING RC68 gameplay adapters refused; shield DoT/SecondLife unavailable.");
 if(GetPrivateProfileIntW(L"Modules",L"Oblivion",1,coreIni)&&BTWOblivion_Initialize())moduleStatus|=256;
 if(GetPrivateProfileIntW(L"Modules",L"ShopChat",1,coreIni)&&BTWShop_Initialize((HINSTANCE)self))moduleStatus|=2;
 if(GetPrivateProfileIntW(L"Modules",L"PartyHUD",1,coreIni)&&BTWPartyHUD_Initialize()){moduleStatus|=4;if(BTWSummonHUD_Initialize())moduleStatus|=32;else core_log("WARNING SummonHUD initialization failed; PartyHUD remains active.");}
 if(BTWPartyRules_Initialize())moduleStatus|=16;else core_log("WARNING PartyRules initialization failed; party friendly-fire protection is NOT active.");
 if(GetPrivateProfileIntW(L"Modules",L"AnimatedPickup",1,coreIni)&&BTWAnimatedPickup_Initialize())moduleStatus|=8;
 if(GetPrivateProfileIntW(L"Modules",L"Necromancer",1,coreIni)&&BTWSkills_NecromancerInitialize())moduleStatus|=512;
 if(!BTWIntegration_Initialize()){core_log("WARNING: integrated early GUI bridge refused; inspect module status.");}
 char line[400];_snprintf(line,sizeof(line),"READY module bits=%u (1=Skills,2=ShopChat,4=PartyHUD,8=AnimatedPickup,16=PartyRules,32=SummonHUD,64=NetSync,128=BetterCombat,256=Oblivion,512=Necromancer; 131072=BrutalCombat bridge available; main-thread activation adds 1024=Weather,2048=NameGuard,4096=Rings,8192=Quest,16384=Auction).",moduleStatus);core_log(line);__atomic_store_n(&coreReady,1,__ATOMIC_RELEASE);return 0;
}
BOOL WINAPI DllMain(HINSTANCE self,DWORD reason,LPVOID reserved){
 (void)reserved;
 if(reason==DLL_PROCESS_ATTACH){LONG expected=0;if(!__atomic_compare_exchange_n(&coreAttachClaim,&expected,1,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return TRUE;DisableThreadLibraryCalls(self);HANDLE t=CreateThread(0,0,core_worker,self,0,0);if(t)CloseHandle(t);}
 return TRUE;
}
