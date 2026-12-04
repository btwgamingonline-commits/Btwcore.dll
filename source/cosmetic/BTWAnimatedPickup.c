#include "../skills/win_min.h"
BOOL VirtualFree(LPVOID,SIZE_T,DWORD);
int BTWAnimatedPickup_Shutdown118(void);

/*
  BTW Animated Pickup 1.2 -- native TES3MP 0.8.1 adaptation of the user's
  MWSE "Animated Pickup" reference.

  IMPORTANT INVARIANT:
  - MWWorld::ActionTake::executeImp is ALWAYS called unchanged.
  - This module sends no packets and changes no inventory/world state.
  - It only retains the already-rendered OSG node for a very short local
    fly-to-player animation after the stock ActionTake has removed the real
    world object from rendering.
  - All addresses/signatures are exact-build gated and fail closed.
*/

#define PICKUP_ACTION_TAKE_RVA       0x294250u
#define PICKUP_GET_PLAYER_PTR_RVA    0x36a6a0u
#define PICKUP_ENVIRONMENT_RVA124    0x98a010u
#define PICKUP_WORLD_VTABLE_RVA124   0x7b7268u
#define PICKUP_WORLD_PLAYER_OFF124   0xb48u
#define PICKUP_PLAYER_CELL_OFF124    0x238u
#define PICKUP_PTR_GET_REFDATA_RVA   0x2ad490u
#define PICKUP_PAT_VTABLE_RVA         0x7d7e78u
#define PICKUP_PAT_CLONE_RVA          0x4e9770u
#define PICKUP_ACTION_TARGET_OFF      0x30u
#define PICKUP_PAT_POS_X_OFF          0xf0u
#define PICKUP_PAT_POS_Y_OFF          0xf4u
#define PICKUP_PAT_POS_Z_OFF          0xf8u
#define PICKUP_PAT_MIN_SIZE           0x130u
#define PICKUP_QUEUE_MAX              16
#define PICKUP_STOLEN                 19u

static unsigned char *pickupHost;
static int pickupReady=0;
static int pickupSpeed=750;
static int pickupTargetZ=70;
static int pickupVanishPercent=70;

/* OSG methods resolved from the already loaded osg.dll. */
typedef int   (*OsgRefFn)(const void *);
typedef int   (*OsgUnrefFn)(const void *);
typedef void *(*OsgGetParentFn)(void *,unsigned int);
typedef unsigned (*OsgCountParents129)(const void *);
typedef unsigned char (*OsgAddChildFn)(void *,void *);
typedef unsigned char (*OsgRemoveChildFn)(void *,void *);
typedef void  (*OsgDirtyBoundFn)(void *);
typedef void  (*OsgCopyOpCtorFn)(void *,unsigned int);
typedef void  (*OsgCopyOpDtorFn)(void *);
typedef void *(*PickupPatCloneFn)(void *,const void *);
static OsgRefFn osgRef;
static OsgUnrefFn osgUnref;
static OsgGetParentFn osgGetParent;
static OsgCountParents129 osgCountParents129;
static OsgAddChildFn osgAddChild;
static OsgRemoveChildFn osgRemoveChild;
static OsgDirtyBoundFn osgDirtyBound;
static OsgCopyOpCtorFn osgCopyOpCtor;
static OsgCopyOpDtorFn osgCopyOpDtor;
static PickupPatCloneFn pickupPatClone;

typedef void *(*PickupGetPlayerPtrFn)(void *);
typedef void *(*PickupGetRefDataFn)(const void *);
typedef void (*PickupActionTakeFn)(void *,const void *);
static PickupActionTakeFn pickupOriginal;
/* A failed install owns its trampoline until exact unpatch + cache flush are
 * proven. Refuse another allocation while that ownership is retained. */
static void *pickupTrampoline118;
static unsigned char pickupSaved118[PICKUP_STOLEN];
static DWORD pickupProtection118;
static int pickupTouched118;

typedef struct {
    void *node;
    void *parent;
    float sx,sy,sz;
    float dx,dy,dz;
    ULONGLONG start;
    DWORD duration;
    int active;
} PickupVisual;
static PickupVisual pickupQueue[PICKUP_QUEUE_MAX];

static int pickup_readable(const void *p,size_t n){
    MEMORY_BASIC_INFORMATION m;
    if(!p||!n||!VirtualQuery(p,&m,sizeof(m))||m.State!=MEM_COMMIT||(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return 0;
    uintptr_t a=(uintptr_t)p,end=(uintptr_t)m.BaseAddress+m.RegionSize;
    return a<=end&&n<=end-a;
}
static float pickup_absf(float x){return x<0.0f?-x:x;}
static int pickup_node_is_pat(void *node){
    return node&&pickup_readable(node,PICKUP_PAT_MIN_SIZE)&&*(void **)node==(void *)(pickupHost+PICKUP_PAT_VTABLE_RVA);
}
static int pickup_node_pos(void *node,float *x,float *y,float *z){
    if(!pickup_node_is_pat(node))return 0;
    *x=*(float *)((unsigned char *)node+PICKUP_PAT_POS_X_OFF);
    *y=*(float *)((unsigned char *)node+PICKUP_PAT_POS_Y_OFF);
    *z=*(float *)((unsigned char *)node+PICKUP_PAT_POS_Z_OFF);
    return 1;
}
static void pickup_set_node_pos(void *node,float x,float y,float z){
    if(!pickup_node_is_pat(node))return;
    *(float *)((unsigned char *)node+PICKUP_PAT_POS_X_OFF)=x;
    *(float *)((unsigned char *)node+PICKUP_PAT_POS_Y_OFF)=y;
    *(float *)((unsigned char *)node+PICKUP_PAT_POS_Z_OFF)=z;
    if(osgDirtyBound)osgDirtyBound(node);
}
/* GUI frames run before World is initialized and after it is torn down.
 * The global native getter dereferences Environment::mWorld before returning,
 * so checking its returned Ptr is too late to protect the startup path. */
static int pickup_world_ready124(void){
    if(!pickupHost||!pickup_readable(pickupHost+PICKUP_ENVIRONMENT_RVA124,sizeof(void *)))return 0;
    void *environment=*(void **)(pickupHost+PICKUP_ENVIRONMENT_RVA124);
    if(!pickup_readable(environment,sizeof(void *)))return 0;
    unsigned char *world=*(unsigned char **)environment;
    if(!pickup_readable(world,PICKUP_WORLD_PLAYER_OFF124+sizeof(void *))||
       *(void **)world!=(void *)(pickupHost+PICKUP_WORLD_VTABLE_RVA124))return 0;
    unsigned char *player=*(unsigned char **)(world+PICKUP_WORLD_PLAYER_OFF124);
    return pickup_readable(player,PICKUP_PLAYER_CELL_OFF124+sizeof(void *))&&
        *(void **)(player+PICKUP_PLAYER_CELL_OFF124)!=0;
}
static int pickup_player_pos(float *x,float *y,float *z){
    if(!pickup_world_ready124())return 0;
    unsigned char p[24] __attribute__((aligned(16)))={0};
    PickupGetPlayerPtrFn gp=(PickupGetPlayerPtrFn)(pickupHost+PICKUP_GET_PLAYER_PTR_RVA);
    PickupGetRefDataFn grd=(PickupGetRefDataFn)(pickupHost+PICKUP_PTR_GET_REFDATA_RVA);
    if(!gp||!grd)return 0;void *ptr=gp(p);if(!ptr)ptr=p;
    if(!pickup_readable(ptr,24)||!*(void **)ptr)return 0;
    void *rd=grd(ptr);if(!pickup_readable(rd,sizeof(void *)))return 0;
    void *node=*(void **)rd;if(!pickup_node_pos(node,x,y,z))return 0;
    *z+=(float)pickupTargetZ;return 1;
}
static int pickup_free_slot(void){for(int i=0;i<PICKUP_QUEUE_MAX;i++)if(!pickupQueue[i].active)return i;return -1;}
static DWORD pickup_duration(float sx,float sy,float sz,float dx,float dy,float dz){
    float ax=pickup_absf(dx-sx),ay=pickup_absf(dy-sy),az=pickup_absf(dz-sz),d=ax;
    if(ay>d)d=ay;if(az>d)d=az;if(pickupSpeed<100)pickupSpeed=100;
    DWORD ms=(DWORD)(d*1000.0f/(float)pickupSpeed);if(ms<120)ms=120;if(ms>520)ms=520;return ms;
}
static void pickup_release(PickupVisual *v){
    if(!v||!v->active)return;
    if(v->parent&&v->node&&pickup_readable(v->parent,sizeof(void *))&&pickup_readable(v->node,sizeof(void *))&&osgRemoveChild)osgRemoveChild(v->parent,v->node);
    if(v->node&&pickup_readable(v->node,sizeof(void *))&&osgUnref)osgUnref(v->node);
    if(v->parent&&pickup_readable(v->parent,sizeof(void *))&&osgUnref)osgUnref(v->parent);
    memset(v,0,sizeof(*v));
}

static void *pickup_make_trampoline(unsigned char *target,size_t stolen){
    if(stolen<14)return 0;
    unsigned char *t=(unsigned char *)VirtualAlloc(0,stolen+14,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);if(!t)return 0;
    pickupTrampoline118=t;
    memcpy(t,target,stolen);unsigned char *j=t+stolen;j[0]=0xff;j[1]=0x25;j[2]=j[3]=j[4]=j[5]=0;uintptr_t back=(uintptr_t)(target+stolen);memcpy(j+6,&back,sizeof(back));
    if(!FlushInstructionCache(GetCurrentProcess(),t,stolen+14))return 0;
    return t;
}
static int pickup_patch_jump(unsigned char *target,size_t stolen,void *hook){
    if(stolen<14)return 0;DWORD old=0,tmp=0;if(!VirtualProtect(target,stolen,PAGE_EXECUTE_READWRITE,&old))return 0;
    pickupProtection118=old;pickupTouched118=1;
    memset(target,0x90,stolen);target[0]=0xff;target[1]=0x25;target[2]=target[3]=target[4]=target[5]=0;memcpy(target+6,&hook,sizeof(hook));
    int flushed=FlushInstructionCache(GetCurrentProcess(),target,stolen)!=0;
    int protected=VirtualProtect(target,stolen,old,&tmp)!=0;
    return flushed&&protected;
}
static int pickup_restore118(void);

/* Clone only a successfully detached native node. Retained OSG references
 * survive the stock action; RefData and the old queue slot need not survive. */
static void *pickup_clone_detached129(void *node){
    if(!pickupReady||!pickup_node_is_pat(node)||osgCountParents129(node))return 0;
    /* Deep-copy nodes and drawables; immutable textures stay shared. */
    unsigned char copyOp[32] __attribute__((aligned(16)))={0};
    osgCopyOpCtor(copyOp,6u);
    void *clone=pickupPatClone(node,copyOp);
    osgCopyOpDtor(copyOp);
    if(!pickup_readable(clone,sizeof(void *)))return 0;
    osgRef(clone); /* clone() returns an owning result with refcount zero */
    if(!pickup_node_is_pat(clone)){osgUnref(clone);return 0;}
    return clone;
}
static void pickup_action_take_hook(void *self,const void *actor){
    void *node=0,*parent=0;
    float sx=0,sy=0,sz=0,dx=0,dy=0,dz=0;
    int held=0;
    if(pickupReady&&self&&pickup_free_slot()>=0&&pickup_readable((unsigned char *)self+PICKUP_ACTION_TARGET_OFF,24)){
        void *targetPtr=(unsigned char *)self+PICKUP_ACTION_TARGET_OFF;
        if(*(void **)targetPtr){
            PickupGetRefDataFn grd=(PickupGetRefDataFn)(pickupHost+PICKUP_PTR_GET_REFDATA_RVA);
            void *rd=grd?grd(targetPtr):0;
            if(pickup_readable(rd,sizeof(void *))&&(node=*(void **)rd)&&pickup_node_pos(node,&sx,&sy,&sz)
              &&osgCountParents129(node)==1u&&pickup_player_pos(&dx,&dy,&dz)){
                parent=osgGetParent(node,0);
                if(pickup_readable(parent,sizeof(void *))){osgRef(node);osgRef(parent);held=1;}
            }
        }
    }
    if(pickupOriginal)pickupOriginal(self,actor);
    if(!held)return;

    int slot=pickup_free_slot();
    void *clone=slot>=0?pickup_clone_detached129(node):0;
    osgUnref(node);
    if(!clone||!osgAddChild(parent,clone)){
        if(clone)osgUnref(clone);
        osgUnref(parent);
        return;
    }
    pickup_set_node_pos(clone,sx,sy,sz);
    PickupVisual *v=&pickupQueue[slot];memset(v,0,sizeof(*v));v->node=clone;v->parent=parent;v->sx=sx;v->sy=sy;v->sz=sz;v->dx=dx;v->dy=dy;v->dz=dz;v->duration=pickup_duration(sx,sy,sz,dx,dy,dz);v->start=GetTickCount64();v->active=1;
}

static int pickup_restore118(void){
    if(!pickupTouched118)return 1;
    unsigned char *target=pickupHost+PICKUP_ACTION_TAKE_RVA,expected[PICKUP_STOLEN];
    if(!pickup_readable(target,sizeof(expected)))return 0;
    memset(expected,0x90,sizeof(expected));expected[0]=0xff;expected[1]=0x25;memset(expected+2,0,4);
    void *hook=pickup_action_take_hook;memcpy(expected+6,&hook,sizeof(hook));
    /* Never overwrite someone else's later hook or free code it may call. */
    if(memcmp(target,pickupSaved118,sizeof(expected))&&memcmp(target,expected,sizeof(expected)))return 0;
    DWORD old=0,tmp=0;if(!VirtualProtect(target,sizeof(expected),PAGE_EXECUTE_READWRITE,&old))return 0;
    memcpy(target,pickupSaved118,sizeof(expected));
    int flushed=FlushInstructionCache(GetCurrentProcess(),target,sizeof(expected))!=0;
    int protected=VirtualProtect(target,sizeof(expected),pickupProtection118,&tmp)!=0;
    if(!flushed||!protected)return 0;
    pickupTouched118=0;return 1;
}
int BTWAnimatedPickup_Shutdown118(void){
    pickupReady=0;
    for(unsigned i=0;i<PICKUP_QUEUE_MAX;i++)pickup_release(pickupQueue+i);
    if(!pickup_restore118())return 0;
    if(pickupTrampoline118&&!VirtualFree(pickupTrampoline118,0,0x8000u))return 0;
    pickupTrampoline118=0;pickupOriginal=0;pickupHost=0;pickupProtection118=0;
    return 1;
}

int BTWAnimatedPickup_Initialize(void){
    if(pickupReady)return 1;if(pickupTrampoline118||pickupTouched118)return 0;pickupHost=(unsigned char *)GetModuleHandleW(0);if(!pickupHost)return 0;
    /* No INI and no module log by design. These fixed values are the tested
       behavior of the local-only cosmetic and avoid extra client files. */
    pickupSpeed=750;
    pickupTargetZ=70;
    pickupVanishPercent=70;

    HMODULE osg=GetModuleHandleW(L"osg.dll");if(!osg)return 0;
#define OSG_GET(dst,name) do{FARPROC f=GetProcAddress(osg,name);memcpy(&(dst),&f,sizeof(dst));if(!(dst))return 0;}while(0)
    OSG_GET(osgRef,"?ref@Referenced@osg@@QEBAHXZ");
    OSG_GET(osgUnref,"?unref@Referenced@osg@@QEBAHXZ");
    OSG_GET(osgGetParent,"?getParent@Node@osg@@QEAAPEAVGroup@2@I@Z");
    OSG_GET(osgCountParents129,"?getNumParents@Node@osg@@QEBAIXZ");
    OSG_GET(osgAddChild,"?addChild@Group@osg@@UEAA_NPEAVNode@2@@Z");
    OSG_GET(osgRemoveChild,"?removeChild@Group@osg@@UEAA_NPEAVNode@2@@Z");
    OSG_GET(osgDirtyBound,"?dirtyBound@Node@osg@@QEAAXXZ");
    OSG_GET(osgCopyOpCtor,"??0CopyOp@osg@@QEAA@I@Z");
    OSG_GET(osgCopyOpDtor,"??1CopyOp@osg@@UEAA@XZ");
#undef OSG_GET

    pickupPatClone=(PickupPatCloneFn)(pickupHost+PICKUP_PAT_CLONE_RVA);
    static const unsigned char clonePro[14]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57,0x48,0x83,0xec};
    if(!pickup_readable((void *)pickupPatClone,sizeof(clonePro))||memcmp((void *)pickupPatClone,clonePro,sizeof(clonePro))){return 0;}

    unsigned char *target=pickupHost+PICKUP_ACTION_TAKE_RVA;
    static const unsigned char pro[PICKUP_STOLEN]={0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x6c,0x24,0x20,0x41,0x56,0x48,0x81,0xec,0x00,0x01,0x00,0x00};
    if(!pickup_readable(target,sizeof(pro))||memcmp(target,pro,sizeof(pro))){return 0;}
    memcpy(pickupSaved118,target,sizeof(pickupSaved118));
    void *tr=pickup_make_trampoline(target,sizeof(pro));
    if(!tr){BTWAnimatedPickup_Shutdown118();return 0;}
    memcpy(&pickupOriginal,&tr,sizeof(tr));
    if(!pickup_patch_jump(target,sizeof(pro),(void *)&pickup_action_take_hook)){BTWAnimatedPickup_Shutdown118();return 0;}
    memset(pickupQueue,0,sizeof(pickupQueue));pickupReady=1;
    return 1;
}

void BTWAnimatedPickup_Tick(void){
    if(!pickupReady)return;
    int active=0;for(int i=0;i<PICKUP_QUEUE_MAX;i++)if(pickupQueue[i].active){active=1;break;}
    if(!active)return;
    if(!pickup_world_ready124()){
        for(int i=0;i<PICKUP_QUEUE_MAX;i++)pickup_release(&pickupQueue[i]);
        return;
    }
    ULONGLONG now=GetTickCount64();float pdx=0,pdy=0,pdz=0;int havePlayer=pickup_player_pos(&pdx,&pdy,&pdz);
    for(int i=0;i<PICKUP_QUEUE_MAX;i++){
        PickupVisual *v=&pickupQueue[i];if(!v->active)continue;
        if(!pickup_readable(v->node,PICKUP_PAT_MIN_SIZE)||!pickup_readable(v->parent,sizeof(void *))){pickup_release(v);continue;}
        if(havePlayer){v->dx=pdx;v->dy=pdy;v->dz=pdz;}
        ULONGLONG elapsed=now-v->start;unsigned pct=v->duration?(unsigned)((elapsed*100u)/v->duration):100u;
        if(pct>=(unsigned)pickupVanishPercent){pickup_release(v);continue;}
        float t=v->duration?(float)elapsed/(float)v->duration:1.0f;if(t<0.0f)t=0.0f;if(t>1.0f)t=1.0f;
        /* Smoothstep: preserves the reference mod's quick "snap to player" feel without libm. */
        float e=t*t*(3.0f-2.0f*t);
        pickup_set_node_pos(v->node,v->sx+(v->dx-v->sx)*e,v->sy+(v->dy-v->sy)*e,v->sz+(v->dz-v->sz)*e);
    }
}
