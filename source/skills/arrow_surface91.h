#ifndef BTW_ARROW_SURFACE91_H
#define BTW_ARROW_SURFACE91_H
#include "arrow_shader_patch91.h"
/* Private nodes/drawables/callbacks; immutable arrays, primitives and textures
 * stay shared. No physics/world transform changes or duplicate drawing pass. */
#define ARROW_COPY91 0x1806u
#define ARROW_PROGRAMS91 24u
#define ARROW_BUDGET91 512u
static void*(*arUniformCtor91)(void*,const char*,const float*);
static unsigned char(*arUniformSet91)(void*,const float*);
static void(*arAddUniform91)(void*,void*,unsigned);
static void(*arVariance91)(void*,int);
static unsigned char(*arSetChild91)(void*,unsigned,void*);
static const float*(*arBBox91)(const void*);
static void*(*arNew91)(size_t);
static void*(*arCreateState91)(void*);
static void*arClock91;static float arTime91;static unsigned arReady91;
typedef struct{void*original,*patched;unsigned long long age;}ArrowProgram91;
static ArrowProgram91 arPrograms91[ARROW_PROGRAMS91];static unsigned long long arAge91;
#ifndef ARROW_AS_DRAWABLE91
static void*arrow_drawable91(void*n){if(!readable(n,8))return 0;void**v=*(void***)n;if(!readable(v,21u*8u)||!v[20])return 0;return ((void*(*)(void*))v[20])(n);}
#define ARROW_AS_DRAWABLE91(n) arrow_drawable91(n)
#endif
#ifndef ARROW_CLONE91
/* Exact MSVC Referenced VFT: setThreadSafeRefUnref0, destructor1,
 * cloneType2, clone(CopyOp)3. Never call cloneType with a CopyOp argument. */
static void*arrow_clone91(void*n){if(!readable(n,8))return 0;void**v=*(void***)n;if(!readable(v,4u*8u)||!v[3])return 0;
 BtwCopyOp62 op;memset(&op,0,sizeof(op));btwCopyCtor62(&op,ARROW_COPY91);void*c=((ForgeClone55)v[3])(n,&op);btwCopyDtor62(&op);return c;}
#define ARROW_CLONE91(n) arrow_clone91(n)
#endif
static int arrow_surface_resolve91(void){
 if(arReady91)return 1;if(!forge_material_resolve55())return 0;HMODULE osg=GetModuleHandleW(L"osg.dll");if(!osg)return 0;
#define ARROW_RESOLVE91(dst,name) do{FARPROC p=GetProcAddress(osg,name);memcpy(&(dst),&p,sizeof(dst));if(!(dst))return 0;}while(0)
 ARROW_RESOLVE91(arUniformCtor91,"??0Uniform@osg@@QEAA@PEBDAEBVVec4f@1@@Z");
 ARROW_RESOLVE91(arUniformSet91,"?set@Uniform@osg@@QEAA_NAEBVVec4f@2@@Z");
 ARROW_RESOLVE91(arAddUniform91,"?addUniform@StateSet@osg@@QEAAXPEAVUniform@2@I@Z");
 ARROW_RESOLVE91(arVariance91,"?setDataVariance@Object@osg@@QEAAXW4DataVariance@12@@Z");
 ARROW_RESOLVE91(arSetChild91,"?setChild@Group@osg@@UEAA_NIPEAVNode@2@@Z");
 ARROW_RESOLVE91(arCreateState91,"?getOrCreateStateSet@Node@osg@@QEAAPEAVStateSet@2@XZ");
 ARROW_RESOLVE91(arBBox91,"?getBoundingBox@Drawable@osg@@QEBAAEBV?$BoundingBoxImpl@VVec3f@osg@@@2@XZ");
#undef ARROW_RESOLVE91
 static const unsigned char allocSig91[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b};
 if(!readable(gHost+0x736914u,sizeof(allocSig91))||memcmp(gHost+0x736914u,allocSig91,sizeof(allocSig91)))return 0;
 arNew91=(void*(*)(size_t))(gHost+0x736914u);arReady91=1;return 1;
}
static void*arrow_uniform91(const char*name,const float*v){void*u=arNew91(0xb8u);if(!u)return 0;arUniformCtor91(u,name,v);fxRef55(u);return u;}
static void arrow_surface_clear91(void){
 for(unsigned i=0;i<ARROW_PROGRAMS91;i++)if(arPrograms91[i].original){fxUnref55(arPrograms91[i].patched);fxUnref55(arPrograms91[i].original);memset(arPrograms91+i,0,sizeof(arPrograms91[i]));}
 if(arClock91){fxUnref55(arClock91);arClock91=0;}arAge91=0;arTime91=0;
}
static void arrow_surface_time91(float dt){
 if(!arClock91||!(dt>0.f&&dt<=.25f))return;arTime91+=dt;if(arTime91>=4096.f)arTime91-=4096.f;float value[4]={arTime91,0,0,0};arUniformSet91(arClock91,value);
}
static void*arrow_program91(void*original){
 for(unsigned i=0;i<ARROW_PROGRAMS91;i++)if(arPrograms91[i].original==original){arPrograms91[i].age=++arAge91;return arPrograms91[i].patched;}
 unsigned count=fxShaders55(original),changed=0,slot=0;if(!count||count>16)return 0;
 void*copy=btw_osg_clone62(fxCloneProgram55,original);if(!copy)return 0;fxRef55(copy);
 NativeString block;ns_borrow_c(&block,"LightBufferBinding");fxBindUBO55(copy,&block,0);
 for(unsigned i=0;i<count;i++){
  void*shader=fxShader55(original,i);unsigned type=shader?fxShaderType55(shader):0;
  if(type!=0x8b31u&&type!=0x8b30u)continue;
  size_t n=0;const char*text=fx_shader_source55(fxSource55(shader),&n);if(!text)goto fail;
  size_t cap=n+sizeof(arrow_fragment_body91)+512u;char*buffer=HeapAlloc(GetProcessHeap(),0,cap);if(!buffer)goto fail;
  int ok=arrow_shader_patch91(buffer,cap,text,n,type==0x8b31u);void*own=ok?btw_osg_clone62(fxCloneShader55,shader):0;
  if(own){fxRef55(own);NativeString changedText;ns_borrow_c(&changedText,buffer);fxSetSource55(own,&changedText);ok=fxRemoveShader55(copy,shader)&&fxAddShader55(copy,own);fxUnref55(own);}else ok=0;
  HeapFree(GetProcessHeap(),0,buffer);if(!ok)goto fail;changed|=type==0x8b31u?1u:2u;
 }
 if(changed!=3u)goto fail;fxSetName55(copy,"BTWArrowSurface91 native material");
 slot=0;for(unsigned i=0;i<ARROW_PROGRAMS91;i++){if(!arPrograms91[i].original){slot=i;break;}if(arPrograms91[i].age<arPrograms91[slot].age)slot=i;}
 if(arPrograms91[slot].original){fxUnref55(arPrograms91[slot].patched);fxUnref55(arPrograms91[slot].original);}
 fxRef55(original);arPrograms91[slot]=(ArrowProgram91){original,copy,++arAge91};return copy;
 fail:fxUnref55(copy);return 0;
}
static int arrow_tree91(void*node,void*inherited,unsigned kind,unsigned depth,unsigned*budget,unsigned*geometries){
 if(!node||!depth||!*budget||!readable(node,8))return 0;--*budget;
 void*state=fxState55(node),*program=state?fxAttr55(state,36,0):0;if(program)inherited=program;
 void*geometry=ARROW_AS_DRAWABLE91(node);
 if(geometry){
  const float*b=arBBox91(geometry);float lo[4],hi[4];if(!readable(b,24)||!arrow_bounds91(b,lo,hi,kind)||!inherited)return 0;
  void*patched=arrow_program91(inherited);if(!patched)return 0;
  if(!state)state=arCreateState91(node);if(!state)return 0;
  void*own=btw_osg_clone62(fxCloneState55,state);if(!own)return 0;fxRef55(own);
  void*umin=arrow_uniform91("btwArrowMin91",lo),*umax=arrow_uniform91("btwArrowMax91",hi);
  if(!umin||!umax){if(umin)fxUnref55(umin);if(umax)fxUnref55(umax);fxUnref55(own);return 0;}
  fxSetAttr55(own,patched,1u); /* retain native shadow-camera override */
  arAddUniform91(own,arClock91,7u);arAddUniform91(own,umin,7u);arAddUniform91(own,umax,7u);fxSetState55(node,own);
  fxUnref55(umin);fxUnref55(umax);fxUnref55(own);++*geometries;
 }
 void*group=FX_AS_GROUP55(node);if(group){unsigned n=fxChildren55(group);if(n>128u)return 0;for(unsigned i=0;i<n;i++)if(!arrow_tree91(fxChild55(group,i),inherited,kind,depth-1,budget,geometries))return 0;}
 return 1;
}
#ifndef ARROW_CLASS91
static const char*arrow_class91(void*n){if(!readable(n,8))return 0;void**v=*(void***)n;if(!readable(v,7u*8u)||!v[6])return 0;return ((const char*(*)(const void*))v[6])(n);}
#define ARROW_CLASS91(n) arrow_class91(n)
#endif
static int arrow_mesh_safe91(void*n,unsigned depth,unsigned*budget){
 if(!n||!depth||!*budget)return 0;--*budget;const char*c=ARROW_CLASS91(n);if(!c||!readable(c,1))return 0;
 if(strstr(c,"Particle")||strstr(c,"Emitter")||strstr(c,"Program"))return 0;
 void*g=FX_AS_GROUP55(n);if(g){unsigned count=fxChildren55(g);if(count>128)return 0;for(unsigned i=0;i<count;i++)if(!arrow_mesh_safe91(fxChild55(g,i),depth-1,budget))return 0;}return 1;
}
static int arrow_surface_apply91(void*scene,void*parent,unsigned kind){
 if(!scene||!parent||kind<1||kind>4||!arrow_surface_resolve91())return 0;
 unsigned safeBudget91=ARROW_BUDGET91;if(!arrow_mesh_safe91(parent,32u,&safeBudget91))return 0;
 void*group=FX_AS_GROUP55(parent);unsigned n=group?fxChildren55(group):0;if(!n||n>32u)return 0;
 if(!arClock91){const float zero[4]={0,0,0,0};arClock91=arrow_uniform91("btwArrowClock91",zero);if(!arClock91)return 0;arVariance91(arClock91,0);}
 void*old[32]={0},*copy[32]={0};unsigned made=0,budget=ARROW_BUDGET91,geometries=0,committed=0;int ok=0;
 for(unsigned i=0;i<n;i++){
  old[i]=fxChild55(group,i);if(!old[i])goto done;fxRef55(old[i]);made=i+1;
  copy[i]=ARROW_CLONE91(old[i]);if(!copy[i])goto done;fxRef55(copy[i]);
  NativeString prefixText;ns_make_sso(&prefixText,"objects");void*owned=copy[i];fxRef55(owned);fxRecreate55(scene,&owned,&prefixText,0,1);
  if(!arrow_tree91(copy[i],0,kind,32u,&budget,&geometries))goto done;
 }
 if(!geometries)goto done;
 for(unsigned i=0;i<n;i++){if(!arSetChild91(group,i,copy[i]))goto done;committed++;}ok=1;
 done:if(!ok)for(unsigned i=0;i<committed;i++)arSetChild91(group,i,old[i]);
 for(unsigned i=0;i<made;i++){if(copy[i])fxUnref55(copy[i]);if(old[i])fxUnref55(old[i]);}return ok;
}
#endif
