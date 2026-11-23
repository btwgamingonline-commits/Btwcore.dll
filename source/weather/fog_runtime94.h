#ifndef BTW_FOG_RUNTIME94_H
#define BTW_FOG_RUNTIME94_H
#include "fog_policy94.h"
/* Call-site redirects preserve SceneManager entry bytes, NIF cache ownership,
 * MSVC hidden ref_ptr return buffer, and all other mods' instance requests.
 * No per-frame scene traversal, no shader discard, no retained node pointers. */
static int gNoFogParticles94=1,gNoSteam94,gNoCloudVolumes94;
typedef void *(*FogInstance94)(void *,void **,const NativeString *);
typedef void *(*FogTemplate94)(void *,void **,const NativeString *,unsigned char);
static FogInstance94 gFogInstance94;
static FogTemplate94 gFogTemplate94;
static int fog_replace94(const NativeString *name){
 /* This const std::string& is the live argument to an original
  * SceneManager call at verified sites; the original also reads its header.
  * Almost all paths miss the exact length set before any heap read/query. */
 if(!name||name->size>name->capacity||!fog_candidate129(name->size,gNoFogParticles94,gNoSteam94))return 0;
 const char *s=name->capacity>15u?name->ptr:(const char *)name;
 if(name->capacity>15u&&!readable(s,name->size+1u))return 0;
 return fog_match94(s,name->size,gNoFogParticles94,gNoSteam94);
}
static NativeString fog_name94(void){
 NativeString empty={0};empty.ptr=fog_empty94;empty.size=sizeof(fog_empty94)-1u;empty.capacity=empty.size;return empty;
}
static void *fog_instance94(void *scene,void **result,const NativeString *name){
 NativeString empty;if(fog_replace94(name)){empty=fog_name94();name=&empty;}
 return gFogInstance94(scene,result,name);
}
static void *fog_template94(void *scene,void **result,const NativeString *name,unsigned char compile){
 NativeString empty;if(fog_replace94(name)){empty=fog_name94();name=&empty;}
 return gFogTemplate94(scene,result,name,compile);
}
static unsigned fog_prepare94(WeatherSite *sites){
 if(!gNoFogParticles94&&!gNoSteam94)return 0;
 static const unsigned char instance[]={0x40,0x55,0x56,0x57,0x48,0x81,0xec,0x80,0x00,0x00,0x00};
 /* Entry verified separately from all eight E8 sites; no entry detour. */
 static const unsigned char templ[]={0x44,0x88,0x4c,0x24,0x20,0x48,0x89,0x54,0x24,0x10,0x53,0x56,0x57,0x41,0x54};
 if(!readable(gHost+0x4e0310u,sizeof(instance))||memcmp(gHost+0x4e0310u,instance,sizeof(instance))||
    !readable(gHost+0x4e0860u,sizeof(templ))||memcmp(gHost+0x4e0860u,templ,sizeof(templ)))return 0;
 gFogInstance94=(FogInstance94)(gHost+0x4e0310u);
 gFogTemplate94=(FogTemplate94)(gHost+0x4e0860u);
 unsigned count=sizeof(fog_sites94)/sizeof(*fog_sites94);
 for(unsigned i=0;i<count;++i)
  site_prepare(sites+i,fog_sites94[i],0x4e0310u,0xe8u,(void*)fog_instance94);
 for(unsigned i=0;i<sizeof(fog_template_sites94)/sizeof(*fog_template_sites94);++i)
  site_prepare(sites+count+i,fog_template_sites94[i],0x4e0860u,0xe8u,(void*)fog_template94);
 return count+sizeof(fog_template_sites94)/sizeof(*fog_template_sites94);
}
#endif
