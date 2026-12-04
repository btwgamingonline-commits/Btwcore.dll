#include "../skills/win_min.h"

double sin(double), cos(double), sqrt(double);
BOOL WINAPI VirtualFree(LPVOID,SIZE_T,DWORD);
#ifndef BTW_CORE_PRIVATE
BOOL WINAPI GetModuleHandleExW(DWORD,const wchar_t *,HMODULE *);
__declspec(dllimport) void BTWSkills_Load(int,void *);
#define DOOR226_ENTRY __declspec(dllexport)
#else
void BTWCore_Log(const char *);
#define DOOR226_ENTRY
#endif

#include "door_motion.h"
#include "door_presentation227.h"

typedef struct { void *ref,*cell,*container; } Ptr;
typedef void (*Activate)(void *,const Ptr *,const Ptr *);
typedef Ptr *(*FacedObject)(void *,Ptr *);
typedef void (*Update)(void *,float,unsigned char);
typedef unsigned char (*RotateDoor)(void *,const Ptr *,int,float);
typedef int (*NodeRef)(const void *);
typedef void (*DirtyBound)(void *);
typedef void (*LookAt)(void *,const double *,const double *,const double *);
typedef struct { char buffer[16]; size_t size,capacity; } NativeShortString;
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
    Preview=1u, Ease=2u, PreviewMs=300u, ReplyGraceMs=700u,
    WorldTable=0x7b7268, WorldActivateSlot=WorldTable+0x668, WorldUpdateSlot=WorldTable+0x3c8,
    WorldFacedSlot=WorldTable+0x238, NativeFacedObject=0x269620,
    LocalFacedCall=0x29ec72, LocalFacedReturn=LocalFacedCall+3,
    NativeActivate=0x25e480, NativeUpdate=0x274000, NativeRotate=0x26ff30, RotateCall=0x26f035,
    SceneIsCellActive=0x27bdc0, CellSearchExact=0x2c6ca0, WorldScene=0xb68,
    CameraLookAtCall=0x87073, CameraLookAtIat=0x788b78,
    DoorClass=0x7bf0f8, ScenePat=0x7d7e78,
    RefData=0x188, RefPosition=RefData+0x60, RefFlags=RefData+0x9c,
    CellRef=0x10, Teleport=CellRef+0xd4, Lock=CellRef+0x110, TrapSize=CellRef+0x148,
    RefNum=CellRef+8, MpNum=CellRef+0x10,
    CellRefYaw=CellRef+0x16d, PatPosition=0xf0, PatAttitude=0x100, PatScale=0x120
};
static unsigned char *image;
static unsigned installed, pendingEase;
static DWORD gameThread;
static NodeRef retainNode, releaseNode;
static DirtyBound dirtyBound;
static LookAt nativeLookAt;
static unsigned cameraInstalled227,previewSequence227;
static DoorCameraMailbox227 cameraMailbox227;

static struct {
    void *world,*node;
    Ptr door,actor;
    unsigned refNum,mpNum;
    float progress;
    float position[3],lastPosition[3];
    double rotation[4],lastRotation[4],hinge[3];
    double approach[3];
    double angle;
    ULONGLONG started;
    unsigned axis,finalFrame,approved;
    unsigned generation;
    DoorTimeline227 timeline;
} preview;

static void door_log227(const char *message)
{
#ifdef BTW_CORE_PRIVATE
    BTWCore_Log(message);
#else
    (void)message;
#endif
}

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

static const unsigned char *preview_door(const Ptr *object)
{
    if(!object->ref||!object->cell||object->container||!readable(object->ref,0x238))
        return 0;
    const unsigned char *ref=object->ref;
    const void *klass=*(void *const *)(ref+8);
    if(!readable(klass,8)||*(void *const *)klass!=image+DoorClass||
        !ref[Teleport]||*(const int *)(ref+Lock)>0||*(const size_t *)(ref+TrapSize)||
        (*(const unsigned *)(ref+RefFlags)&1u))
        return 0;
    const unsigned char *base=*(const unsigned char *const *)(ref+0x230);
    return readable(base,0x80)&&*(const size_t *)(base+0x70)==0 ? ref : 0;
}

static void *door_node(const unsigned char *ref,const Model **plan)
{
    *plan=profile(*(const unsigned char *const *)(ref+0x230));
    if(!*plan)
        return 0;
    void *node=*(void *const *)(ref+RefData);
    return readable(node,0x130)&&*(void **)node==image+ScenePat?node:0;
}

static int resolve_door(void *world,const Ptr *door,unsigned refNum,unsigned mpNum,Ptr *live)
{
    if((!refNum&&!mpNum)||!readable(world,WorldScene+8))
        return 0;
    void *scene=*(void **)((unsigned char *)world+WorldScene);
    if(!readable(scene,8)||!readable(door->cell,8)||
        !((unsigned char (*)(void *,void *))(image+SceneIsCellActive))(scene,door->cell))
        return 0;
    /* MSVC's callee destroys this by-value short string. An exact native
       lookup must still resolve to the object approved by the server. */
    NativeShortString refId={{0},0,15};
    ((Ptr *(*)(void *,Ptr *,unsigned,unsigned,NativeShortString *,unsigned char))(image+CellSearchExact))(
        door->cell,live,refNum,mpNum,&refId,0);
    return same(door,live);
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

static void release_leaf(void)
{
    void *node=preview.node;
    if(node){
        if(still_owns_pose())
            pose(node,preview.position,preview.rotation);
        releaseNode(node);
        preview.node=0;
    }
}

static void clear_preview(void)
{
    if(preview.world&&cameraInstalled227)
        door_log227(door_camera_was_observed227(&cameraMailbox227,preview.generation)?
            "Door227 camera pulse submitted to native view.":"Door227 preview ended without a submitted camera pulse.");
    door_camera_publish227(&cameraMailbox227,preview.generation,0,0.f,0);
    release_leaf();
    memset(&preview,0,sizeof(preview));
}

static void begin_leaf(const unsigned char *ref,const Ptr *actor)
{
    const Model *plan;
    const unsigned char *node=retainNode&&releaseNode&&dirtyBound ? door_node(ref,&plan) : 0;
    if(!node)
        return;

    float position[3], scale[3];
    double rotation[4], norm=0.;
    memcpy(position,node+PatPosition,sizeof(position));
    memcpy(rotation,node+PatAttitude,sizeof(rotation));
    memcpy(scale,node+PatScale,sizeof(scale));
    for(unsigned i=0;i<4;++i)norm+=rotation[i]*rotation[i];
    if(!(norm>.98&&norm<1.02))
        return;
    for(unsigned i=0;i<3;++i)
        if(!(scale[i]>.1f&&scale[i]<8.f&&position[i]>-8000000.f&&position[i]<8000000.f))
            return;

    const float *player=(const float *)((const unsigned char *)actor->ref+RefPosition);
    const double delta[3]={player[0]-position[0],player[1]-position[1],player[2]-position[2]};
    const double inverse[4]={-rotation[0],-rotation[1],-rotation[2],rotation[3]};
    double local[3];
    door_quat_vector(local,inverse,delta);
    if(!(local[0]*local[0]+local[1]*local[1]+local[2]*local[2]<420.f*420.f))
        return;
    const unsigned hingeAxis=plan->span==0?0:1;
    preview.hinge[hingeAxis]=plan->hinge*scale[hingeAxis];
    preview.axis=plan->span==2?0:2;
    preview.angle=0.17453292519943295; /* 10 degrees */
    if((plan->span==0&&local[1]>0.)||(plan->span==1&&local[0]<0.))
        preview.angle=-preview.angle;
    memcpy(preview.position,position,sizeof(position));
    memcpy(preview.lastPosition,position,sizeof(position));
    memcpy(preview.rotation,rotation,sizeof(rotation));
    memcpy(preview.lastRotation,rotation,sizeof(rotation));
    retainNode(node);
    preview.node=(void *)node;
}

static int begin(void *world,const Ptr *object,const Ptr *actor,unsigned approved)
{
    const unsigned char *ref=preview_door(object);
    Ptr live={0};
    if(!ref||gui_open()||!eligible_player(actor))
        return 0;
    const unsigned refNum=*(const unsigned *)(ref+RefNum);
    const unsigned mpNum=*(const unsigned *)(ref+MpNum);
    /* The activation already identifies the door. The client's facing ray
       can point elsewhere by the time the server acknowledgement arrives. */
    if(!resolve_door(world,object,refNum,mpNum,&live))
        return 0;
    const float *playerPosition=(const float *)((const unsigned char *)actor->ref+RefPosition);
    const float *doorPosition=(const float *)(ref+RefPosition);
    const double dx=(double)doorPosition[0]-playerPosition[0];
    const double dy=(double)doorPosition[1]-playerPosition[1];
    const double planarDistanceSquared=dx*dx+dy*dy;
    if(planarDistanceSquared>1.&&planarDistanceSquared<4000000.){
        /* Short visual anticipation, capped at 12 units or 20% of the gap. */
        const double scale=planarDistanceSquared>3600. ? 12./sqrt(planarDistanceSquared) : .2;
        preview.approach[0]=dx*scale;
        preview.approach[1]=dy*scale;
    }
    begin_leaf(ref,actor);
    /* Unsupported/multipart mesh: a camera-only preview is still valid.
       If neither presentation path is available, leave activation native. */
    if(!preview.node&&!cameraInstalled227){
        clear_preview();return 0;
    }
    preview.world=world; preview.door=*object; preview.actor=*actor;
    preview.refNum=refNum; preview.mpNum=mpNum;
    preview.approved=approved;
    preview.started=GetTickCount64();
    if(++previewSequence227==0)++previewSequence227;
    preview.generation=previewSequence227;
    door_camera_publish227(&cameraMailbox227,preview.generation,cameraInstalled227,0.f,preview.approach);
    return 1;
}

static void finish_preview(void *world,const Ptr *player)
{
    Ptr door={0};
    const int found=preview.approved&&resolve_door(world,&preview.door,preview.refNum,preview.mpNum,&door);
    clear_preview();
    if(found)
        ((Activate)(image+NativeActivate))(world,&door,player);
}

/* Player::activate uses this slot after checking control state and before
 * constructing the TES3MP request. Other facing queries remain untouched. */
static __attribute__((noinline)) Ptr *preview_local_use(void *world,Ptr *out)
{
    Ptr *result=((FacedObject)(image+NativeFacedObject))(world,out);
    Ptr player={0};
    if(__builtin_return_address(0)!=image+LocalFacedReturn||
        GetCurrentThreadId()!=__atomic_load_n(&gameThread,__ATOMIC_ACQUIRE)||
        !result||!preview_door(result)||!local_player(world,&player))
        return result;
    if(!preview.approved&&(!preview.world||preview.world!=world||!same(result,&preview.door))){
        clear_preview();
        begin(world,result,&player,0);
    }
    return result;
}

static void after_server_activate(void *world,const Ptr *object,const Ptr *actor)
{
    Activate native=(Activate)(image+NativeActivate);
    Ptr player={0};
    if(GetCurrentThreadId()!=__atomic_load_n(&gameThread,__ATOMIC_ACQUIRE)||!local_player(world,&player)||!same(actor,&player)){
        native(world,object,actor);
        return;
    }
    if(preview.world){
        if(preview.world==world&&same(object,&preview.door)&&same(actor,&preview.actor)){
            preview.approved=1;
            /* The acknowledgement authorizes activation; it is not a
               presentation frame. Let world_update finish exactly once. */
            return;
        }
        if(preview.approved){
            native(world,object,actor);
            return;
        }
        clear_preview();
    }
    if(!begin(world,object,actor,1))
        native(world,object,actor);
}

static int install_easing(void);

static void world_update(void *world,float duration,unsigned char paused)
{
    if(!__atomic_load_n(&gameThread,__ATOMIC_RELAXED))
        __atomic_store_n(&gameThread,GetCurrentThreadId(),__ATOMIC_RELEASE);
    if(__atomic_exchange_n(&pendingEase,0u,__ATOMIC_ACQ_REL)){
        int ready=install_easing(); /* Install once from the simulation thread. */
#ifdef BTW_CORE_PRIVATE
        BTWCore_Log(ready?"Door226 easing active.":"Door226 easing refused on simulation thread.");
#else
        (void)ready;
#endif
    }
    if(preview.world){
        Ptr player={0};
        if(preview.world!=world||!local_player(world,&player)||
            !same(&player,&preview.actor)||!eligible_player(&player))
            clear_preview();
        else{
            const ULONGLONG elapsed=GetTickCount64()-preview.started;
            if(paused||gui_open()||elapsed>=PreviewMs+ReplyGraceMs||
                (preview.node&&!still_owns_pose()))
                finish_preview(world,&player);
            else if(preview.finalFrame){
                if(preview.approved)finish_preview(world,&player);
                else{
                    release_leaf();
                    door_camera_publish227(&cameraMailbox227,preview.generation,0,0.f,0);
                }
            }else{
                preview.progress=door_timeline_advance227(&preview.timeline,duration);
                if(preview.node){
                    door_preview_pose(preview.lastRotation,preview.lastPosition,preview.rotation,
                        preview.position,preview.hinge,preview.axis,preview.angle*door_ease(preview.progress));
                    pose(preview.node,preview.lastPosition,preview.lastRotation);
                }
                preview.finalFrame=preview.timeline.finalSubmitted;
                door_camera_publish227(&cameraMailbox227,preview.generation,cameraInstalled227,
                    preview.progress,preview.approach);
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

static int world_signatures(void)
{
    static const unsigned char update[]={0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x30};
    return readable(image+WorldUpdateSlot,8)&&readable(image+NativeUpdate,sizeof(update))&&
        *(void **)(image+WorldUpdateSlot)==image+NativeUpdate&&
        !memcmp(image+NativeUpdate,update,sizeof(update));
}

static int activation_signatures(void)
{
    static const unsigned char entry[]={0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x50};
    static const unsigned char cellActive[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57};
    static const unsigned char cellSearch[]={0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x41,0x56,0x41,0x57};
    static const unsigned char localUse[]={0x41,0xff,0xd0,0x48,0x8b,0x4c,0x24,0x38};
    static const unsigned char faced[]={0x48,0x8b,0xc4,0x55,0x56,0x57,0x48,0x81,0xec,0xa0,0,0,0};
    return readable(image+WorldActivateSlot,8)&&readable(image+NativeActivate,sizeof(entry))&&
        readable(image+SceneIsCellActive,sizeof(cellActive))&&readable(image+CellSearchExact,sizeof(cellSearch))&&
        readable(image+WorldFacedSlot,8)&&*(void **)(image+WorldFacedSlot)==image+NativeFacedObject&&
        readable(image+LocalFacedCall,sizeof(localUse))&&!memcmp(image+LocalFacedCall,localUse,sizeof(localUse))&&
        readable(image+NativeFacedObject,sizeof(faced))&&!memcmp(image+NativeFacedObject,faced,sizeof(faced))&&
        *(void **)(image+WorldActivateSlot)==image+NativeActivate&&
        !memcmp(image+NativeActivate,entry,sizeof(entry))&&
        !memcmp(image+SceneIsCellActive,cellActive,sizeof(cellActive))&&
        !memcmp(image+CellSearchExact,cellSearch,sizeof(cellSearch));
}

static int easing_signature(void)
{
    static const unsigned char rotate[]={0xe8,0xf6,0x0e,0,0,0x84,0xc0};
    return readable(image+RotateCall,sizeof(rotate))&&!memcmp(image+RotateCall,rotate,sizeof(rotate));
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
    if(!easing_signature())
        return 0;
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

static __attribute__((noinline)) void camera_look_at(void *camera,const double *eye,const double *center,const double *up)
{
    DoorCameraFrame227 frame;
    if(__builtin_return_address(0)==image+CameraLookAtCall+6&&
        door_camera_read227(&cameraMailbox227,&frame)){
        double shiftedEye[3],shiftedCenter[3];
        door_camera_pose(shiftedEye,shiftedCenter,eye,center,up,frame.approach,frame.progress);
        nativeLookAt(camera,shiftedEye,shiftedCenter,up);
        door_camera_observed227(&cameraMailbox227,frame.generation);
    }else
        nativeLookAt(camera,eye,center,up);
}

static int install_camera(void)
{
    static const unsigned char call[]={0xff,0x15,0xff,0x1a,0x70,0x00};
    LookAt *slot=(LookAt *)(image+CameraLookAtIat);
    HMODULE osg=GetModuleHandleW(L"osg.dll");
    if(!osg||!readable(image+CameraLookAtCall,sizeof(call))||
        memcmp(image+CameraLookAtCall,call,sizeof(call))||!readable(slot,sizeof(*slot))){
        door_log227("Door227 camera preflight refused.");
        return 0;
    }
    LookAt target=(LookAt)GetProcAddress(osg,"?setViewMatrixAsLookAt@Camera@osg@@QEAAXAEBVVec3d@2@00@Z");
    DWORD old,ignored;
    if(!target||*slot!=target||!VirtualProtect(slot,sizeof(*slot),PAGE_READWRITE,&old)){
        door_log227("Door227 camera provider unavailable or already owned; native view retained.");
        return 0;
    }
    nativeLookAt=target;
    __atomic_store_n(slot,camera_look_at,__ATOMIC_RELEASE);
    VirtualProtect(slot,sizeof(*slot),old,&ignored);
    door_log227("Door227 camera presentation callback installed.");
    return 1;
}

static unsigned install_world_hooks(unsigned options)
{
    void **update=(void **)(image+WorldUpdateSlot);
    void **activate=(void **)(image+WorldActivateSlot);
    void **faced=(void **)(image+WorldFacedSlot);
    DWORD oldUpdate,oldActivate,oldFaced,ignored;
    if(!VirtualProtect(update,8,PAGE_READWRITE,&oldUpdate))
        return 0;
    if((options&Preview)&&!VirtualProtect(activate,8,PAGE_READWRITE,&oldActivate)){
        VirtualProtect(update,8,oldUpdate,&ignored);
        return 0;
    }
    if(options&Preview){
        if(!VirtualProtect(faced,8,PAGE_READWRITE,&oldFaced))options&=~Preview;
        else{
            cameraInstalled227=(unsigned)install_camera();
            if(!cameraInstalled227&&!(retainNode&&releaseNode&&dirtyBound)){
                VirtualProtect(faced,8,oldFaced,&ignored);
                options&=~Preview;
            }
        }
        if(!(options&Preview))VirtualProtect(activate,8,oldActivate,&ignored);
    }
    if(options){
        __atomic_store_n(&pendingEase,options&Ease,__ATOMIC_RELEASE);
        __atomic_store_n(update,(void *)world_update,__ATOMIC_RELEASE);
        if(options&Preview){
            __atomic_store_n(activate,(void *)after_server_activate,__ATOMIC_RELEASE);
            __atomic_store_n(faced,(void *)preview_local_use,__ATOMIC_RELEASE);
            VirtualProtect(faced,8,oldFaced,&ignored);
            VirtualProtect(activate,8,oldActivate,&ignored);
        }
    }
    VirtualProtect(update,8,oldUpdate,&ignored);
    return options;
}

DOOR226_ENTRY unsigned BTWDoorPreview_Initialize(HMODULE core,unsigned options)
{
    if(installed)
        return installed;
#ifndef BTW_CORE_PRIVATE
    HMODULE owner=0;
    const DWORD fromAddressUnchanged=0x04u|0x02u;
    if(!GetModuleHandleExW(fromAddressUnchanged,(const wchar_t *)&BTWSkills_Load,&owner)||owner!=core)
        return 0;
#else
    (void)core; /* Only Core calls this after its exact host preflight. */
#endif
    image=(unsigned char *)GetModuleHandleW(0);
    if(!image||!world_signatures()){
        door_log227("Door227 world callback preflight refused; native door retained.");
        return 0;
    }
    options&=Preview|Ease;
    if((options&Preview)&&!activation_signatures()){
        door_log227("Door227 activation preflight refused; native activation retained.");
        options&=~Preview;
    }
    if((options&Ease)&&!easing_signature()){
        door_log227("Door227 ordinary door easing preflight refused.");
        options&=~Ease;
    }
    if(options&Preview){
        if(!GetModuleHandleW(L"osg.dll"))return 0; /* Retry on the established GUI startup. */
        if(!resolve_osg())
            door_log227("Door227 leaf renderer unavailable; camera preflight remains independent.");
    }
    if(options)
        installed=install_world_hooks(options);
    return installed;
}

#ifndef BTW_CORE_PRIVATE
BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID reserved)
{
    (void)instance;(void)reason;(void)reserved;
    return TRUE;
}
#endif
