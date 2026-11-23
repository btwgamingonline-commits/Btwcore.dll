#ifndef BTW_FORGE_MATERIAL55_H
#define BTW_FORGE_MATERIAL55_H
#include "forge_material_source55.h"
#include "../bridge/osg_copyop62.h"
/* OSG3.6.5/TES3MP0.8.1 only. No global ShaderManager template or shared
 * Program/Shader is modified. Generated object programs are shallow-cloned,
 * then only their fragment shader is cloned and its additive fog line fixed.
 * Each live NIF root is identified by a marker authored into our seven FX. */
typedef BtwOsgClone62 ForgeClone55;
typedef const NativeString *(*ForgeString55)(const void*);
typedef void *(*ForgeNode55)(void*);
typedef void *(*ForgeChild55)(void*,unsigned);
typedef unsigned(*ForgeCount55)(const void*);
typedef void *(*ForgeAttr55)(void*,int,unsigned);
typedef const void *(*ForgePair55)(void*,int,unsigned);
typedef void(*ForgeSet55)(void*,void*);
typedef void(*ForgeAttrSet55)(void*,void*,unsigned);
typedef unsigned char(*ForgeShaderSet55)(void*,void*);
typedef void(*ForgeSourceSet55)(void*,const NativeString*);
typedef int(*ForgeRef55)(const void*);
typedef void(*ForgeName55)(void*,const char*);
typedef void(*ForgeUBOBind55)(void*,const NativeString*,unsigned);
typedef void(*ForgeRecreate55)(void*,void**,const NativeString*,unsigned char,unsigned char);
static ForgeClone55 fxCloneState55,fxCloneProgram55,fxCloneShader55;
static ForgeString55 fxName55,fxSource55;
static ForgeNode55 fxState55;
static ForgeChild55 fxChild55,fxShader55;
static ForgeCount55 fxChildren55,fxShaders55,fxShaderType55,fxSourceRGB55,fxDestRGB55;
static ForgeAttr55 fxAttr55;
static ForgePair55 fxPair55;
static ForgeSet55 fxSetState55;
static ForgeAttrSet55 fxSetAttr55;
static ForgeShaderSet55 fxAddShader55,fxRemoveShader55;
static ForgeSourceSet55 fxSetSource55;
static ForgeRef55 fxRef55,fxUnref55;
static ForgeName55 fxSetName55;
static ForgeRecreate55 fxRecreate55;
static ForgeUBOBind55 fxBindUBO55;
static unsigned fxReady55,fxFailed55;
#ifndef FX_AS_GROUP55
/* Exact shipped PAT vftable slot verified in weather/host_081.h and its EXE
 * IAT gate. Dynamic virtual dispatch also correctly rejects Drawables. */
static void *fx_as_group55(void *node){
 if(!readable(node,sizeof(void*)))return 0;void **vt=*(void***)node;
 if(!readable(vt,42u*sizeof(void*))||!vt[41])return 0;
 return ((ForgeNode55)vt[41])(node);
}
#define FX_AS_GROUP55(node) fx_as_group55(node)
#endif
static int forge_material_resolve55(void){
 if(fxReady55)return 1;if(fxFailed55)return 0;
 HMODULE osg=GetModuleHandleW(L"osg.dll");if(!osg)return 0;if(!btw_copyop_resolve62(osg))goto failed;
#define FX_RESOLVE55(dst,name) do{FARPROC p=GetProcAddress(osg,name);memcpy(&(dst),&p,sizeof(dst));if(!(dst))goto failed;}while(0)
 FX_RESOLVE55(fxCloneState55,"?clone@StateSet@osg@@UEBAPEAVObject@2@AEBVCopyOp@2@@Z");
 FX_RESOLVE55(fxCloneProgram55,"?clone@Program@osg@@UEBAPEAVObject@2@AEBVCopyOp@2@@Z");
 FX_RESOLVE55(fxCloneShader55,"?clone@Shader@osg@@UEBAPEAVObject@2@AEBVCopyOp@2@@Z");
 FX_RESOLVE55(fxName55,"?getName@Object@osg@@QEBAAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@XZ");
 FX_RESOLVE55(fxSetName55,"?setName@Object@osg@@QEAAXPEBD@Z");
 FX_RESOLVE55(fxState55,"?getStateSet@Node@osg@@QEAAPEAVStateSet@2@XZ");
 FX_RESOLVE55(fxSetState55,"?setStateSet@Node@osg@@QEAAXPEAVStateSet@2@@Z");
 FX_RESOLVE55(fxChild55,"?getChild@Group@osg@@QEAAPEAVNode@2@I@Z");
 FX_RESOLVE55(fxChildren55,"?getNumChildren@Group@osg@@UEBAIXZ");
 FX_RESOLVE55(fxAttr55,"?getAttribute@StateSet@osg@@QEAAPEAVStateAttribute@2@W4Type@32@I@Z");
 FX_RESOLVE55(fxPair55,"?getAttributePair@StateSet@osg@@QEAAPEAU?$pair@V?$ref_ptr@VStateAttribute@osg@@@osg@@I@std@@W4Type@StateAttribute@2@I@Z");
 FX_RESOLVE55(fxSetAttr55,"?setAttributeAndModes@StateSet@osg@@QEAAXPEAVStateAttribute@2@I@Z");
 FX_RESOLVE55(fxShaders55,"?getNumShaders@Program@osg@@QEBAIXZ");
 FX_RESOLVE55(fxShader55,"?getShader@Program@osg@@QEAAPEAVShader@2@I@Z");
 FX_RESOLVE55(fxShaderType55,"?getType@Shader@osg@@QEBA?AW4Type@12@XZ");
 FX_RESOLVE55(fxSource55,"?getShaderSource@Shader@osg@@QEBAAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@XZ");
 FX_RESOLVE55(fxSetSource55,"?setShaderSource@Shader@osg@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z");
 FX_RESOLVE55(fxSourceRGB55,"?getSourceRGB@BlendFunc@osg@@QEBAIXZ");
 FX_RESOLVE55(fxDestRGB55,"?getDestinationRGB@BlendFunc@osg@@QEBAIXZ");
 FX_RESOLVE55(fxAddShader55,"?addShader@Program@osg@@QEAA_NPEAVShader@2@@Z");
 FX_RESOLVE55(fxRemoveShader55,"?removeShader@Program@osg@@QEAA_NPEAVShader@2@@Z");
 FX_RESOLVE55(fxBindUBO55,"?addBindUniformBlock@Program@osg@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@I@Z");
 FX_RESOLVE55(fxRef55,"?ref@Referenced@osg@@QEBAHXZ");
 FX_RESOLVE55(fxUnref55,"?unref@Referenced@osg@@QEBAHXZ");
#undef FX_RESOLVE55
 /* Native ABI: ref_ptr<Node> is passed as address of 8-byte storage and
  * consumed by the callee. Fifth arg forces shaders only on this subtree. */
 static const unsigned char recreate[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x54,0x24,0x10,0x57,0x48,0x83,0xec,0x30};
 static const unsigned char resourceGet[]={0x48,0x8b,0x01,0xc3};
 if(!readable(gHost+0x4e2190u,sizeof(recreate))||memcmp(gHost+0x4e2190u,recreate,sizeof(recreate))||
    !readable(gHost+0x8bf70u,sizeof(resourceGet))||memcmp(gHost+0x8bf70u,resourceGet,sizeof(resourceGet)))goto failed;
 fxRecreate55=(ForgeRecreate55)(gHost+0x4e2190u);fxReady55=1;return 1;
failed:fxFailed55=1;log_line("FORGE55 FOG: native shader/OSG ABI unavailable; effects retain their native material.");return 0;
}
static const char *fx_shader_source55(const NativeString *s,size_t *length){
 if(!readable(s,sizeof(*s))||s->size>524288u||s->capacity<s->size||s->capacity>1048576u)return 0;
 const char *p=s->capacity<=15?s->data.small:s->data.heap;
 if(!readable(p,s->size+1)||p[s->size])return 0;*length=(size_t)s->size;return p;
}
#define FX_PROGRAM_CACHE61 24u
typedef struct {void *original,*patched;unsigned src,dst,unlit;unsigned long long stamp;} ForgeProgram61;
static ForgeProgram61 fxPrograms61[FX_PROGRAM_CACHE61];
static unsigned long long fxProgramClock61,fxProgramBuilds61,fxProgramHits61;
static void fx_program_cache_clear61(void){
 for(unsigned i=0;i<FX_PROGRAM_CACHE61;i++)if(fxPrograms61[i].patched){fxUnref55(fxPrograms61[i].patched);fxUnref55(fxPrograms61[i].original);memset(fxPrograms61+i,0,sizeof(fxPrograms61[i]));}
}
static void *fx_program_cached61(void *original,unsigned src,unsigned dst,unsigned unlit){
 for(unsigned i=0;i<FX_PROGRAM_CACHE61;i++){ForgeProgram61 *c=fxPrograms61+i;
  if(c->original==original&&c->src==src&&c->dst==dst&&c->unlit==unlit){c->stamp=++fxProgramClock61;fxProgramHits61++;return c->patched;}
 }return 0;
}
static void fx_program_store61(void *original,void *patched,unsigned src,unsigned dst,unsigned unlit){
 unsigned slot=0;for(unsigned i=0;i<FX_PROGRAM_CACHE61;i++){
  if(!fxPrograms61[i].patched){slot=i;break;}
  if(fxPrograms61[i].stamp<fxPrograms61[slot].stamp)slot=i;
 }
 ForgeProgram61 *c=fxPrograms61+slot;if(c->patched){fxUnref55(c->patched);fxUnref55(c->original);}
 fxRef55(original);fxRef55(patched);*c=(ForgeProgram61){original,patched,src,dst,unlit,++fxProgramClock61};fxProgramBuilds61++;
}
static int fx_assign_program61(void *node,void *state,void *original,void *program){
 void *own=btw_osg_clone62(fxCloneState55,state);if(!own)return 0;fxRef55(own);
 const void *pair=fxPair55(state,36,0);unsigned mode=1;
 if(readable(pair,12u)&&*(void *const*)pair==original)mode=*(const unsigned*)((const char*)pair+8);
 fxSetAttr55(own,program,mode);fxSetState55(node,own);fxUnref55(own);return 1;
}
static int fx_patch_node55(void *node,unsigned src,unsigned dst,unsigned *programs){
 void *state=fxState55(node);if(!state)return 1;
 void *program=fxAttr55(state,36,0);if(!program)return 1;
 if(dst!=1u||(src!=0x302u&&src!=0x306u))return 1;
 ++*programs;
 const char *name=ns_data(fxName55(program));if(name&&prefix(name,"BTWForgeFog55"))return 1;
 const char *stateName=ns_data(fxName55(state));unsigned unlit=stateName&&!strcmp(stateName,"BTWForgeFFP55");
 void *cached=fx_program_cached61(program,src,dst,unlit);if(cached)return fx_assign_program61(node,state,program,cached);
 unsigned count=fxShaders55(program);if(!count||count>16u)return 0;
 void *copy=0,*fragment=0;int patched=0;
 for(unsigned i=0;i<count;i++){
  void *shader=fxShader55(program,i);if(!shader||fxShaderType55(shader)!=0x8b30u)continue;
  size_t length=0;const char *source=fx_shader_source55(fxSource55(shader),&length);if(!source){if(copy)fxUnref55(copy);return 0;}
  char *buffer=HeapAlloc(GetProcessHeap(),0,length+256u);if(!buffer){if(copy)fxUnref55(copy);return 0;}
  int ok=forge_fragment55(buffer,length+256u,source,length,src,dst);
  if(ok&&unlit)ok=forge_unlit_fragment55(buffer,length+256u);
  if(!ok){HeapFree(GetProcessHeap(),0,buffer);if(copy)fxUnref55(copy);return 0;}
  if(!copy){copy=btw_osg_clone62(fxCloneProgram55,program);if(!copy){HeapFree(GetProcessHeap(),0,buffer);return 0;}fxRef55(copy);
   /* OSG3.6.5 Program's copy ctor omits its UBO binding map. The native
    * ShaderManager declares exactly LightBufferBinding at enum value 0.
    * An unused block binding is inert for FFP/per-object permutations. */
   NativeString block;ns_borrow_c(&block,"LightBufferBinding");fxBindUBO55(copy,&block,0u);
  }
  fragment=btw_osg_clone62(fxCloneShader55,shader);if(!fragment){HeapFree(GetProcessHeap(),0,buffer);fxUnref55(copy);return 0;}fxRef55(fragment);
  NativeString text;ns_borrow_c(&text,buffer);fxSetSource55(fragment,&text);HeapFree(GetProcessHeap(),0,buffer);
  ok=fxRemoveShader55(copy,shader)&&fxAddShader55(copy,fragment);fxUnref55(fragment);fragment=0;
  if(!ok){fxUnref55(copy);return 0;}patched++;
 }
 if(!copy||!patched){if(copy)fxUnref55(copy);return 0;}
 fxSetName55(copy,"BTWForgeFog55 additive native permutation");
 fxRef55(program); /* assigning the private state can drop its last old Program owner */
 int assigned=fx_assign_program61(node,state,program,copy);
 if(assigned)fx_program_store61(program,copy,src,dst,unlit);
 fxUnref55(program);fxUnref55(copy);return assigned;
}
static int fx_patch_tree55(void *node,unsigned src,unsigned dst,unsigned depth,unsigned *budget,unsigned *programs){
 if(!node||!depth||!*budget||!readable(node,8))return 0;--*budget;
 void *state=fxState55(node),*blend=state?fxAttr55(state,21,0):0;
 if(blend){src=fxSourceRGB55(blend);dst=fxDestRGB55(blend);}
 int ok=fx_patch_node55(node,src,dst,programs);void *group=FX_AS_GROUP55(node);
 if(group){unsigned count=fxChildren55(group);if(count>1024u)return 0;
  for(unsigned i=0;i<count;i++)if(!fx_patch_tree55(fxChild55(group,i),src,dst,depth-1,budget,programs))ok=0;
 }return ok;
}
/* Preserve which state requirements were FFP before the native visitor
 * recreates shaders. StateSet names survive its shallow copy and also retain
 * the decision across a delayed-program retry. Never stamp a shared StateSet. */
static int fx_mark_ffp55(void *node,int hadProgram,unsigned depth,unsigned *budget){
 if(!node||!depth||!*budget||!readable(node,8))return 0;--*budget;
 void *state=fxState55(node);if(state){
  void *program=fxAttr55(state,36,0);
  if(program)hadProgram=fxShaders55(program)>0u;
  if(!hadProgram){void *own=btw_osg_clone62(fxCloneState55,state);if(!own)return 0;
   fxRef55(own);fxSetName55(own,"BTWForgeFFP55");fxSetState55(node,own);fxUnref55(own);
  }
 }
 void *group=FX_AS_GROUP55(node);if(group){unsigned count=fxChildren55(group);if(count>1024u)return 0;
  for(unsigned i=0;i<count;i++)if(!fx_mark_ffp55(fxChild55(group,i),hadProgram,depth-1,budget))return 0;
 }return 1;
}
static void fx_prepare_root55(void *anim,void *node){
 const char *name=ns_data(fxName55(node));if(!name||!strcmp(name,"BTWSpellforgeFX55:ready"))return;
 if(strcmp(name,"BTWSpellforgeFX55")&&strcmp(name,"BTWSpellforgeFX55:forced"))return;
 if(!strcmp(name,"BTWSpellforgeFX55")){
  if(!readable((char*)anim+0xf8u,8))return;void *resources=*(void**)((char*)anim+0xf8u);
  if(!readable(resources,8))return;void *scene=*(void**)resources;if(!readable(scene,8))return;
  unsigned markBudget=2048;if(!fx_mark_ffp55(node,0,64u,&markBudget))return;
  NativeString prefixText;ns_make_sso(&prefixText,"objects");void *copy=node;fxRef55(node);
  fxRecreate55(scene,&copy,&prefixText,0,1);
  fxSetName55(node,"BTWSpellforgeFX55:forced");
 }
 unsigned budget=2048,programs=0;if(fx_patch_tree55(node,0x302u,1u,64u,&budget,&programs)&&programs)fxSetName55(node,"BTWSpellforgeFX55:ready");
}
static unsigned fxPending61;
static void fx_find_roots55(void *anim,void *node,unsigned depth,unsigned *budget){
 if(!node||!depth||!*budget||!readable(node,8))return;--*budget;
 const char *name=ns_data(fxName55(node));
 if(name&&prefix(name,"BTWSpellforgeFX55")){fx_prepare_root55(anim,node);
  name=ns_data(fxName55(node));if(!name||strcmp(name,"BTWSpellforgeFX55:ready"))fxPending61++;return;}
 void *group=FX_AS_GROUP55(node);if(!group)return;unsigned count=fxChildren55(group);if(count>1024u)return;
 for(unsigned i=0;i<count;i++)fx_find_roots55(anim,fxChild55(group,i),depth-1,budget);
}
static int forge_material_tick55(void *anim){
 if(!anim||!forge_material_resolve55())return 0;fxPending61=0;
 const char *bones[]={"Weapon Bone","Shield Bone","Bip01 Head","Head","Bip01 R Hand","Bip01 L Hand"};unsigned budget=4096;
 for(unsigned i=0;i<6;i++){void *bone=COMBAT_THROW_BONE(anim,bones[i]);if(bone)fx_find_roots55(anim,bone,8u,&budget);}
 return fxPending61!=0;
}
#endif
