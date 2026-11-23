/* Execute the production C adapter against live-boundary mocks, Linux x64.
   This is deliberately NOT described as a Windows game/render test. */
#include "../BTWRings.c"
extern void *malloc(size_t);extern void free(void*);extern int printf(const char*,...);extern void abort(void);
extern void *mmap(void*,size_t,int,int,int,long long);
extern int vsnprintf(char*,size_t,const char*,__builtin_va_list);
#define CHECK(x) do{if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);abort();}}while(0)
static ULONGLONG clockMs;static DWORD thread=7;static unsigned slotsRead,adds,removes,checks,runs,caseCount;static int missingFile,missingBone;
static unsigned tableAdds,tableDeletes;static int addTableFail;
static unsigned fx;static Ptr equipped[19];static void *inventory;
static unsigned char anim[0x600],npc[0x240],item[2][0x240],record[2][0x100],glove[0x240];
static void *npcClass,*clothingClass;static unsigned char rootA[8],rootB[8],insertA[8];
static const char *lastBone;static char lastModel[256];
static void set_string(void *dst,const char*text){Str s=borrowed(text);memcpy(dst,&s,sizeof(s));}
static void native_add(void*a,const Str*model,int id,unsigned char loop,const Str*bone,const Str*texture){
 CHECK(a==anim&&own_id(id)&&loop==1);CHECK(texture->size==0);lastBone=str_data(bone);CHECK(lastBone!=0);const char*m=str_data(model);CHECK(m&&strlen(m)<sizeof(lastModel));memcpy(lastModel,m,strlen(m)+1);fx|=id==LEFT_ID?1:2;adds++;
}
static void native_remove(void*a,int id){CHECK(a==anim&&own_id(id));fx&=~(id==LEFT_ID?1u:2u);removes++;}
static void*native_node(void*a,const Str*bone){CHECK(a==anim);const char*n=str_data(bone);CHECK(n&&(ring_equal(n,"Bip01 L Finger1")||ring_equal(n,"Bip01 R Finger1")));return missingBone?0:rootA;}
static void*fake_get_inventory(void*cl,const Ptr*p){CHECK(cl==npcClass&&p->ref==npc);return inventory;}
static void*fake_slot(void*inv,void*out,int slot){CHECK(inv==inventory&&slot>=0&&slot<19);memset(out,0,0x88);*(int*)out=slot;slotsRead++;return out;}
static void*fake_end(void*inv,void*out){CHECK(inv==inventory);memset(out,0,0x88);*(int*)out=-1;return out;}
static unsigned char fake_ne(const void*it,const void*end){CHECK(*(int*)end==-1);return equipped[*(int*)it].ref!=0;}
static void*fake_deref(const void*it,Ptr*out){*out=equipped[*(int*)it];return out;}
static void*fake_run(void*a,void*out,float dt){CHECK(a==anim);(void)dt;runs++;return out;}
static void fake_loops(const void*a,IntVector*out){CHECK(a==anim);*out->end++=999;if(fx&1)*out->end++=LEFT_ID;if(fx&2)*out->end++=RIGHT_ID;}
static void*fake_dtor(void*a,unsigned flags){CHECK(a==anim);(void)flags;fx=0;return a;}
static void bind(unsigned rva,void*fn){unsigned char*p=host+rva;/* absolute tail jump, valid in both x64 ABIs */jump(p,fn);}
static void poll(void){clockMs+=130;after_run(anim);}
static void loops(void){int data[16]={LEFT_ID,77};IntVector v={data,data+2,data+16};loops_hook(anim,&v);CHECK(v.end==data+3&&data[0]==LEFT_ID&&data[1]==77&&data[2]==999);}
static void setup(void){
 memset(entries,0,sizeof(entries));memset(equipped,0,sizeof(equipped));memset(anim,0,sizeof(anim));memset(npc,0,sizeof(npc));memset(item,0,sizeof(item));memset(record,0,sizeof(record));fx=adds=removes=checks=slotsRead=0;missingFile=missingBone=0;
 enabled=first=third=1;bareOnly=0;epoch++;clockMs=1000;
 *(void**)anim=host+0x799d30;*(void**)(anim+0x40)=insertA;*(void**)(anim+0x48)=rootA;*(Ptr*)(anim+0xe0)=(Ptr){npc,0,0};*(unsigned*)(anim+0x4c8)=0;
 *(void**)(npc+8)=npcClass;set_string(npc+0x28,"player");
 for(unsigned h=0;h<2;h++){
  *(void**)(item[h]+8)=clothingClass;*(void**)(item[h]+0x230)=record[h];*(int*)record[h]=8;
  set_string(record[h]+0x68,h?"c\\c_ring_expensive_1.nif":"c\\c_ring_common05.nif");set_string(item[h]+0x28,h?"ring_right":"ring_left");
  equipped[12+h]=(Ptr){item[h],0,inventory};
 }
 nativeAdd=native_add;nativeRemove=native_remove;nativeNode=native_node;previousRun=fake_run;previousLoops=fake_loops;previousDtor=fake_dtor;
 initialized=1;engineThread=thread;
}
int main(void){
 host=mmap(0,0x800000,7,0x22,-1,0);CHECK(host!=(void*)-1);
 npcClass=malloc(8);clothingClass=malloc(8);inventory=malloc(8);*(void**)npcClass=host+0x7bd2c0;*(void**)clothingClass=host+0x7bed38;
 *(void**)(host+0x7bd2c0+21*8)=host+0x338760;
 bind(0x338760,fake_get_inventory);bind(0x2a99e0,fake_slot);bind(0x28eb20,fake_end);bind(0x283160,fake_ne);bind(0x28baa0,fake_deref);
 setup();void*out=(void*)0x1234;CHECK(run_hook(anim,out,.016f)==out&&runs==1&&adds==2&&fx==3);CHECK(ring_contains(lastModel,"0_R_BB")&&ring_equal(lastBone,"Bip01 R Finger1"));caseCount++;
 unsigned reads=slotsRead;for(unsigned i=0;i<500;i++)after_run(anim);CHECK(slotsRead==reads&&adds==2);caseCount++;
 loops();poll();CHECK(adds==2);caseCount++;
 equipped[12].ref=0;poll();CHECK(adds==2&&fx==2);caseCount++;
 equipped[12]=(Ptr){item[0],0,inventory};poll();CHECK(adds==3&&fx==3);caseCount++;
 set_string(record[1]+0x68,"c\\c_ring_expensive_2.nif");poll();CHECK(adds==4&&fx==3);caseCount++;
 *(unsigned*)(anim+0x4c8)=1;after_run(anim);CHECK(adds==6&&ring_contains(lastModel,"1_R_BB"));caseCount++;
 *(void**)(anim+0x48)=rootB;after_run(anim);CHECK(adds==8);caseCount++;
 fx&=~1u;loops();poll();CHECK(adds==9&&fx==3);caseCount++;
 CHECK(BTWRings_SetEnabled(0)==0);after_run(anim);CHECK(fx==0);CHECK(BTWRings_SetEnabled(1)==1);after_run(anim);CHECK(fx==3&&adds==11);caseCount++;
 thread=8;CHECK(BTWRings_SetEnabled(0)==-1);unsigned old=adds;poll();CHECK(adds==old);thread=7;caseCount++;
 dtor_hook(anim,0);for(unsigned i=0;i<CAP;i++)CHECK(!entries[i].used);after_run(anim);CHECK(fx==3&&adds==old+2);caseCount++;
 setup();bareOnly=1;*(void**)(glove+8)=clothingClass;set_string(glove+0x28,"iron_gauntlet_left");equipped[5]=(Ptr){glove,0,inventory};after_run(anim);CHECK(fx==2&&adds==1);caseCount++;
 setup();missingFile=1;after_run(anim);unsigned tries=checks;for(unsigned i=0;i<10;i++)poll();CHECK(adds==0&&checks==tries);epoch++;poll();CHECK(checks>tries);caseCount++;
 setup();missingBone=1;after_run(anim);CHECK(!adds&&!checks);missingBone=0;epoch++;poll();CHECK(adds==2);caseCount++;
 setup();set_string(npc+0x28,"other_player");after_run(anim);CHECK(!adds&&!slotsRead);caseCount++;
 setup();*(unsigned*)(anim+0x4c8)=2;after_run(anim);CHECK(!adds&&!slotsRead);caseCount++;
 CHECK(ring_model("MESHES\\C\\C_RING_COMMON05_GND.NIF")==RING_DEFAULT_INDEX);CHECK(ring_model("../../secret.nif")==RING_DEFAULT_INDEX);caseCount++;
 CHECK(ring_equal(ring_size("darkBrotherhood gauntlet_l",0,"BB",0),"55"));CHECK(ring_equal(ring_size("darkBrotherhood gauntlet_l",1,"BB",0),"60"));CHECK(ring_equal(ring_size("steel_gauntlet_right",1,"BB",0),"70"));caseCount++;
 setup();*(int*)record[0]=9;after_run(anim);CHECK(fx==2&&adds==1);caseCount++;
 setup();first=0;*(unsigned*)(anim+0x4c8)=1;after_run(anim);CHECK(!adds);*(unsigned*)(anim+0x4c8)=0;after_run(anim);CHECK(adds==2);caseCount++;
 setup();for(unsigned i=0;i<CAP;i++){entries[i].used=1;entries[i].anim=(void*)(uintptr_t)(0x10000+i);}after_run(anim);CHECK(!adds&&!slotsRead);caseCount++;
 unsigned count=99;IntVector bad={0,(int*)4,(int*)8};CHECK(!vector_count(&bad,&count));IntVector empty={0,0,0};CHECK(vector_count(&empty,&count)&&count==0);caseCount++;
 setup();const unsigned char prologue[]={0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
 memcpy(host+0x4d680,prologue,16);*(void**)(host+0x799d58)=fake_run;*(void**)(host+0x799d38)=fake_dtor;
 CHECK(install());CHECK(*(void**)(host+0x799d58)==run_hook&&*(void**)(host+0x799d38)==dtor_hook);void*installedLoop=0;memcpy(&installedLoop,host+0x4d686,8);CHECK(installedLoop==loops_hook);CHECK(!memcmp((void*)previousLoops,prologue,16));caseCount++;
 setup();jump(host+0x4d680,fake_loops);host[0x4d68e]=0x12;host[0x4d68f]=0x34;*(void**)(host+0x799d58)=fake_run;*(void**)(host+0x799d38)=fake_dtor;CHECK(install());CHECK(previousLoops==fake_loops&&host[0x4d68e]==0x12&&host[0x4d68f]==0x34);run_hook(anim,out,.016f);loops();CHECK(fx==3);caseCount++;
 setup();memset(host+0x4d680,0xcc,16);*(void**)(host+0x799d58)=fake_run;*(void**)(host+0x799d38)=fake_dtor;CHECK(!install());CHECK(*(void**)(host+0x799d58)==fake_run&&*(void**)(host+0x799d38)==fake_dtor);caseCount++;
 setup();memcpy(host+0x4d680,prologue,16);*(void**)(host+0x799d58)=fake_run;*(void**)(host+0x799d38)=fake_dtor;addTableFail=1;unsigned tables=tableAdds;CHECK(!install());CHECK(tableAdds==tables+1&&!memcmp(host+0x4d680,prologue,16)&&*(void**)(host+0x799d58)==fake_run);addTableFail=0;caseCount++;
 setup();memcpy(host+0x4d680,prologue,16);*(void**)(host+0x799d58)=run_hook;*(void**)(host+0x799d38)=fake_dtor;tables=tableAdds;CHECK(!install()&&tableAdds==tables);caseCount++;
 setup();unsigned char *tr=ring_make_trampoline60(prologue);CHECK(tr);unsigned deletions=tableDeletes;ring_release_unused60(tr);CHECK(tableDeletes==deletions+1&&!ringTrampoline60);caseCount++;
 printf("PASS: %u production adapter scenarios; first/third views, native slots, cache, lifetime, filter, missing assets and ownership.\n",caseCount);
 return 0;
}
/* Win32 mocks. No real files, memory probing, cryptography or renderer here. */
SIZE_T VirtualQuery(LPCVOID p,MEMORY_BASIC_INFORMATION*m,SIZE_T n){(void)n;if(!p)return 0;memset(m,0,sizeof(*m));m->BaseAddress=(void*)p;m->RegionSize=0x1000000;m->State=MEM_COMMIT;m->Protect=0x40;return sizeof(*m);}
DWORD GetCurrentThreadId(void){return thread;}ULONGLONG GetTickCount64(void){return clockMs;}
HANDLE CreateFileW(const wchar_t*p,DWORD a,DWORD b,void*c,DWORD d,DWORD e,HANDLE f){(void)p;(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;checks++;return missingFile?INVALID_HANDLE_VALUE:(HANDLE)1;}
BOOL CloseHandle(HANDLE h){(void)h;return 1;}BOOL WriteFile(HANDLE h,const void*b,DWORD n,DWORD*out,void*x){(void)h;(void)b;(void)x;*out=n;return 1;}
size_t wcslen(const wchar_t*s){size_t n=0;while(s[n])n++;return n;}
int _snprintf(char*out,size_t n,const char*fmt,...){__builtin_va_list v;__builtin_va_start(v,fmt);int r=vsnprintf(out,n,fmt,v);__builtin_va_end(v);return r;}
BOOL VirtualProtect(LPVOID p,SIZE_T n,DWORD flags,DWORD*old){(void)p;(void)n;(void)flags;*old=PAGE_READWRITE;return 1;}
BOOL FlushInstructionCache(HANDLE h,LPCVOID p,SIZE_T n){(void)h;(void)p;(void)n;return 1;}HANDLE GetCurrentProcess(void){return (HANDLE)1;}
LPVOID VirtualAlloc(LPVOID p,SIZE_T n,DWORD a,DWORD b){(void)p;(void)a;(void)b;return mmap(0,n,7,0x22,-1,0);}

static unsigned char mock_add60(RingsRuntimeFunction60 *f,DWORD n,ULONG_PTR base){CHECK(n==1&&f->begin==0&&f->end==30&&f->unwind==32&&f==(void*)(base+64));const unsigned char *u=(const unsigned char*)(base+32);printf("UNWIND60 ");for(unsigned i=0;i<20;i++)printf("%02x",u[i]);printf("\n");tableAdds++;return !addTableFail;}
static unsigned char mock_delete60(RingsRuntimeFunction60 *f){(void)f;tableDeletes++;return 1;}
HMODULE GetModuleHandleW(const wchar_t*p){(void)p;return (HMODULE)1;}
FARPROC GetProcAddress(HMODULE h,const char*n){(void)h;if(!strcmp(n,"RtlAddFunctionTable"))return (void*)mock_add60;if(!strcmp(n,"RtlDeleteFunctionTable"))return(void*)mock_delete60;return 0;}
BOOL VirtualFree(LPVOID p,SIZE_T n,DWORD f){(void)p;(void)n;(void)f;return 1;}
