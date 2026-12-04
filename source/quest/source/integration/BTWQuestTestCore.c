/* Isolated test bootstrap, not the production BTWCore feature set.
 * One existing UI frame function; no input hooks, polling thread or game calls
 * in DllMain/worker. Process-resident; test in a separate client directory.
 */
#include "../native/win_min.h"
#include "../native/host_guard.h"
#include "BTWQuestLoader.h"
typedef struct{DWORD begin,end,unwind;} TestUnwind;
typedef BYTE(WINAPI*TestAddUnwind)(TestUnwind*,DWORD,ULONG_PTR);
static TestUnwind unwind[2];
static BYTE*host,*page;static volatile LONG ready;
static void(*frameOriginal)(void*);
static DWORD engineThread;static int questStarted,questAttempted;
static ULONGLONG lastDiagnostic;
static wchar_t logPath[1024];
static void testLog(const char*s){
 HANDLE f=CreateFileW(logPath,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
 if(f==INVALID_HANDLE_VALUE)return;DWORD n;WriteFile(f,s,(DWORD)strlen(s),&n,0);WriteFile(f,"\r\n",2,&n,0);CloseHandle(f);
}
static void testFrame(void*p){
 frameOriginal(p);
 if(!__atomic_load_n(&ready,__ATOMIC_ACQUIRE))return;
 DWORD thread=GetCurrentThreadId();if(engineThread&&engineThread!=thread)return;engineThread=thread;
 if(!questAttempted){questAttempted=1;questStarted=BTWQuestBridge_Start();testLog(questStarted?"START: BTWQuest bridge active on UI thread.":"REFUSED: BTWQuest start failed; restart after checking files/ABI.");}
 if(!questStarted)return;BTWQuestBridge_Frame();
 ULONGLONG now=GetTickCount64();if(lastDiagnostic&&now-lastDiagnostic<5000)return;lastDiagnostic=now;
 HMODULE q=GetModuleHandleW(L"BTWQuest.dll");if(!q)return;
 const char*names[]={"BTWQuest_GetStatus","BTWQuest_GetMapStatus","BTWQuest_GetHeadStatus","BTWQuest_GetItemStatus","BTWQuest_GetItemMarkerCount","BTWQuest_GetNifStatus","BTWQuest_GetNifMarkerCount"};
 unsigned values[7]={0};for(unsigned i=0;i<7;i++){unsigned(*get)(void)=(unsigned(*)(void))GetProcAddress(q,names[i]);if(get)values[i]=get();}
 char line[256];_snprintf(line,sizeof(line),"Quest=%u Map=%u Head=%u Items=%u VisibleItems=%u Nif=%u Attached=%u",values[0],values[1],values[2],values[3],values[4],values[5],values[6]);testLog(line);
}
static void absoluteJump(BYTE*p,const void*fn){p[0]=0xff;p[1]=0x25;memset(p+2,0,4);memcpy(p+6,&fn,8);}
static DWORD WINAPI testWorker(void*ignored){
 (void)ignored;DWORD n=GetModuleFileNameW(0,logPath,1024);if(!n||n>=980)return 0;
 wchar_t*s=wcsrchr(logPath,'\\');if(!s)return 0;s[1]=0;wcscat(logPath,L"BTWQuestTestCore.log");
 testLog("BTWQuest isolated test core 0.7.4; production modules are not included.");
 host=GetModuleHandleW(0);if(!host||!quest_check_module(0,quest_host_sha256)){testLog("REFUSED: unsupported EXE SHA256.");return 0;}
 static const BYTE signature[]={0x40,0x53,0x48,0x83,0xec,0x20};
 if(memcmp(host+0x1b83d0,signature,6)){testLog("REFUSED: UI frame callback already patched. Use a clean test copy.");return 0;}
 HMODULE kernel=GetModuleHandleW(L"kernel32.dll");TestAddUnwind add=(TestAddUnwind)GetProcAddress(kernel,"RtlAddFunctionTable");if(!add)return 0;
 for(uintptr_t d=0x1000000;d<=0x40000000;d+=0x10000){page=VirtualAlloc(host+d,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(page)break;}
 if(!page)return 0;absoluteJump(page,testFrame);memcpy(page+16,signature,6);absoluteJump(page+22,host+0x1b83d6);
 static const BYTE info[]={1,6,2,0,6,0x32,2,0x30};memset(page+44,0,4);page[44]=1;memcpy(page+48,info,8);
 unwind[0]=(TestUnwind){0,14,44};unwind[1]=(TestUnwind){16,36,48};
 DWORD old,unused;if(!VirtualProtect(page,4096,PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),page,4096)||!add(unwind,2,(ULONG_PTR)page))return 0;
 frameOriginal=(void(*)(void*))(page+16);
 BYTE patch[6]={0xe9,0,0,0,0,0x90};int distance=(int)(page-(host+0x1b83d5));memcpy(patch+1,&distance,4);
 if(!VirtualProtect(host+0x1b83d0,6,PAGE_EXECUTE_READWRITE,&old))return 0;
 memcpy(host+0x1b83d0,patch,6);
 if(!VirtualProtect(host+0x1b83d0,6,old,&unused)||!FlushInstructionCache(GetCurrentProcess(),host+0x1b83d0,6)){
  testLog("REFUSED: UI relay remains resident, but page protection/cache finalization failed.");return 0;
 }
 __atomic_store_n(&ready,1,__ATOMIC_RELEASE);testLog("READY: UI frame relay installed; waiting for engine callback.");return 0;
}
__declspec(dllexport) int BTWCore_IsReady(void){return questStarted;}
__declspec(dllexport) unsigned BTWCore_GetVersion(void){return 0x00000704;}
__declspec(dllexport) unsigned BTWCore_GetModuleStatus(void){return questStarted?512u:0u;}
/* The exact EXE imports these two legacy entry points at load time. Keep
 * their original signatures even though this test core omits their modules. */
__declspec(dllexport) void BTWSkills_Load(int eventCode){(void)eventCode;}
__declspec(dllexport) void BTWShop_Load(void){}
BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,LPVOID reserved){
 (void)reserved;if(reason==DLL_PROCESS_ATTACH){DisableThreadLibraryCalls(h);HANDLE t=CreateThread(0,0,testWorker,0,0,0);if(t)CloseHandle(t);}return TRUE;
}
