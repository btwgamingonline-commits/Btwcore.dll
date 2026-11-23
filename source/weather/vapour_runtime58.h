#ifndef BTW_VAPOUR_RUNTIME58_H
#define BTW_VAPOUR_RUNTIME58_H
/* Native TES3 NIF instances: two bounded cloud clusters during crossfade.
 * The native WeatherManager remains authoritative for all ten weather IDs,
 * precipitation, sky, sun, fog and transition. Nothing forces a weather ID. */
#include "watch_skies61.h"
#include "../bridge/osg_copyop62.h"
static int gVapourEnabled58,gWatchSkies61=1;
static void *gVapourProgram58,*gVapourBindingRoot61;
static BtwOsgClone62 gVapourClone61;
static void (*gVapourSetState61)(void*,void*);
static ULONGLONG gVapourRetry61[10];
static const NativeString *(*gVapourName60)(const void *);
static void (*gVapourCull58)(void *,unsigned char);
static struct {void *root,*parent,*sky,*uniform,*sunUniform;int weather;SkyFrame129 frame;} gVapour58[2];
static const char vapour_vertex58[]=
 "#version 120\nvarying vec4 vapourColour;varying vec2 vapourUV;varying vec3 vapourRay;void main(){"
 "vapourColour=gl_Color;vapourUV=gl_MultiTexCoord0.xy;vapourRay=(gl_ModelViewMatrix*gl_Vertex).xyz;gl_Position=ftransform();"
 "gl_Position.z=gl_Position.w*0.99999;}\n";
static const char vapour_fragment58[]=
 "#version 120\nuniform sampler2D diffuseMap;uniform vec4 btwVapourTint;uniform vec4 btwVapourSun;"
 "varying vec4 vapourColour;varying vec2 vapourUV;varying vec3 vapourRay;void main(){"
 "vec4 t=texture2D(diffuseMap,vapourUV);"
 "float edge=smoothstep(0.0,0.045,vapourUV.x)*smoothstep(0.0,0.045,vapourUV.y)"
 "*smoothstep(0.0,0.045,1.0-vapourUV.x)*smoothstep(0.0,0.045,1.0-vapourUV.y);"
 "float sd=max(0.0,dot(normalize(vapourRay),btwVapourSun.xyz));float s2=sd*sd;float s4=s2*s2;float halo=s4*s4*s4;\n"
 "vec3 lit=t.rgb*btwVapourTint.rgb*(0.86+0.14*vapourUV.y);lit+=t.rgb*halo*btwVapourSun.w;\n"
 "gl_FragColor=vec4(lit,t.a*vapourColour.a*btwVapourTint.a*edge);}\n";
static void vapour_clear_slot61(unsigned i){
 if(gVapour58[i].root){if(gVapour58[i].parent)gFlockRemove55(gVapour58[i].parent,gVapour58[i].root);gUnref(gVapour58[i].root);}
 if(gVapour58[i].parent)gUnref(gVapour58[i].parent);
 if(gVapour58[i].uniform)gUnref(gVapour58[i].uniform);
 if(gVapour58[i].sunUniform)gUnref(gVapour58[i].sunUniform);
 memset(&gVapour58[i],0,sizeof(gVapour58[i]));gVapour58[i].weather=-1;
}
static void vapour_shutdown58(void){
 if(!gNode)gStatus&=~BTW_WEATHER_STATUS_ATTACHED;
 for(unsigned i=0;i<2u;i++)vapour_clear_slot61(i);
}
static void vapour_suspend61(void){
 for(unsigned i=0;i<2u;i++)weather_mask129(&gVapour58[i].frame,gVapour58[i].root,0u);
}
static int vapour_program58(void){
 if(gVapourProgram58)return 1;
 if(!weather_scene_resolve129())return 0;
 HMODULE osg=GetModuleHandleW(L"osg.dll");if(!btw_copyop_resolve62(osg)){log_line("WEATHER62: native osg::CopyOp constructor/destructor unavailable; no unsafe clone attempted.");return 0;}
 FARPROC nameFn=GetProcAddress(osg,"?getName@Object@osg@@QEBAAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@XZ");
 memcpy(&gVapourName60,&nameFn,sizeof(nameFn));if(!gVapourName60)return 0;
 FARPROC clone=GetProcAddress(osg,"?clone@StateSet@osg@@UEBAPEAVObject@2@AEBVCopyOp@2@@Z");
 memcpy(&gVapourClone61,&clone,sizeof(clone));
 FARPROC set=GetProcAddress(osg,"?setStateSet@Node@osg@@QEAAXPEAVStateSet@2@@Z");
 memcpy(&gVapourSetState61,&set,sizeof(set));if(!gVapourClone61||!gVapourSetState61)return 0;
 FARPROC f=GetProcAddress(osg,"?setCullingActive@Node@osg@@QEAAX_N@Z");
 memcpy(&gVapourCull58,&f,sizeof(f));if(!gVapourCull58)return 0;
 void *p=gNew(WEATHER_PROGRAM_SIZE);if(!p)return 0;
 gProgramCtor(p);gRef(p);
 void *vs=make_shader(0x8b31u,vapour_vertex58),*fs=make_shader(0x8b30u,vapour_fragment58);
 int ok=vs&&fs&&gAddShader(p,vs)&&gAddShader(p,fs);
 if(vs)gUnref(vs);if(fs)gUnref(fs);
 if(!ok){gUnref(p);return 0;}gVapourProgram58=p;return 1;
}
#include "vapour_tree59.h"
static unsigned gVapourGroupSlot59,gVapourCards60;
static int vapour_native_model60(void *model);
static void *vapour_group59(void *node){
 if(!readable(node,sizeof(void *)))return 0;
 void **v=*(void ***)node;NodeCastFn cast=0;
 if(!readable(v,(gVapourGroupSlot59+1u)*sizeof(void *)))return 0;
 memcpy(&cast,v+gVapourGroupSlot59,sizeof(cast));return cast?cast(node):0;
}
static int vapour_state59(void *node,void *uniform){
 if(!vapour_native_model60(node))return 0;
 gVapourCull58(node,0);
 if(node==gVapourBindingRoot61){
  void *state=gGetOrCreateState(node);if(!state)return 0;
  gSetAttr(state,gVapourProgram58,7u);gAddUniform(state,uniform,7u);
  gFlockMode55(state,0x0bc0u,2u);gFlockMode55(state,0x0b44u,2u);
 }else{
  void *state=gGetState(node);
  if(state&&gGetAttr(state,36,0)){
   if(!gVapourClone61||!gVapourSetState61)return 0;
   void *own=btw_osg_clone62(gVapourClone61,state);if(!own)return 0;gRef(own);
   gRemoveAttr(own,36,0);gVapourSetState61(node,own);gUnref(own);
  }
 }
 return 1;
}
static int vapour_bind58(void *node,void *uniform,unsigned depth){
 if(depth||!gNumChildren||!gChild||!readable(node,sizeof(void *)))return 0;
 /* The PAT here is constructed by osg.dll, unlike the native sky PAT in
  * the EXE. Match the VERIFIED ABI slot, not a unique address search: MSVC
  * ICF can merge const/non-const asGroup into the same function address. */
 void **v=*(void ***)node;
 if(!readable(v,(WEATHER_AS_GROUP_SLOT+1u)*sizeof(void *)))return 0;
 NodeCastFn rootCast=0;memcpy(&rootCast,v+WEATHER_AS_GROUP_SLOT,sizeof(rootCast));
 if(rootCast==gGroupAsGroup)gVapourGroupSlot59=WEATHER_AS_GROUP_SLOT;
 else if(!cloud_group_dispatch51(node,&gVapourGroupSlot59))return 0;
 VapourTree59 api={vapour_group59,gNumChildren,gChild,vapour_state59};unsigned visited=0;gVapourCards60=0;
 gVapourBindingRoot61=node;int ok=vapour_tree59(&api,node,uniform,0,&visited);gVapourBindingRoot61=0;
 return ok&&(!gVapourName60||gVapourCards60>0);
}
static void vapour_after_camera58(void *sky,const VolumeNative53 *n);
static int vapour_native_model60(void *model){
 if(!gVapourName60)return 1; /* portable scene fixture has no native Object */
 const NativeString *name=gVapourName60(model);if(!readable(name,sizeof(*name))||name->size>4096u||name->size>name->capacity)return 0;
 const char *p=name->capacity>15u?name->ptr:(const char*)name;
 if(!readable(p,name->size+1u))return 0;
 if(name->size==16u&&!memcmp(p,"Vapourmist cloud",16u))gVapourCards60++;
 const char *bad[4]={"marker_error","error_marker","error marker","errormarker"};
 for(unsigned k=0;k<4;k++)for(size_t i=0;i<name->size;i++){
  size_t j=0;while(bad[k][j]&&i+j<name->size){char c=p[i+j];if(c>='A'&&c<='Z')c+=32;if(c!=bad[k][j])break;j++;}
  if(!bad[k][j]){log_line("VAPOUR61 ERROR: native SceneManager substituted marker_error; cloud NIF was not decoded. Install all RC61 meshes; see openmw.log.");return 0;}
 }
 return 1;
}
static int vapour_load58(unsigned slot,void *sky,int weather){
 if(weather<0||weather>9)return 0;ULONGLONG now61=GetTickCount64();
 if(gVapourRetry61[weather]&&now61<gVapourRetry61[weather])return 0;gVapourRetry61[weather]=now61+2000u;
 if(!vapour_program58())return 0;
 void *parent=*(void **)((unsigned char *)sky+0x10u),*scene=*(void **)sky;
 if(!readable(parent,0xe8u)||!readable(scene,8u))return 0;
 void *root=flock_new_pat55("BTW61 Vapourmist TES3MP cloud volume");if(!root)return 0;
 float zero[4]={0,0,0,0};void *u=gNew(WEATHER_UNIFORM_SIZE);
 if(!u){gUnref(root);return 0;}gUniformCtorVec453(u,"btwVapourTint",zero);gRef(u);gDataVariance53(u,0);
 char path[100];_snprintf(path,sizeof(path),"meshes\\btw\\weather\\vapour\\weather_%d.nif",weather);
 NativeString name=flock_string55(path);void *model=0;
 void *result=gFlockInstance55(scene,&model,&name,root);
 if(result!=&model||!model||!vapour_native_model60(model)){if(model)gUnref(model);gUnref(root);gUnref(u);return 0;}
 /* A native model instance owns its NIF material states. No ShaderVisitor
  * mutation of cached templates or other mods' cloud models is performed. */
 int ok=vapour_bind58(root,u,0);gUnref(model);
 void *state=gGetOrCreateState(root);NativeString bin=flock_string55("DepthSortedBin");
 gFlockBin55(state,10,&bin,1);gFlockMode55(state,0x0b71u,3u); /* behind world depth */
 gFlockMode55(state,0x0be2u,3u);gFlockMode55(state,0x3000u,2u);
 gSetNodeMask53(root,0u);
 if(!ok){log_line("VAPOUR61 ERROR: NIF tree binding or expected Vapourmist card tag missing; no cloud attached.");gUnref(root);gUnref(u);return 0;}
 if(!gFlockAdd55(parent,root)){gUnref(root);gUnref(u);return 0;}
 gRef(parent);gVapour58[slot].root=root;gVapour58[slot].parent=parent;gVapour58[slot].sky=sky;
 void *sun=gNew(WEATHER_UNIFORM_SIZE);if(sun){gUniformCtorVec453(sun,"btwVapourSun",zero);gRef(sun);gDataVariance53(sun,0);gAddUniform(state,sun,7u);}
 gVapour58[slot].sunUniform=sun;gVapour58[slot].uniform=u;gVapour58[slot].weather=weather;gStatus|=BTW_WEATHER_STATUS_ATTACHED;gVapourRetry61[weather]=0;
 char line[128];_snprintf(line,sizeof(line),"VAPOUR61: NIF loaded for weather=%d slot=%u; native sky/precipitation retained.",weather,slot);log_line(line);
 return 1;
}
static void vapour_after_weather58(void *sky,const VolumeNative53 *n){
 if(!gVapourEnabled58||gConfig.profile<0||__atomic_load_n(&gNativeRequested,__ATOMIC_ACQUIRE)){vapour_shutdown58();return;}
 if(!weather_sky_visible207(sky,n)){vapour_suspend61();return;}
 int next=n->next<0?n->current:n->next;
 void *parent61=*(void**)((unsigned char*)sky+0x10u);
 if(gVapour58[1].root&&gVapour58[1].sky==sky&&gVapour58[1].parent==parent61&&gVapour58[1].weather==n->current&&gVapour58[0].weather!=n->current){
  vapour_clear_slot61(0);
  gVapour58[0]=gVapour58[1];memset(&gVapour58[1],0,sizeof(gVapour58[1]));gVapour58[1].weather=-1;
 }
 for(unsigned i=0;i<2u;i++)if(gVapour58[i].root&&
  (gVapour58[i].sky!=sky||gVapour58[i].parent!=parent61||gVapour58[i].weather!=(i?next:n->current)))vapour_clear_slot61(i);
 if(!gVapour58[0].root&&!vapour_load58(0,sky,n->current))return;
 if(next!=n->current&&!gVapour58[1].root)(void)vapour_load58(1,sky,next);
 /* Publish mask/tint on the proven native weather path too. A camera owner
  * mismatch must never leave a successfully loaded cluster at mask=0 forever.
  * The AFTER-camera path refines the eye position later in the same update. */
 vapour_after_camera58(sky,n);
}
static float vapour_wrap58(float value){return value-(float)(int)(value/32768.f)*32768.f;}
static void vapour_after_camera58(void *sky,const VolumeNative53 *n){
 if(!gVapourEnabled58)return;
 if(gConfig.profile<0||__atomic_load_n(&gNativeRequested,__ATOMIC_ACQUIRE)){vapour_shutdown58();return;}
 if(!weather_sky_visible207(sky,n)){vapour_suspend61();return;}
 VolumeUniforms53 values;if(!volume_policy53(n,&gVolumeMotion53,&values))return;
 float t=n->next<0?0.f:volume_clamp53(n->blend,0.f,1.f);
 for(unsigned i=0;i<2u;i++){
  unsigned char *p=gVapour58[i].root;if(!p)continue;
  float fade=i?t:1.f-t;
  if(n->next==n->current||n->next<0)fade=i?0.f:1.f;
  int expected=i&&n->next>=0?n->next:n->current;
  unsigned mask=gVapour58[i].weather==expected&&fade>0.001f?~0u:0u;
  if(!mask){weather_mask129(&gVapour58[i].frame,p,0u);continue;}
  float tint[4];for(unsigned c=0;c<3u;c++){
   float daylight=n->ambient[c]*.75f+n->sun[c]*.55f;
   float dust=gVapour58[i].weather==6||gVapour58[i].weather==7?1.f:0.f;
   float colour=volume_clamp53(daylight,.025f,1.1f);
   tint[c]=colour*(1.f-dust*.35f)+n->fog[c]*dust*.35f;
   if(gWatchSkies61)tint[c]*=.85f+.15f*watch_sky_palette61[gVapour58[i].weather][c];
  }tint[3]=fade;weather_uniform129(&gVapour58[i].frame,0,gVapour58[i].uniform,tint);
  if(gVapour58[i].sunUniform){float sun[4]={0,0,0,0};
   for(unsigned axis=0;axis<3u;axis++)for(unsigned c=0;c<3u;c++)sun[axis]+=n->sunDir[c]*n->cameraBasis[axis*3u+c];
   float light=n->sun[0];if(n->sun[1]>light)light=n->sun[1];if(n->sun[2]>light)light=n->sun[2];
   sun[3]=gWatchSkies61?volume_clamp53(light,0.f,1.f)*watch_sky_palette61[gVapour58[i].weather][3]:0.f;
   weather_uniform129(&gVapour58[i].frame,1,gVapour58[i].sunUniform,sun);
  }
  double position[3]={vapour_wrap58(values.wind[0]-n->eye[0]),vapour_wrap58(values.wind[1]-n->eye[1]),-n->eye[2]};
  if(memcmp(p+0xf0u,position,sizeof(position))){
   memcpy(p+0xf0u,position,sizeof(position));gFlockDirtyBound55(p);
  }
  weather_mask129(&gVapour58[i].frame,p,mask);
  if(mask && gVapour58[i].weather>=0 && gVapour58[i].weather<10){
   static unsigned logged59;unsigned bit=1u<<(unsigned)gVapour58[i].weather;
   if(!(logged59&bit)){logged59|=bit;char line[160];
    _snprintf(line,sizeof(line),"VAPOUR61 VISIBLE: weather=%d slot=%u mask=ffffffff alphaPermille=%d; tree bound through virtual asGroup.",gVapour58[i].weather,i,(int)(fade*1000));log_line(line);}
  }
 }
}
#endif
