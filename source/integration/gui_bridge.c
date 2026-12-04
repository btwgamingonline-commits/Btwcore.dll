#include "module_api.h"
#include "../audio119/audio119.h"
#include "quest_bridge72.h"
#include "../skills/win_min.h"
#include "gui_preferences175.h"
/* One early GUI bridge owned by Core. Exact EXE/MyGUI are checked by Skills.
 * IAT methods are used before inventory/character animation exists. No input
 * polling or additional render clock; original GUI methods always run. */
int BTWCore_IsReady(void);
void BTWCore_SetModuleBit(unsigned);
void BTWCore_Log(const char *);
void BTWCore_RetryDoors226(void);
int BTWWeather_Initialize(void);
int BTWWeather_Activate(void);
void BTWWeather_Shutdown(void);
int BTWNameGuard_Initialize(void);
int BTWNameGuard_Activate(void);
void BTWNameGuard_Tick(void);
int BTWNameGuard_Shutdown(void);
int Oblivion_Activate(void);
int Oblivion_Shutdown(void);
void BTWOblivion_Tick(void);
void BTWCombat_ClearMaterialCache61(void);
int BTWCombat_PotionsShutdown120(void);
int BTWAnimatedPickup_Shutdown118(void);
int BTWPartyRules_Shutdown118(void);
void BTWSkills_SummonFrame75(void);
void BTWBoss_Frame83(void);
void BTWBoss_Shutdown83(void);
void BTWSkills_SummonShutdown75(void);
void BTWSkills_ReanimateFrame73(void);
void BTWSkills_TrapFrame96(void);
void BTWSkills_SmithFrame102(void);
void BTWSkills_EntityFrame107(void);
void BTWSkills_UIFrame121(void);
void BTWSkills_GuiCfgFlush170(void);
void *BTWShop_SdlPollHook175(void);
void BTWCombat_PotionsBindGUI124(void);
void BTWSkills_SmithShutdown102(void);
void BTWSkills_TrapShutdown96(void);
void BTWSkills_ReanimateShutdown73(void);
void BTWCombat_DodgeReset77(void);
void BTWSkills_HUDTick71(void);
void BTWSkills_TargetHUDFrame181(void);
void BTWSkills_HUDShutdown71(void);
int BTWAuctionNative_Start80(void);
int BTWAuctionNative_Shutdown80(void);
int BTWAuctionGUI_Start80(void);
void BTWAuctionGUI_Frame80(float);
void BTWAuctionGUI_Shutdown80(void);

typedef void (*FrameFn)(void *,float);
typedef void (*InitFn)(void *,const void *);
typedef void (*ShutdownFn)(void *);
static FrameFn frameOriginal;
static InitFn initOriginal;
static ShutdownFn shutdownOriginal;
static int useWeather,useNames,useOblivion,useQuest,useAuction,weatherPrepared,mainStarted,closing;
static DWORD mainThread;
static unsigned integrationStatus;
static ULONGLONG retryOblivion58,retryAuction80;
static int auctionRetained80;
static void integration_auction_start80(void){
 if(!useAuction||auctionRetained80||(integrationStatus&0x10000u))return;
 if(BTWAuctionNative_Start80()&&BTWAuctionGUI_Start80()){
  integrationStatus|=0x10000u;integrationStatus&=~0x20000u;BTWCore_SetModuleBit(16384u);
  BTWCore_Log("Auction80: embedded native GUI/transport ready.");
 }else{
  BTWAuctionGUI_Shutdown80();if(!BTWAuctionNative_Shutdown80())auctionRetained80=1;
  integrationStatus|=0x20000u;BTWCore_Log("Auction80: activation incomplete; inspect native/GUI status.");
 }
}

BTW_MODULE_API unsigned BTWIntegration_GetStatus(void){return integrationStatus;}

static void integration_main_start(void){
 if(!BTWCore_IsReady()||closing)return;
 if(mainThread&&mainThread!=GetCurrentThreadId())return;
 if(!mainThread)mainThread=GetCurrentThreadId();
 if(mainStarted)return;
 BTWCore_RetryDoors226();
 BTWCombat_PotionsBindGUI124();mainStarted=1;integrationStatus|=4u;BTWAudio119_Initialize();
 retryAuction80=GetTickCount64();integration_auction_start80();
 if(useOblivion){
  if(Oblivion_Activate())integrationStatus|=32u;
  else {integrationStatus|=0x100u;BTWCore_Log("Oblivion: main-thread drop activation failed.");}
 }
 if(weatherPrepared){
  if(BTWWeather_Activate()){integrationStatus|=8u;BTWCore_SetModuleBit(1024u);}
  else {integrationStatus|=0x200u;BTWCore_Log("Weather: main-thread activation failed; native sky retained.");}
 }
 if(useNames){
  if(BTWNameGuard_Initialize()&&BTWNameGuard_Activate()){
   integrationStatus|=16u;BTWCore_SetModuleBit(2048u);
  }else {integrationStatus|=0x400u;BTWCore_Log("NameGuard: main-thread initialization/activation failed.");}
 }
 if(useQuest){
  if(BTWQuestCore_Start72()){integrationStatus|=0x2000u;BTWCore_SetModuleBit(8192u);}
  else integrationStatus|=0x4000u;
 }
}
static void integration_frame(void *self,float dt){
 integration_main_start();
 if(!closing&&mainThread==GetCurrentThreadId()&&BTWCore_IsReady()){
  if(useAuction&&!(integrationStatus&0x10000u)&&GetTickCount64()-retryAuction80>=2000u){retryAuction80=GetTickCount64();integration_auction_start80();}
  if(useOblivion && !(integrationStatus&32u) && GetTickCount64()-retryOblivion58>=2000u){
   retryOblivion58=GetTickCount64();
   if(Oblivion_Activate()){integrationStatus|=32u;integrationStatus&=~0x100u;BTWCore_Log("DROP58: main-thread activation recovered.");}
  }
  if(integrationStatus&16u)BTWNameGuard_Tick();
  if(useOblivion)BTWOblivion_Tick();
 }
 frameOriginal(self,dt);
 if(!closing&&mainThread==GetCurrentThreadId()&&BTWCore_IsReady()){
  BTWAudio119_Frame();BTWSkills_UIFrame121();BTWSkills_SmithFrame102();BTWSkills_EntityFrame107();BTWSkills_TrapFrame96();BTWSkills_ReanimateFrame73();BTWSkills_SummonFrame75();BTWBoss_Frame83();BTWSkills_HUDTick71();BTWSkills_TargetHUDFrame181();
  if(integrationStatus&0x2000u)BTWQuestCore_Frame72();
  if(integrationStatus&0x10000u)BTWAuctionGUI_Frame80(dt);
 }
}
static void integration_gui_init(void *self,const void *file){
 
 initOriginal(self,file);
 integration_main_start();
}
static void integration_gui_shutdown(void *self){
 if(!closing&&(!mainThread||mainThread==GetCurrentThreadId())){
  closing=1;
  BTWSkills_GuiCfgFlush170();
  if(!BTWCombat_PotionsShutdown120())integrationStatus|=0x8000000u;
  if(useAuction){BTWAuctionGUI_Shutdown80();if(!BTWAuctionNative_Shutdown80())integrationStatus|=0x40000u;}
  if(!BTWAudio119_Shutdown())integrationStatus|=0x4000000u;
  if(useQuest&&!BTWQuestCore_Stop72())integrationStatus|=0x8000u;
  BTWSkills_SmithShutdown102();BTWSkills_TrapShutdown96();BTWSkills_ReanimateShutdown73();BTWBoss_Shutdown83();BTWCombat_DodgeReset77();BTWSkills_SummonShutdown75();BTWSkills_HUDShutdown71();BTWCombat_ClearMaterialCache61();
  if(!BTWAnimatedPickup_Shutdown118())integrationStatus|=0x100000u;
  if(!BTWPartyRules_Shutdown118())integrationStatus|=0x200000u;
  if(integrationStatus&16u)if(!BTWNameGuard_Shutdown())integrationStatus|=0x800u;
  if(integrationStatus&8u)BTWWeather_Shutdown();
  if(useOblivion)if(!Oblivion_Shutdown())integrationStatus|=0x1000u;
 }
 shutdownOriginal(self);
}
typedef struct {unsigned rva;const char *name;void *original,*replacement;} GuiSlot;
static GuiSlot slots[3];
static int gui_slot_write(GuiSlot *slot,int install){
 void **address=(void **)((unsigned char*)GetModuleHandleW(0)+slot->rva);
 void *expected=install?slot->original:slot->replacement;
 void *desired=install?slot->replacement:slot->original;
 DWORD old=0,unused=0;
 if(!VirtualProtect(address,sizeof(void*),PAGE_READWRITE,&old))return 0;
 int ok=__atomic_compare_exchange_n(address,&expected,desired,0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);
 int protected=VirtualProtect(address,sizeof(void*),old,&unused)!=0;
 /* If restoration failed, report it; do not silently install a partial bridge. */
 return ok&&protected;
}
static int (*quickSdlPollOriginal175)(void*);
static int quick_sdl_poll175(void *event){
 int result;
 while((result=quickSdlPollOriginal175(event))>0&&event&&!closing){
  const unsigned char *bytes=event;unsigned type=0,scancode=0;
  memcpy(&type,bytes,sizeof(type));
  if(type!=0x300u)break;
  memcpy(&scancode,bytes+16,sizeof(scancode));
  if(scancode==58u){
   if(!BTWQuickAccessF1175(bytes[13]!=0))break;
  }else if(scancode==66u||scancode==67u){
   unsigned short modifiers;
   memcpy(&modifiers,bytes+24,sizeof(modifiers));
   if(!(modifiers&0xc0u)||(modifiers&0x0f03u)||!BTWViewDistance212(scancode==66u?-1:1,bytes[13]!=0))break;
  }else break;
 }
 return result;
}
static void integration_quick_access175(unsigned char *host){
 HMODULE sdl=GetModuleHandleW(L"SDL2.dll");if(!sdl)return;
 void *native=GetProcAddress(sdl,"SDL_PollEvent");if(!native)return;
 void **address=(void**)(host+0x7882a0u);
 void *original=*address;
 if(original!=native&&original!=BTWShop_SdlPollHook175())return;
 if(!original)return;
 GuiSlot slot={0x7882a0u,"SDL_PollEvent",original,(void*)quick_sdl_poll175};
 memcpy(&quickSdlPollOriginal175,&original,sizeof(original));
 if(!gui_slot_write(&slot,1)&&*address==slot.replacement)gui_slot_write(&slot,0);
}
int BTWIntegration_Initialize(void){
 wchar_t ini[MAX_PATH];DWORD n=GetModuleFileNameW(0,ini,MAX_PATH);
 if(!n||n>=MAX_PATH)return 0;wchar_t *slash=wcsrchr(ini,L'\\');
 if(!slash||slash-ini>MAX_PATH-32)return 0;wcscpy(slash+1,L"BTWCore.ini");
 useWeather=GetPrivateProfileIntW(L"Modules",L"Weather",1,ini)!=0;
 useNames=GetPrivateProfileIntW(L"Modules",L"NameGuard",1,ini)!=0;
 useOblivion=GetPrivateProfileIntW(L"Modules",L"Oblivion",1,ini)!=0;
 useQuest=GetPrivateProfileIntW(L"Modules",L"Quest",1,ini)!=0;
 useAuction=GetPrivateProfileIntW(L"Modules",L"Auction",1,ini)!=0;
 weatherPrepared=useWeather&&BTWWeather_Initialize();
 if(useWeather&&!weatherPrepared)integrationStatus|=0x200u;
 /* HUD71 needs this existing bridge even if optional Weather/Names/Oblivion are disabled. */
 HMODULE gui=GetModuleHandleW(L"MyGUIEngine.dll");unsigned char *host=GetModuleHandleW(0);
 if(!gui||!host)return 0;
 slots[0]=(GuiSlot){0x7872e8u,"?onFrameEvent@RenderManager@MyGUI@@MEAAXM@Z",0,(void*)integration_frame};
 slots[1]=(GuiSlot){0x7876c8u,"?initialise@Gui@MyGUI@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z",0,(void*)integration_gui_init};
 slots[2]=(GuiSlot){0x7876d0u,"?shutdown@Gui@MyGUI@@QEAAXXZ",0,(void*)integration_gui_shutdown};
 for(unsigned i=0;i<3;i++){
  slots[i].original=GetProcAddress(gui,slots[i].name);
  if(!slots[i].original||*(void**)(host+slots[i].rva)!=slots[i].original){
   integrationStatus|=0x80000000u;return 0;
  }
 }
 memcpy(&frameOriginal,&slots[0].original,sizeof(frameOriginal));
 memcpy(&initOriginal,&slots[1].original,sizeof(initOriginal));
 memcpy(&shutdownOriginal,&slots[2].original,sizeof(shutdownOriginal));
 for(unsigned i=0;i<3;i++)if(!gui_slot_write(slots+i,1)){
  /* Include this site: the write may have succeeded but re-protection failed. */
  for(unsigned j=i+1;j>0;j--)if(*(void**)(host+slots[j-1].rva)==slots[j-1].replacement)gui_slot_write(slots+j-1,0);
  integrationStatus|=0x80000000u;return 0;
 }
 integration_quick_access175(host);
 integrationStatus|=3u;return 1;
}

