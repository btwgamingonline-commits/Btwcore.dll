/* Executes the actual client state machine/GUI adapter with mocked MyGUI and
 * Win32. It does not emulate TES3MP or claim an in-game multiplayer test. */
#define __declspec(x)
#include "../nameguard.c"
int printf(const char*,...);void exit(int);
#define CHECK(c) do{if(!(c)){printf("FAIL %d: %s\n",__LINE__,#c);exit(1);}}while(0)
static BYTE fakeHost[0x800000], fakePage[4096];
static uint64_t dialogMemory[16], creatorMemory[16], guiMemory[8];
static void *rootList[1];
static String rootString, editString;
static char rootText[160], editText[128], labelText[160], buttonText[160];
static int shown, forwards, signals, frees;
static ULONGLONG clockTime=1000;
static int rootToken;static void *editToken;
static void *buttonToken, *labelToken, *captionTable[18];
int vsnprintf(char*,size_t,const char*,__builtin_va_list);
int _snprintf(char*p,size_t n,const char*f,...){__builtin_va_list v;__builtin_va_start(v,f);int r=vsnprintf(p,n,f,v);__builtin_va_end(v);return r;}
SIZE_T VirtualQuery(LPCVOID p,MEMORY_BASIC_INFORMATION*m,SIZE_T s){(void)s;if(!p)return 0;
 memset(m,0,sizeof(*m));m->BaseAddress=(void*)((uintptr_t)p&~(uintptr_t)4095);m->RegionSize=0x1000000;m->State=MEM_COMMIT;m->Protect=PAGE_READWRITE;return sizeof(*m);}
DWORD GetCurrentThreadId(void){return 7;}
ULONGLONG GetTickCount64(void){return clockTime;}
void AcquireSRWLockExclusive(Lock*p){(void)p;}
void ReleaseSRWLockExclusive(Lock*p){(void)p;}
BOOL SetEvent(HANDLE p){(void)p;signals++;return 1;}
BOOL VirtualProtect(LPVOID p,SIZE_T n,DWORD a,DWORD*b){(void)p;(void)n;(void)a;*b=PAGE_EXECUTE_READ;return 1;}
LPVOID VirtualAlloc(LPVOID p,SIZE_T n,DWORD a,DWORD b){(void)p;(void)n;(void)a;(void)b;return fakePage;}
BOOL VirtualFree(LPVOID p,SIZE_T n,DWORD f){(void)n;(void)f;CHECK(p==fakePage);frees++;return 1;}
HANDLE GetCurrentProcess(void){return (void*)1;}
BOOL FlushInstructionCache(HANDLE p,LPCVOID q,SIZE_T n){(void)p;(void)q;(void)n;return 1;}
LONG InterlockedExchange(volatile LONG*p,LONG n){LONG old=*p;*p=n;return old;}
DWORD WaitForSingleObject(HANDLE p,DWORD n){(void)p;(void)n;return 0;}
BOOL CloseHandle(HANDLE p){(void)p;return 1;}
static void* guiMock(void){return guiMemory;}
static const String*nameMock(void*p){CHECK(p==&rootToken);return &rootString;}
static void*findMock(void*p,const String*s){CHECK(p==&rootToken);char a[192];CHECK(stringCopy(s,a,191));
 if(strstr(a,"OKButton"))return &buttonToken;if(strstr(a,"LabelT"))return &labelToken;return 0;}
static void visibleMock(void*p,BYTE n){CHECK(p==&buttonToken);shown=n;}
static BYTE visibleGetMock(void*p){CHECK(p==&rootToken);return 1;}
static const void*captionMock(void*p){CHECK(p==&editToken);return &editString;}
static const String*utf8Mock(const void*p){return p;}
static void initMock(void*p,const char*s){CHECK(strlen(s)<128);memcpy(p,s,strlen(s)+1);}
static void destroyMock(void*p){(void)p;}
static void setMock(void*p,const void*s){char*dest=p==&editToken?editText:p==&buttonToken?buttonText:labelText;memcpy(dest,s,strlen(s)+1);if(p==&editToken)editString=borrowed(editText);}
static void originalMock(void*a,void*b){CHECK(a==creatorMemory);(void)b;forwards++;}
static void openMock(void*a){CHECK(a==dialogMemory);}
static void edit(const char*s){memset(editText,0,sizeof(editText));memcpy(editText,s,strlen(s)+1);editString=borrowed(editText);}
static void tick(unsigned delta){clockTime+=delta;BTWNameGuard_Tick();}
static void answer(int value){replySeq=currentSeq;replyStatus=value;memset(replyCanonical,0,128);if(value==2)memcpy(replyCanonical,"Арранус",15);tick(100);}
static void attach(void){active=0;submitted=0;rootList[0]=&rootToken;*(void***)(guiMemory+4)=rootList;*(void***)(guiMemory+5)=rootList+1;}
int main(void){
 host=fakeHost;guiThread=7;status=3;
 guiInstance=guiMock;widgetName=nameMock;findWidget=findMock;visible=visibleMock;isVisible=visibleGetMock;
 caption=captionMock;utf8=utf8Mock;ustringInit=initMock;ustringDestroy=destroyMock;setCaption=setMock;doneOriginal=originalMock;
 captionTable[17]=(void*)setMock;buttonToken=labelToken=editToken=captionTable;
 *(void**)dialogMemory=host+NG_VTABLE;*(void**)((BYTE*)dialogMemory+8)=&rootToken;
 String prefix=borrowed("prefix_");memcpy((BYTE*)dialogMemory+0x10,&prefix,32);
 *(void**)((BYTE*)dialogMemory+0x78)=&editToken;*(void**)((BYTE*)creatorMemory+0x68)=dialogMemory;
 _snprintf(rootText,sizeof(rootText),"%llX__Main",(unsigned long long)(uintptr_t)dialogMemory);rootString=borrowed(rootText);
 attach();edit("Арранус");tick(100);CHECK(!shown&&currentSeq==0);tick(400);CHECK(currentSeq&&signals==1&&!shown);
 unsigned first=currentSeq;answer(1);CHECK(shown&&!strcmp(buttonText,"Подтвердить"));
 edit("арраНус");nameDone(creatorMemory,0);CHECK(!shown&&forwards==0&&currentSeq==0);
 tick(400);CHECK(currentSeq!=first);replySeq=first;replyStatus=1;tick(100);CHECK(!shown);
 answer(2);CHECK(shown&&!strcmp(buttonText,"Войти"));nameDone(creatorMemory,0);CHECK(forwards==1&&!strcmp(editText,"Арранус"));
 attach();edit("FreeName");tick(100);tick(400);answer(1);CHECK(shown);
 clockTime+=5001;nameDone(creatorMemory,0);CHECK(!shown&&forwards==1);answer(4);CHECK(!shown);
 nameDone(creatorMemory,0);CHECK(forwards==1);
 edit("Fresh");tick(100);tick(400);answer(5);CHECK(!shown);nameDone(creatorMemory,0);CHECK(forwards==1);
 edit("../evil");tick(100);CHECK(!shown&&!currentSeq&&uiStatus==3);
 CHECK(validName("Ёж")&&validName("ЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯ"));
 CHECK(!validName("ЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯЯ")&&!validName("CON")&&!validName("Lpt9"));
 CHECK(parseReply("BTWNAMES1 42 FREE\n",42)==1);CHECK(parseReply("BTWNAMES1 41 FREE\n",42)==5);
 CHECK(parseReply("BTWNAMES1 42949672960 FREE\n",42)==5);CHECK(parseReply("BTWNAMES1 42 FREE\nextra",42)==5);
 char output[128],body[384];
 _snprintf(body,sizeof(body),"BTWNAMES1 42 EXISTS d090d180d180d0b0d0bdd183d181\n");
 CHECK(parseCanonical(body,42,"аррАнус",output)==2&&!strcmp(output,"Арранус"));
 CHECK(sameName("ЁЖ","ёж")&&!sameName("Ёж","Еж"));
 _snprintf(body,sizeof(body),"BTWNAMES1 42 EXISTS 416c696365\n");CHECK(parseCanonical(body,42,"Арранус",output)==5);
 _snprintf(body,sizeof(body),"BTWNAMES1 42 EXISTS\n");CHECK(parseCanonical(body,42,"Арранус",output)==5);
 *(void***)(guiMemory+5)=rootList;tick(100);CHECK(!active);
 openOriginal=openMock;shown=1;nameOpen(dialogMemory);CHECK(!shown&&active==dialogMemory);
 status=1;memcpy(host+NG_DONE,original,15);host[NG_LIMIT]=31;*(void**)(host+NG_OPEN_SLOT)=host+NG_OPEN;
 CHECK(BTWNameGuard_Activate());CHECK(host[NG_DONE]==0xe9&&host[NG_LIMIT]==127&&*(void**)(host+NG_OPEN_SLOT)==(void*)nameOpen);
 CHECK(BTWNameGuard_Activate());host[NG_DONE]=0xcc;CHECK(!BTWNameGuard_Shutdown()&&status&4&&frees==0);
 memcpy(host+NG_DONE,patched,5);CHECK(BTWNameGuard_Shutdown());CHECK(!memcmp(host+NG_DONE,original,15)&&host[NG_LIMIT]==31&&frees==1&&*(void**)(host+NG_OPEN_SLOT)==host+NG_OPEN);
 host=0;guiThread=7;nativeMode154=1;status=1;nativeReset154();
 char canon[128];CHECK(nativeCheck154("аррАнус",canon,128)==0&&!canon[0]);
 clockTime+=400;CHECK(nativeCheck154("аррАнус",canon,128)==0&&currentSeq);
 const unsigned stale=currentSeq;CHECK(nativeCheck154("аРранус",canon,128)==0&&!canon[0]);
 clockTime+=400;CHECK(nativeCheck154("аРранус",canon,128)==0&&currentSeq!=stale);
 replySeq=stale;replyStatus=1;CHECK(nativeCheck154("аРранус",canon,128)==0&&!canon[0]);
 replySeq=currentSeq;replyStatus=2;memcpy(replyCanonical,"Арранус",15);
 CHECK(nativeCheck154("аРранус",canon,128)==2&&!strcmp(canon,"Арранус"));
 clockTime+=5000;CHECK(nativeCheck154("аРранус",canon,128)==0&&!canon[0]);
 CHECK(nativeCheck154("../bad",canon,128)==3&&!canon[0]);
 nativeMode154=2;CHECK(nativeCheck154("Valid",canon,128)==-1);
 CHECK(BTWNameGuard_Shutdown());
 printf("PASS legacy and typed host: Enter, stale replies, TTL, Cyrillic canonical spelling, hook ownership and shutdown\n");return 0;
}
