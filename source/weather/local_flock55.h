#ifndef BTW_LOCAL_FLOCK55_H
#define BTW_LOCAL_FLOCK55_H
#include "local_flock_policy55.h"
/* Exact SHA-pinned TES3MP081 bridge. It uses the native VFS/NIF loader and
 * native OSG allocations, not a second renderer or a platform module export. */
typedef unsigned char (*FlockChild55)(void *,void *);
typedef void (*FlockMode55)(void *,unsigned,unsigned);
typedef void (*FlockBin55)(void *,int,const NativeString *,int);
typedef void *(*FlockInstance55)(void *,void **,const NativeString *,void *);
typedef unsigned char (*FlockWater55)(void *,const float *);
typedef void (*FlockRecreate55)(void *,void **,const NativeString *,unsigned char,unsigned char);
static CtorFn gFlockPatCtor55;
static FlockChild55 gFlockAdd55,gFlockRemove55;
static FlockMode55 gFlockMode55;
static FlockBin55 gFlockBin55;
typedef void (*FlockDirtyFn55)(void *);
static FlockDirtyFn55 gFlockDirtyBound55;
static FlockInstance55 gFlockInstance55;
static FlockWater55 gFlockWater55;
static FlockRecreate55 gFlockRecreate55;
static struct {
    void *root,*parent,*sky,*bird[FLOCK_CAP55],*fade[FLOCK_CAP55];
    FlockMotion55 motion;
    unsigned count;
    int enabled,elevation,attempted,resolved;
} gFlock55;
static void *(*gFlockPrepare63)(void *,void *);
static void (*gFlockSetFade63)(void *,float);
static const char *const flock_models55[3]={
    "meshes\\btw\\weather\\birds\\btw_gull.nif",
    "meshes\\btw\\weather\\birds\\btw_crow.nif",
    "meshes\\btw\\weather\\birds\\btw_swift.nif"
};
static NativeString flock_string55(const char *text){
    NativeString s={0};s.size=strlen(text);
    if(s.size<16u){memcpy(&s,text,s.size);s.capacity=15u;}
    else{s.ptr=text;s.capacity=s.size;}return s;
}
static int flock_resolve55(void){
    if(gFlock55.resolved)return gFlock55.resolved>0;
    gFlock55.resolved=-1;
    static const unsigned char instance[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x54,0x24,0x10,0x57,0x48,0x83,0xec,0x30};
    static const unsigned char water[]={0xf3,0x0f,0x10,0x41,0x74,0x0f,0x2f,0x42,0x08,0x76,0x0f};
    static const unsigned char recreate[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x54,0x24,0x10,0x57,0x48,0x83,0xec,0x30};
    if(!readable(gHost+0x4e04a0u,sizeof(instance))||memcmp(gHost+0x4e04a0u,instance,sizeof(instance))||
       !readable(gHost+0x93c60u,sizeof(water))||memcmp(gHost+0x93c60u,water,sizeof(water))||
       !readable(gHost+0x4e2190u,sizeof(recreate))||memcmp(gHost+0x4e2190u,recreate,sizeof(recreate))){
        log_line("Birds55: local NIF bridge signature refused; cloud path remains independent.");return 0;}
    HMODULE osg=GetModuleHandleW(L"osg.dll");if(!osg)return 0;
#define FLOCK_RESOLVE55(dst,name) do{FARPROC p=GetProcAddress(osg,name);memcpy(&(dst),&p,sizeof(dst));if(!(dst))return 0;}while(0)
    FLOCK_RESOLVE55(gFlockPatCtor55,"??0PositionAttitudeTransform@osg@@QEAA@XZ");
    FLOCK_RESOLVE55(gFlockAdd55,"?addChild@Group@osg@@UEAA_NPEAVNode@2@@Z");
    FLOCK_RESOLVE55(gFlockRemove55,"?removeChild@Group@osg@@UEAA_NPEAVNode@2@@Z");
    FLOCK_RESOLVE55(gFlockMode55,"?setMode@StateSet@osg@@QEAAXII@Z");
    FLOCK_RESOLVE55(gFlockBin55,"?setRenderBinDetails@StateSet@osg@@QEAAXHAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@W4RenderBinMode@12@@Z");
    FLOCK_RESOLVE55(gFlockDirtyBound55,"?dirtyBound@Node@osg@@QEAAXXZ");
#undef FLOCK_RESOLVE55
    gFlockInstance55=(FlockInstance55)(gHost+0x4e04a0u);
    gFlockWater55=(FlockWater55)(gHost+0x93c60u);
    gFlockRecreate55=(FlockRecreate55)(gHost+0x4e2190u);
    gFlock55.resolved=1;return 1;
}
/* Scene ownership may change when graphics settings rebuild SkyRoot. The
 * flight clock belongs to the weather session, not to this render graph. */
static void flock_release_scene119(void){
    if(gFlock55.root){
        if(gFlock55.parent&&gFlockRemove55)gFlockRemove55(gFlock55.parent,gFlock55.root);
        gUnref(gFlock55.root);
    }
    if(gFlock55.parent)gUnref(gFlock55.parent);
    for(unsigned i=0;i<FLOCK_CAP55;i++)if(gFlock55.fade[i]){gUnref(gFlock55.fade[i]);gFlock55.fade[i]=0;}
    gFlock55.root=gFlock55.parent=gFlock55.sky=0;
    memset(gFlock55.bird,0,sizeof(gFlock55.bird));
    gFlock55.attempted=0;
}
static void flock_shutdown55(void){
    flock_release_scene119();memset(&gFlock55.motion,0,sizeof(gFlock55.motion));
}
static void flock_configure55(int enabled,unsigned count,int elevation){
    flock_shutdown55();gFlock55.enabled=enabled!=0;
    gFlock55.count=count<1u?1u:(count>FLOCK_CAP55?FLOCK_CAP55:count);
    gFlock55.elevation=elevation<500?500:(elevation>12000?12000:elevation);
}
static int flock_need_sky_hooks55(void){return gFlock55.enabled;}
static void *flock_new_pat55(const char *name){
    void *p=gNew(0x158u);if(!p)return 0;
    gFlockPatCtor55(p);gRef(p);gSetName(p,name);gDataVariance53(p,0);return p;
}
static void flock_after_weather55(void *sky){
    if(!gFlock55.enabled||!readable(sky,WEATHER_SKY_MIN_SIZE))return;
    void *parent=*(void **)((unsigned char *)sky+0x10u);
    if(gFlock55.sky!=sky||gFlock55.parent!=parent)flock_release_scene119();
    if(gFlock55.root||gFlock55.attempted)return;
    gFlock55.attempted=1;gFlock55.sky=sky;
    if(!readable(parent,0xe8u)||!flock_resolve55())return;
    void *scene=*(void **)sky;if(!readable(scene,8u))return;
    void *root=flock_new_pat55("BTW55 local sky flock");if(!root)return;
    gFlock55.root=root;gRef(parent);gFlock55.parent=parent;
    void *state=gGetOrCreateState(root);
    /* SkyRoot carries empty Program ON|OVERRIDE|PROTECTED. A PROTECTED own
     * empty Program WITHOUT OVERRIDE clears that inherited override so each
     * native NIF material program can work, including textured replacements.
     * Fixed-function vertex colours fail when OSG attribute aliasing is on. */
    void *program=gNew(WEATHER_PROGRAM_SIZE);
    if(!program){flock_shutdown55();return;}
    gProgramCtor(program);gRef(program);gSetName(program,"BTW55 bird material boundary");
    gSetAttr(state,program,5u);gUnref(program);
    NativeString bin=flock_string55("RenderBin");gFlockBin55(state,0,&bin,1);
    gFlockMode55(state,0x0b50u,2u); /* GL_LIGHTING OFF|OVERRIDE: vertex-coloured silhouettes. */
    gFlockMode55(state,0x0b71u,3u); /* GL_DEPTH_TEST ON|OVERRIDE: world can occlude birds. */
    gFlockMode55(state,0x3000u,2u); /* native sky has the same water-plane exclusion. */
    gSetNodeMask53(root,0u);
    for(unsigned i=0;i<gFlock55.count;++i){
        void *pat=flock_new_pat55("BTW55 replaceable bird");
        if(!pat){flock_shutdown55();return;}
        if(!gFlockAdd55(root,pat)){gUnref(pat);flock_shutdown55();return;}
        gFlock55.bird[i]=pat;
        NativeString path=flock_string55(flock_models55[i%3u]);void *model=0;
        /* MSVC ref_ptr<Node> return has an eight-byte out parameter RDX;
         * parent is R9. Native getInstance attaches model and returns a ref. */
        void *result=gFlockInstance55(scene,&model,&path,pat);
        gUnref(pat);
        if(result!=&model||!model){if(model)gUnref(model);flock_shutdown55();return;}
        /* Force shaders on this owned instance only. Native recreateShaders
         * uses non-shared StateSets, preserving NIF textures/UVs/materials.
         * Its by-value ref_ptr is consumed and cleared by the native callee. */
        void *shaderNode=model;gRef(shaderNode);NativeString prefix=flock_string55("objects");
        gFlockRecreate55(scene,&shaderNode,&prefix,0,1);
        if(gFlockPrepare63){
            gFlock55.fade[i]=gFlockPrepare63(pat,model);
            if(!gFlock55.fade[i]){gUnref(model);flock_shutdown55();log_line("BIRDS63: native fade material failed; birds hidden, weather retained.");return;}
        }
        gUnref(model); /* PAT owns loaded instance. */
    }
    if(!gFlockAdd55(parent,root)){flock_shutdown55();return;}
    log_line("BIRDS63: two bounded native animated models; rare single/pair fly-bys, varying open paths, real alpha fade; no server actors.");
}
static void flock_after_camera55(void *sky,void *rendering,const VolumeNative53 *live){
    if(!gFlock55.root||gFlock55.sky!=sky||!live)return;
    if(!readable(sky,WEATHER_SKY_MIN_SIZE)||*(void **)((unsigned char *)sky+0x10u)!=gFlock55.parent){flock_release_scene119();return;}
    int enabled=*((unsigned char *)sky+0x1d0u)!=0,underwater=0;
    if(readable(rendering,0xa0u)){
        void *water=*(void **)((unsigned char *)rendering+0x98u);
        if(readable(water,0x78u))underwater=gFlockWater55(water,live->eye)!=0;
    }
    FlockPose55 poses[FLOCK_CAP55];
    flock_poses55(live,&gFlock55.motion,GetTickCount64(),gFlock55.count,
                  (float)gFlock55.elevation,enabled,underwater,poses);
    unsigned any=0;
    for(unsigned i=0;i<gFlock55.count;++i){
        unsigned char *p=gFlock55.bird[i];if(!p)continue;
        memcpy(p+0xf0u,poses[i].position,3u*sizeof(double));
        memcpy(p+0x108u,poses[i].attitude,4u*sizeof(double));
        double scale[3]={poses[i].scale,poses[i].scale,poses[i].scale};memcpy(p+0x128u,scale,sizeof(scale));
        if(gFlock55.fade[i]&&gFlockSetFade63)gFlockSetFade63(gFlock55.fade[i],poses[i].opacity);
        gFlockDirtyBound55(p);gSetNodeMask53(p,poses[i].visible?~0u:0u);any|=poses[i].visible;
    }
    gSetNodeMask53(gFlock55.root,any?~0u:0u);
}
#endif
