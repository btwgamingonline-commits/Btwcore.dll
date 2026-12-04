/* Exercise the installed callbacks with a mapped host fixture. The fixture
 * supplies engine calls, a clock, a cell store and the renderer's import. */
#define __declspec(x)
#define __stdcall
#define __cdecl
#include "../source/doorpreview/BTWDoorPreview.c"

extern void *mmap(void *,size_t,int,int,int,long);
extern void abort(void);
extern int puts(const char *);

#define CHECK(condition) do { if(!(condition)) { puts(#condition); abort(); } } while(0)
static unsigned char world[0xc20],playerRef[0x240],doorRef[0x240],base[0xe0],node[0x130],stats[0x80],env[0x30],cell,scene,core,osg;
static void *doorClass=0,*playerClass=0,*windowManager=0;
static void *playerFunctions[7],*windowFunctions[15];
static unsigned nativeCalls,updates,retainCount,draws;
static int focused=1,activeCell=1,gui=0,exists=1,cameraAvailable=1,leafAvailable=1;
static DWORD fixtureThread=1;
static unsigned char *host;
static ULONGLONG clockMs=1000;
static double lastEye[3],lastCenter[3];
static Ptr get_door(void){ return (Ptr){doorRef,&cell,0}; }
static Ptr get_player(void){ return (Ptr){playerRef,&cell,0}; }

#ifndef BTW_CORE_PRIVATE
BOOL WINAPI GetModuleHandleExW(DWORD opts,const wchar_t *fn,HMODULE *out)
{
    CHECK(opts==6&&fn==(const wchar_t *)&BTWSkills_Load);
    *out=&core;return 1;
}
void BTWSkills_Load(int i,void *p){ (void)i;(void)p; }
#else
void BTWCore_Log(const char *s){(void)s;}
#endif
HMODULE GetModuleHandleW(const wchar_t *name){ return name ? (void *)&osg : host; }
DWORD GetCurrentThreadId(void){ return fixtureThread; }
ULONGLONG GetTickCount64(void){ return clockMs; }
SIZE_T VirtualQuery(LPCVOID p,MEMORY_BASIC_INFORMATION *info,SIZE_T size)
{
    info->BaseAddress=(void *)p;
    info->RegionSize=0x1000000u;
    info->State=MEM_COMMIT;
    info->Protect=PAGE_EXECUTE_READWRITE;
    return size;
}
BOOL VirtualProtect(LPVOID p,SIZE_T n,DWORD prot,DWORD *old)
{
    (void)p;(void)n;(void)prot;*old=PAGE_EXECUTE_READWRITE;return 1;
}
LPVOID VirtualAlloc(LPVOID p,SIZE_T n,DWORD kind,DWORD prot)
{
    (void)p;(void)n;(void)kind;(void)prot;return 0;
}
BOOL VirtualFree(LPVOID p,SIZE_T n,DWORD kind){ (void)p;(void)n;(void)kind;return 1; }
BOOL FlushInstructionCache(HANDLE process,LPCVOID p,SIZE_T size)
{
    (void)process;(void)p;(void)size;return 1;
}
HANDLE GetCurrentProcess(void){ return 0; }

static int add_ref(const void *p){ CHECK(p==node); return ++retainCount; }
static int drop_ref(const void *p){ CHECK(p==node&&retainCount==1); return --retainCount; }
static void dirty(void *p){ CHECK(p==node); }
static void look_at(void *camera,const double *eye,const double *to,const double *up)
{
    (void)camera;(void)up;
    memcpy(lastEye,eye,sizeof(lastEye));memcpy(lastCenter,to,sizeof(lastCenter));++draws;
}
FARPROC GetProcAddress(HMODULE module,const char *name)
{
    CHECK(module==&osg);
    if(!strcmp(name,"?ref@Referenced@osg@@QEBAHXZ"))return leafAvailable?add_ref:0;
    if(!strcmp(name,"?unref@Referenced@osg@@QEBAHXZ"))return leafAvailable?drop_ref:0;
    if(!strcmp(name,"?dirtyBound@Node@osg@@QEAAXXZ"))return leafAvailable?dirty:0;
    if(!strcmp(name,"?setViewMatrixAsLookAt@Camera@osg@@QEAAXAEBVVec3d@2@00@Z"))return cameraAvailable ? look_at : 0;
    return 0;
}

static void activate(void *w,const Ptr *d,const Ptr *a)
{
    CHECK(w==world&&d->ref==doorRef&&a->ref==playerRef&&retainCount==0);
    ++nativeCalls;
}
static void update(void *w,float dt,unsigned char paused){ (void)w;(void)dt;(void)paused;++updates; }
static Ptr *local_ptr(void *p,Ptr *out){ CHECK(p==playerRef); *out=get_player();return out; }
static void *get_stats(void *klass,const Ptr *p)
{
    CHECK(klass==&playerClass&&p->ref==playerRef);
    return stats;
}
static void *get_manager(void *e){ CHECK(e==env); return &windowManager; }
static unsigned char gui_opened(void *wm){ CHECK(wm==&windowManager);return gui; }
static Ptr *faced(void *w,Ptr *result)
{
    CHECK(w==world);
    *result=focused ? get_door() : (Ptr){0};return result;
}
static float max_distance(void *w){ CHECK(w==world);return 165.f; }
static unsigned char is_cell_active(void *s,void *c)
{
    CHECK(s==&scene&&c==&cell);
    return activeCell;
}
static Ptr *find_exact(void *c,Ptr *out,unsigned index,unsigned mp,NativeShortString *id,unsigned char onlyActors)
{
    CHECK(c==&cell&&index==100&&mp==9&&!id->size&&id->capacity==15&&!onlyActors);
    *out=exists ? get_door() : (Ptr){0};
    return out;
}
static void jump(unsigned address,void *fn)
{
    unsigned char *target=host+address;
    static const unsigned char jumpHere[]={0xff,0x25,0,0,0,0};
    memcpy(target,jumpHere,sizeof(jumpHere));
    memcpy(target+sizeof(jumpHere),&fn,sizeof(fn));
}
static void set_model(const char *name)
{
    *(const char **)(base+0x40)=name;
    *(size_t *)(base+0x50)=strlen(name);
    *(size_t *)(base+0x58)=31;
}
int main(void)
{
    host=mmap(0,0xa00000,7,0x22,-1,0);
    CHECK(host!=(void *)-1);
    image=host;
    static const unsigned char updateSignature[]={0x48,0x89,0x5c,0x24,8,0x57,0x48,0x83,0xec,0x30};
    static const unsigned char activateSignature[]={0x48,0x89,0x5c,0x24,8,0x57,0x48,0x83,0xec,0x50};
    static const unsigned char activeSignature[]={0x48,0x89,0x5c,0x24,8,0x48,0x89,0x74,0x24,0x10,0x57};
    static const unsigned char findSignature[]={0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x41,0x56,0x41,0x57};
    static const unsigned char facedSignature[]={0x48,0x8b,0xc4,0x55,0x56,0x57,0x48,0x81,0xec,0xa0,0,0,0};
    static const unsigned char camCall[]={0x48,0x83,0xec,0x08,0xff,0x15,0xff,0x1a,0x70,0x00,0x48,0x83,0xc4,0x08,0xc3};
    static const unsigned char localUse[]={0x48,0x83,0xec,0x08,0x4c,0x8b,0x05,0,0,0,0,
        0x41,0xff,0xd0,0x48,0x8b,0x4c,0x24,0x38,0x48,0x83,0xc4,0x08,0xc3};
    memcpy(host+NativeUpdate,updateSignature,sizeof(updateSignature));
    memcpy(host+NativeActivate,activateSignature,sizeof(activateSignature));
    memcpy(host+SceneIsCellActive,activeSignature,sizeof(activeSignature));
    memcpy(host+CellSearchExact,findSignature,sizeof(findSignature));
    memcpy(host+NativeFacedObject,facedSignature,sizeof(facedSignature));
    memcpy(host+LocalFacedCall-11,localUse,sizeof(localUse));
    int faceOffset=WorldFacedSlot-LocalFacedCall;
    memcpy(host+LocalFacedCall-4,&faceOffset,4);
    memcpy(host+CameraLookAtCall-4,camCall,sizeof(camCall));
    *(void **)(host+WorldUpdateSlot)=host+NativeUpdate;
    *(void **)(host+WorldActivateSlot)=host+NativeActivate;
    *(void **)(host+WorldFacedSlot)=host+NativeFacedObject;
    *(LookAt *)(host+CameraLookAtIat)=look_at;
    cameraAvailable=leafAvailable=0;
    CHECK(BTWDoorPreview_Initialize(&core,Preview)==0);
    CHECK(*(void **)(host+WorldActivateSlot)==host+NativeActivate);
    cameraAvailable=leafAvailable=1;
    /* Rotation signatures deliberately absent. Preview must still install. */
    CHECK(BTWDoorPreview_Initialize(&core,Preview|Ease)==Preview);

    jump(NativeUpdate,update);jump(NativeActivate,activate);
    jump(SceneIsCellActive,is_cell_active);jump(CellSearchExact,find_exact);
    jump(0x29ef50,local_ptr);jump(0x269620,faced);jump(0x26a0a0,max_distance);jump(0x11eeb0,get_manager);
    *(void **)(host+0x98a010)=env;
    *(void **)world=host+WorldTable;
    *(void **)(world+WorldScene)=&scene;
    *(void **)(world+0xb48)=playerRef;
    *(float *)(world+0xc0c)=80.f;
    playerFunctions[6]=get_stats;
    playerClass=playerFunctions;
    *(void **)(playerRef+8)=&playerClass;
    *(float *)(stats+0x70)=100.f;
    windowFunctions[14]=gui_opened;
    windowManager=windowFunctions;
    doorClass=host+DoorClass;
    *(void **)(doorRef+8)=&doorClass;
    doorRef[Teleport]=1;
    doorRef[CellRef]=1; /* The CellRef change flag is not the reference ID. */
    *(unsigned *)(doorRef+0x18)=100;
    *(unsigned *)(doorRef+0x20)=9;
    *(float *)(doorRef+RefPosition)=100.f;
    *(void **)(doorRef+0x230)=base;
    *(void **)(doorRef+RefData)=node;
    *(void **)node=host+ScenePat;
    ((double *)(node+PatAttitude))[3]=1.;
    for(int i=0;i<3;++i) ((float *)(node+PatScale))[i]=1.f;
    set_model("d/ex_common_door_01.nif");

    Activate onActivate=*(Activate *)(host+WorldActivateSlot);
    Update onFrame=*(Update *)(host+WorldUpdateSlot);
    LookAt render=(LookAt)(host+CameraLookAtCall-4);
    FacedObject localUseCall=(FacedObject)(host+LocalFacedCall-11);
    Ptr focusedDoor={0};
    Ptr door=get_door(),actor=get_player();
    const double eye[3]={3.,4.,50.},to[3]={3.,5.,50.},up[3]={0.,0.,1.};
    onFrame(world,.016f,0);
    (*(FacedObject *)(host+WorldFacedSlot))(world,&focusedDoor);
    CHECK(!preview.world);
    localUseCall(world,&focusedDoor);
    CHECK(preview.world==world&&!preview.approved&&retainCount==1&&nativeCalls==0);
    /* Approval after a stalled frame must not skip the visible pulse. */
    clockMs+=350;
    focused=0;
    onActivate(world,&door,&actor);
    onActivate(world,&door,&actor);
    CHECK(preview.approved&&nativeCalls==0);
    onFrame(world,.5f,0);
    fixtureThread=2; /* OSG presentation may be on a different thread. */
    render(0,eye,to,up);
    CHECK(draws==1&&lastEye[0]>11.&&lastEye[2]<48.&&lastCenter[2]<lastEye[2]);
    CHECK(door_camera_was_observed227(&cameraMailbox227,preview.generation));
    fixtureThread=1;
    CHECK(preview.world==world&&nativeCalls==0&&retainCount==1);
    CHECK(preview.approved);
    camera_look_at(0,eye,to,up); /* Unrelated OSG callers use the native view. */
    CHECK(draws==2&&lastEye[0]==eye[0]&&lastEye[2]==50.);
    clockMs+=100;onFrame(world,.1f,0);
    clockMs+=100;onFrame(world,.1f,0);
    CHECK(preview.finalFrame&&nativeCalls==0);
    onFrame(world,.016f,0);
    CHECK(nativeCalls==1&&preview.world==0&&retainCount==0);
    CHECK(((double *)(node+PatAttitude))[3]==1.);

    set_model("d/other_plugin_a.nif");
    focused=1;
    onActivate(world,&door,&actor);
    CHECK(preview.world==world&&preview.node==0&&nativeCalls==1);
    onFrame(world,.1f,0);render(0,eye,to,up);
    CHECK(lastEye[0]>eye[0]&&lastCenter[2]<lastEye[2]);
    gui=1;
    onFrame(world,.016f,0);
    CHECK(nativeCalls==2&&preview.world==0);

    gui=0;onActivate(world,&door,&actor);exists=0;clockMs+=1000;
    onFrame(world,.016f,0);
    CHECK(nativeCalls==2&&preview.world==0);
    exists=1; *(int *)(doorRef+Lock)=10;
    onActivate(world,&door,&actor);
    CHECK(nativeCalls==3&&preview.world==0);
    *(int *)(doorRef+Lock)=0;
    onActivate(world,&door,&actor);activeCell=0;clockMs+=1000;
    onFrame(world,.016f,0);
    CHECK(nativeCalls==3&&preview.world==0&&retainCount==0);
    activeCell=1;
    localUseCall(world,&focusedDoor);
    for(unsigned i=0;i<3;++i){clockMs+=100;onFrame(world,.1f,0);}
    onFrame(world,.016f,0);
    CHECK(preview.world==world&&!preview.approved&&preview.node==0&&nativeCalls==3);
    onActivate(world,&door,&actor);
    CHECK(preview.approved&&nativeCalls==3);
    onFrame(world,.016f,0);
    CHECK(!preview.world&&nativeCalls==4);
    localUseCall(world,&focusedDoor);
    clockMs+=1000;onFrame(world,.016f,0);
    CHECK(!preview.world&&nativeCalls==4&&retainCount==0);
    /* A missing leaf-render helper must not disable the camera effect. */
    set_model("d/ex_common_door_01.nif");retainNode=releaseNode=0;dirtyBound=0;
    onActivate(world,&door,&actor);CHECK(preview.world&&preview.node==0);
    onFrame(world,.1f,0);render(0,eye,to,up);CHECK(lastEye[0]>eye[0]);
    gui=1;onFrame(world,.016f,0);CHECK(!preview.world&&nativeCalls==5);
    puts("PASS visible stalled-frame preview, separate render thread, late/missing reply, single activation, camera-only fallback");
    return 0;
}
