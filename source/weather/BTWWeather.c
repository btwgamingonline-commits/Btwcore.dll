#include "../integration/module_api.h"
#define BTW_WEATHER_IMPLEMENTATION
#include "win_min.h"
#include "BTWWeather.h"
#include "weather_config.h"
#include "host_081.h"
#include "shader_source.h"
#include "volume_policy53.h"

/* No input hook, network bridge, FBO, texture upload or frame allocation.
 * Core prepares this DLL after Skills' guard; Activate runs once on the
 * engine main thread. The native weather update always runs in full. */
BOOL VirtualFree(LPVOID,SIZE_T,DWORD);
#define MEM_RELEASE 0x8000u
#define WEATHER_SOURCE_MAX 12288u
typedef struct { const char *ptr; unsigned char pad[8]; size_t size,capacity; } NativeString;
_Static_assert(sizeof(NativeString)==32,"MSVC x64 std::string layout");
typedef void (*WeatherFn)(void *,const void *);
typedef void (*CameraCallbackFn53)(void *,void *,void *);
typedef void *(*UniformVec4Ctor53)(void *,const char *,const float *);
typedef unsigned char (*UniformVec4Set53)(void *,const float *);
typedef void *(*CameraInverse53)(const void *,double *);
typedef void (*NodeMask53)(void *,unsigned);
typedef void (*DataVariance53)(void *,int);
typedef void *(*NewFn)(size_t);
typedef void *(*CtorFn)(void *);
typedef void *(*ShaderCtorFn)(void *,unsigned);
typedef void *(*UniformCtorFn)(void *,const char *,int);
typedef void (*SourceFn)(void *,const NativeString *);
typedef int (*RefFn)(const void *);
typedef void *(*StateFn)(void *);
typedef unsigned char (*AddShaderFn)(void *,void *);
typedef void (*SetAttrFn)(void *,void *,unsigned);
typedef void (*AddUniformFn)(void *,void *,unsigned);
typedef void *(*GetAttrFn)(void *,int,unsigned);
typedef void (*RemoveAttrFn)(void *,int,unsigned);
typedef void (*RemoveUniformFn)(void *,void *);
typedef int (*TypeFn)(const void *);
typedef void (*NameFn)(void *,const char *);
typedef void *(*NodeCastFn)(void *);
typedef unsigned (*ChildrenFn)(const void *);
typedef void *(*ChildFn)(void *,unsigned);
typedef const void *(*AttrPairFn)(void *,int,unsigned);
typedef void *(*GetUniformFn)(void *,const NativeString *);
static unsigned char *gHost;
static WeatherFn gOriginal;
static CameraCallbackFn53 gCameraCallbackOriginal53;
static void *gCameraCallbackTrampoline53;
static int gCameraCallbackHooked53;
static UniformVec4Ctor53 gUniformCtorVec453;
static UniformVec4Set53 gUniformSetVec453;
static CameraInverse53 gCameraInverse53;
static NodeMask53 gSetNodeMask53;
static DataVariance53 gDataVariance53;
static void *gVolumeUniforms53[BTW_VOLUME_UNIFORMS53];
static VolumeNative53 gVolumeNative53;
static VolumeMotion53 gVolumeMotion53;
static VolumeUniforms53 gVolumeValues53,gVolumePushed53;
static int gVolumeValid53,gVolumePushedValid53;
static void *gVolumeSkyOwner53,*gVolumeResultOwner53,*gHiddenNext53;
static unsigned gNextNativeMask53;
static NewFn gNew;
static CtorFn gProgramCtor;
static ShaderCtorFn gShaderCtor;
static UniformCtorFn gUniformCtor;
static SourceFn gSetSource;
static RefFn gRef,gUnref;
static StateFn gGetState,gGetOrCreateState;
static AddShaderFn gAddShader;
static SetAttrFn gSetAttr;
static AddUniformFn gAddUniform;
static GetAttrFn gGetAttr;
static RemoveAttrFn gRemoveAttr;
static RemoveUniformFn gRemoveUniform;
static TypeFn gGetType;
static NameFn gSetName;
static NodeCastFn gGroupAsGroup;
static ChildrenFn gNumChildren;
static ChildFn gChild;
static AttrPairFn gGetAttrPair;
static GetUniformFn gGetUniform;
static ChildrenFn gNumShaders;
static void *gProgram,*gSampler,*gNode,*gTrampoline;
static void *gAttachedState;
static unsigned gCloudUpdates;
static int gLoggedCurrent58=-10,gLoggedNext58=-10,gLoggedInvalid58;
static ULONGLONG gLastInvalidLog61;
static int gProgramType,gAttemptedProgram,gLogEnabled=1;
static DWORD gMainThread;
static unsigned gStatus;
static unsigned gFeatures;
static int gCloudHooked;
static volatile LONG gNativeRequested;
static WeatherConfig gConfig;
static wchar_t gLogPath[MAX_PATH];
static char gFragment[WEATHER_SOURCE_MAX];
static char gVertex[2048];

static void log_line(const char *line) { (void)line; /* RC92: non-auction diagnostics disabled. */ }
static int refuse(const char *why) {gStatus|=BTW_WEATHER_STATUS_REFUSED;log_line(why);return 0;}
static int readable(const void *p,size_t n) {
    MEMORY_BASIC_INFORMATION m;
    if(!p||!n||!VirtualQuery(p,&m,sizeof(m))||m.State!=MEM_COMMIT||(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return 0;
    uintptr_t a=(uintptr_t)p,end=(uintptr_t)m.BaseAddress+m.RegionSize;
    return a<=end&&n<=end-a;
}
static int host_hash(void) {
    /* Read the EXE once with a bounded stack buffer, off the frame path. */
    wchar_t path[MAX_PATH];DWORD n=GetModuleFileNameW(0,path,MAX_PATH);
    if(!n||n>=MAX_PATH)return 0;
    HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
    if(f==INVALID_HANDLE_VALUE)return 0;
    BCRYPT_ALG_HANDLE a=0;BCRYPT_HASH_HANDLE h=0;PUCHAR obj=0;DWORD os=0,res=0;
    unsigned char buf[16384],digest[32];int ok=0;
    if(BCryptOpenAlgorithmProvider(&a,BCRYPT_SHA256_ALGORITHM,0,0)<0)goto done;
    if(BCryptGetProperty(a,BCRYPT_OBJECT_LENGTH,(PUCHAR)&os,sizeof(os),&res,0)<0||!os||os>65536)goto done;
    obj=HeapAlloc(GetProcessHeap(),0,os);if(!obj)goto done;
    if(BCryptCreateHash(a,&h,obj,os,0,0,0)<0)goto done;
    for(;;){
        DWORD got=0;if(!ReadFile(f,buf,sizeof(buf),&got,0))goto done;
        if(!got)break;
        if(BCryptHashData(h,buf,got,0)<0)goto done;
    }
    if(BCryptFinishHash(h,digest,sizeof(digest),0)>=0&&!memcmp(digest,weather_host_sha256,32))ok=1;
done:
    if(h)BCryptDestroyHash(h);if(obj)HeapFree(GetProcessHeap(),0,obj);
    if(a)BCryptCloseAlgorithmProvider(a,0);CloseHandle(f);return ok;
}
#include "hook_sites.h"
#include "visual_filters.h"
#include "fog_runtime94.h"
#include "oblivion_bootstrap.h"

static int resolve_osg(void) {
    HMODULE osg=GetModuleHandleW(L"osg.dll");if(!osg)return 0;
#define RESOLVE(dst,name) do{FARPROC p=GetProcAddress(osg,name);memcpy(&(dst),&p,sizeof(dst));if(!(dst))return 0;}while(0)
    RESOLVE(gProgramCtor,"??0Program@osg@@QEAA@XZ");
    RESOLVE(gShaderCtor,"??0Shader@osg@@QEAA@W4Type@01@@Z");
    RESOLVE(gUniformCtorVec453,"??0Uniform@osg@@QEAA@PEBDAEBVVec4f@1@@Z");
    RESOLVE(gUniformSetVec453,"?set@Uniform@osg@@QEAA_NAEBVVec4f@2@@Z");
    RESOLVE(gCameraInverse53,"?getInverseViewMatrix@Camera@osg@@QEBA?AVMatrixd@2@XZ");
    RESOLVE(gSetNodeMask53,"?setNodeMask@Node@osg@@QEAAXI@Z");
    RESOLVE(gDataVariance53,"?setDataVariance@Object@osg@@QEAAXW4DataVariance@12@@Z");
    RESOLVE(gSetSource,"?setShaderSource@Shader@osg@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z");
    RESOLVE(gRef,"?ref@Referenced@osg@@QEBAHXZ");
    RESOLVE(gUnref,"?unref@Referenced@osg@@QEBAHXZ");
    RESOLVE(gGetState,"?getStateSet@Node@osg@@QEAAPEAVStateSet@2@XZ");
    RESOLVE(gGetOrCreateState,"?getOrCreateStateSet@Node@osg@@QEAAPEAVStateSet@2@XZ");
    RESOLVE(gAddShader,"?addShader@Program@osg@@QEAA_NPEAVShader@2@@Z");
    RESOLVE(gSetAttr,"?setAttributeAndModes@StateSet@osg@@QEAAXPEAVStateAttribute@2@I@Z");
    RESOLVE(gAddUniform,"?addUniform@StateSet@osg@@QEAAXPEAVUniform@2@I@Z");
    RESOLVE(gGetAttr,"?getAttribute@StateSet@osg@@QEAAPEAVStateAttribute@2@W4Type@32@I@Z");
    RESOLVE(gRemoveAttr,"?removeAttribute@StateSet@osg@@QEAAXW4Type@StateAttribute@2@I@Z");
    RESOLVE(gRemoveUniform,"?removeUniform@StateSet@osg@@QEAAXPEAVUniform@2@@Z");
    RESOLVE(gGetType,"?getType@Program@osg@@UEBA?AW4Type@StateAttribute@2@XZ");
    RESOLVE(gSetName,"?setName@Object@osg@@QEAAXPEBD@Z");
#undef RESOLVE
    /* Diagnostic/repair APIs are optional as one set; absence must never
     * disable the independent cloud attachment/recovery path. */
#define OPTIONAL(dst,name) do{FARPROC p=GetProcAddress(osg,name);memcpy(&(dst),&p,sizeof(dst));}while(0)
    OPTIONAL(gGetUniform,"?getUniform@StateSet@osg@@QEAAPEAVUniform@2@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z");
    OPTIONAL(gGroupAsGroup,"?asGroup@Group@osg@@UEAAPEAV12@XZ");
    OPTIONAL(gNumChildren,"?getNumChildren@Group@osg@@UEBAIXZ");
    OPTIONAL(gChild,"?getChild@Group@osg@@QEAAPEAVNode@2@I@Z");
    OPTIONAL(gGetAttrPair,"?getAttributePair@StateSet@osg@@QEAAPEAU?$pair@V?$ref_ptr@VStateAttribute@osg@@@osg@@I@std@@W4Type@StateAttribute@2@I@Z");
#undef OPTIONAL
    /* Optional inline API export: if absent, report a protected child but do
     * not guess whether its Program is empty or overwrite a custom shader. */
    FARPROC count=GetProcAddress(osg,"?getNumShaders@Program@osg@@QEBAIXZ");
    memcpy(&gNumShaders,&count,sizeof(gNumShaders));
    gNew=(NewFn)(gHost+WEATHER_OPERATOR_NEW_RVA);return 1;
}
#include "sky_scene129.h"
#include "volume_runtime53.h"

static void *make_shader(unsigned type,const char *source) {
    void *s=gNew(WEATHER_SHADER_SIZE);if(!s)return 0;
    gShaderCtor(s,type);gRef(s);
    gSetName(s,type==0x8b31u?"BTW Weather vertex 1.2.1 / RC12.55":"BTW Weather fragment 1.2.1 / RC12.55");
    /* Borrowed const MSVC string. The native setter copies source using
     * its own CRT. Never run a native destructor on this borrowed value. */
    NativeString str={0};str.ptr=source;str.size=strlen(source);str.capacity=str.size;
    gSetSource(s,&str);return s;
}
#include "cloud_audit51.h"
#include "vapour_runtime58.h"
#include "watch_sky63.h"
static int make_program(void) {
    if(gProgram)return 1;
    if(gAttemptedProgram)return 0;gAttemptedProgram=1;
    void *p=gNew(WEATHER_PROGRAM_SIZE);if(!p)return 0;
    gProgramCtor(p);gRef(p);gSetName(p,"BTW Weather Native 1.2.1 / RC12.55");
    void *vs=make_shader(0x8b31u,gVertex);
    void *fs=make_shader(0x8b30u,gFragment);
    int ok=vs&&fs&&gAddShader(p,vs)&&gAddShader(p,fs);
    if(vs)gUnref(vs);if(fs)gUnref(fs);
    if(!ok){gUnref(p);return 0;}
    for(unsigned i=0;i<BTW_VOLUME_UNIFORMS53;++i){
        void *u=gNew(WEATHER_UNIFORM_SIZE);
        if(!u){for(unsigned j=0;j<i;++j){gUnref(gVolumeUniforms53[j]);gVolumeUniforms53[j]=0;}gUnref(p);return 0;}
        const float zero[4]={0,0,0,0};gUniformCtorVec453(u,volume_uniform_names53[i],zero);gRef(u);
        gDataVariance53(u,0); /* DYNAMIC: update before threaded cull/draw. */
        gVolumeUniforms53[i]=u;
    }
    gProgramType=gGetType(p);gSampler=gVolumeUniforms53[0];gProgram=p;volume_push53();return 1;
}
static void cloud_restore_masks51(void);
static void *cloud_sampler51(void *state){return volume_get_uniform53(state,0u);}
static void detach_node(void) {
    volume_restore_secondary53();
    if(!gNode)return;
    /* Native StateSetUpdater can swap to a shallow copy. Roll back the
     * retained state and any of our objects inherited by the active copy. */
    void *state=gAttachedState;
    void *active=gGetState(gNode);
    if(active&&active!=state){
        if(gGetUniform)volume_unbind53(active);
        if(gGetAttr(active,gProgramType,0)==gProgram){
            const CloudMask51 *mask=0;
            for(unsigned i=0;i<gCloudMaskCount51;++i){
                if(gCloudMasks51[i].state==state)mask=gCloudMasks51+i;
                if(gCloudMasks51[i].state==active){mask=gCloudMasks51+i;break;}
            }
            if(mask)gSetAttr(active,mask->oldProgram,mask->mode);
            else gRemoveAttr(active,gProgramType,0);
        }
    }
    if(state)volume_unbind53(state);
    cloud_restore_masks51();
    if(state&&gGetAttr(state,gProgramType,0)==gProgram){
        gRemoveAttr(state,gProgramType,0);
    }
    if(state)gUnref(state);
    gUnref(gNode);gNode=0;gAttachedState=0;gCloudUpdates=0;
    gStatus&=~BTW_WEATHER_STATUS_ATTACHED;
}
static void retire_sky_scene129(void){
    for(unsigned i=0;i<2u;++i){sky_clear63(i);vapour_clear_slot61(i);}
    detach_node();memset(&gVolumeMotion53,0,sizeof(gVolumeMotion53));
    gVolumeValid53=gVolumePushedValid53=0;gVolumeSkyOwner53=gVolumeResultOwner53=0;
    memset(gSkyRetry63,0,sizeof(gSkyRetry63));memset(gVapourRetry61,0,sizeof(gVapourRetry61));
    gStatus&=~BTW_WEATHER_STATUS_ATTACHED;
}
static void reject_sky_frame207(void *sky,const void *result){
    if(!volume_rendering53(sky,result)){
        retire_sky_scene129();
        return;
    }
    /* An incomplete snapshot in a live scene only suspends its layers. */
    sky_suspend63();vapour_suspend61();detach_node();gVolumeValid53=0;
}
static void weather_hook(void *self,const void *result) {
    uintptr_t caller=(uintptr_t)__builtin_return_address(0);
    gOriginal(self,result);
    if(GetCurrentThreadId()!=gMainThread){refuse("REFUSED: weather update outside main thread.");return;}
    if(caller==(uintptr_t)(gHost+WEATHER_NATIVE_CALLER53)){
        if(gVolumeSkyOwner53&&(gVolumeSkyOwner53!=self||gVolumeResultOwner53!=result))retire_sky_scene129();
        VolumeNative53 snapshot;
        if(!volume_snapshot53(self,result,caller,&snapshot)){
            if(!gLoggedInvalid58||GetTickCount64()-gLastInvalidLog61>5000u){gLoggedInvalid58=1;gLastInvalidLog61=GetTickCount64();log_line("WEATHER60: native snapshot validation failed; custom clouds hidden, native weather retained.");}
            reject_sky_frame207(self,result);return;
        }
        if(snapshot.current!=gLoggedCurrent58||snapshot.next!=gLoggedNext58){
            char state[160];_snprintf(state,sizeof(state),"WEATHER60: native current=%d next=%d blendPercent=%d windPercent=%d cloudSpeedPercent=%d.",
                snapshot.current,snapshot.next,(int)(snapshot.blend*100.f),(int)(snapshot.wind*100.f),(int)(snapshot.cloudSpeed*100.f));
            log_line(state);gLoggedCurrent58=snapshot.current;gLoggedNext58=snapshot.next;
        }
        gVolumeNative53=snapshot;gVolumeValid53=1;gVolumeSkyOwner53=self;gVolumeResultOwner53=(void *)result;
    }
    if(!gVolumeValid53||gVolumeSkyOwner53!=self)return;
    sky_after_weather63(self,&gVolumeNative53);
    if(gNoCloudVolumes94){vapour_shutdown58();detach_node();return;}
    vapour_after_weather58(self,&gVolumeNative53);
    if(gVapourEnabled58||gVolumeNative53.underwater){detach_node();return;}
    /* Main fast path: one atomic load and pointer comparisons. */
    if(gConfig.profile<0||__atomic_load_n(&gNativeRequested,__ATOMIC_ACQUIRE)){
        if(gNode){
            if(GetCurrentThreadId()!=gMainThread)return;
            detach_node();log_line("NATIVE: cloud shader removed; original sky restored.");
        }
        return;
    }
    if(!self)return;
    if(gNode)volume_select_primary53(self);
    if(!*((unsigned char *)self+WEATHER_CREATED_OFFSET))return;
    void *node=*(void **)((unsigned char *)self+WEATHER_CLOUD_NODE_OFFSET);
    if(!node||(gStatus&(BTW_WEATHER_STATUS_CONFLICT|BTW_WEATHER_STATUS_REFUSED)))return;
    if(node==gNode){
        ++gCloudUpdates;
        /* The native engine may replace a StateSet after attachment. The old
         * pointer-only fast path then reported ATTACHED forever with no shader.
         * Check rarely, including both initial double-buffered update passes. */
        unsigned phase=gCloudUpdates&1023u;
        int early=gCloudUpdates==2u||gCloudUpdates==3u||gCloudUpdates==64u||gCloudUpdates==65u;
        if(!early&&(gCloudUpdates<1024u||phase>1u))return;
        if(GetCurrentThreadId()!=gMainThread){refuse("REFUSED: cloud state recovery is outside the engine main thread.");return;}
        void *state=gGetState(node);
        if(state==gAttachedState&&gGetAttr(state,gProgramType,0)==gProgram){
            if(!volume_uniforms_bound53(state)){
                volume_bind53(state);
                log_line("UNIFORM-RESTORED 1.2.1/RC12.55: volume uniform set was removed/replaced; restored.");
            }
            cloud_audit51(node);
            if(gCloudUpdates==64u)cloud_inputs51(result);
            return;
        }
        detach_node();
        log_line("STATE-REPLACED 1.2.1/RC12.55: cloud StateSet/program changed after attach; reattaching.");
    }
    if(!readable(self,WEATHER_SKY_MIN_SIZE)||!readable(node,sizeof(void *))){refuse("REFUSED: invalid live SkyManager/CloudNode.");return;}
    if(GetCurrentThreadId()!=gMainThread){refuse("REFUSED: weather update is outside the engine main thread.");return;}
    if(!make_program()){refuse("REFUSED: OSG program construction failed; native sky retained.");return;}
    void *state=gGetOrCreateState(node);if(!state){refuse("REFUSED: no cloud StateSet.");return;}
    void *previous=gGetAttr(state,gProgramType,0);unsigned previousMode=0;
    if(previous){
        const void *pair=gGetAttrPair?gGetAttrPair(state,gProgramType,0):0;
        if(!gNumShaders||gNumShaders(previous)!=0u||!pair||!readable(pair,12u)||*(void *const *)pair!=previous){
            gStatus|=BTW_WEATHER_STATUS_CONFLICT;log_line("CONFLICT: CloudNode has a nonempty/unknown program; existing renderer retained.");return;
        }
        previousMode=*(const unsigned *)((const unsigned char *)pair+8u);
    }
    detach_node();gRef(node);gRef(state);gNode=node;gAttachedState=state;
    if(previous&&!cloud_unmask51(state,previous,previousMode)){
        detach_node();refuse("REFUSED: cannot preserve original empty cloud Program for rollback.");return;
    }
    volume_bind53(state);if(!previous)gSetAttr(state,gProgram,7u);
    volume_select_primary53(self);
    gStatus|=BTW_WEATHER_STATUS_ATTACHED;
    log_line("ATTACHED 1.2.1/RC12.55: 3D volume Program assigned; driver compile/render is not yet confirmed. GLSL errors are in openmw.log.");
    cloud_inputs51(result);
    cloud_audit51(node);
}
/* Native OSG callback traverses then updates master view matrix. Read AFTER
 * original: after Sky/RenderingManager::update alone the camera is stale. */
static void camera_update_hook53(void *callback,void *camera,void *visitor){
    gCameraCallbackOriginal53(callback,camera,visitor);
    if(GetCurrentThreadId()!=gMainThread)return;
    void *sky=gVolumeSkyOwner53;
    if(!sky)return;
    if(!readable(sky,WEATHER_SKY_MIN_SIZE)){retire_sky_scene129();return;}
    if(*(void **)((unsigned char *)sky+8u)!=camera){
        if(!volume_rendering53(sky,gVolumeResultOwner53))retire_sky_scene129();
        return; /* A secondary camera can traverse a healthy scene. */
    }
    VolumeNative53 snapshot;
    if(!volume_snapshot53(sky,gVolumeResultOwner53,(uintptr_t)(gHost+WEATHER_NATIVE_CALLER53),&snapshot)){
        reject_sky_frame207(sky,gVolumeResultOwner53);return;
    }
    gVolumeNative53=snapshot;gVolumeValid53=1;
    sky_after_camera63(sky,&snapshot);
    if(gNoCloudVolumes94){vapour_shutdown58();detach_node();return;}
    vapour_after_camera58(sky,&snapshot);
    if(gVapourEnabled58)return;

    if(snapshot.underwater||gConfig.profile<0||__atomic_load_n(&gNativeRequested,__ATOMIC_ACQUIRE)){detach_node();return;}
    volume_push53();volume_select_primary53(sky);
}
BTW_MODULE_API unsigned BTWWeather_GetABI(void){return BTW_WEATHER_ABI;}
BTW_MODULE_API unsigned BTWWeather_GetVersion(void){return BTW_WEATHER_VERSION;}
BTW_MODULE_API unsigned BTWWeather_GetBuild(void){return BTW_WEATHER_BUILD;}
BTW_MODULE_API unsigned BTWWeather_GetFeatures(void){return gFeatures;}
BTW_MODULE_API unsigned BTWWeather_GetStatus(void){return gStatus;}
BTW_MODULE_API int BTWWeather_GetProfile(void){return gConfig.profile;}
BTW_MODULE_API void BTWWeather_RequestNative(void){
    __atomic_store_n(&gNativeRequested,1,__ATOMIC_RELEASE);gStatus|=BTW_WEATHER_STATUS_NATIVE_REQUESTED;
}
static int build_source(char *dst,size_t cap,const char *source){
    const char *body=source;while(*body&&*body!='\n')++body;if(*body)++body;
    int n=_snprintf(dst,cap,
        "#version 120\n#define BTW_STEPS %u\n#define BTW_LIGHT_STEPS %u\n#define BTW_RELIEF (%d.0/100.0)\n#define BTW_DEPTH (%d.0/100.0)\n%s",
        weather_samples(gConfig.profile),weather_light_samples(gConfig.profile),gConfig.relief,gConfig.depth,body);
    return n>0&&(size_t)n<cap;
}
BTW_MODULE_API int BTWWeather_Initialize(void) {
    if(gStatus&BTW_WEATHER_STATUS_REFUSED)return 0;
    if(gStatus&BTW_WEATHER_STATUS_READY)return 1;
    wchar_t path[MAX_PATH];DWORD n=GetModuleFileNameW(0,path,MAX_PATH);
    if(!n||n>=MAX_PATH)return 0;
    wchar_t *sep=wcsrchr(path,L'\\');if(!sep||sep-path>MAX_PATH-32)return 0;
    wcscpy(sep+1,L"BTWCore.ini");wcscpy(gLogPath,path);
    wchar_t *logSep=wcsrchr(gLogPath,L'\\');wcscpy(logSep+1,L"BTWWeather.log");
    gLogEnabled=GetPrivateProfileIntW(L"Weather",L"Log",1,path)!=0;
    gNoFogParticles94=GetPrivateProfileIntW(L"Performance",L"DisableFogParticles",1,path)!=0;
    gNoSteam94=GetPrivateProfileIntW(L"Performance",L"DisableSteamParticles",0,path)!=0;
    gNoCloudVolumes94=GetPrivateProfileIntW(L"Performance",L"DisableVolumetricClouds",0,path)!=0;
    gVapourEnabled58=GetPrivateProfileIntW(L"Weather",L"Vapourmist",1,path)!=0;
    gWatchSkies61=GetPrivateProfileIntW(L"Weather",L"WatchSkies",1,path)!=0;
    gConfig=weather_config((int)GetPrivateProfileIntW(L"Weather",L"Profile",0,path),
        (int)GetPrivateProfileIntW(L"Weather",L"ReliefPercent",60,path),
        (int)GetPrivateProfileIntW(L"Weather",L"DepthPercent",45,path));
    gVisualConfig.disableBlood=GetPrivateProfileIntW(L"WeatherEffects",L"DisableVanillaBlood",1,path)!=0;
    gVisualConfig.disableSpawnFlashes=GetPrivateProfileIntW(L"WeatherEffects",L"DisableSpawnSpellFlashes",1,path)!=0;
    gVisualConfig.disableSpellGlow=GetPrivateProfileIntW(L"WeatherEffects",L"DisableSpellGlow",1,path)!=0;
    oblivion_bootstrap_prepare(path);
    if(gConfig.profile==-1&&!gVisualConfig.disableBlood&&
       !gVisualConfig.disableSpawnFlashes&&!gVisualConfig.disableSpellGlow&&
       !gNoFogParticles94&&!gNoSteam94) {
        gStatus=BTW_WEATHER_STATUS_READY|BTW_WEATHER_STATUS_DISABLED;
        log_line("DISABLED: native sky, visual filters off; Weather has no render hooks.");return 1;
    }
    gHost=(unsigned char *)GetModuleHandleW(0);
    if(!gHost||!host_hash())return refuse("REFUSED: unsupported EXE SHA-256; native sky retained.");
    if(gConfig.profile>=0) {
        if(!readable(gHost+WEATHER_SET_WEATHER_RVA,WEATHER_STOLEN)||
           memcmp(gHost+WEATHER_SET_WEATHER_RVA,weather_set_weather_prologue,WEATHER_STOLEN)||
           !readable(gHost+WEATHER_CAMERA_CALLBACK_RVA53,WEATHER_CAMERA_CALLBACK_STOLEN53)||
           memcmp(gHost+WEATHER_CAMERA_CALLBACK_RVA53,weather_camera_callback_prologue53,WEATHER_CAMERA_CALLBACK_STOLEN53)||
           memcmp(gHost+WEATHER_OPERATOR_NEW_RVA,weather_new_prologue,sizeof(weather_new_prologue)))
            return refuse("REFUSED: live native cloud function signature mismatch.");
        if(!resolve_osg())return refuse("REFUSED: required native osg.dll exports unavailable.");
        (void)weather_water_resolve207();
        if(gConfig.profile>=0&&(!build_source(gVertex,sizeof(gVertex),weather_vertex)||!build_source(gFragment,sizeof(gFragment),weather_fragment)))
            return refuse("REFUSED: shader source exceeds fixed buffer.");
    }
    gSiteCount=visual_sites(gSites);
    unsigned fogCount94=fog_prepare94(gSites+gSiteCount);
    if((gNoFogParticles94||gNoSteam94)&&fogCount94!=18u)return refuse("REFUSED: atmospheric mesh instance signature changed; native loader retained.");
    gSiteCount+=fogCount94;
    if(!sites_build())return refuse("REFUSED: visual callsite changed or no near relay memory; native functions retained.");
    gStatus|=BTW_WEATHER_STATUS_READY;
    char line[280];_snprintf(line,sizeof(line),
        "READY 1.3.7/RC12.66: profile=%d, primaryMarch<=%u, noBlood=%d, noSpawnFlash=%d, noSpellGlow=%d, sites=%u, packets=0.",
        gConfig.profile,weather_samples(gConfig.profile),
        gVisualConfig.disableBlood,gVisualConfig.disableSpawnFlashes,gVisualConfig.disableSpellGlow,gSiteCount);log_line(line);
    return 1;
}
#include "cloud_unwind53.h"
static uintptr_t cloud_jump_target53(const unsigned char *p){uintptr_t target=0;memcpy(&target,p+6,8u);return target;}
static void cloud_entry_jump53(unsigned char *target,unsigned stolen,const void *hook){
    unsigned char jump[16]={0xff,0x25,0,0,0,0};memcpy(jump+6,&hook,8u);
    if(stolen>14u)jump[14]=0x90;memcpy(target,jump,stolen);
}
static int activate_clouds(void){
    if(gConfig.profile<0)return 1;
    unsigned char *target=gHost+WEATHER_SET_WEATHER_RVA,*camera=gHost+WEATHER_CAMERA_CALLBACK_RVA53;
    if(memcmp(target,weather_set_weather_prologue,WEATHER_STOLEN)||
       memcmp(camera,weather_camera_callback_prologue53,WEATHER_CAMERA_CALLBACK_STOLEN53))
        return refuse("REFUSED: weather/camera callback entry changed before activation.");
    unsigned char *t=cloud_trampoline53(target,WEATHER_STOLEN);
    if(!t)return refuse("REFUSED: weather trampoline/unwind preparation failed.");
    unsigned char *c=cloud_trampoline53(camera,WEATHER_CAMERA_CALLBACK_STOLEN53);
    if(!c){if(!cloud_release_trampoline53(t))gTrampoline=t;return refuse("REFUSED: camera trampoline/unwind preparation failed.");}
    DWORD oldWeather=0,oldCamera=0,tmp=0;
    if(!VirtualProtect(target,WEATHER_STOLEN,PAGE_EXECUTE_READWRITE,&oldWeather))goto prepare_failed;
    if(!VirtualProtect(camera,WEATHER_CAMERA_CALLBACK_STOLEN53,PAGE_EXECUTE_READWRITE,&oldCamera)){
        VirtualProtect(target,WEATHER_STOLEN,oldWeather,&tmp);goto prepare_failed;
    }
    gMainThread=GetCurrentThreadId();gTrampoline=t;gOriginal=(WeatherFn)t;
    gCameraCallbackTrampoline53=c;gCameraCallbackOriginal53=(CameraCallbackFn53)c;
    cloud_entry_jump53(target,WEATHER_STOLEN,(const void *)weather_hook);
    cloud_entry_jump53(camera,WEATHER_CAMERA_CALLBACK_STOLEN53,(const void *)camera_update_hook53);
    gCloudHooked=gCameraCallbackHooked53=1;
    int okWeather=VirtualProtect(target,WEATHER_STOLEN,oldWeather,&tmp);
    int okCamera=VirtualProtect(camera,WEATHER_CAMERA_CALLBACK_STOLEN53,oldCamera,&tmp);
    FlushInstructionCache(GetCurrentProcess(),target,WEATHER_STOLEN);
    FlushInstructionCache(GetCurrentProcess(),camera,WEATHER_CAMERA_CALLBACK_STOLEN53);
    if(!okWeather||!okCamera)return refuse("REFUSED: entry protection restore failed; registered hooks retained for safe shutdown.");
    log_line("HOOKED 1.2.1/RC12.55: native weather plus AFTER master camera callback; dynamic partial-frame unwind registered.");return 1;
prepare_failed:
    if(!cloud_release_trampoline53(t))gTrampoline=t;
    if(!cloud_release_trampoline53(c))gCameraCallbackTrampoline53=c;
    return refuse("REFUSED: weather/camera pre-patch protection failed; native entries unchanged.");
}
BTW_MODULE_API int BTWWeather_Activate(void) {
    if(gStatus&BTW_WEATHER_STATUS_DISABLED){
        if(gMainThread&&gMainThread!=GetCurrentThreadId())return 0;
        gMainThread=GetCurrentThreadId();oblivion_bootstrap_activate();return 1;
    }
    if(gStatus&BTW_WEATHER_STATUS_HOOKED)return GetCurrentThreadId()==gMainThread;
    if(!(gStatus&BTW_WEATHER_STATUS_READY)||(gStatus&BTW_WEATHER_STATUS_REFUSED))return 0;
    gMainThread=GetCurrentThreadId();
    oblivion_bootstrap_activate();
    if(!sites_install())return refuse("REFUSED: local redirects changed/protection failed; rollback requested, DLL retained.");
    if(!activate_clouds()) {sites_restore();return 0;}
    if(gConfig.profile>=0&&!gNoCloudVolumes94)gFeatures|=BTW_WEATHER_FEATURE_CLOUDS;
    if(gNoFogParticles94)gFeatures|=BTW_WEATHER_FEATURE_NO_FOG_PARTICLES94;

    if(gVisualConfig.disableBlood)gFeatures|=BTW_WEATHER_FEATURE_NO_BLOOD;
    if(gVisualConfig.disableSpawnFlashes)gFeatures|=BTW_WEATHER_FEATURE_NO_SPAWN_FLASHES;
    if(gVisualConfig.disableSpellGlow)gFeatures|=BTW_WEATHER_FEATURE_NO_SPELL_GLOW;
    gStatus|=BTW_WEATHER_STATUS_HOOKED;
    log_line("ACTIVE 1.3.7/RC12.66: local weather hooks installed; visible shader rendering requires a cloud draw.");return 1;
}
BTW_MODULE_API void BTWWeather_Shutdown(void) {
    if(gMainThread&&GetCurrentThreadId()!=gMainThread)return;
    if(!oblivion_bootstrap_shutdown()){log_line("SHUTDOWN: standalone Oblivion still owns hooks; DLL must remain loaded.");return;}
    if(!sites_owned()){log_line("SHUTDOWN: local redirect ownership changed; DLL must remain loaded.");return;}
    unsigned char *target=gHost?gHost+WEATHER_SET_WEATHER_RVA:0;
    unsigned char *camera=gHost?gHost+WEATHER_CAMERA_CALLBACK_RVA53:0;
    if((gCloudHooked&&(target[0]!=0xff||target[1]!=0x25||cloud_jump_target53(target)!=(uintptr_t)weather_hook))||
       (gCameraCallbackHooked53&&(camera[0]!=0xff||camera[1]!=0x25||cloud_jump_target53(camera)!=(uintptr_t)camera_update_hook53))){
        log_line("SHUTDOWN: weather/camera hook ownership changed; DLL must remain loaded.");return;
    }
    if(gCloudHooked){DWORD old=0,tmp=0;if(!VirtualProtect(target,WEATHER_STOLEN,PAGE_EXECUTE_READWRITE,&old))return;
        memcpy(target,weather_set_weather_prologue,WEATHER_STOLEN);VirtualProtect(target,WEATHER_STOLEN,old,&tmp);
        FlushInstructionCache(GetCurrentProcess(),target,WEATHER_STOLEN);gCloudHooked=0;}
    if(gCameraCallbackHooked53){DWORD old=0,tmp=0;if(!VirtualProtect(camera,WEATHER_CAMERA_CALLBACK_STOLEN53,PAGE_EXECUTE_READWRITE,&old))return;
        memcpy(camera,weather_camera_callback_prologue53,WEATHER_CAMERA_CALLBACK_STOLEN53);VirtualProtect(camera,WEATHER_CAMERA_CALLBACK_STOLEN53,old,&tmp);
        FlushInstructionCache(GetCurrentProcess(),camera,WEATHER_CAMERA_CALLBACK_STOLEN53);gCameraCallbackHooked53=0;}
    if(gTrampoline){if(!cloud_release_trampoline53(gTrampoline))return;gTrampoline=0;gOriginal=0;}
    if(gCameraCallbackTrampoline53){if(!cloud_release_trampoline53(gCameraCallbackTrampoline53))return;gCameraCallbackTrampoline53=0;gCameraCallbackOriginal53=0;}
    if(!sites_restore()){log_line("SHUTDOWN: local redirects could not be restored; DLL must remain loaded.");return;}
    sky_shutdown63();vapour_shutdown58();if(gVapourProgram58){gUnref(gVapourProgram58);gVapourProgram58=0;}detach_node();if(gProgram)gUnref(gProgram);
    if(gVolumeUniforms53[0]){for(unsigned i=0;i<BTW_VOLUME_UNIFORMS53;++i){gUnref(gVolumeUniforms53[i]);gVolumeUniforms53[i]=0;}}
    else if(gSampler)gUnref(gSampler);
    memset(&gVolumeMotion53,0,sizeof(gVolumeMotion53));gVolumeValid53=gVolumePushedValid53=0;gVolumeSkyOwner53=gVolumeResultOwner53=0;
    sites_release();gVisualSnapshotDepth=0;
    gProgram=gSampler=gTrampoline=0;gOriginal=0;gStatus=0;gFeatures=0;gAttemptedProgram=0;gMainThread=0;
    __atomic_store_n(&gNativeRequested,0,__ATOMIC_RELEASE);
}
#ifndef BTW_WEATHER_EMBEDDED
BOOL WINAPI DllMain(HINSTANCE self,DWORD reason,LPVOID reserved){
    (void)reserved;if(reason==DLL_PROCESS_ATTACH)DisableThreadLibraryCalls(self);return TRUE;
}

#endif
