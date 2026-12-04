/* BTWRings 0.1.2 RC12.62: embedded in exact BTW TES3MP0.8.1 x64 Core.
   No modern OpenMW Lua, no network packets, no input hooks or inventory writes.
   GPL-3.0-or-later; supplied ring assets retain their original authorship.
*/
#include "../integration/host_fingerprint.h"
#include "win_min.h"
#include "rings_policy.h"
#define BTWRINGS_BUILD
#include "BTWRings.h"
#ifndef BTWRINGS_EMBEDDED
int _fltused=0;
#define EXPORT __declspec(dllexport)
#else
#define EXPORT
int BTWCore_IsReady(void);
#endif
#define RIGHT_ID 0x42575210
#define LEFT_ID  0x42575211
#define CAP 8u
static const unsigned char rings_host_sha256[32]=BTW_HOST_SHA256_BYTES;
typedef struct {union {char small[16];char*heap;}data;size_t size,capacity;} Str;
typedef struct {void *ref,*cell,*container;} Ptr;
typedef struct {int *begin,*end,*cap;} IntVector;
_Static_assert(sizeof(Str)==32&&sizeof(Ptr)==24&&sizeof(IntVector)==24,"native ABI");
typedef void*(*RunFn)(void*,void*,float);
typedef void(*LoopsFn)(const void*,IntVector*);
typedef void*(*DtorFn)(void*,unsigned);
typedef void(*AddFn)(void*,const Str*,int,unsigned char,const Str*,const Str*);
typedef void(*RemoveFn)(void*,int);
typedef void*(*NodeFn)(void*,const Str*);
static RunFn previousRun;static LoopsFn previousLoops;static DtorFn previousDtor;
static AddFn nativeAdd;static RemoveFn nativeRemove;static NodeFn nativeNode;
static unsigned char *host;static HMODULE module;static DWORD engineThread;
static int initialized,enabled=1,first=1,third=1,bareOnly;
static unsigned pollMs=125;static unsigned long long changes;
static char body[2][8]={{'B','B',0},{'B','B',0}};
static wchar_t basePath[1024],iniPath[1024],logPath[1024],resourcePath[1024];
static unsigned epoch=1;
typedef struct {
 void *anim,*root,*insert;Ptr actor;unsigned view,epoch;ULONGLONG next;
 RingChoice choice[2];unsigned present,failed;int used;
} Entry;
static Entry entries[CAP];
static int readable(const void*p,size_t n){
 MEMORY_BASIC_INFORMATION m;if(!p||!n||!VirtualQuery(p,&m,sizeof(m))||m.State!=MEM_COMMIT||(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return 0;
 uintptr_t a=(uintptr_t)p,e=(uintptr_t)m.BaseAddress+m.RegionSize;return a<=e&&n<=e-a;
}
static int executable(const void*p){MEMORY_BASIC_INFORMATION m;if(!p||!VirtualQuery(p,&m,sizeof(m))||m.State!=MEM_COMMIT||(m.Protect&PAGE_GUARD))return 0;unsigned q=m.Protect&255;return q==0x10||q==0x20||q==0x40||q==0x80;}
static int writable(void*p,size_t n){MEMORY_BASIC_INFORMATION m;if(!readable(p,n)||!VirtualQuery(p,&m,sizeof(m)))return 0;unsigned q=m.Protect&255;return q==4||q==8||q==0x40||q==0x80;}
static void log_line(const char*s){ (void)s; /* RC92: non-auction diagnostics disabled. */ }
static Str borrowed(const char*s){Str x;size_t n=strlen(s);memset(&x,0,sizeof(x));x.size=n;if(n<=15){memcpy(x.data.small,s,n+1);x.capacity=15;}else{x.data.heap=(char*)s;x.capacity=n;}return x;}
static const char *str_data(const Str*s){if(!readable(s,sizeof(*s))||s->size>1023||s->capacity<s->size||s->capacity>0x100000)return 0;const char*p=s->capacity<=15?s->data.small:s->data.heap;return readable(p,s->size+1)&&!p[s->size]?p:0;}
static int same_ptr(const Ptr*a,const Ptr*b){return a->ref==b->ref&&a->cell==b->cell&&a->container==b->container;}
static int hash_host(void){
 wchar_t path[1024];DWORD pathLength=GetModuleFileNameW(0,path,1024);if(!pathLength||pathLength>=1024)return 0;
 HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);if(file==INVALID_HANDLE_VALUE)return 0;
 BCRYPT_ALG_HANDLE alg=0;BCRYPT_HASH_HANDLE hash=0;ULONG size=0,done=0;void*object=0;int ok=0;unsigned char digest[32],buffer[16384];DWORD count;
 if(BCryptOpenAlgorithmProvider(&alg,L"SHA256",0,0)<0)goto end;
 if(BCryptGetProperty(alg,L"ObjectLength",(PUCHAR)&size,sizeof(size),&done,0)<0||size>1048576)goto end;
 object=HeapAlloc(GetProcessHeap(),0,size);if(!object)goto end;
 if(BCryptCreateHash(alg,&hash,object,size,0,0,0)<0)goto end;
 for(;;){if(!ReadFile(file,buffer,sizeof(buffer),&count,0))goto end;if(!count)break;if(BCryptHashData(hash,buffer,count,0)<0)goto end;}
 if(BCryptFinishHash(hash,digest,32,0)<0)goto end;
 ok=!memcmp(digest,rings_host_sha256,sizeof(digest));
end:if(hash)BCryptDestroyHash(hash);if(alg)BCryptCloseAlgorithmProvider(alg,0);if(object)HeapFree(GetProcessHeap(),0,object);CloseHandle(file);return ok;
}
static int paths(void){
 DWORD n=GetModuleFileNameW(module,basePath,1024);if(!n||n>=980)return 0;
 wchar_t *p=wcsrchr(basePath,'\\');if(!p)return 0;p[1]=0;
 _snwprintf(iniPath,1024,L"%sBTWCore.ini",basePath);_snwprintf(logPath,1024,L"%sBTWRings.log",basePath);return 1;
}
static void config(void){
 enabled=GetPrivateProfileIntW(L"Rings",L"Enabled",1,iniPath)!=0;
 first=GetPrivateProfileIntW(L"Rings",L"FirstPerson",1,iniPath)!=0;
 third=GetPrivateProfileIntW(L"Rings",L"ThirdPerson",1,iniPath)!=0;
 bareOnly=GetPrivateProfileIntW(L"Rings",L"BareHandsOnly",0,iniPath)!=0;
 pollMs=GetPrivateProfileIntW(L"Rings",L"PollMilliseconds",125,iniPath);if(pollMs<50)pollMs=50;if(pollMs>2000)pollMs=2000;
 const wchar_t*keys[]={L"BodyThird",L"BodyFirst"};
 for(unsigned v=0;v<2;v++){wchar_t value[32];GetPrivateProfileStringW(L"Rings",keys[v],L"BB",value,32,iniPath);unsigned i=0;for(;value[i]&&i<7;i++)body[v][i]=(char)value[i];body[v][i]=0;if(!ring_valid_size(body[v],v))memcpy(body[v],"BB",3);}
 wchar_t value[512]={0};GetPrivateProfileStringW(L"Rings",L"Resources",L"Data Files",value,512,iniPath);
 if(!value[0]){const wchar_t fallback[]=L"Data Files";memcpy(value,fallback,sizeof(fallback));}
 if(value[0]=='\\'||value[0]=='/'||value[1]==':')_snwprintf(resourcePath,1024,L"%s",value);
 else _snwprintf(resourcePath,1024,L"%s%s",basePath,value);
 resourcePath[1023]=0;epoch++;
}
static int own_id(int id){return id==RIGHT_ID||id==LEFT_ID;}
static int vector_count(const IntVector*v,unsigned*n){
 if(!readable(v,sizeof(*v)))return 0;uintptr_t b=(uintptr_t)v->begin,e=(uintptr_t)v->end,c=(uintptr_t)v->cap;
 if(!b){if(e||c)return 0;*n=0;return 1;}
 if(e<b||c<e||(e-b)%4||(c-b)%4||(e-b)/4>65536)return 0;
 if(e>b&&!readable(v->begin,e-b))return 0;*n=(unsigned)((e-b)/4);return 1;
}
static void loops_hook(const void*anim,IntVector*out){
 unsigned prefix=0,n=0;int valid=vector_count(out,&prefix);previousLoops(anim,out);
 if(!initialized||GetCurrentThreadId()!=engineThread||!valid||!vector_count(out,&n)||prefix>n)return;
 unsigned found=0;for(unsigned i=prefix;i<n;i++){if(out->begin[i]==LEFT_ID)found|=1;if(out->begin[i]==RIGHT_ID)found|=2;}
 for(unsigned i=0;i<CAP;i++)if(entries[i].used&&entries[i].anim==anim)entries[i].present=found;
 if(n==prefix||!writable(out,sizeof(*out))||!writable(out->begin,(size_t)n*4))return;
 unsigned kept=prefix;for(unsigned i=prefix;i<n;i++)if(!own_id(out->begin[i]))out->begin[kept++]=out->begin[i];out->end=out->begin+kept;
}
static void *dtor_hook(void*anim,unsigned flags){
 for(unsigned i=0;i<CAP;i++)if(entries[i].used&&entries[i].anim==anim)memset(&entries[i],0,sizeof(entries[i]));
 return previousDtor(anim,flags);
}
static int owned(int hand){return hand?RIGHT_ID:LEFT_ID;}
static void remove_owned(void *anim){nativeRemove(anim,LEFT_ID);nativeRemove(anim,RIGHT_ID);}
static Entry *entry_for(void *anim,const Ptr*actor,void*root,void*insert,unsigned view){
 Entry *freeSlot=0;
 for(unsigned i=0;i<CAP;i++){
  Entry*e=&entries[i];if(!e->used){if(!freeSlot)freeSlot=e;continue;}if(e->anim!=anim)continue;
  if(e->root!=root||e->insert!=insert||e->view!=view||!same_ptr(&e->actor,actor)){
   remove_owned(anim);memset(e,0,sizeof(*e));freeSlot=e;break;
  }return e;
 }
 if(!freeSlot)return 0;freeSlot->used=1;freeSlot->anim=anim;freeSlot->root=root;freeSlot->insert=insert;freeSlot->view=view;freeSlot->actor=*actor;return freeSlot;
}
static int slot_ptr(void*inv,int slot,Ptr*out){
 unsigned long long it[17]={0},end[17]={0};memset(out,0,sizeof(*out));
 ((void*(*)(void*,void*,int))(host+0x2a99e0))(inv,it,slot);
 ((void*(*)(void*,void*))(host+0x28eb20))(inv,end);
 if(!((unsigned char(*)(const void*,const void*))(host+0x283160))(it,end))return 0;
 ((void*(*)(const void*,Ptr*))(host+0x28baa0))(it,out);return out->ref!=0;
}
static const char *item_id(const Ptr*p){return p&&p->ref?str_data((Str*)((char*)p->ref+0x28)):0;}
static int ring_info(const Ptr*p,unsigned *index){
 if(!readable(p->ref,0x238))return 0;void*cl=*(void**)((char*)p->ref+8);
 if(!readable(cl,8)||*(void**)cl!=host+0x7bed38)return 0;
 void*base=*(void**)((char*)p->ref+0x230);if(!readable(base,0x88)||*(int*)base!=8)return 0;
 const char *model=str_data((Str*)((char*)base+0x68));if(!model)return 0;*index=ring_model(model);return 1;
}
static int file_available(const char*relative){
 wchar_t path[1400];size_t n=wcslen(resourcePath);if(n+strlen(relative)+2>=1400)return 0;memcpy(path,resourcePath,(n+1)*sizeof(wchar_t));path[n++]='\\';
 for(unsigned i=0;relative[i];i++)path[n++]=relative[i]=='/'?'\\':(unsigned char)relative[i];path[n]=0;
 /* Only on an actual attachment change, never the input/frame hot path. */
 HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);if(f==INVALID_HANDLE_VALUE)return 0;CloseHandle(f);return 1;
}
static void apply(void*anim,Entry*e,RingChoice desired[2]){
 int changed[2];for(unsigned h=0;h<2;h++){
  changed[h]=e->epoch!=epoch||!ring_choice_equal(&e->choice[h],&desired[h])||(desired[h].present&&!(e->present&(1u<<h))&&!(e->failed&(1u<<h)));
  if(changed[h]){nativeRemove(anim,owned(h));e->present&=~(1u<<h);e->failed&=~(1u<<h);}
 }
 for(unsigned h=0;h<2;h++)if(changed[h]){
  e->choice[h]=desired[h];if(!desired[h].present)continue;
  const char*boneName=h?"Bip01 R Finger1":"Bip01 L Finger1";Str bone=borrowed(boneName),empty=borrowed("");
  if(!nativeNode(anim,&bone)){e->failed|=1u<<h;continue;}
  char relative[192],modelName[192];_snprintf(relative,sizeof(relative),"meshes/btw/rings/%u_%c_%s/%03u.nif",e->view,h?'R':'L',desired[h].size,desired[h].index);
  if(!file_available(relative)){log_line("ASSET MISSING: ring omitted; check Resources and data= mount.");e->failed|=1u<<h;continue;}
  memcpy(modelName,relative,strlen(relative)+1);for(unsigned i=0;modelName[i];i++)if(modelName[i]=='/')modelName[i]='\\';
  Str model=borrowed(modelName);nativeAdd(anim,&model,owned(h),1,&bone,&empty);e->present|=1u<<h;changes++;
 }
 e->epoch=epoch;
}
static void after_run(void *anim){
 if(!initialized||GetCurrentThreadId()!=engineThread||!anim||*(void**)anim!=host+0x799d30)return;
 /* This wrapper is entered with a live NpcAnimation by the native vtable.
    Reject other actors using its valid current Ptr/string before any memory
    queries or inventory calls. Do not probe every NPC's pages each frame. */
 Ptr actor=*(Ptr*)((char*)anim+0xe0);if(!actor.ref)return;
 const Str*key=(const Str*)((const char*)actor.ref+0x28);if(key->size!=6)return;
 const char*id=key->capacity<=15?key->data.small:str_data(key);if(!id||memcmp(id,"player",6))return;
 if(!readable(anim,0x4cc)||!readable(actor.ref,0x48))return;
 unsigned view=*(unsigned*)((char*)anim+0x4c8);void*root=*(void**)((char*)anim+0x48),*insert=*(void**)((char*)anim+0x40);
 if(!readable(root,8)||!readable(insert,8))return;
 Entry *e=entry_for(anim,&actor,root,insert,view);if(!e)return;
 if(view>1||!enabled||(view?!first:!third)){
  if(e->choice[0].present||e->choice[1].present||e->present)remove_owned(anim);memset(e->choice,0,sizeof(e->choice));e->present=0;e->failed=0;return;
 }
 ULONGLONG now=GetTickCount64();if(e->epoch==epoch&&now<e->next)return;e->next=now+pollMs;
 void*cl=*(void**)((char*)actor.ref+8);if(!readable(cl,8)||*(void**)cl!=host+0x7bd2c0)return;
 void**vt=*(void***)cl;if(!readable(vt+21,8)||vt[21]!=host+0x338760)return;
 void*inv=((void*(*)(void*,const Ptr*))vt[21])(cl,&actor);if(!readable(inv,8))return;
 RingChoice desired[2]={{0}};
 for(unsigned h=0;h<2;h++){
  Ptr ring={0},glove={0};if(!slot_ptr(inv,h?13:12,&ring))continue;
  unsigned index;if(!ring_info(&ring,&index))continue;
  const char *gloveId=slot_ptr(inv,h?6:5,&glove)?item_id(&glove):0;
  const char*size=ring_size(gloveId,view,body[view],bareOnly);if(!size)continue;
  desired[h].present=1;desired[h].index=index;desired[h].size=size;
 }
 apply(anim,e,desired);
}
static void *run_hook(void*anim,void*out,float dt){void*r=previousRun(anim,out,dt);after_run(anim);return r;}
static int write_patch(void*p,const void*b,size_t n){DWORD old,unused;if(!VirtualProtect(p,n,PAGE_EXECUTE_READWRITE,&old))return 0;memcpy(p,b,n);VirtualProtect(p,n,old,&unused);FlushInstructionCache(GetCurrentProcess(),p,n);return 1;}
static void jump(unsigned char*p,const void*fn){p[0]=0xff;p[1]=0x25;p[2]=p[3]=p[4]=p[5]=0;memcpy(p+6,&fn,8);}
typedef struct {DWORD begin,end,unwind;} RingsRuntimeFunction60;
typedef unsigned char (WINAPI *RingsAddTable60)(RingsRuntimeFunction60*,DWORD,ULONG_PTR);
typedef unsigned char (WINAPI *RingsDeleteTable60)(RingsRuntimeFunction60*);
BOOL VirtualFree(LPVOID,SIZE_T,DWORD);
static RingsRuntimeFunction60 *ringFunction60;
static RingsDeleteTable60 ringDeleteTable60;
static unsigned char *ringTrampoline60;
static unsigned char *ring_make_trampoline60(const unsigned char *target){
 HMODULE nt=GetModuleHandleW(L"ntdll.dll");RingsAddTable60 add=0;
 FARPROC p=GetProcAddress(nt,"RtlAddFunctionTable");memcpy(&add,&p,sizeof(p));
 p=GetProcAddress(nt,"RtlDeleteFunctionTable");memcpy(&ringDeleteTable60,&p,sizeof(p));
 if(!add||!ringDeleteTable60)return 0;
 unsigned char *tr=VirtualAlloc(0,128,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(!tr)return 0;
 memcpy(tr,target,16);jump(tr+16,target+16);
 const unsigned char unwind[]={1,16,7,0,16,0xf0,14,0xe0,12,0xd0,10,0xc0,8,0x70,7,0x60,6,0x50,0,0};
 memcpy(tr+32,unwind,sizeof(unwind));ringFunction60=(RingsRuntimeFunction60*)(tr+64);*ringFunction60=(RingsRuntimeFunction60){0,30,32};
 DWORD old;
 if(!VirtualProtect(tr,128,0x20,&old)||!FlushInstructionCache(GetCurrentProcess(),tr,128)){
  VirtualFree(tr,0,0x8000u);return 0;
 }
 if(!add(ringFunction60,1,(ULONG_PTR)tr)){VirtualFree(tr,0,0x8000u);return 0;}
 ringTrampoline60=tr;return tr;
}
/* Existing looping-effects owners are chained; raw native prologues receive a
 * registered Win64 unwind table. No new packet, worker or input hook. */
static void ring_release_unused60(unsigned char *tr){
 if(tr&&ringDeleteTable60&&ringDeleteTable60((RingsRuntimeFunction60*)(tr+64))){VirtualFree(tr,0,0x8000u);if(ringTrampoline60==tr)ringTrampoline60=0;}
}
static int install(void){
 void **run=(void**)(host+0x799d58),**dtor=(void**)(host+0x799d38);
 if(!executable(*run)||!executable(*dtor)||*run==(void*)run_hook||*dtor==(void*)dtor_hook)return 0;
 unsigned char*target=host+0x4d680;const unsigned char bytes[]={0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
 void *loops=0;unsigned char*tr=0;size_t patchSize=16;
 if(!memcmp(target,bytes,sizeof(bytes))){
  tr=ring_make_trampoline60(target);if(!tr)return 0;loops=tr;
 }else if(!memcmp(target,"\xff\x25\0\0\0\0",6)){memcpy(&loops,target+6,sizeof(loops));if(!executable(loops))return 0;patchSize=14;}
 else return 0;
 previousRun=(RunFn)*run;previousDtor=(DtorFn)*dtor;previousLoops=(LoopsFn)loops;
 unsigned char saved[16],patch[16];memcpy(saved,target,16);memset(patch,0x90,16);jump(patch,loops_hook);
 void *r=run_hook,*d=dtor_hook;
 if(!write_patch(target,patch,patchSize)){ring_release_unused60(tr);return 0;}
 if(!write_patch(dtor,&d,8)){if(write_patch(target,saved,patchSize))ring_release_unused60(tr);return 0;}
 if(!write_patch(run,&r,8)){void*prev=(void*)previousDtor;int a=write_patch(dtor,&prev,8),b=write_patch(target,saved,patchSize);if(a&&b)ring_release_unused60(tr);return 0;}
 return 1;
}
EXPORT unsigned BTWRings_GetVersion(void){return 0x102;}
EXPORT unsigned BTWRings_GetStatus(void){return initialized?(1u|(enabled?2u:0u)|(first?4u:0u)|(third?8u:0u)):0;}
EXPORT unsigned long long BTWRings_GetChanges(void){return changes;}
EXPORT int BTWRings_SetEnabled(int value){if(!initialized||GetCurrentThreadId()!=engineThread)return -1;enabled=value!=0;epoch++;return enabled;}
EXPORT int BTWRings_ReloadConfig(void){if(!initialized||GetCurrentThreadId()!=engineThread)return 0;config();return 1;}
EXPORT int BTWRings_Initialize(void){
 if(initialized)return GetCurrentThreadId()==engineThread;
 if(!paths())return 0;host=(unsigned char*)GetModuleHandleW(0);
#ifdef BTWRINGS_EMBEDDED
 if(!host||!BTWCore_IsReady()){
#else
 if(!host||!hash_host()){
#endif
 log_line("REFUSED: unsupported executable SHA256; no hooks installed.");return 0;}
 if(memcmp(host+0x49bf0,"\x40\x55\x53\x56\x57\x41\x54\x41",8)||memcmp(host+0x4de30,"\x48\x89\x5c\x24\x18\x55\x56\x57",8)||memcmp(host+0x50290,"\x48\x89\x5c\x24\x10\x48\x89\x74",8)){
  log_line("REFUSED: native effect API occupied or changed.");return 0;
 }
 nativeAdd=(AddFn)(host+0x49bf0);nativeRemove=(RemoveFn)(host+0x50290);nativeNode=(NodeFn)(host+0x4de30);
 config();engineThread=GetCurrentThreadId();if(!install()){log_line("REFUSED: incompatible animation hook chain.");return 0;}
 initialized=1;log_line("READY BTWRings 0.1.2/RC12.62 embedded: local player 1P/3P; two real equipment slots; native finger attachment.");return 1;
}
#ifndef BTWRINGS_EMBEDDED
BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID reserved){(void)reserved;if(reason==DLL_PROCESS_ATTACH){module=instance;DisableThreadLibraryCalls(instance);}return TRUE;}

#else
int BTWRings_InitializeEmbedded60(void){module=GetModuleHandleW(L"BTWCore.dll");return BTWRings_Initialize();}
#endif
