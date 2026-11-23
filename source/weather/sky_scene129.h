#ifndef BTW_WEATHER_SKY_SCENE129_H
#define BTW_WEATHER_SKY_SCENE129_H
/* Native NIF and OSG bindings shared by WatchSkies and Vapourmist. */
typedef unsigned char (*FlockChild55)(void *,void *);
typedef void (*FlockMode55)(void *,unsigned,unsigned);
typedef void (*FlockBin55)(void *,int,const NativeString *,int);
typedef void *(*FlockInstance55)(void *,void **,const NativeString *,void *);
typedef unsigned char (*FlockWater55)(void *,const float *);
static CtorFn gFlockPatCtor55;
static FlockChild55 gFlockAdd55,gFlockRemove55;
static FlockMode55 gFlockMode55;
static FlockBin55 gFlockBin55;
typedef void (*FlockDirtyFn55)(void *);
static FlockDirtyFn55 gFlockDirtyBound55;
static FlockInstance55 gFlockInstance55;
static FlockWater55 gFlockWater55;
static NativeString flock_string55(const char *text){
    NativeString s={0};s.size=strlen(text);
    if(s.size<16u){memcpy(&s,text,s.size);s.capacity=15u;}
    else{s.ptr=text;s.capacity=s.size;}return s;
}
static int weather_scene_resolved129;
static int weather_water_resolve207(void){
    static const unsigned char water[]={0xf3,0x0f,0x10,0x41,0x74,0x0f,0x2f,0x42,0x08,0x76,0x0f};
    if(gFlockWater55)return 1;
    if(!gHost||!readable(gHost+0x93c60u,sizeof(water))||memcmp(gHost+0x93c60u,water,sizeof(water)))return 0;
    gFlockWater55=(FlockWater55)(gHost+0x93c60u);
    return 1;
}
static int weather_underwater207(const void *rendering,const float eye[3]){
    if(!gFlockWater55)return 0;
    /* volume_rendering53 has validated the RenderingManager range. */
    void *water=*(void *const *)((const unsigned char *)rendering+0x98u);
    return readable(water,0x78u)&&gFlockWater55(water,eye)!=0;
}
static int weather_sky_visible207(const void *sky,const VolumeNative53 *n){
    return !n->underwater&&((const unsigned char *)sky)[0x1d0u]!=0;
}
static int weather_scene_resolve129(void){
    if(weather_scene_resolved129)return weather_scene_resolved129>0;
    weather_scene_resolved129=-1;
    static const unsigned char instance[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x54,0x24,0x10,0x57,0x48,0x83,0xec,0x30};
    if(!readable(gHost+0x4e04a0u,sizeof(instance))||memcmp(gHost+0x4e04a0u,instance,sizeof(instance))||
       !weather_water_resolve207())return 0;
    HMODULE osg=GetModuleHandleW(L"osg.dll");if(!osg)return 0;
#define SCENE_RESOLVE129(dst,name) do{FARPROC p=GetProcAddress(osg,name);memcpy(&(dst),&p,sizeof(dst));if(!(dst))return 0;}while(0)
    SCENE_RESOLVE129(gFlockPatCtor55,"??0PositionAttitudeTransform@osg@@QEAA@XZ");
    SCENE_RESOLVE129(gFlockAdd55,"?addChild@Group@osg@@UEAA_NPEAVNode@2@@Z");
    SCENE_RESOLVE129(gFlockRemove55,"?removeChild@Group@osg@@UEAA_NPEAVNode@2@@Z");
    SCENE_RESOLVE129(gFlockMode55,"?setMode@StateSet@osg@@QEAAXII@Z");
    SCENE_RESOLVE129(gFlockBin55,"?setRenderBinDetails@StateSet@osg@@QEAAXHAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@W4RenderBinMode@12@@Z");
    SCENE_RESOLVE129(gFlockDirtyBound55,"?dirtyBound@Node@osg@@QEAAXXZ");
#undef SCENE_RESOLVE129
    gFlockInstance55=(FlockInstance55)(gHost+0x4e04a0u);
    weather_scene_resolved129=1;return 1;
}
static void *flock_new_pat55(const char *name){
    void *p=gNew(0x158u);if(!p)return 0;
    gFlockPatCtor55(p);gRef(p);gSetName(p,name);gDataVariance53(p,0);return p;
}
/* Suppress repeat OSG writes from the weather and master-camera callbacks.
 * State is owned per retained node and transferred with a promoted slot. */
typedef struct {float values[3][4];unsigned mask;unsigned valid;} SkyFrame129;
static void weather_uniform129(SkyFrame129 *cache,unsigned i,void *u,const float value[4]){
    unsigned bit=1u<<i;
    if(u&&(!(cache->valid&bit)||memcmp(cache->values[i],value,16u))){
        if(gUniformSetVec453(u,value)){memcpy(cache->values[i],value,16u);cache->valid|=bit;}
    }
}
static void weather_mask129(SkyFrame129 *cache,void *root,unsigned mask){
    if(root&&(!(cache->valid&8u)||cache->mask!=mask)){
        gSetNodeMask53(root,mask);cache->mask=mask;cache->valid|=8u;
    }
}
#endif
