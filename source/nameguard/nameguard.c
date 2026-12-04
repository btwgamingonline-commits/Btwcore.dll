#include "../integration/module_api.h"
#include "win_min.h"
#define BTW_NAMEGUARD_BUILD
#include "BTWNameGuard.h"
#include "host_guard.h"
#include "nameguard_host154.h"

#define EXPORT BTW_MODULE_API
#define NG_NAME_MAX 127u
#define NG_DONE 0x1156b0u
#define NG_LIMIT 0x115752u
#define NG_VTABLE 0x7a2bd8u
#define NG_OPEN_SLOT (NG_VTABLE+5u*8u)
#define NG_OPEN 0xc3940u
#define MEM_RELEASE 0x8000u
typedef struct { union {char small[16]; char *ptr;} data; uint64_t size, capacity; } String;
_Static_assert(sizeof(String)==32,"MSVC release std::string ABI");
typedef struct { void *ptr; } Lock;
void AcquireSRWLockExclusive(Lock*); void ReleaseSRWLockExclusive(Lock*);
HANDLE CreateEventW(void*,BOOL,BOOL,const wchar_t*);
BOOL SetEvent(HANDLE); DWORD WaitForSingleObject(HANDLE,DWORD);
BOOL VirtualFree(void*,SIZE_T,DWORD);
typedef struct {
 DWORD size; wchar_t *scheme; DWORD schemeLength; int schemeId;
 wchar_t *host; DWORD hostLength; WORD port;
 wchar_t *user; DWORD userLength; wchar_t *password; DWORD passwordLength;
 wchar_t *path; DWORD pathLength; wchar_t *extra; DWORD extraLength;
} Url;
_Static_assert(sizeof(Url)==104,"WinHTTP URL_COMPONENTS x64 ABI");
HANDLE WinHttpOpen(const wchar_t*,DWORD,const wchar_t*,const wchar_t*,DWORD);
BOOL WinHttpCloseHandle(HANDLE);
BOOL WinHttpCrackUrl(const wchar_t*,DWORD,DWORD,Url*);
HANDLE WinHttpConnect(HANDLE,const wchar_t*,WORD,DWORD);
HANDLE WinHttpOpenRequest(HANDLE,const wchar_t*,const wchar_t*,const wchar_t*,const wchar_t*,const wchar_t**,DWORD);
BOOL WinHttpSetTimeouts(HANDLE,int,int,int,int);
BOOL WinHttpSetOption(HANDLE,DWORD,void*,DWORD);
BOOL WinHttpSendRequest(HANDLE,const wchar_t*,DWORD,void*,DWORD,DWORD,ULONG_PTR);
BOOL WinHttpReceiveResponse(HANDLE,void*);
BOOL WinHttpQueryHeaders(HANDLE,DWORD,const wchar_t*,void*,DWORD*,DWORD*);
BOOL WinHttpReadData(HANDLE,void*,DWORD,DWORD*);

static HMODULE module;
static BYTE *host, *page;
static DWORD guiThread;
static unsigned status;
static int nativeMode154;
static BYTE patched[5];
static const BYTE original[15]={0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x6c,0x24,0x20,0x57,0x48,0x83,0xec,0x60};
static const BYTE guiHash[32]={0xf9,0x61,0xea,0x0c,0x48,0x3d,0x00,0xe6,0x69,0x79,0xd4,0xb0,0xbb,0x63,0x00,0x15,0x07,0xb7,0x58,0xe8,0x6b,0xff,0x17,0x34,0x64,0x4d,0x04,0xbb,0x88,0x8c,0xef,0xd7};
static void (*doneOriginal)(void*,void*);
static void (*openOriginal)(void*);
static void *(*guiInstance)(void);
static const String *(*widgetName)(void*);
static void *(*findWidget)(void*,const String*);
static void (*visible)(void*,BYTE);
static BYTE (*isVisible)(void*);
static const void *(*caption)(void*);
static const String *(*utf8)(const void*);
static void (*ustringInit)(void*,const char*), (*ustringDestroy)(void*), (*setCaption)(void*,const void*);
static HANDLE worker, wake;
static volatile int stopping;
_Static_assert(__atomic_always_lock_free(sizeof(stopping), 0), "stop flag must be an inline atomic");
static Lock lock;
static wchar_t endpoint[512], httpHost[256], httpPath[256];
static WORD httpPort;
static DWORD httpFlags;
static unsigned seq, queuedSeq, replySeq;
static int replyStatus;
static char queuedName[128];
static char replyCanonical[128], approvedCanonical[128];
static void *active, *okButton, *label;
static char text[128];
static unsigned currentSeq;
static int uiStatus=-1, captionStatus=-2, submitted;
static ULONGLONG changed, approvedAt, lastPoll, sentAt;

static int readable(const void *p, size_t n) {
 uintptr_t a=(uintptr_t)p, end=a+n;
 if(!a||!n||end<a)return 0;
 while(a<end){MEMORY_BASIC_INFORMATION m;
  if(!VirtualQuery((void*)a,&m,sizeof(m))||m.State!=MEM_COMMIT||(m.Protect&(PAGE_GUARD|PAGE_NOACCESS)))return 0;
  uintptr_t e=(uintptr_t)m.BaseAddress+m.RegionSize;if(e<=a)return 0;a=e;
 }return 1;
}
static int stringCopy(const String*s,char*out,unsigned limit){
 if(!readable(s,sizeof(*s))||s->size>limit||s->capacity<s->size)return 0;
 if(s->capacity<16 && (s->capacity!=15||s->size>15))return 0;
 const char *p=s->capacity<16?s->data.small:s->data.ptr;
 if(!readable(p,s->size+1)||p[s->size])return 0;
 for(unsigned i=0;i<s->size;i++)if(!p[i])return 0;
 memcpy(out,p,s->size);out[s->size]=0;return 1;
}
static String borrowed(char*p){String s;memset(&s,0,sizeof(s));s.size=strlen(p);
 if(s.size<16){memcpy(s.data.small,p,s.size+1);s.capacity=15;}else{s.data.ptr=p;s.capacity=s.size;}return s;}
/* The new-name policy is identical in Python/Lua/C. No locale-sensitive lower(). */
static int validName(const char*p){
 unsigned count=0;char ascii[128];unsigned j=0;
 for(unsigned i=0;p[i];){unsigned a=(BYTE)p[i++],b;
  if((a>='A'&&a<='Z')||(a>='a'&&a<='z')||(a>='0'&&a<='9')||a==32||a==95||a==39||a==45){ascii[j++]=(char)(a>='A'&&a<='Z'?a+32:a);}
  else if(a==208||a==209){b=(BYTE)p[i++];if(!(a==208?((b>=144&&b<=191)||b==129):((b>=128&&b<=143)||b==145)))return 0;ascii[j++]='?';}
  else return 0;
  if(++count>31)return 0;
 }ascii[j]=0;
 if(!count||p[0]==' '||p[strlen(p)-1]==' ')return 0;
 if(!strcmp(ascii,"con")||!strcmp(ascii,"prn")||!strcmp(ascii,"aux")||!strcmp(ascii,"nul"))return 0;
 if(j==4&&((!memcmp(ascii,"com",3))||(!memcmp(ascii,"lpt",3)))&&ascii[3]>='1'&&ascii[3]<='9')return 0;
 return 1;
}
static void captionSet(void*w,const char*p){
 /* Use the real virtual slot, so Gui::AutoSizedButton::setCaption recalculates
  * width. Calling TextBox's implementation directly clips the Russian label. */
 if(!readable(w,8))return;void **table=*(void***)w;if(!readable(table,18*8))return;
 void(*method)(void*,const void*)=(void(*)(void*,const void*))table[17];
 uint64_t u[16];memset(u,0,sizeof(u));ustringInit(u,p);method(w,u);ustringDestroy(u);
}
static void *widget(void*dialog,const char *suffix){
 char prefix[160], full[192];if(!stringCopy((String*)((BYTE*)dialog+0x10),prefix,150))return 0;
 _snprintf(full,sizeof(full),"%s%s",prefix,suffix);full[sizeof(full)-1]=0;String s=borrowed(full);
 return findWidget(*(void**)((BYTE*)dialog+8),&s);
}
static int readText(void*dialog,char*out){
 if(!readable(dialog,0x80)||*(void**)dialog!=host+NG_VTABLE)return 0;
 void*edit=*(void**)((BYTE*)dialog+0x78);if(!readable(edit,8))return 0;
 return stringCopy(utf8(caption(edit)),out,NG_NAME_MAX);
}
static void display(void){
 if(!okButton||!label)return;
 visible(okButton,(BYTE)(uiStatus==1||uiStatus==2));
 if(captionStatus==uiStatus)return;captionStatus=uiStatus;
 static const char *messages[]={"Проверка имени…","Имя свободно","Имя занято: вход","Недопустимое имя","Конфликт аккаунтов","Нет ответа сервера"};
 int s=uiStatus;if(s<0||s>5)s=3;captionSet(label,messages[s]);
 if(s==1)captionSet(okButton,"Подтвердить");else if(s==2)captionSet(okButton,"Войти");
}
static int parseReply(const char *body,unsigned wanted){
 if(memcmp(body,"BTWNAMES1 ",10))return 5;
 unsigned value=0;const char*p=body+10;unsigned n=0;
 while(*p>='0'&&*p<='9'){unsigned d=(unsigned)(*p++-'0');if(++n>10||value>(0xffffffffu-d)/10)return 5;value=value*10+d;}
 if(!n||value!=wanted||*p++!=' ')return 5;
 if(!strcmp(p,"FREE\n"))return 1;if(!strcmp(p,"EXISTS\n"))return 2;
 if(!strcmp(p,"INVALID\n"))return 3;if(!strcmp(p,"CONFLICT\n"))return 4;return 5;
}
static unsigned foldedChar(const char **p){
 unsigned a=(BYTE)*(*p)++;
 if(a>=65&&a<=90)return a+32;
 if(a==208||a==209){unsigned b=(BYTE)*(*p)++;a=((a&31)<<6)|(b&63);
  if(a>=0x410&&a<=0x42f)a+=32;else if(a==0x401)a=0x451;}
 return a;
}
static int sameName(const char*a,const char*b){
 while(*a&&*b)if(foldedChar(&a)!=foldedChar(&b))return 0;return !*a&&!*b;
}
static int parseCanonical(char*body,unsigned wanted,const char*name,char*out){
 out[0]=0;char *suffix=strstr(body," EXISTS ");
 if(!suffix)return parseReply(body,wanted)==2?5:parseReply(body,wanted);
 char *p=suffix+8;unsigned n=0;
 while(*p&&*p!='\n'){
  unsigned a=(BYTE)*p++,b=(BYTE)*p++;if(!b||n>=127)return 5;
  if(a>='0'&&a<='9')a-='0';else if(a>='a'&&a<='f')a=a-'a'+10;else return 5;
  if(b>='0'&&b<='9')b-='0';else if(b>='a'&&b<='f')b=b-'a'+10;else return 5;
  unsigned c=a*16+b;if(!c)return 5;out[n++]=(char)c;
 }
 if(*p!='\n'||p[1])return 5;out[n]=0;
 suffix[7]='\n';suffix[8]=0;
 if(parseReply(body,wanted)!=2||!validName(out)||!sameName(name,out)){out[0]=0;return 5;}
 return 2;
}
static int query(HANDLE session,unsigned requestSeq,const char *name,char*canonical){
 static const char hex[]="0123456789ABCDEF";wchar_t request[768];unsigned n=0;
 while(httpPath[n]&&n<250){request[n]=httpPath[n];n++;}
 char arg[64];_snprintf(arg,sizeof(arg),"?seq=%u&name=",requestSeq);
 for(unsigned i=0;arg[i];i++)request[n++]=(BYTE)arg[i];
 for(unsigned i=0;name[i];i++){unsigned c=(BYTE)name[i];request[n++]='%';request[n++]=hex[c>>4];request[n++]=hex[c&15];}
 const char *extra="&canonical=1";for(unsigned i=0;extra[i];i++)request[n++]=(BYTE)extra[i];
 request[n]=0;HANDLE conn=0,req=0;int result=5;
 if(!(conn=WinHttpConnect(session,httpHost,httpPort,0)))goto done;
 if(!(req=WinHttpOpenRequest(conn,L"GET",request,0,0,0,httpFlags)))goto done;
 DWORD disable=2;if(!WinHttpSetOption(req,63,&disable,sizeof(disable)))goto done; /* no redirects */
 if(!WinHttpSendRequest(req,0,0,0,0,0,0)||!WinHttpReceiveResponse(req,0))goto done;
 DWORD code=0,size=sizeof(code);if(!WinHttpQueryHeaders(req,19u|0x20000000u,0,&code,&size,0)||code!=200)goto done;
 char body[384];DWORD total=0,got=0;
 while(total<383){if(!WinHttpReadData(req,body+total,383-total,&got))goto done;if(!got)break;total+=got;}
 if(total<12||total>=383)goto done;body[total]=0;
 if(strlen(body)!=total)goto done;result=parseCanonical(body,requestSeq,name,canonical);
done:if(req)WinHttpCloseHandle(req);if(conn)WinHttpCloseHandle(conn);return result;
}
static DWORD WINAPI workerMain(void*unused){
 (void)unused;HANDLE session=WinHttpOpen(L"BTWNameGuard/1",1,0,0,0);
 if(session)WinHttpSetTimeouts(session,1500,2000,2000,3000);
 while(!__atomic_load_n(&stopping,__ATOMIC_ACQUIRE)){
  if(WaitForSingleObject(wake,0xffffffffu)!=0)break;
  if(__atomic_load_n(&stopping,__ATOMIC_ACQUIRE))break;
  char candidate[128];unsigned request;
  AcquireSRWLockExclusive(&lock);request=queuedSeq;memcpy(candidate,queuedName,128);ReleaseSRWLockExclusive(&lock);
  char canonical[128]={0};int result=session?query(session,request,candidate,canonical):5;
  AcquireSRWLockExclusive(&lock);replySeq=request;replyStatus=result;memcpy(replyCanonical,canonical,128);ReleaseSRWLockExclusive(&lock);
 }
 if(session)WinHttpCloseHandle(session);return 0;
}
static void request(void){
 if(++seq==0)++seq;currentSeq=seq;sentAt=GetTickCount64();approvedAt=0;uiStatus=0;
 AcquireSRWLockExclusive(&lock);queuedSeq=seq;memcpy(queuedName,text,128);ReleaseSRWLockExclusive(&lock);SetEvent(wake);
}
static void updateCandidate(const char*current){
 ULONGLONG now=GetTickCount64();
 if(strcmp(current,text)){size_t n=strlen(current);memset(text,0,sizeof(text));memcpy(text,current,n+1);changed=now;currentSeq=0;approvedAt=0;uiStatus=validName(text)?0:3;}
 if(!validName(text)){uiStatus=3;return;}
 if(!currentSeq&&now-changed>=400)request();
 unsigned response;int value;char canonical[128];AcquireSRWLockExclusive(&lock);response=replySeq;value=replyStatus;memcpy(canonical,replyCanonical,128);ReleaseSRWLockExclusive(&lock);
 if(currentSeq&&response==currentSeq&&uiStatus==0){uiStatus=value;approvedAt=now;memcpy(approvedCanonical,canonical,128);}
 if(currentSeq&&((approvedAt&&now-approvedAt>=5000)||(!approvedAt&&now-sentAt>=10000)))request();
}
static void update(void*dialog){
 char current[128]={0};
 if(!readText(dialog,current))current[0]=0;
 updateCandidate(current);display();
}
static int bindDialog(void*dialog){
 active=dialog;submitted=0;text[0]=0;currentSeq=0;approvedAt=0;uiStatus=0;captionStatus=-2;changed=GetTickCount64();
 okButton=widget(dialog,"OKButton");label=widget(dialog,"LabelT");
 if(!okButton||!label){active=0;return 0;}display();return 1;
}
static void nameOpen(void*self){
 openOriginal(self);
 /* Vtable override hides OK in the same onOpen call, BEFORE first render.
  * The 100ms discovery scan remains just a late-load/lifetime recovery path. */
 if(GetCurrentThreadId()==guiThread&&readable(self,0x80)&&*(void**)self==host+NG_VTABLE)
  if(bindDialog(self))update(self);
}
static void nameDone(void*self,void*window){
 if(GetCurrentThreadId()!=guiThread)return;
 void*dialog=readable(self,0x70)?*(void**)((BYTE*)self+0x68):0;
 if(!dialog||dialog!=active||submitted)return;
 update(dialog); /* Enter is checked against CURRENT text, not last render frame. */
 if((uiStatus!=1&&uiStatus!=2)||!approvedAt||GetTickCount64()-approvedAt>=5000)return;
 if(uiStatus==2){
  if(!validName(approvedCanonical)||!sameName(text,approvedCanonical))return;
  captionSet(*(void**)((BYTE*)dialog+0x78),approvedCanonical);
  char normalized[128];if(!readText(dialog,normalized)||strcmp(normalized,approvedCanonical))return;
 }
 submitted=1;active=okButton=label=0;currentSeq=0;
 doneOriginal(self,window); /* Original char creation/password path. */
}
static void absoluteJump(BYTE*out,const void*p){out[0]=0xff;out[1]=0x25;memset(out+2,0,4);memcpy(out+6,&p,8);}
static int writeCode(BYTE*p,const void*data,unsigned n){DWORD old=0,unused=0;if(!VirtualProtect(p,n,PAGE_EXECUTE_READWRITE,&old))return 0;
 memcpy(p,data,n);int ok=VirtualProtect(p,n,old,&unused)!=0;if(!FlushInstructionCache(GetCurrentProcess(),p,n))ok=0;return ok;}
static int configPath(wchar_t* path){
 DWORD n=GetModuleFileNameW(module,path,1024);if(!n||n>=1000)return 0;
 wchar_t*slash=wcsrchr(path,'\\');if(!slash)return 0;slash[1]=0;wcscat(path,L"BTWCore.ini");return 1;
}
static int configure(void){
 wchar_t path[1024];if(!configPath(path))return 0;
 GetPrivateProfileStringW(L"NameGuard",L"Endpoint",L"",endpoint,512,path);
 Url u;memset(&u,0,sizeof(u));u.size=sizeof(u);u.schemeLength=u.hostLength=u.userLength=u.passwordLength=u.pathLength=u.extraLength=0xffffffffu;
 if(!WinHttpCrackUrl(endpoint,0,0,&u)||(u.schemeId!=1&&u.schemeId!=2)||!u.hostLength||u.hostLength>=256||u.pathLength>=256||u.extraLength||u.userLength||u.passwordLength)return 0;
 if(!u.pathLength)return 0;memcpy(httpHost,u.host,u.hostLength*2);httpHost[u.hostLength]=0;
 memcpy(httpPath,u.path,u.pathLength*2);httpPath[u.pathLength]=0;httpPort=u.port;httpFlags=u.schemeId==2?0x800000u:0;return 1;
}
static int startWorker(void){
 wake=CreateEventW(0,FALSE,FALSE,0);if(!wake)return 0;
 __atomic_store_n(&stopping,0,__ATOMIC_RELEASE);worker=CreateThread(0,0,workerMain,0,0,0);
 if(!worker){CloseHandle(wake);wake=0;return 0;}status=1;return 1;
}
static void nativeReset154(void){
 if(GetCurrentThreadId()!=guiThread)return;
 text[0]=approvedCanonical[0]=0;currentSeq=0;approvedAt=0;uiStatus=3;
}
static int nativeCheck154(const char*name,char*out,unsigned capacity){
 if(!out||capacity<BTW_NAMEGUARD154_NAME_CAPACITY)return 5;
 out[0]=0;
 if(GetCurrentThreadId()!=guiThread||!nativeMode154)return 5;
 if(nativeMode154==2)return -1;
 if(!(status&1))return 5;
 unsigned n=0;if(name)while(n<128&&name[n])++n;
 if(!name||n>=128){updateCandidate("");return 3;}
 updateCandidate(name);
 if(uiStatus==1)memcpy(out,text,strlen(text)+1);
 if(uiStatus==2){
  if(!validName(approvedCanonical)||!sameName(text,approvedCanonical))return 5;
  memcpy(out,approvedCanonical,strlen(approvedCanonical)+1);
 }
 return uiStatus;
}
void BTWNameGuardNative_Attach154(BtwNameGuardHost154* api){
 if(!api||api->size!=sizeof(*api)||api->abi!=BTW_NAMEGUARD154_ABI)return;
 if(!nativeMode154){
  if(status)return;
  module=GetModuleHandleW(L"BTWCore.dll");if(!module)return;
  guiThread=GetCurrentThreadId();
  wchar_t path[1024];nativeMode154=1;
  if(configPath(path)){
   if(!GetPrivateProfileIntW(L"Modules",L"NameGuard",1,path))nativeMode154=2;
   else if(configure())startWorker();
  }
 }
 if(GetCurrentThreadId()!=guiThread)return;
 api->check=nativeCheck154;api->reset=nativeReset154;api->shutdown=BTWNameGuard_Shutdown;
}
EXPORT unsigned __cdecl BTWNameGuard_GetABI(void){return 1;}
EXPORT unsigned __cdecl BTWNameGuard_GetVersion(void){return 0x00010100u;}
EXPORT unsigned __cdecl BTWNameGuard_GetStatus(void){return status;}
EXPORT int __cdecl BTWNameGuard_Initialize(void){
 if(nativeMode154)return 0;
 if(status&1)return GetCurrentThreadId()==guiThread;if(status&4)return 0;
#ifdef BTW_NAMEGUARD_EMBEDDED
 module=GetModuleHandleW(L"BTWCore.dll");
#endif
 guiThread=GetCurrentThreadId();host=GetModuleHandleW(0);HMODULE gui=GetModuleHandleW(L"MyGUIEngine.dll");
 if(!host||!gui||!configure()||!nameguard_check_module(0,nameguard_host_sha256)||!nameguard_check_module(gui,guiHash))return 0;
#define RESOLVE(target,name) do{*(FARPROC*)&target=GetProcAddress(gui,name);if(!target)return 0;}while(0)
 RESOLVE(guiInstance,"?getInstance@Gui@MyGUI@@SAAEAV12@XZ");
 RESOLVE(widgetName,"?getName@Widget@MyGUI@@QEBAAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@XZ");
 RESOLVE(findWidget,"?findWidget@Widget@MyGUI@@QEAAPEAV12@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z");
 RESOLVE(visible,"?setVisible@Widget@MyGUI@@UEAAX_N@Z");RESOLVE(isVisible,"?getVisible@Widget@MyGUI@@QEBA_NXZ");
 RESOLVE(caption,"?getCaption@EditBox@MyGUI@@UEBAAEBVUString@2@XZ");
 RESOLVE(utf8,"?asUTF8@UString@MyGUI@@QEBAAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@XZ");
 RESOLVE(ustringInit,"??0UString@MyGUI@@QEAA@PEBD@Z");RESOLVE(ustringDestroy,"??1UString@MyGUI@@QEAA@XZ");
 RESOLVE(setCaption,"?setCaption@TextBox@MyGUI@@UEAAXAEBVUString@2@@Z");
#undef RESOLVE
 return startWorker();
}
EXPORT int __cdecl BTWNameGuard_Activate(void){
 if(status&4||!(status&1)||GetCurrentThreadId()!=guiThread)return 0;if(status&2)return 1;
 if(memcmp(host+NG_DONE,original,15)||host[NG_LIMIT]!=31||*(void**)(host+NG_OPEN_SLOT)!=host+NG_OPEN)return 0;
 for(uintptr_t delta=0x1000000;delta<=0x40000000;delta+=0x10000){page=VirtualAlloc(host+delta,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(page)break;}
 if(!page)return 0;absoluteJump(page,(void*)nameDone);memcpy(page+16,original,5);absoluteJump(page+21,host+NG_DONE+5);
 /* The stolen MOV changes neither RSP nor any register; trampoline and relay
  * are leaf-unwindable, then execution resumes in the original pdata range. */
 DWORD old;if(!VirtualProtect(page,4096,PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),page,4096)){VirtualFree(page,0,MEM_RELEASE);page=0;return 0;}
 doneOriginal=(void(*)(void*,void*))(page+16);patched[0]=0xe9;int64_t distance=(int64_t)(uintptr_t)page-(int64_t)(uintptr_t)(host+NG_DONE+5);
 if(distance<(-2147483647ll-1)||distance>2147483647ll){VirtualFree(page,0,MEM_RELEASE);page=0;return 0;}
 int d=(int)distance;memcpy(patched+1,&d,4);BYTE max=127;
 openOriginal=(void(*)(void*))(host+NG_OPEN);void *openReplacement=(void*)nameOpen;
 /* Threshold only: validated <=31 characters (<=62 UTF-8 bytes) bypass stock
  * byte-truncation branch entirely. Never change the fixed-size copy branch. */
 status|=2;
 if(!writeCode(host+NG_LIMIT,&max,1)||!writeCode(host+NG_DONE,patched,5)
     ||!writeCode(host+NG_OPEN_SLOT,&openReplacement,8)){status|=4;return 0;}
 return 1;
}
EXPORT void __cdecl BTWNameGuard_Tick(void){
 if(!(status&2)||(status&4)||GetCurrentThreadId()!=guiThread)return;
 if(submitted&&!active)return; /* After login: no widget scanning or HTTP. */
 ULONGLONG now=GetTickCount64();if(now-lastPoll<100)return;lastPoll=now;
 void*gui=guiInstance();if(!readable(gui,0x30))return;
 void**begin=*(void***)((BYTE*)gui+0x20),**end=*(void***)((BYTE*)gui+0x28);
 uintptr_t b=(uintptr_t)begin,e=(uintptr_t)end;if(e<b||e-b>1024*8||(e-b)%8||(!readable(begin,e-b)&&e!=b))return;
 void*found=0;
 for(void**i=begin;i!=end;i++){
  void*root=*i;if(!readable(root,8)||!isVisible(root))continue;char name[160];
  if(!stringCopy(widgetName(root),name,159))continue;
  uintptr_t candidate=0;unsigned j=0;if(name[0]=='0'&&(name[1]=='x'||name[1]=='X'))j=2;
  unsigned digits=0;for(;name[j]&&name[j]!='_'&&digits<16;j++,digits++){
   unsigned v=(BYTE)name[j];if(v>='0'&&v<='9')v-='0';else if(v>='A'&&v<='F')v=v-'A'+10;else if(v>='a'&&v<='f')v=v-'a'+10;else break;candidate=(candidate<<4)|v;
  }
  if(!digits||strcmp(name+j,"__Main"))continue;
  void*dialog=(void*)candidate;
  if(!readable(dialog,0x80)||*(void**)dialog!=host+NG_VTABLE||*(void**)((BYTE*)dialog+8)!=root)continue;
  found=dialog;break;
 }
 if(!found){if(active)submitted=1;active=okButton=label=0;currentSeq=0;text[0]=0;return;}
 if(found!=active&&!bindDialog(found))return;
 update(found);
}
EXPORT int __cdecl BTWNameGuard_Shutdown(void){
 if(guiThread&&GetCurrentThreadId()!=guiThread)return 0;
 if(status&2){
  void*openCurrent=*(void**)(host+NG_OPEN_SLOT);
  if((memcmp(host+NG_DONE,patched,5)&&memcmp(host+NG_DONE,original,5))||(host[NG_LIMIT]!=127&&host[NG_LIMIT]!=31)
    ||(openCurrent!=(void*)nameOpen&&openCurrent!=host+NG_OPEN)){status|=4;return 0;}
  BYTE limit=31;void*openRestore=host+NG_OPEN;
  if(!writeCode(host+NG_DONE,original,5)||!writeCode(host+NG_LIMIT,&limit,1)||!writeCode(host+NG_OPEN_SLOT,&openRestore,8)){status|=4;return 0;}
  status&=~2u;
 }
 if(worker){__atomic_store_n(&stopping,1,__ATOMIC_RELEASE);SetEvent(wake);if(WaitForSingleObject(worker,5000)!=0)return 0;CloseHandle(worker);worker=0;}
 if(wake){CloseHandle(wake);wake=0;}if(page&&!VirtualFree(page,0,MEM_RELEASE))return 0;page=0;
 active=okButton=label=0;text[0]=0;submitted=0;currentSeq=0;uiStatus=-1;captionStatus=-2;lastPoll=0;approvedAt=0;
 status=0;nativeMode154=0;guiThread=0;return 1;
}
#ifndef BTW_NAMEGUARD_EMBEDDED
BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID reserved){(void)reserved;
 if(reason==DLL_PROCESS_ATTACH){module=instance;DisableThreadLibraryCalls(instance);}return TRUE;}

#endif
