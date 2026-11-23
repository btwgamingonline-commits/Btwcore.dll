#include "../../integration/host_fingerprint.h"
#include "../win_min.h"
#define OBLIVION_TIME_BUILD
#include "OblivionTime.h"
#include "detector.h"

typedef struct {WORD wYear,wMonth,wDayOfWeek,wDay,wHour,wMinute,wSecond,wMilliseconds;} SYSTEMTIME;
void WINAPI GetLocalTime(SYSTEMTIME*);
BOOL WINAPI QueryPerformanceCounter(LARGE_INTEGER*);
BOOL WINAPI QueryPerformanceFrequency(LARGE_INTEGER*);
typedef struct {union{char small[16];char*heap;}data;size_t size,capacity;} OtString;
_Static_assert(sizeof(OtString)==32,"MSVC native string");
static HMODULE selfModule;static unsigned char*host;static int initialized,refReady,attempted;static DWORD ownerThread;
static wchar_t iniPath[1024],logPath[1024];
static int(*coreReady)(void);static unsigned(*sessionMarker)(void);static int(*sendCommand)(const char*);
static void(WINAPI*unbiasedPrecise)(ULONGLONG*);static BOOL(WINAPI*unbiased)(ULONGLONG*);
static double frequency;static OtDetector detector;
static int(*nativeGlobal)(const char*,int*);
static OblivionTimeClockView nativeClock;
static double lastUi=-1,lastNet=-1,lastControl=-1,baseRef,baseFast,due;static unsigned marker,nonce,sequence,baseEpoch;
static char pending[256];
static unsigned samples74,reports74,accepted74,tickSeen74,refState74;
static double lastDiagnostic74=-1;

static int ot_readable(const void*p,size_t n){MEMORY_BASIC_INFORMATION m;if(!p||!n||!VirtualQuery(p,&m,sizeof(m))||m.State!=MEM_COMMIT||(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return 0;uintptr_t a=(uintptr_t)p,e=(uintptr_t)m.BaseAddress+m.RegionSize;return a<=e&&n<=e-a;}
static OtString ot_borrowed(const char*p){OtString s;memset(&s,0,sizeof(s));s.size=strlen(p);if(s.size<=15){memcpy(s.data.small,p,s.size+1);s.capacity=15;}else{s.data.heap=(char*)p;s.capacity=s.size;}return s;}
static void ot_log(const char*p){ (void)p; /* RC92: non-auction diagnostics disabled. */ }
static int ot_hash_module(HMODULE module,const unsigned char expected[32]) {
    wchar_t path[MAX_PATH];DWORD n=GetModuleFileNameW(module,path,MAX_PATH);
    if(!n||n>=MAX_PATH)return 0;
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
    if(file==INVALID_HANDLE_VALUE)return 0;
    BCRYPT_ALG_HANDLE alg=0;BCRYPT_HASH_HANDLE hash=0;PUCHAR object=0;
    DWORD bytes=0,out=0;unsigned char chunk[16384],digest[32];int ok=0;
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,0,0)<0)goto done;
    if(BCryptGetProperty(alg,BCRYPT_OBJECT_LENGTH,(PUCHAR)&bytes,sizeof(bytes),&out,0)<0||!bytes||bytes>65536)goto done;
    object=HeapAlloc(GetProcessHeap(),0,bytes);if(!object)goto done;
    if(BCryptCreateHash(alg,&hash,object,bytes,0,0,0)<0)goto done;
    for(;;) {
        DWORD got=0;if(!ReadFile(file,chunk,sizeof(chunk),&got,0))goto done;
        if(!got)break;
        if(BCryptHashData(hash,chunk,got,0)<0)goto done;
    }
    if(BCryptFinishHash(hash,digest,32,0)>=0&&!memcmp(digest,expected,32))ok=1;
done:
    if(hash)BCryptDestroyHash(hash);if(object)HeapFree(GetProcessHeap(),0,object);
    if(alg)BCryptCloseAlgorithmProvider(alg,0);CloseHandle(file);return ok;
}

#include "mygui_clock.h"
static int ot_global(const char*name,int*out){
 if(nativeGlobal)return nativeGlobal(name,out);
 if(!ot_readable(host+0x98a010,8))return 0;void*env=*(void**)(host+0x98a010);if(!ot_readable(env,8))return 0;
 void*world=*(void**)env;if(!ot_readable(world,8)||*(void**)world!=host+0x7b7268)return 0;
 void**vt=*(void***)world;if(!ot_readable(vt,0x120))return 0;OtString key=ot_borrowed(name);
 if(!((unsigned char(*)(void*,const OtString*))vt[31])(world,&key))return 0;
 *out=((int(*)(void*,const OtString*))vt[35])(world,&key);return 1;
}
static int ot_reference(double*out){ULONGLONG t=0;if(unbiased){if(!unbiased(&t))return 0;}else if(unbiasedPrecise)unbiasedPrecise(&t);else return 0;*out=(double)t/10000.;return 1;}
static void ot_network(double now){
 unsigned m=coreReady&&coreReady()&&sessionMarker?sessionMarker():0;
 if(m!=marker){samples74=reports74=accepted74=0;marker=m;nonce=sequence=0;pending[0]=0;ot_break(&detector);lastNet=-1;}
 if(!m)return;
 int ackSession=0,newNonce=0,newSeq=0;
 if(ot_global("btw_ot_session",&ackSession)&&ackSession==(int)m&&ot_global("btw_ot_nonce",&newNonce)&&newNonce>0&&newNonce<=8388607&&ot_global("btw_ot_seq",&newSeq)&&newSeq>0&&newSeq<=8388607&&((unsigned)newNonce!=nonce||(unsigned)newSeq!=sequence)){
  if(nonce&&(unsigned)newSeq>sequence)accepted74++;
  if(!nonce)ot_log("SERVER: authenticated timer interval received; measurement reporting enabled.");
  nonce=(unsigned)newNonce;sequence=(unsigned)newSeq;pending[0]=0;baseRef=detector.eligible;baseFast=detector.filtered;baseEpoch=detector.epoch;due=now+5000;lastNet=-1;
 }
 if(detector.epoch!=baseEpoch){baseEpoch=detector.epoch;baseRef=detector.eligible;baseFast=detector.filtered;pending[0]=0;due=now+5000;}
 if(lastNet>=0&&now-lastNet<2000)return;
 if(!nonce){char hello[64];_snprintf(hello,sizeof(hello),"/btwtime 1 %u hello",m);sendCommand(hello);lastNet=now;return;}
 if(!refReady)return;
 if(!pending[0]){
  if(now<due)return;
  double r=detector.eligible-baseRef,f=detector.filtered-baseFast;if(r<500||!ot_finite(r)||!ot_finite(f))return;
  _snprintf(pending,sizeof(pending),"/btwtime 1 %u %u %u %u %.0f %.0f %.0f %.0f 7",m,nonce,sequence,detector.epoch,r,f,detector.streak>86400000.?86400000.:detector.streak,detector.lead>2764800000.?2764800000.:detector.lead);pending[sizeof(pending)-1]=0;
 }
 if(sendCommand(pending))reports74++;lastNet=now;
}
unsigned OblivionTime_GetVersion(void){return 0x00000101;}
unsigned OblivionTime_GetStatus(void){return (initialized?1u:0u)|(guiReady?2u:0u)|(refReady?4u:0u)|(nonce?8u:0u)|(samples74?16u:0u)|(hudState74==6?32u:0u)|(accepted74?64u:0u);}
static int ot_ini(void){
 DWORD n=GetModuleFileNameW(GetModuleHandleW(L"BTWCore.dll"),iniPath,1024);if(!n||n>=960)return 0;wchar_t*slash=wcsrchr(iniPath,L'\\');if(!slash)return 0;slash[1]=0;wcscpy(logPath,iniPath);wcscat(logPath,L"oblivion_time.log");wcscat(iniPath,L"BTWCore.ini");
 return 1;
}
static void ot_start(void);
int OblivionTime_Initialize(void){
 if(initialized)return ownerThread==GetCurrentThreadId();if(attempted)return 0;attempted=1;
 if(!ot_ini())return 0;
 host=GetModuleHandleW(0);static const unsigned char sha[32]=BTW_HOST_SHA256_BYTES;
 if(!host||!ot_hash_module(0,sha)){ot_log("REFUSED: EXE SHA256 mismatch.");return 0;}
 HMODULE core=GetModuleHandleW(L"BTWCore.dll");if(!core)return 0;
 FARPROC p=GetProcAddress(core,"BTWCore_IsReady");memcpy(&coreReady,&p,sizeof(p));p=GetProcAddress(core,"BTWSkills_GetSessionMarker");memcpy(&sessionMarker,&p,sizeof(p));p=GetProcAddress(core,"BTWSkills_SendServerCommand");memcpy(&sendCommand,&p,sizeof(p));if(!coreReady||!sessionMarker||!sendCommand){ot_log("REFUSED: BTWCore session/transport exports missing.");return 0;}
 ot_start();return 1;
}
int OblivionTime_AttachNative(int(*global)(const char*,int*),int(*ready)(void),unsigned(*session)(void),
 int(*send)(const char*),OblivionTimeClockView view){
 if(initialized)return nativeGlobal&&ownerThread==GetCurrentThreadId();
 if(!global||!ready||!session||!send||!view||!ot_ini())return 0;
 nativeGlobal=global;nativeClock=view;coreReady=ready;sessionMarker=session;sendCommand=send;
 ot_start();return 1;
}
static void ot_start(void){
 HMODULE kernel=GetModuleHandleW(L"kernel32.dll");FARPROC p=GetProcAddress(kernel,"QueryUnbiasedInterruptTimePrecise");memcpy(&unbiasedPrecise,&p,sizeof(p));p=GetProcAddress(kernel,"QueryUnbiasedInterruptTime");memcpy(&unbiased,&p,sizeof(p));
 LARGE_INTEGER f;if(QueryPerformanceFrequency(&f)&&f.QuadPart>0&&(unbiasedPrecise||unbiased)){frequency=(double)f.QuadPart;refReady=1;}
 hudEnabled=GetPrivateProfileIntW(L"OblivionClock",L"Visible",1,iniPath)!=0;showSeconds=GetPrivateProfileIntW(L"OblivionClock",L"ShowSeconds",1,iniPath)!=0;
 gap=(int)GetPrivateProfileIntW(L"OblivionClock",L"GapAboveHealth",2,iniPath);if(gap<0||gap>200)gap=2;
 fontSize=(int)GetPrivateProfileIntW(L"OblivionClock",L"FontHeight",0,iniPath);if(fontSize<0||fontSize>48)fontSize=0;
 offsetX=(int)GetPrivateProfileIntW(L"OblivionClock",L"OffsetX",0,iniPath);offsetY=(int)GetPrivateProfileIntW(L"OblivionClock",L"OffsetY",0,iniPath);
 if(nativeClock)guiReady=1;else ot_gui_init();
 ownerThread=GetCurrentThreadId();initialized=1;ot_log(refReady?"READY: PC clock HUD + unbiased/QPC/tick median detector; server decides bans.":"WARNING: reference timer unavailable; HUD only; server heartbeat policy applies.");
}
void OblivionTime_Tick(void){
 if(!initialized||GetCurrentThreadId()!=ownerThread)return;
 if(!tickSeen74){tickSeen74=1;ot_log("TICK LIVE: main-thread HUD, local timer sampling and server transport are running.");}
 double ref=0;int haveRef=refReady&&ot_reference(&ref);double now=haveRef?ref:(double)GetTickCount64();
 if(lastUi<0||now<lastUi||now-lastUi>=1000){
  if(nativeClock){
   SYSTEMTIME t;GetLocalTime(&t);char label[16];
   if(showSeconds)_snprintf(label,sizeof(label),"%02u:%02u:%02u",t.wHour,t.wMinute,t.wSecond);
   else _snprintf(label,sizeof(label),"%02u:%02u",t.wHour,t.wMinute);
   offsetX=offsetX>4096?4096:offsetX< -4096? -4096:offsetX;
   offsetY=offsetY>4096?4096:offsetY< -4096? -4096:offsetY;
   hudState74=nativeClock(label,hudEnabled,gap,offsetX,offsetY,fontSize)?6u:4u;
  }else ot_gui_tick();
  lastUi=now;
 }
 if(haveRef&&(!detector.primed||ref<detector.ref||ref-detector.ref>=100)){LARGE_INTEGER q;if(QueryPerformanceCounter(&q)&&q.QuadPart>=0){if(ot_sample(&detector,ref,(double)q.QuadPart*1000./frequency,(double)GetTickCount64())){samples74++;if(samples74==1)ot_log("DETECTOR LIVE: qualified QPC/tick versus unbiased-clock samples are being compared.");}}else {refReady=0;ot_break(&detector);}}
 if(lastControl<0||now<lastControl||now-lastControl>=250){lastControl=now;ot_network(now);}
 unsigned reference=haveRef?1u:2u;
 if(refState74!=reference){refState74=reference;ot_log(haveRef?"REFERENCE LIVE: unbiased interrupt clock is readable.":"REFERENCE WAIT: local acceleration samples unavailable; HUD and server heartbeat continue.");}
 if(lastDiagnostic74<0||now<lastDiagnostic74||now-lastDiagnostic74>=30000){
  char line[256];double ratio=detector.eligible>0?detector.filtered/detector.eligible:0;
  _snprintf(line,sizeof(line),"STATUS: samples=%u ratio=%.4f streak_ms=%.0f lead_ms=%.0f session=%u interval=%u reports_sent=%u reports_acked=%u hud=%u ref=%u",samples74,ratio,detector.streak,detector.lead,marker,sequence,reports74,accepted74,hudState74,haveRef?1u:0u);
  line[sizeof(line)-1]=0;ot_log(line);lastDiagnostic74=now;
 }
}
int OblivionTime_Shutdown(void){
 if(!initialized)return 1;if(GetCurrentThreadId()!=ownerThread)return 0;if(nativeClock){nativeClock("",0,0,0,0,0);nativeClock=0;nativeGlobal=0;guiReady=0;hudState74=0;}else ot_gui_shutdown();initialized=0;attempted=0;refReady=0;coreReady=0;sessionMarker=0;sendCommand=0;memset(&detector,0,sizeof(detector));marker=nonce=sequence=0;pending[0]=0;lastUi=lastNet=lastControl=lastDiagnostic74=-1;samples74=reports74=accepted74=tickSeen74=refState74=0;return 1;
}
