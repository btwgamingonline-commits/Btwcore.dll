#define __declspec(x)
#include "gui_bridge.c"
int printf(const char*,...);void exit(int);
#define CHECK(x) do{if(!(x)){printf("FAIL %d %s\n",__LINE__,#x);exit(1);}}while(0)
static unsigned char image[0x800000];static int ready,tid=5,events[40],eventCount,wp=1,np=1,op=1,doorRetries;
static ULONGLONG clock58;
ULONGLONG GetTickCount64(void){return clock58;}
static unsigned bits;static int writes,failWriteAt;
int BTWCore_IsReady(void){return ready;}
void BTWCore_SetModuleBit(unsigned n){bits|=n;}
void BTWCore_Log(const char*s){}
void BTWCore_RetryDoors226(void){CHECK(ready&&tid==5);doorRetries++;}
int BTWWeather_Initialize(void){events[eventCount++]=1;return wp;}
int BTWWeather_Activate(void){events[eventCount++]=2;return wp;}
void BTWWeather_Shutdown(void){events[eventCount++]=8;}
int BTWNameGuard_Initialize(void){events[eventCount++]=3;return np;}
int BTWNameGuard_Activate(void){events[eventCount++]=4;return np;}
void BTWNameGuard_Tick(void){events[eventCount++]=5;}
int BTWNameGuard_Shutdown(void){events[eventCount++]=7;return 1;}
int Oblivion_Activate(void){events[eventCount++]=9;return op;}
int Oblivion_Shutdown(void){events[eventCount++]=10;return 1;}
void BTWOblivion_Tick(void){events[eventCount++]=11;}
DWORD GetCurrentThreadId(void){return tid;}
HMODULE GetModuleHandleW(const wchar_t*p){return p?(void*)1:image;}
DWORD GetModuleFileNameW(HMODULE m,wchar_t*p,DWORD n){const wchar_t *s=L"C:\\Game\\BTW.exe";unsigned i=0;do{p[i]=s[i];}while(s[i++]);return i-1;}
UINT GetPrivateProfileIntW(const wchar_t*a,const wchar_t*b,int d,const wchar_t*p){return 1;}
static void frame(void*p,float n){events[eventCount++]=12;}
static void init(void*p,const void*q){events[eventCount++]=13;}
static void shutdown(void*p){events[eventCount++]=14;}
FARPROC GetProcAddress(HMODULE h,const char*n){if(strstr(n,"onFrameEvent"))return (void*)frame;if(strstr(n,"initialise"))return (void*)init;return (void*)shutdown;}
BOOL VirtualProtect(LPVOID p,SIZE_T n,DWORD v,DWORD*o){*o=PAGE_READONLY;return ++writes!=failWriteAt;}
/* Avoid libc wchar ABI: Windows wchar_t is 16-bit in this harness. */
wchar_t*wcsrchr(const wchar_t*p,wchar_t c){wchar_t*out=0;do{if(*p==c)out=(wchar_t*)p;}while(*p++);return out;}
wchar_t*wcscpy(wchar_t*p,const wchar_t*s){wchar_t*r=p;while((*p++=*s++));return r;}
static void reset(void){retryOblivion58=retryAuction80=clock58=0;auctionRetained80=doorRetries=0;frameOriginal=0;initOriginal=0;shutdownOriginal=0;useWeather=useNames=useOblivion=useQuest=useAuction=weatherPrepared=mainStarted=closing=mainThread=integrationStatus=0;bits=writes=eventCount=failWriteAt=ready=0;wp=np=op=1;tid=5;*(void**)(image+0x7872e8)=(void*)frame;*(void**)(image+0x7876c8)=(void*)init;*(void**)(image+0x7876d0)=(void*)shutdown;}
int main(void){
 reset();*(void**)(image+0x7876c8)=0;CHECK(!BTWIntegration_Initialize());CHECK(*(void**)(image+0x7872e8)==(void*)frame);
 reset();failWriteAt=3;CHECK(!BTWIntegration_Initialize());CHECK(*(void**)(image+0x7872e8)==(void*)frame&&*(void**)(image+0x7876c8)==(void*)init);
 reset();CHECK(BTWIntegration_Initialize());integration_frame(0,0);CHECK(!mainStarted&&eventCount==2);
 ready=1;integration_gui_init(0,0);CHECK(mainStarted&&bits==3072&&mainThread==5&&doorRetries==1);CHECK(events[2]==13&&events[3]==9&&events[4]==2&&events[5]==3&&events[6]==4);
 eventCount=0;tid=6;integration_frame(0,0);CHECK(eventCount==1&&events[0]==12);tid=5;eventCount=0;integration_frame(0,0);CHECK(eventCount==3&&events[0]==5&&events[1]==11&&events[2]==12&&doorRetries==1);
 eventCount=0;integration_gui_shutdown(0);CHECK(eventCount==4&&events[0]==7&&events[1]==8&&events[2]==10&&events[3]==14);eventCount=0;integration_gui_shutdown(0);CHECK(eventCount==1&&events[0]==14);
 reset();wp=np=op=0;ready=1;CHECK(BTWIntegration_Initialize());integration_gui_init(0,0);CHECK(bits==0&&(integrationStatus&0x700)==0x700);
 op=1;clock58=2500;eventCount=0;integration_frame(0,0);CHECK((integrationStatus&32u)&&!(integrationStatus&0x100u));
 printf("PASS transient Oblivion GUI activation recovers after2seconds on main thread.\n");
 printf("PASS Core GUI bridge: exact slots, rollback, ready/thread gates, single activation, frame forwarding, status and shutdown ownership.\n");return 0;
}

void BTWCombat_ClearMaterialCache61(void){}
/* Current private module boundaries introduced since the original bridge test. */
void BTWAudio119_Initialize(void){}
void BTWAudio119_Frame(void){}
int BTWAudio119_Shutdown(void){return 1;}
int BTWCombat_PotionsShutdown120(void){return 1;}
void BTWCombat_PotionsBindGUI124(void){}
int BTWAnimatedPickup_Shutdown118(void){return 1;}
int BTWPartyRules_Shutdown118(void){return 1;}
void BTWSkills_SummonFrame75(void){}
void BTWBoss_Frame83(void){}
void BTWBoss_Shutdown83(void){}
void BTWSkills_SummonShutdown75(void){}
void BTWSkills_ReanimateFrame73(void){}
void BTWSkills_TrapFrame96(void){}
void BTWSkills_SmithFrame102(void){}
void BTWSkills_EntityFrame107(void){}
void BTWSkills_UIFrame121(void){}
void BTWSkills_GuiCfgFlush170(void){}
void BTWSkills_SmithShutdown102(void){}
void BTWSkills_TrapShutdown96(void){}
void BTWSkills_ReanimateShutdown73(void){}
void BTWCombat_DodgeReset77(void){}
void BTWSkills_HUDTick71(void){}
void BTWSkills_TargetHUDFrame181(void){}
void BTWSkills_HUDShutdown71(void){}
int BTWAuctionNative_Start80(void){return 0;}
int BTWAuctionNative_Shutdown80(void){return 1;}
int BTWAuctionGUI_Start80(void){return 0;}
void BTWAuctionGUI_Frame80(float dt){(void)dt;}
void BTWAuctionGUI_Shutdown80(void){}
int BTWQuestCore_Start72(void){return 0;}
void BTWQuestCore_Frame72(void){}
int BTWQuestCore_Stop72(void){return 1;}
void *BTWShop_SdlPollHook175(void){return 0;}
int BTWQuickAccessF1175(int repeated){(void)repeated;return 0;}
int BTWViewDistance212(int direction,int repeated){(void)direction;(void)repeated;return 0;}
