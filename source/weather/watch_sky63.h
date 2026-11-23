#ifndef BTW_WATCH_SKY63_H
#define BTW_WATCH_SKY63_H
#include "sky_textures63.h"
/* Native Models/skyclouds geometry/UV/horizon alpha, never a generated dome.
 * DDS carriers stay off-scene. The two owned PATs inherit the actual early sky
 * bin and camera-relative root; native cloud timer already contains weather
 * speed. See docs/WEATHER_SKY_RC12_64.txt for source and exact ABI evidence. */
static struct {void *root,*parent,*sky,*tint,*sun,*motion;int weather,variant;SkyFrame129 frame;} gSky63[2];
static void *gSkyProgram63,*gSkyBinding63;
static unsigned gSkyCards63,gSkyRandom63;
static int gSkyLast63[10]={-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
static ULONGLONG gSkyRetry63[10];
typedef NativeString *(*SkySetting64)(NativeString *,const NativeString *,const NativeString *);
typedef void (*SkyStringRelease64)(NativeString *,const char *,size_t);
static SkySetting64 gSkySetting64;
static SkyStringRelease64 gSkyStringRelease64;
static void *(*gSkyTexture64)(void *,unsigned,int);
static void (*gSkySetTexture64)(void *,unsigned,void *,unsigned);
static void *(*gSkyParent64)(void *,unsigned);
static char gSkyModel64[1024];static void *gSkyCarrierTexture64;
/* MSVC static string-return sret: output RCX, setting RDX, category R8. The
 * output is native-owned: release heap storage through the exact EXE helper,
 * including its aligned-allocation branch, never this DLL's CRT. */
static const unsigned char sky_setting_bytes64[]={0x48,0x89,0x4c,0x24,0x08,0x53,0x55,0x56,0x57,0x41,0x56,0x48,0x81,0xec,0x00,0x01,0x00,0x00};
static const unsigned char sky_release_bytes64[]={0x48,0x83,0xec,0x38,0x48,0x8b,0xc2,0x49,0x8d,0x50,0x01,0x48,0x81,0xfa,0x00,0x10,0x00,0x00,0x72,0x18,0x48,0x8b,0x48,0xf8};
static const unsigned char sky_sret_bytes64[]={0x4c,0x8d,0x44,0x24,0x48,0x48,0x8d,0x54,0x24,0x68,0x48,0x8d,0x4d,0x88,0xe8,0xf7,0xdb,0x44,0x00,0x90,0x4c,0x8b,0xcf,0x4c,0x8b,0xc0,0x48,0x8d,0x54,0x24,0x30,0x48,0x8b,0xce,0xe8,0x33,0x45,0x48,0x00};
static int sky_api64(void){
 if(gSkySetting64&&gSkyStringRelease64&&gSkyTexture64&&gSkySetTexture64&&gSkyParent64)return 1;
 if(!gHost||!readable(gHost+0x4a9b50u,sizeof(sky_setting_bytes64))||memcmp(gHost+0x4a9b50u,sky_setting_bytes64,sizeof(sky_setting_bytes64))||
    !readable(gHost+0x3ce40u,sizeof(sky_release_bytes64))||memcmp(gHost+0x3ce40u,sky_release_bytes64,sizeof(sky_release_bytes64))||
    !readable(gHost+0x5bf46u,sizeof(sky_sret_bytes64))||memcmp(gHost+0x5bf46u,sky_sret_bytes64,sizeof(sky_sret_bytes64))){
  log_line("SKY64 ERROR: native Models/skyclouds Settings/string ABI refused; native sky retained.");return 0;}
 HMODULE osg=GetModuleHandleW(L"osg.dll");if(!osg)return 0;
#define SKY_RESOLVE64(dst,name) do{FARPROC p=GetProcAddress(osg,name);memcpy(&(dst),&p,sizeof(dst));if(!(dst))return 0;}while(0)
 SKY_RESOLVE64(gSkyTexture64,"?getTextureAttribute@StateSet@osg@@QEAAPEAVStateAttribute@2@IW4Type@32@@Z");
 SKY_RESOLVE64(gSkySetTexture64,"?setTextureAttributeAndModes@StateSet@osg@@QEAAXIPEAVStateAttribute@2@I@Z");
 SKY_RESOLVE64(gSkyParent64,"?getParent@Node@osg@@QEAAPEAVGroup@2@I@Z");
#undef SKY_RESOLVE64
 gSkySetting64=(SkySetting64)(gHost+0x4a9b50u);gSkyStringRelease64=(SkyStringRelease64)(gHost+0x3ce40u);return 1;
}
static int sky_model64(void){
 if(gSkyModel64[0])return 1;if(!sky_api64())return 0;
 NativeString setting=flock_string55("skyclouds"),category=flock_string55("Models"),out={0};out.capacity=15u;
 NativeString *result=gSkySetting64(&out,&setting,&category);
 const char *p=out.capacity>15u?out.ptr:(const char*)&out;
 int ok=result==&out&&out.size>0u&&out.size<sizeof(gSkyModel64)&&out.capacity>=out.size&&readable(p,out.size+1u)&&p[out.size]==0;
 if(ok){memcpy(gSkyModel64,p,out.size+1u);for(size_t j=0;j<out.size;j++)if((unsigned char)gSkyModel64[j]<32u){ok=0;break;}}
 if(out.capacity>15u)gSkyStringRelease64(&out,out.ptr,out.capacity);
 if(!ok){gSkyModel64[0]=0;log_line("SKY64 ERROR: invalid configured Models/skyclouds path; native sky retained.");}return ok;
}
static const char sky_vertex63[]=
 "#version 120\nvarying vec2 skyUV;varying vec3 skyRay;varying float skyEdge;void main(){"
 "skyUV=gl_MultiTexCoord0.xy;skyRay=(gl_ModelViewMatrix*gl_Vertex).xyz;skyEdge=gl_Color.a;"
 "gl_Position=ftransform();gl_Position.z=gl_Position.w*0.999998;}\n";
static const char sky_fragment63[]=
 "#version 120\nuniform sampler2D diffuseMap;uniform vec4 btwSkyTint63,btwSkySun63,btwSkyMotion63;"
 "varying vec2 skyUV;varying vec3 skyRay;varying float skyEdge;void main(){"
 "vec2 uv=skyUV+btwSkyMotion63.xy;vec4 cloud=texture2D(diffuseMap,uv);"
 "float sunlight=pow(max(0.,dot(normalize(skyRay),btwSkySun63.xyz)),52.);"
 "vec3 colour=cloud.rgb*btwSkyTint63.rgb;colour+=cloud.rgb*sunlight*btwSkySun63.w*.35;"
 "gl_FragColor=vec4(colour,cloud.a*btwSkyTint63.a*skyEdge);}\n";
static void sky_clear63(unsigned i){
 if(gSky63[i].root){if(gSky63[i].parent)gFlockRemove55(gSky63[i].parent,gSky63[i].root);gUnref(gSky63[i].root);}
 if(gSky63[i].parent)gUnref(gSky63[i].parent);
 if(gSky63[i].tint)gUnref(gSky63[i].tint);if(gSky63[i].sun)gUnref(gSky63[i].sun);if(gSky63[i].motion)gUnref(gSky63[i].motion);
 memset(&gSky63[i],0,sizeof(gSky63[i]));gSky63[i].weather=-1;
}
static void sky_shutdown63(void){
 for(unsigned i=0;i<2u;i++)sky_clear63(i);if(gSkyProgram63){gUnref(gSkyProgram63);gSkyProgram63=0;}gSkyModel64[0]=0;
}
static void sky_suspend63(void){for(unsigned i=0;i<2u;i++)weather_mask129(&gSky63[i].frame,gSky63[i].root,0u);}
static int sky_program63(void){
 if(gSkyProgram63)return 1;if(!vapour_program58())return 0;
 void *p=gNew(WEATHER_PROGRAM_SIZE);if(!p)return 0;gProgramCtor(p);gRef(p);
 void *vs=make_shader(0x8b31u,sky_vertex63),*fs=make_shader(0x8b30u,sky_fragment63);
 int ok=vs&&fs&&gAddShader(p,vs)&&gAddShader(p,fs);
 if(vs)gUnref(vs);if(fs)gUnref(fs);if(!ok){gUnref(p);return 0;}gSkyProgram63=p;return 1;
}
/* SceneUtil::CopyOp shares ordinary Drawables/arrays. Do not assign StateSets,
 * alter culling, colours or UVs on native descendants. ShaderVisitor Programs
 * are ON only; this PRIVATE ROOT's OVERRIDE suppresses them without mutation. */
static int sky_bind_node63(void *node,void *tint){
 if(!vapour_native_model60(node))return 0;if(!vapour_group59(node))gSkyCards63++;
 if(node==gSkyBinding63){void *state=gGetOrCreateState(node);if(!state)return 0;
  gSetAttr(state,gSkyProgram63,7u);gAddUniform(state,tint,7u);
  gFlockMode55(state,0x0bc0u,2u);gFlockMode55(state,0x0b44u,2u);gFlockMode55(state,0x0b60u,2u);}
 return 1;
}
static int sky_carrier_node64(void *node,void *unused){
 (void)unused;if(!vapour_native_model60(node))return 0;
 void *state=gGetState(node);if(state&&!gSkyCarrierTexture64)gSkyCarrierTexture64=gSkyTexture64(state,0u,0);return 1;
}
static void *sky_parent64(void *sky){
 void *cloud=*(void**)((unsigned char*)sky+0x38u);if(!readable(cloud,0x128u)||!gSkyParent64)return 0;
 /* Native create(): mCloudNode's sole parent is mEarlyRenderBinRoot. This
  * inherits native depth-write-off/blend/fog state with no guessed object ABI. */
 return gSkyParent64(cloud,0u);
}
static void *sky_uniform63(const char *name){
 float zero[4]={0,0,0,0};void *u=gNew(WEATHER_UNIFORM_SIZE);if(!u)return 0;
 gUniformCtorVec453(u,name,zero);gRef(u);gDataVariance53(u,0);return u;
}
static int sky_load63(unsigned i,void *sky,int weather){
 if(weather<0||weather>9)return 0;ULONGLONG now=GetTickCount64();
 if(gSkyRetry63[weather]&&now<gSkyRetry63[weather])return 0;gSkyRetry63[weather]=now+5000u;
 if(!sky_program63()||!sky_model64())return 0;
 void *parent=sky_parent64(sky),*scene=*(void**)sky;if(!readable(parent,0xe8u)||!readable(scene,8u))return 0;
 if(!gSkyRandom63)gSkyRandom63=(unsigned)now|1u;gSkyRandom63=gSkyRandom63*1664525u+1013904223u;
 unsigned count=sky_counts63[weather],variant=gSkyRandom63%count;
 if(count>1u&&(int)variant==gSkyLast63[weather])variant=(variant+1u)%count;
 void *root=flock_new_pat55("BTW64 native UV Watch the Skies layer");if(!root)return 0;
 void *tint=sky_uniform63("btwSkyTint63"),*sun=sky_uniform63("btwSkySun63"),*motion=sky_uniform63("btwSkyMotion63");
 if(!tint||!sun||!motion){if(tint)gUnref(tint);if(sun)gUnref(sun);if(motion)gUnref(motion);gUnref(root);return 0;}
 char path[128];_snprintf(path,sizeof(path),"meshes\\btw\\weather\\watch_skies\\%d_%u.nif",weather,variant);
 NativeString file=flock_string55(gSkyModel64);void *model=0;void *result=gFlockInstance55(scene,&model,&file,root);
 int ok=result==&model&&model&&vapour_native_model60(model);
 if(ok){void **vt=*(void ***)root;NodeCastFn cast=0;memcpy(&cast,vt+WEATHER_AS_GROUP_SLOT,sizeof(cast));
  if(cast==gGroupAsGroup)gVapourGroupSlot59=WEATHER_AS_GROUP_SLOT;else if(!cloud_group_dispatch51(root,&gVapourGroupSlot59))ok=0;}
 if(ok){VapourTree59 api={vapour_group59,gNumChildren,gChild,sky_bind_node63};unsigned visited=0;
  gSkyBinding63=root;gSkyCards63=0;ok=vapour_tree59(&api,root,tint,0,&visited)&&gSkyCards63>0u;gSkyBinding63=0;}
 if(model)gUnref(model);
 /* Never render carrier geometry: retain only its native VFS Texture2D. */
 void *carrier=0,*texture=0;
 if(ok){carrier=flock_new_pat55("BTW64 off-scene DDS carrier");if(!carrier)ok=0;
  if(ok){file=flock_string55(path);model=0;result=gFlockInstance55(scene,&model,&file,carrier);
   ok=result==&model&&model&&vapour_native_model60(model);
   if(ok){VapourTree59 api={vapour_group59,gNumChildren,gChild,sky_carrier_node64};unsigned visited=0;
    gSkyCarrierTexture64=0;ok=vapour_tree59(&api,carrier,0,0,&visited)&&gSkyCarrierTexture64;
    if(ok){texture=gSkyCarrierTexture64;gRef(texture);}gSkyCarrierTexture64=0;}
   if(model)gUnref(model);}}
 if(carrier)gUnref(carrier);
 void *state=ok?gGetOrCreateState(root):0;if(!state)ok=0;
 if(!ok){if(texture)gUnref(texture);gUnref(root);gUnref(tint);gUnref(sun);gUnref(motion);log_line("SKY64 ERROR: native sky mesh/DDS carrier binding failed; native sky retained.");return 0;}
 gSkySetTexture64(state,0u,texture,7u);gSkySetTexture64(state,1u,texture,7u);gUnref(texture);
 gAddUniform(state,sun,7u);gAddUniform(state,motion,7u);
 /* This is a CHILD bin of native RenderBin_Sky (-1). A negative child
  * draws before its parent's atmosphere and gets painted over. Child 0
  * draws after native sky leaves, still inside Sky's pre-world bin. */
 NativeString bin=flock_string55("RenderBin");gFlockBin55(state,0,&bin,1);
 gFlockMode55(state,0x0b71u,3u);gFlockMode55(state,0x0be2u,3u);gFlockMode55(state,0x3000u,2u);gSetNodeMask53(root,0u);
 if(!gFlockAdd55(parent,root)){gUnref(root);gUnref(tint);gUnref(sun);gUnref(motion);return 0;}
 gRef(parent);gSky63[i].root=root;gSky63[i].parent=parent;gSky63[i].sky=sky;gSky63[i].tint=tint;gSky63[i].sun=sun;gSky63[i].motion=motion;
 gSky63[i].weather=weather;gSky63[i].variant=(int)variant;gSkyLast63[weather]=(int)variant;gSkyRetry63[weather]=0;
 char line[256];_snprintf(line,sizeof(line),"SKY66: weather=%d variant=%u texture=%s; child bin 0 after native atmosphere, native UV scroll.",weather,variant,sky_textures63[weather][variant]);log_line(line);return 1;
}
static void sky_after_camera63(void *sky,const VolumeNative53 *n){
 if(!gWatchSkies61)return;if(gConfig.profile<0||__atomic_load_n(&gNativeRequested,__ATOMIC_ACQUIRE)){sky_shutdown63();return;}
 if(!weather_sky_visible207(sky,n)){sky_suspend63();return;}
 float t=n->next<0?0.f:volume_clamp53(n->textureBlend,0.f,1.f);int next=n->next<0?n->current:n->next;
 void *cloud=*(void**)((unsigned char*)sky+0x38u);if(!readable(cloud,0x128u)){sky_suspend63();return;}
 for(unsigned i=0;i<2u;i++){
  if(!gSky63[i].root)continue;float fade=i?t:1.f-t;if(n->next<0||next==n->current)fade=i?0.f:1.f;
  unsigned mask=gSky63[i].weather==(i?next:n->current)&&fade>.001f?~0u:0u;
  if(!mask){weather_mask129(&gSky63[i].frame,gSky63[i].root,0u);continue;}
  float tint[4],sun[4]={0,0,0,0},motion[4]={0.f,-n->timer,0.f,0.f};
  for(unsigned c=0;c<3u;c++)tint[c]=volume_clamp53(n->ambient[c]*.8f+n->sun[c]*.5f+n->fog[c]*.15f,.025f,1.1f);tint[3]=fade;
  for(unsigned axis=0;axis<3u;axis++)for(unsigned c=0;c<3u;c++)sun[axis]+=n->sunDir[c]*n->cameraBasis[axis*3u+c];sun[3]=volume_clamp53(n->sun[0],0.f,1.f);
  weather_uniform129(&gSky63[i].frame,0,gSky63[i].tint,tint);weather_uniform129(&gSky63[i].frame,1,gSky63[i].sun,sun);weather_uniform129(&gSky63[i].frame,2,gSky63[i].motion,motion);
  /* Native SkyRoot already removes camera translation. Copy live storm
   * attitude, including return to identity; never subtract eye position. */
  unsigned char *root=gSky63[i].root;if(memcmp(root+0x108u,(unsigned char*)cloud+0x108u,32u)){
   memcpy(root+0x108u,(unsigned char*)cloud+0x108u,32u);gFlockDirtyBound55(root);}
  weather_mask129(&gSky63[i].frame,root,mask);
 }
}
static void sky_after_weather63(void *sky,const VolumeNative53 *n){
 if(!gWatchSkies61||gConfig.profile<0||__atomic_load_n(&gNativeRequested,__ATOMIC_ACQUIRE)){sky_shutdown63();return;}
 if(!weather_sky_visible207(sky,n)){sky_suspend63();return;}
 int next=n->next<0?n->current:n->next;if(!sky_program63()||!sky_model64()){sky_suspend63();return;}
 void *parent=sky_parent64(sky);if(!readable(parent,0xe8u)){sky_suspend63();return;}
 if(gSky63[1].root&&gSky63[1].sky==sky&&gSky63[1].parent==parent&&gSky63[1].weather==n->current&&gSky63[0].weather!=n->current){
  sky_clear63(0);gSky63[0]=gSky63[1];memset(&gSky63[1],0,sizeof(gSky63[1]));gSky63[1].weather=-1;}
 for(unsigned i=0;i<2u;i++)if(gSky63[i].root&&(gSky63[i].sky!=sky||gSky63[i].parent!=parent||gSky63[i].weather!=(i?next:n->current)))sky_clear63(i);
 if(!gSky63[0].root)(void)sky_load63(0,sky,n->current);if(next!=n->current&&!gSky63[1].root)(void)sky_load63(1,sky,next);
 sky_after_camera63(sky,n);
}
#endif
