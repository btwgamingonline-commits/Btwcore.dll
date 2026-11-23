#define __declspec(x)
static int qdTestVersion(void);static void qdTestFinish(void*);static void qdTestOriginal(void*,void*);
#define QD_VERSION() qdTestVersion()
#define QD_FINISH(d) qdTestFinish(d)
#include "../native/quest.c"
int printf(const char*,...);void exit(int);
int _stricmp(const char*a,const char*b){for(;;){unsigned char x=*a++,y=*b++;if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)return(int)x-y;if(!x)return 0;}}
int vsnprintf(char*,size_t,const char*,__builtin_va_list);
int _snprintf(char*p,size_t n,const char*f,...){__builtin_va_list v;__builtin_va_start(v,f);int r=vsnprintf(p,n,f,v);__builtin_va_end(v);return r;}
#define CHECK(x)do{if(!(x)){printf("FAIL %d %s\n",__LINE__,#x);exit(1);}}while(0)
static BYTE executable[0xa00000],relay[4096],foreignRelay[64],localPlayer[0x220];
static ULONGLONG clockTime=10000;
static unsigned sends,vanillaIndex,vanillaEntry,vanillaTopic,unwindAdds,unwindDeletes,frees;
static char commands[128][512];
typedef struct {char name[1200];BYTE data[2*1024*1024];unsigned size,pos;int exists;} MemFile;
static MemFile files[8];static DWORD lastError;static int diskWrite=1,flushWorks=1;
static void narrow(const wchar_t*w,char*c){unsigned i=0;while(w[i]){c[i]=(char)w[i];i++;}c[i]=0;}
static unsigned wide(const char*c,wchar_t*w){unsigned i=0;while(c[i]){w[i]=(BYTE)c[i];i++;}w[i]=0;return i;}
DWORD GetEnvironmentVariableW(const wchar_t*n,wchar_t*out,DWORD max){(void)n;(void)max;return wide("/mock",out);}
BOOL CreateDirectoryW(const wchar_t*p,void*s){(void)p;(void)s;return 1;}
DWORD GetLastError(void){return lastError;}
HANDLE CreateFileW(const wchar_t*path,DWORD access,DWORD share,void*security,DWORD mode,DWORD flags,HANDLE template){
 (void)share;(void)security;(void)flags;(void)template;char name[1200];narrow(path,name);MemFile*f=0,*empty=0;
 for(unsigned i=0;i<8;i++){if(files[i].exists&&!strcmp(files[i].name,name))f=&files[i];if(!files[i].exists&&!empty)empty=&files[i];}
 if(!f&&mode==OPEN_EXISTING){lastError=2;return Q_INVALID;}
 if(!f){CHECK(empty);f=empty;memset(f,0,sizeof(*f));memcpy(f->name,name,strlen(name)+1);f->exists=1;}
 if(mode==2)f->size=0;f->pos=access==FILE_APPEND_DATA?f->size:0;return f;
}
BOOL ReadFile(HANDLE h,void*p,DWORD n,DWORD*got,void*over){(void)over;MemFile*f=h;unsigned available=f->size-f->pos;if(n>available)n=available;
 memcpy(p,f->data+f->pos,n);f->pos+=n;*got=n;return 1;}
BOOL WriteFile(HANDLE h,const void*p,DWORD n,DWORD*written,void*over){(void)over;MemFile*f=h;if(!diskWrite){*written=0;return 0;}
 CHECK(f->pos+n<=sizeof(f->data));memcpy(f->data+f->pos,p,n);f->pos+=n;if(f->pos>f->size)f->size=f->pos;*written=n;return 1;}
BOOL CloseHandle(HANDLE h){(void)h;return 1;}
BOOL FlushFileBuffers(HANDLE h){(void)h;return flushWorks;}
BOOL GetFileSizeEx(HANDLE h,LARGE_INTEGER*out){out->QuadPart=((MemFile*)h)->size;return 1;}
BOOL MoveFileExW(const wchar_t*from,const wchar_t*to,DWORD flags){(void)flags;char a[1200],b[1200];narrow(from,a);narrow(to,b);MemFile*source=0;
 for(unsigned i=0;i<8;i++){if(files[i].exists&&!strcmp(files[i].name,a))source=&files[i];if(files[i].exists&&!strcmp(files[i].name,b))files[i].exists=0;}
 CHECK(source);memcpy(source->name,b,strlen(b)+1);return 1;}
LONG BCryptGenRandom(void*a,BYTE*out,ULONG n,ULONG flags){(void)a;(void)flags;for(unsigned i=0;i<n;i++)out[i]=(BYTE)(i+10);return 0;}
size_t wcslen(const wchar_t*s){size_t n=0;while(s[n])n++;return n;}
wchar_t*wcscpy(wchar_t*d,const wchar_t*s){size_t i=0;do{d[i]=s[i];}while(s[i++]);return d;}
wchar_t*wcscat(wchar_t*d,const wchar_t*s){wcscpy(d+wcslen(d),s);return d;}
int _snwprintf(wchar_t*out,size_t n,const wchar_t*format,...){
 (void)format;__builtin_va_list ap;__builtin_va_start(ap,format);const wchar_t*folder=__builtin_va_arg(ap,const wchar_t*);
 unsigned a=__builtin_va_arg(ap,unsigned),b=__builtin_va_arg(ap,unsigned),c=__builtin_va_arg(ap,unsigned),d=__builtin_va_arg(ap,unsigned);
 const char*profile=__builtin_va_arg(ap,const char*);char prefix[1200],line[1400];narrow(folder,prefix);
 int result=_snprintf(line,sizeof(line),"%s/%05x%05x%05x%05x-%s.wal",prefix,a,b,c,d,profile);
 CHECK((unsigned)result<n);wide(line,out);__builtin_va_end(ap);return result;
}
SIZE_T VirtualQuery(LPCVOID p,MEMORY_BASIC_INFORMATION*m,SIZE_T n){(void)n;if(!p)return 0;
 memset(m,0,sizeof(*m));m->BaseAddress=(void*)((uintptr_t)p&~(uintptr_t)4095);m->RegionSize=0x1000000;m->State=MEM_COMMIT;m->Protect=p==(void*)qdTestOriginal?PAGE_EXECUTE_READ:PAGE_READWRITE;return sizeof(*m);}
DWORD GetCurrentThreadId(void){return 7;}ULONGLONG GetTickCount64(void){return clockTime;}
BOOL VirtualProtect(LPVOID p,SIZE_T n,DWORD a,DWORD*b){(void)p;(void)n;(void)a;*b=PAGE_EXECUTE_READ;return 1;}
LPVOID VirtualAlloc(LPVOID p,SIZE_T n,DWORD a,DWORD b){(void)p;(void)n;(void)a;(void)b;memset(relay,0,sizeof(relay));return relay;}
BOOL VirtualFree(LPVOID p,SIZE_T n,DWORD f){(void)n;(void)f;CHECK(p==relay);frees++;return 1;}
HANDLE GetCurrentProcess(void){return(void*)1;}BOOL FlushInstructionCache(HANDLE p,LPCVOID q,SIZE_T n){(void)p;(void)q;(void)n;return 1;}
static BYTE WINAPI addUnwind(QUnwind*f,DWORD n,ULONG_PTR p){CHECK(n==12&&p==(ULONG_PTR)relay);unwindAdds++;
 for(unsigned i=0;i<n;i++)CHECK(f[i].BeginAddress<f[i].EndAddress);
 CHECK(!memcmp(relay+56,"\1\5\4\0\5\160\4\140\3\60\2\120",12));return 1;}
static BYTE WINAPI removeUnwind(QUnwind*p){CHECK(p==unwindTable);unwindDeletes++;return 1;}
HMODULE GetModuleHandleW(const wchar_t*s){(void)s;return(void*)1;}
FARPROC GetProcAddress(HMODULE h,const char*n){(void)h;if(!strcmp(n,"RtlAddFunctionTable"))return(FARPROC)addUnwind;if(!strcmp(n,"RtlDeleteFunctionTable"))return(FARPROC)removeUnwind;return 0;}
static int sendMock(const char*s){CHECK(sends<128&&strlen(s)<512);memcpy(commands[sends++],s,strlen(s)+1);return 1;}
static void originalIndex(void*p,const QStr*q,int n){(void)p;(void)q;(void)n;vanillaIndex++;}
static void originalEntry(void*p,const QStr*q,int n,const void*a){(void)p;(void)q;(void)n;(void)a;vanillaEntry++;}
static QStr wire;
static void originalTopic(void*p,const QStr*s){(void)s;vanillaTopic++;*(QStr**)((BYTE*)p+0x1d0)=&wire;*(QStr**)((BYTE*)p+0x1d8)=&wire+1;}
static int qtMockNonce=1234,qtMockCursor,qtMockOnline=1,qtMockDialogue,qtMockFail;
static unsigned qtMockSends,qtMockReads,qtMockLogins;static char qtMockCommands[32][192];
static int qtReadMock(const char*name,int*out){qtMockReads++;
 if(!strcmp(name,"btw_q_topics_nonce")){*out=qtMockNonce;return 1;}
 if(!strcmp(name,"btw_q_topics_cursor")){*out=qtMockCursor;return 1;}return 0;}
static int qtSendMock(const char*text){CHECK(qtMockSends<32);memcpy(qtMockCommands[qtMockSends++],text,strlen(text)+1);return !qtMockFail;}
static int qtLoggedMock(void){qtMockLogins++;return qtMockOnline;}
static int qtDialogueMock(void){return qtMockDialogue;}
static void testTopicsRuntime(void){
 QTCallbacks callbacks={qtReadMock,qtSendMock,qtLoggedMock,qtDialogueMock};qtInitialize(callbacks);
 CHECK(BTWQuest_GetTopicCount()==Q_TOPIC_COUNT&&Q_TOPIC_COUNT>128&&BTWQuest_GetTopicStatus()==1&&!BTWQuest_GetTopicsLoaded());
 qtTick(0,1,1234);CHECK(qtMockSends==1&&(qtStatus&4));
 char expected[192];_snprintf(expected,sizeof(expected),"/btwquest topics 1234 0 %s",Q_PROFILE_DIGEST);CHECK(!strcmp(expected,qtMockCommands[0]));
 unsigned reads=qtMockReads;qtTick(124,1,1234);CHECK(qtMockSends==1&&qtMockReads==reads);
 qtMockCursor=64;qtTick(125,1,1234);CHECK(qtMockSends==2&&qtLoaded==64);
 qtTick(250,1,1234);CHECK(qtMockSends==2);qtTick(1125,1,1234);CHECK(qtMockSends==3);
 CHECK(!strcmp(qtMockCommands[1],qtMockCommands[2]));
 qtMockDialogue=1;reads=qtMockReads;qtTick(1250,1,1234);CHECK((qtStatus&8)&&qtMockReads==reads&&qtMockSends==3);
 qtTick(1375,1,1234);CHECK(qtMockReads==reads);qtTick(2250,1,1234);CHECK(qtMockReads==reads);
 qtMockDialogue=0;qtMockCursor=128;qtTick(3250,1,1234);CHECK(qtMockSends==4&&qtLoaded==128);
 qtMockDialogue=-1;reads=qtMockReads;qtTick(3375,1,1234);CHECK((qtStatus&128)&&qtMockReads==reads);
 qtMockDialogue=0;qtTick(4375,1,1234);CHECK(qtMockSends==5);
 qtMockCursor=(-2147483647-1);qtTick(4500,1,1234);CHECK((qtStatus&32)&&qtLoaded==128&&qtMockSends==5);
 qtMockCursor=(int)Q_TOPIC_COUNT+1;qtTick(4625,1,1234);CHECK(qtStatus&32);
 qtMockCursor=127;qtTick(4750,1,1234);CHECK((qtStatus&32)&&qtLoaded==128);
 qtMockCursor=-(int)Q_TOPIC_COUNT;qtTick(4875,1,1234);CHECK((qtStatus&16)&&qtLoaded==Q_TOPIC_COUNT&&qtMockSends==5);
 reads=qtMockReads;qtTick(5000,1,1234);CHECK(qtMockReads==reads);
 qtNewSession();CHECK(!qtLoaded&&qtStatus==1);qtTick(6000,1,5678);CHECK((qtStatus&4)&&qtMockSends==5);
 qtMockNonce=5678;qtMockCursor=0;qtTick(6125,1,5678);CHECK(qtMockSends==6&&!qtLoaded);
 qtMockOnline=0;qtTick(6250,1,5678);CHECK(qtStatus==1&&!qtLoaded&&!qtSession);
 unsigned logins=qtMockLogins;qtTick(6375,1,5678);CHECK(qtMockLogins==logins);
 qtMockOnline=1;qtTick(7250,1,5678);CHECK(qtMockSends==7&&qtSession==5678);
 qtDispose();CHECK(!qtStatus&&!qtLoaded);qtTick(9000,1,5678);CHECK(qtMockSends==7);
 qtMockFail=1;qtInitialize(callbacks);qtTick(0,1,5678);CHECK(qtMockSends==8&&(qtStatus&64));
 qtTick(125,1,5678);CHECK(qtMockSends==8);qtMockFail=0;qtTick(1000,1,5678);CHECK(qtMockSends==9&&!(qtStatus&64));
 qtDispose();printf("PASS native topics: 125ms batching, 1s retry/idle, dialogue pause, bounds, nonce/logout/reset, zero clock and send failure\n");
}
static unsigned localEntries,localIndices;
static void qfMockEntry(void*p,const QStr*q,int index,const void*a,int days,int month,int day){(void)p;(void)q;(void)index;(void)a;CHECK(days==13&&month==4&&day==2);localEntries++;}
static void qfMockIndex(void*p,const QStr*q,int index){(void)p;(void)q;(void)index;localIndices++;}
static void testLocalFailureGuard(void){
 qfEntryOriginal=qfMockEntry;qfIndexOriginal=qfMockIndex;QStr q=borrowed("mg_apprentice");
 serverReady=0;qfLocalEntry(0,&q,200,0,13,4,2);qfLocalIndex(0,&q,200);CHECK(!localEntries&&!localIndices);
 qfLocalEntry(0,&q,100,0,13,4,2);qfLocalIndex(0,&q,100);CHECK(localEntries==1&&localIndices==1);
 QStr success=borrowed("da_sheogorath");qfLocalEntry(0,&success,70,0,13,4,2);CHECK(localEntries==2);serverReady=1;
 printf("PASS actual Journal guards: local failure blocked offline/before mutation, successful kill and timestamp ABI retained\n");
}
static int qdMockVersion=702;static unsigned qdFinishCalls,qdVanillaCalls;
static int qdTestVersion(void){return qdMockVersion;}
static void qdTestFinish(void*d){((BYTE*)d)[0]=0;qdFinishCalls++;}
static void qdTestOriginal(void*h,void*s){(void)h;(void)s;qdVanillaCalls++;}
static void testItemDrop(void){
 unsigned key[4]={9,9,9,9};state=3;serverReady=1;CHECK(walOpen(key));
 BYTE hud[0x288]={0},drag[0x60]={0},ref[0xe0]={0};
 *(void**)(hud+0x280)=drag;drag[0]=1;*(void**)(drag+0x40)=ref;*(int*)(drag+0x58)=2;
 *(QStr*)(ref+0x28)=borrowed("misc_skull_llevule");*(QStr*)(ref+0x90)=borrowed("");
 *(int*)(ref+0xd4)=-1;*(unsigned*)(ref+0xdc)=0xbf800000u;qdHudOriginal=qdTestOriginal;
 qdMockVersion=701;qdHud(hud,0);CHECK(!count&&drag[0]&&!qdFinishCalls&&!qdVanillaCalls);
 qdMockVersion=702;qdHud(hud,0);CHECK(count==1&&!drag[0]&&qdFinishCalls==1&&!qdVanillaCalls);
 CHECK(events[first].kind=='D'&&events[first].index==2&&!strcmp(events[first].payload,"702:-1:bf800000:"));
 unsigned seq=nextSeq;drag[0]=1;qdHud(hud,0);CHECK(count==1&&nextSeq==seq&&qdFinishCalls==1);
 CHECK(walOpen(key)&&count==1&&events[first].kind=='D');CHECK(acceptAck(seq)&&!count);
 *(QStr*)(ref+0x28)=borrowed("gold_001");qdHud(hud,0);CHECK(qdVanillaCalls==1&&qdFinishCalls==1&&!count);
 *(QStr*)(ref+0x28)=borrowed("misc_skull_llevule");*(int*)(drag+0x58)=0;qdHud(hud,0);CHECK(!count&&qdFinishCalls==1);
 *(int*)(drag+0x58)=1;*(unsigned*)(ref+0xdc)=0x7fc00000;qdHud(hud,0);CHECK(!count&&qdFinishCalls==1);
 unsigned before=vanillaIndex;QStr f=borrowed("mg_apprentice");onIndex(0,&f,200);CHECK(!count&&vanillaIndex==before);
 qdPending=0;printf("PASS native drop: no spawn, version gate, WAL restart/retry, nonquest passthrough, invalid counts/NaN and failure guard\n");
}
int main(void){
 CHECK(BTWQuest_GetAdventureCount()==468u&&BTWQuest_GetAdventureTitle(0)&&!BTWQuest_GetAdventureTitle(468u));
 CHECK(BTWQuest_GetVersion()==0x704u&&BTWQuest_GetGiverCount()==42u);
 CHECK(BTWQuest_GetGiverRefId(0)&&BTWQuest_GetGiverName(0)&&!BTWQuest_GetGiverRefId(42u)&&!BTWQuest_GetGiverName(42u));
 CHECK(BTWQuest_GetAdventureGiver(0)&&!BTWQuest_GetAdventureGiver(468u));
 CHECK(!strcmp(BTWQuest_GetAdventureDigest(),Q_ADV_DIGEST));
 CHECK(!BTWQuest_OpenAdventureBoard(0)&&!BTWQuest_OpenAdventureBoard(2));
 host=executable;mainThread=7;state=3;serverReady=1;nonce=1234;sendCommand=sendMock;
 entryOriginal=originalEntry;indexOriginal=originalIndex;topicOriginal=originalTopic;
 unsigned key[4]={1,2,3,4};CHECK(walOpen(key));
 unsigned qid=0;for(unsigned i=0;i<Q_CATALOG_COUNT;i++)if(qManaged[i]){qid=i+1;break;}CHECK(qid);
 QStr q=borrowed(qCatalog[qid-1]);CHECK(questId(&q)==qid);CHECK(knownIndex(qid,qEntryIndices[qIndexOffsets[qid-1]]));
 onIndex(0,&q,50);onIndex(0,&q,10);CHECK(count==2&&sends==2&&!vanillaIndex&&events[1].index==10);
 clockTime+=1501;pump();CHECK(sends==4&&!strcmp(commands[0],commands[2]));
 CHECK(acceptAck(1)&&count==1);clockTime+=1501;pump();CHECK(sends==5);
 CHECK(acceptAck(2)&&!count);
 QStr missing=borrowed("not_in_profile");onIndex(0,&missing,1);CHECK(vanillaIndex==1&&!count);
 onEntry(0,&missing,1,0);CHECK(vanillaEntry==1&&!count);
 wire=borrowed("English wire topic");QStr localized=borrowed("русский топик");onTopic(localPlayer,&localized);
 CHECK(vanillaTopic==1&&count==1&&!strcmp(events[first].payload,"English wire topic"));CHECK(acceptAck(3));
 CHECK(append('I',qid,70,""));
 CHECK(!acceptAck(5)&&(state&4)&&!serverReady);
 state=3;serverReady=1;
 /* Reopen after a simulated crash: unacknowledged metadata and stream survive. */
 char stream[33];memcpy(stream,walStream,33);CHECK(walOpen(key));
 CHECK(count==1&&events[first].index==70&&events[first].seq==4&&!strcmp(stream,walStream));
 CHECK(acceptAck(4)&&!count);
 /* A torn final record is discarded; every previously flushed event survives. */
 CHECK(append('I',qid,80,""));MemFile*log=walFile;log->data[log->size++]=0x17;
 CHECK(walOpen(key)&&count==1&&events[first].index==80);CHECK(acceptAck(5)&&!count);
 CHECK(walOpen(key)&&!count&&nextSeq==5&&walAck==5);
 /* An empty local cache can adopt a newer committed server watermark. */
 CHECK(acceptAck(20)&&walOpen(key)&&nextSeq==20&&!count);
 /* A complete record with invalid CRC is rejected, never silently skipped. */
 CHECK(append('I',qid,90,""));log=walFile;log->data[sizeof(QWalHeader)+3]^=1;
 CHECK(!walOpen(key)&&(state&128));
 state=3;serverReady=1;unsigned otherKey[4]={5,6,7,8};CHECK(walOpen(otherKey));
 diskWrite=0;CHECK(!append('I',qid,1,"")&&!count&&(state&128));diskWrite=1;
 state=3;serverReady=1;CHECK(walOpen(otherKey));
 flushWorks=0;CHECK(!append('I',qid,1,"")&&!count&&(state&128));flushWorks=1;
 state=3;serverReady=1;
 state=3;serverReady=1;count=Q_MAX;unsigned old=nextSeq;CHECK(!append('I',qid,5,""));CHECK((state&8)&&nextSeq==old);
 testItemDrop();testLocalFailureGuard();
 count=0;state=1;memcpy(host+0x1b8330,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\xf9\xc6\x01\x00",16);for(unsigned i=0;i<6;i++)memcpy(host+sites[i],signatures[i],15);
 *(void**)(host+0x7b1328+3*8)=host+0x1e24c0;*(void**)(host+0x7b1328+4*8)=host+0x1e3bd0;*(void**)(host+0x7b1328+5*8)=host+0x1e2d80;
 CHECK(BTWQuest_Activate()&&unwindAdds==1);for(unsigned i=0;i<3;i++)CHECK(!memcmp(host+sites[i],patches[i],5));
 host[sites[1]]=0xcc;CHECK(!BTWQuest_Shutdown(0)&&!frees);memcpy(host+sites[1],patches[1],5);
 CHECK(BTWQuest_Shutdown(0)&&unwindDeletes==1&&frees==1);
 for(unsigned i=0;i<3;i++)CHECK(!memcmp(host+sites[i],signatures[i],15));
 /* Verify preserving a pre-existing Oblivion-style seven-byte detour. */
 mainThread=7;state=1;memcpy(host+sites[3],signatures[3],15);
 absoluteJump(foreignRelay,(void*)qdTestOriginal);
 int disp=(int)((intptr_t)foreignRelay-(intptr_t)(host+sites[3]+5));host[sites[3]]=0xe9;memcpy(host+sites[3]+1,&disp,4);host[sites[3]+5]=host[sites[3]+6]=0x90;
 BYTE prior[15];memcpy(prior,host+sites[3],15);
 CHECK(BTWQuest_Activate()&&unwindAdds==2);void*chained;memcpy(&chained,page+262,8);CHECK(chained==(void*)qdTestOriginal);
 CHECK(BTWQuest_Shutdown(0)&&frees==2&&!memcmp(prior,host+sites[3],15));
 printf("PASS existing Oblivion HUD detour chains without replacement and restores unchanged\n");
 testTopicsRuntime();
 printf("PASS native queue: order, retry, ACK loss, WAL restart/CRC/torn tail/write failures, decreasing indices, translation, fallback, bounds, hooks and Win64 unwind\n");return 0;
}
