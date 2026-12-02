#include "../skills/win_min.h"

double sin(double), cos(double), sqrt(double);
BOOL WINAPI VirtualFree(LPVOID,SIZE_T,DWORD);
BOOL WINAPI GetModuleHandleExW(DWORD,const wchar_t *,HMODULE *);
__declspec(dllimport) void BTWSkills_Load(int,void *);

#include "door_motion.h"

typedef struct { void *ref,*cell,*container; } Ptr;
typedef void (*Activate)(void *,const Ptr *,const Ptr *);
typedef void (*Update)(void *,float,unsigned char);
typedef unsigned char (*RotateDoor)(void *,const Ptr *,int,float);
typedef int (*NodeRef)(const void *);
typedef void (*DirtyBound)(void *);
typedef struct { char model[44]; short hinge; unsigned char span; } Model;
/* Curated profiles for single rigid door leaves. Hinge position in model units.
 * Span is 0 for X, 1 for Y, 2 for a horizontal hatch with an X hinge. */
static const Model models[]={
    {"d/ex_common_door_01.nif",-68,0},
    {"d/ex_common_door_balcony.nif",-42,0},
    {"d/ex_cave_door_01.nif",-69,0},
    {"d/ex_imp_loaddoor_01.nif",-59,0},
    {"d/ex_imp_loaddoor_02.nif",-64,0},
    {"d/ex_imp_loaddoor_03.nif",-64,0},
    {"d/ex_t_door_01.nif",-93,0},
    {"d/ex_velothi_loaddoor_01.nif",-63,1},
    {"d/in_c_door_wood_square.nif",0,0},
    {"d/in_hlaalu_door.nif",0,1},
    {"d/in_s_door.nif",-70,0},
    {"d/in_t_s_plain_door.nif",-31,0},
    {"d/ex_h_trapdoor_01.nif",-62,2},
    {"d/ex_r_trapdoor_01.nif",-45,2},
};

enum {
    Preview=1u, Ease=2u, PreviewMs=300u,
    WorldTable=0x7b7268, WorldActivateSlot=WorldTable+0x668, WorldUpdateSlot=WorldTable+0x3c8,
    NativeActivate=0x25e480, NativeUpdate=0x274000, NativeRotate=0x26ff30, RotateCall=0x26f035,
    DoorClass=0x7bf0f8, ScenePat=0x7d7e78,
    RefData=0x188, RefPosition=RefData+0x60, RefFlags=RefData+0x9c,
    CellRef=0x10, Teleport=CellRef+0xd4, Lock=CellRef+0x110, TrapSize=CellRef+0x148,
    CellRefYaw=CellRef+0x16d, PatPosition=0xf0, PatAttitude=0x100, PatScale=0x120
};
static unsigned char *image;
static unsigned installed, pendingEase;
static DWORD gameThread;
static NodeRef retainNode, releaseNode;
static DirtyBound dirtyBound;

static struct {
    void *world,*node;
    Ptr door,actor;
    float position[3],lastPosition[3];
    double rotation[4],lastRotation[4],hinge[3];
    double angle;
    ULONGLONG started;
    unsigned axis,finalFrame;
} preview;

static int readable(const void *p,size_t size)
{
    MEMORY_BASIC_INFORMATION info;
    if(!p||!VirtualQuery(p,&info,sizeof(info))||info.State!=MEM_COMMIT||
        (info.Protect&(PAGE_GUARD|PAGE_NOACCESS)))
        return 0;
    uintptr_t address=(uintptr_t)p,end=(uintptr_t)info.BaseAddress+info.RegionSize;
    return address<=end&&size<=end-address;
}

static int same(const Ptr *a,const Ptr *b)
{
    return a->ref==b->ref&&a->cell==b->cell&&a->container==b->container;
}

static const Model *profile(const unsigned char *base)
{
    if(!readable(base,0x80)||*(const size_t *)(base+0x70)!=0)
        return 0;
    const size_t length=*(const size_t *)(base+0x50);
    const size_t capacity=*(const size_t *)(base+0x58);
    const char *name=capacity>15?*(const char *const *)(base+0x40):(const char *)(base+0x40);
    if(length<7||length>50||length>capacity||!readable(name,length))
        return 0;
    char key[51];
    for(size_t i=0;i<length;++i){
        char c=name[i];
        key[i]=c=='\\'?'/':c>='A'&&c<='Z'?(char)(c+32):c;
    }
    key[length]=0;
    const char *relative=!memcmp(key,"meshes/",7)?key+7:key;
    for(unsigned i=0;i<sizeof(models)/sizeof(models[0]);++i)
        if(!strcmp(relative,models[i].model))
            return models+i;
    return 0;
}

static void *door_node(const Ptr *object,const Model **plan)
{
    if(!object->ref||!object->cell||object->container||!readable(object->ref,0x238))
        return 0;
    const unsigned char *ref=object->ref;
    const void *klass=*(void *const *)(ref+8);
    if(!readable(klass,8)||*(void *const *)klass!=image+DoorClass||
        !ref[Teleport]||*(const int *)(ref+Lock)>0||*(const size_t *)(ref+TrapSize)||
        (*(const unsigned *)(ref+RefFlags)&1u))
        return 0;
    *plan=profile(*(const unsigned char *const *)(ref+0x230));
    if(!*plan)
        return 0;
    void *node=*(void *const *)(ref+RefData);
    return readable(node,0x130)&&*(void **)node==image+ScenePat?node:0;
}

static int local_player(void *world,Ptr *result)
{
    if(!readable(world,0xb50)||*(void **)world!=image+WorldTable)
        return 0;
    void *player=*(void **)((unsigned char *)world+0xb48);
    if(!readable(player,0x240))
        return 0;
    ((void *(*)(void *,Ptr *))(image+0x29ef50))(player,result);
    return result->ref&&result->cell;
}

static int eligible_player(const Ptr *player)
{
    if(!readable(player->ref,RefPosition+24))
        return 0;
    void *klass=*(void **)((unsigned char *)player->ref+8);
    if(!readable(klass,8)||!readable(*(void **)klass,0x38))
        return 0;
    void *stats=((void *(*)(void *,const Ptr *))(*(void ***)klass)[6])(klass,player);
    return readable(stats,0x74)&&*(const float *)((const unsigned char *)stats+0x70)>0.f;
}

static int gui_open(void)
{
    void *env=*(void **)(image+0x98a010);
    if(!readable(env,8))
        return 1;
    void *wm=((void *(*)(void *))(image+0x11eeb0))(env);
    if(!readable(wm,8)||!readable(*(void **)wm,0x78))
        return 1;
    return ((unsigned char (*)(void *))(*(void ***)wm)[0x70/8])(wm)!=0;
}

static int facing(void *world,const Ptr *wanted,Ptr *result)
{
    ((void *(*)(void *,Ptr *))(image+0x269620))(world,result);
    if(!same(result,wanted))
        return 0;
    const float distance=*(const float *)((const unsigned char *)world+0xc0c);
    const float limit=((float (*)(void *))(image+0x26a0a0))(world);
    return distance>=0.f&&distance<=limit;
}

static void pose(void *node,const float position[3],const double rotation[4])
{
    memcpy((unsigned char *)node+PatPosition,position,12);
    memcpy((unsigned char *)node+PatAttitude,rotation,32);
    dirtyBound(node);
}

static int still_owns_pose(void)
{
    const unsigned char *node=preview.node;
    return !memcmp(node+PatPosition,preview.lastPosition,12)&&
        !memcmp(node+PatAttitude,preview.lastRotation,32);
}

static void clear_preview(void)
{
    if(!preview.node)
        return;
    void *node=preview.node;
    if(still_owns_pose())
        pose(node,preview.position,preview.rotation);
    memset(&preview,0,sizeof(preview));
    releaseNode(node);
}

static int begin(void *world,const Ptr *object,const Ptr *actor)
{
    const Model *plan;
    unsigned char *node=door_node(object,&plan);
    Ptr faced={0};
    if(!node||gui_open()||!eligible_player(actor)||!facing(world,object,&faced))
        return 0;

    float position[3], scale[3];
    double rotation[4], norm=0.;
    memcpy(position,node+PatPosition,sizeof(position));
    memcpy(rotation,node+PatAttitude,sizeof(rotation));
    memcpy(scale,node+PatScale,sizeof(scale));
    for(unsigned i=0;i<4;++i)norm+=rotation[i]*rotation[i];
    if(!(norm>.98&&norm<1.02))
        return 0;
    for(unsigned i=0;i<3;++i)
        if(!(scale[i]>.1f&&scale[i]<8.f&&position[i]>-8000000.f&&position[i]<8000000.f))
            return 0;

    const float *player=(const float *)((const unsigned char *)actor->ref+RefPosition);
    const double delta[3]={player[0]-position[0],player[1]-position[1],player[2]-position[2]};
    const double inverse[4]={-rotation[0],-rotation[1],-rotation[2],rotation[3]};
    double local[3];
    door_quat_vector(local,inverse,delta);
    if(!(local[0]*local[0]+local[1]*local[1]+local[2]*local[2]<420.f*420.f))
        return 0;
    const unsigned hingeAxis=plan->span==0?0:1;
    preview.hinge[hingeAxis]=plan->hinge*scale[hingeAxis];
    preview.axis=plan->span==2?0:2;
    preview.angle=0.17453292519943295; /* 10 degrees */
    if((plan->span==0&&local[1]>0.)||(plan->span==1&&local[0]<0.))
        preview.angle=-preview.angle;
    preview.world=world; preview.door=*object; preview.actor=*actor;
    memcpy(preview.position,position,sizeof(position));
    memcpy(preview.lastPosition,position,sizeof(position));
    memcpy(preview.rotation,rotation,sizeof(rotation));
    memcpy(preview.lastRotation,rotation,sizeof(rotation));
    retainNode(node);
    preview.node=node;
    preview.started=GetTickCount64();
    return 1;
}

static void after_server_activate(void *world,const Ptr *object,const Ptr *actor)
{
    Activate native=(Activate)(image+NativeActivate);
    Ptr player={0};
    if(GetCurrentThreadId()!=__atomic_load_n(&gameThread,__ATOMIC_ACQUIRE)||!local_player(world,&player)||!same(actor,&player)){
        native(world,object,actor);
        return;
    }
    if(preview.node){
        if(preview.world==world&&same(object,&preview.door)&&same(actor,&preview.actor))
            return;  /* Coalesce additional replies for the already pending input. */
        clear_preview();
    }
    if(!begin(world,object,actor))
        native(world,object,actor);
}

static int install_easing(void);

static void world_update(void *world,float duration,unsigned char paused)
{
    if(!__atomic_load_n(&gameThread,__ATOMIC_RELAXED))
        __atomic_store_n(&gameThread,GetCurrentThreadId(),__ATOMIC_RELEASE);
    if(__atomic_exchange_n(&pendingEase,0u,__ATOMIC_ACQ_REL))
        install_easing(); /* Patch the CALL from the simulation thread. */
    if(preview.node){
        Ptr player={0};
        if(paused||preview.world!=world||!local_player(world,&player)||
            !same(&player,&preview.actor)||!eligible_player(&player)||gui_open()||!still_owns_pose())
            clear_preview();
        else{
            const ULONGLONG elapsed=GetTickCount64()-preview.started;
            if(preview.finalFrame||elapsed>PreviewMs+500u){
                Ptr live={0};
                const Model *plan;
                const int valid=facing(world,&preview.door,&live)&&door_node(&live,&plan)==preview.node;
                clear_preview();
                if(valid)
                    ((Activate)(image+NativeActivate))(world,&live,&player);
            }else{
                door_preview_pose(preview.lastRotation,preview.lastPosition,preview.rotation,
                    preview.position,preview.hinge,preview.axis,
                    preview.angle*door_ease((float)elapsed/PreviewMs));
                pose(preview.node,preview.lastPosition,preview.lastRotation);
                preview.finalFrame=elapsed>=PreviewMs;
            }
        }
    }
    ((Update)(image+NativeUpdate))(world,duration,paused);
}

static unsigned char ease_native_rotation(void *world,const Ptr *door,int state,float duration)
{
    if((state==1||state==2)&&duration>0.f&&duration<.25f&&door->ref&&
        readable(door->ref,RefPosition+24)){
        const unsigned char *ref=door->ref;
        float baseYaw,currentYaw;
        memcpy(&baseYaw,ref+CellRefYaw,sizeof(baseYaw));
        memcpy(&currentYaw,ref+RefPosition+20,sizeof(currentYaw));
        const float opened=(currentYaw-baseYaw)/1.57079632679f;
        if(opened>=-.0001f&&opened<=1.0001f)
            duration=door_step_time(state==1?opened:1.f-opened,duration);
    }
    return ((RotateDoor)(image+NativeRotate))(world,door,state,duration);
}

static int signatures(void)
{
    static const unsigned char entry[]={0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x50};
    static const unsigned char update[]={0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x30};
    static const unsigned char rotate[]={0xe8,0xf6,0x0e,0,0,0x84,0xc0};
    return readable(image+WorldActivateSlot,8)&&readable(image+WorldUpdateSlot,8)&&
        readable(image+NativeActivate,sizeof(entry))&&readable(image+NativeUpdate,sizeof(update))&&
        readable(image+RotateCall,sizeof(rotate))&&
        *(void **)(image+WorldActivateSlot)==image+NativeActivate&&
        *(void **)(image+WorldUpdateSlot)==image+NativeUpdate&&
        !memcmp(image+NativeActivate,entry,sizeof(entry))&&
        !memcmp(image+NativeUpdate,update,sizeof(update))&&
        !memcmp(image+RotateCall,rotate,sizeof(rotate));
}

static unsigned char *allocate_relay(void)
{
    const uintptr_t base=(uintptr_t)image&~(uintptr_t)0xffff;
    for(uintptr_t offset=0x10000;offset<=0x2000000;offset+=0x10000){
        unsigned char *page=VirtualAlloc((void *)(base+offset),4096,
            MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
        if(page)
            return page;
    }
    return 0;
}

static int install_easing(void)
{
    unsigned char *relay=allocate_relay();
    if(!relay)
        return 0;
    static const unsigned char jump[]={0xff,0x25,0,0,0,0};
    void *entry=ease_native_rotation;
    memcpy(relay,jump,sizeof(jump));
    memcpy(relay+sizeof(jump),&entry,sizeof(entry));
    DWORD old,ignored;
    unsigned char *call=image+RotateCall;
    if(!VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old)||
        !FlushInstructionCache(GetCurrentProcess(),relay,14)||
        !VirtualProtect(call,5,PAGE_EXECUTE_READWRITE,&old)){
        VirtualFree(relay,0,0x8000u);
        return 0;
    }
    const int offset=(int)((intptr_t)relay-(intptr_t)(call+5));
    memcpy(call+1,&offset,sizeof(offset));
    if(!FlushInstructionCache(GetCurrentProcess(),call,5)){
        static const unsigned char original[]={0xe8,0xf6,0x0e,0,0};
        memcpy(call,original,sizeof(original));
        if(FlushInstructionCache(GetCurrentProcess(),call,5)){
            VirtualProtect(call,5,old,&ignored);
            VirtualFree(relay,0,0x8000u);
            return 0;
        }
        /* Keep executable ownership if instruction-cache rollback is uncertain. */
    }
    VirtualProtect(call,5,old,&ignored);
    return 1;
}

static int resolve_osg(void)
{
    HMODULE osg=GetModuleHandleW(L"osg.dll");
    if(!osg)
        return 0;
    retainNode=(NodeRef)GetProcAddress(osg,"?ref@Referenced@osg@@QEBAHXZ");
    releaseNode=(NodeRef)GetProcAddress(osg,"?unref@Referenced@osg@@QEBAHXZ");
    dirtyBound=(DirtyBound)GetProcAddress(osg,"?dirtyBound@Node@osg@@QEAAXXZ");
    return retainNode&&releaseNode&&dirtyBound;
}

static int install_world_hooks(unsigned options)
{
    void **update=(void **)(image+WorldUpdateSlot);
    void **activate=(void **)(image+WorldActivateSlot);
    DWORD oldUpdate,oldActivate,ignored;
    if(!VirtualProtect(update,8,PAGE_READWRITE,&oldUpdate))
        return 0;
    if((options&Preview)&&!VirtualProtect(activate,8,PAGE_READWRITE,&oldActivate)){
        VirtualProtect(update,8,oldUpdate,&ignored);
        return 0;
    }
    __atomic_store_n(&pendingEase,options&Ease,__ATOMIC_RELEASE);
    __atomic_store_n(update,(void *)world_update,__ATOMIC_RELEASE);
    if(options&Preview){
        __atomic_store_n(activate,(void *)after_server_activate,__ATOMIC_RELEASE);
        VirtualProtect(activate,8,oldActivate,&ignored);
    }
    VirtualProtect(update,8,oldUpdate,&ignored);
    return 1;
}

__declspec(dllexport) unsigned BTWDoorPreview_Initialize(HMODULE core,unsigned options)
{
    if(installed)
        return installed;
    HMODULE owner=0;
    const DWORD fromAddressUnchanged=0x04u|0x02u;
    if(!GetModuleHandleExW(fromAddressUnchanged,(const wchar_t *)&BTWSkills_Load,&owner)||owner!=core)
        return 0;
    image=(unsigned char *)GetModuleHandleW(0);
    if(!image||!signatures())
        return 0;
    options&=Preview|Ease;
    if((options&Preview)&&!resolve_osg())
        options&=~Preview;
    if(options&&install_world_hooks(options))
        installed=options;
    return installed;
}

BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID reserved)
{
    (void)instance;(void)reason;(void)reserved;
    return TRUE;
}
