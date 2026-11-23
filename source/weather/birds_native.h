#ifndef BTW_WEATHER_BIRDS_NATIVE_H
#define BTW_WEATHER_BIRDS_NATIVE_H
#include "birds_policy.h"
typedef struct {void *ref,*cell,*container;} BirdsPtr;
typedef struct {float x,y,z;} BirdsVec;
typedef void (*BirdsMoveFn)(void *,const BirdsPtr *,const BirdsVec *);
typedef float (*BirdsRayFn)(void *,const BirdsVec *,const BirdsVec *,float,unsigned char);
static BirdsConfig gBirdsConfig;
static BirdsState gBirds;
#include "birds_abi55.h"
static void *birds_world(void) {
    void *env=((void *(*)(void))(gHost+0x3c87c0u))();
    if(!env)return 0;
    void *world=*(void **)env;
    return world&&*(void **)world==gHost+0x7b7268u?world:0;
}
static float birds_native_sample(void *context,float x,float y,float z,float height) {
    (void)context;void *world=birds_world();if(!world)return height;
    BirdsVec start={x,y,z},down={0,0,-1};
    return ((BirdsRayFn)(gHost+0x269030u))(world,&start,&down,height,0);
}
static void birds_move_hook(void *renderer,const BirdsPtr *ptr,const BirdsVec *pos) {
    BirdsMoveFn original=(BirdsMoveFn)(gHost+0x3f250u);
    if(!gBirdsConfig.enabled||!ptr||!ptr->ref||!pos) {original(renderer,ptr,pos);return;}
    /* ptr is native-owned and valid for this exact call. getRefData().baseNode
     * is LiveCellRef+0x188; CellRef.refId is +0x28, verified in supplied host. */
    const NativeString *id=(const NativeString *)((unsigned char *)ptr->ref+0x28u);
    const char *data=id->capacity<16?(const char *)id:id->ptr;
    unsigned hash=id->size<=191?birds_record(data,(unsigned)id->size):0;
    if(!hash) {original(renderer,ptr,pos);return;}
    void *node=*(void **)((unsigned char *)ptr->ref+0x188u);
    if(!node) {original(renderer,ptr,pos);return;}
    BirdClock now=GetTickCount64();BirdState *b=birds_slot(&gBirds,ptr->ref,node,hash,now);
    if(!b) {original(renderer,ptr,pos);return;}
    BirdsVec renderPos=*pos;
    renderPos.z=birds_move(&gBirds,&gBirdsConfig,b,now,pos->x,pos->y,pos->z,birds_native_sample,0);
    original(renderer,ptr,&renderPos);
}
static unsigned birds_sites(WeatherSite *out) {
    if(!gBirdsConfig.enabled||!gBirdsBridgeReady55)return 0;
    site_prepare(out,0x28091du,0x3f250u,0xe8,(void *)birds_move_hook);return 1;
}
#endif
