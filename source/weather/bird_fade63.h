#ifndef BTW_BIRD_FADE63_H
#define BTW_BIRD_FADE63_H
/* Patch only private clones of the two birds' native object vertex/fragment shaders.
 * Texture/skin/lighting/fog permutations remain native; no per-frame clone or
 * ShaderManager cache mutation. Alpha comes from the transit scheduler. */
static BtwOsgClone62 gBirdCloneProgram63,gBirdCloneShader63;
static const NativeString *(*gBirdSource63)(const void *);
static unsigned (*gBirdShaderCount63)(const void *),(*gBirdShaderType63)(const void *);
static void *(*gBirdShader63)(void *,unsigned);
static unsigned char (*gBirdRemoveShader63)(void *,void *);
static void (*gBirdBindUBO63)(void *,const NativeString *,unsigned);
static void *(*gBirdBlendCtor63)(void *,unsigned,unsigned);
static void *(*gBirdDepthCtor63)(void *,int,double,double,unsigned char);
static int gBirdReady63;
static int bird_resolve63(void){
 if(gBirdReady63)return 1;if(!vapour_program58())return 0;
 HMODULE osg=GetModuleHandleW(L"osg.dll");
#define BIRD63(dst,name) do{FARPROC p=GetProcAddress(osg,name);memcpy(&(dst),&p,sizeof(dst));if(!(dst))return 0;}while(0)
 BIRD63(gBirdCloneProgram63,"?clone@Program@osg@@UEBAPEAVObject@2@AEBVCopyOp@2@@Z");
 BIRD63(gBirdCloneShader63,"?clone@Shader@osg@@UEBAPEAVObject@2@AEBVCopyOp@2@@Z");
 BIRD63(gBirdSource63,"?getShaderSource@Shader@osg@@QEBAAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@XZ");
 BIRD63(gBirdShaderCount63,"?getNumShaders@Program@osg@@QEBAIXZ");
 BIRD63(gBirdShaderType63,"?getType@Shader@osg@@QEBA?AW4Type@12@XZ");
 BIRD63(gBirdShader63,"?getShader@Program@osg@@QEAAPEAVShader@2@I@Z");
 BIRD63(gBirdRemoveShader63,"?removeShader@Program@osg@@QEAA_NPEAVShader@2@@Z");
 BIRD63(gBirdBindUBO63,"?addBindUniformBlock@Program@osg@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@I@Z");
 BIRD63(gBirdBlendCtor63,"??0BlendFunc@osg@@QEAA@II@Z");
 BIRD63(gBirdDepthCtor63,"??0Depth@osg@@QEAA@W4Function@01@NN_N@Z");
#undef BIRD63
 gBirdReady63=1;return 1;
}
static int bird_patch_program63(void *node,unsigned *patched){
 void *state=gGetState(node);if(!state)return 1;
 void *program=gGetAttr(state,36,0);if(!program)return 1;
 unsigned count=gBirdShaderCount63(program);if(!count)return 1;if(count>16u)return 0;
 void *copy=0;
 for(unsigned i=0;i<count;i++){
  void *shader=gBirdShader63(program,i);if(!shader)continue;
  unsigned type=gBirdShaderType63(shader);if(type!=0x8b30u&&type!=0x8b31u)continue;
  const NativeString *text=gBirdSource63(shader);
  if(!readable(text,sizeof(*text))||text->size>524288u||text->capacity<text->size){if(copy)gUnref(copy);return 0;}
  const char *source=text->capacity<16u?(const char*)text:text->ptr;
  if(!readable(source,text->size+1u)||source[text->size]){if(copy)gUnref(copy);return 0;}
  const char *main=strstr(source,"void main(");if(!main)main=strstr(source,"void main (");
  if(!main){if(copy)gUnref(copy);return 0;}
  size_t before=(size_t)(main-source)+5u;
  char *buffer=HeapAlloc(GetProcessHeap(),0,text->size+512u);if(!buffer){if(copy)gUnref(copy);return 0;}
  memcpy(buffer,source,before);memcpy(buffer+before,"btwBirdMain63",13u);
  size_t tail=(size_t)text->size-before-4u;
  memcpy(buffer+before+13u,source+before+4u,tail);
  /* Like native sky geometry, birds are a camera-relative sky layer.
   * Pin only clip depth, leaving projected XY, skinning, UVs and lighting
   * untouched. Ordinary world depth still occludes this far layer.
   * World distance fog is a draw-distance setting, so sky birds instead
   * use the existing weather/day/storm opacity policy. */
  const char *wrap=type==0x8b31u?
   "\nvoid main(){btwBirdMain63();gl_Position.z=gl_Position.w*0.99998;linearDepth=min(linearDepth,gl_Fog.start);euclideanDepth=min(euclideanDepth,gl_Fog.start); }\n":
   "\nuniform vec4 btwBirdFade63;void main(){btwBirdMain63();gl_FragData[0].a*=btwBirdFade63.a;}\n";
  memcpy(buffer+before+13u+tail,wrap,strlen(wrap)+1u);
  if(!copy){copy=btw_osg_clone62(gBirdCloneProgram63,program);if(!copy){HeapFree(GetProcessHeap(),0,buffer);return 0;}gRef(copy);
   NativeString block=flock_string55("LightBufferBinding");gBirdBindUBO63(copy,&block,0u);}
  void *own=btw_osg_clone62(gBirdCloneShader63,shader);
  if(!own){HeapFree(GetProcessHeap(),0,buffer);gUnref(copy);return 0;}gRef(own);
  NativeString changed=flock_string55(buffer);gSetSource(own,&changed);HeapFree(GetProcessHeap(),0,buffer);
  int ok=gBirdRemoveShader63(copy,shader)&&gAddShader(copy,own);gUnref(own);
  if(!ok){gUnref(copy);return 0;}
 }
 if(!copy)return 0;
 void *own=btw_osg_clone62(gVapourClone61,state);if(!own){gUnref(copy);return 0;}gRef(own);
 gSetAttr(own,copy,5u);gVapourSetState61(node,own);gUnref(own);gUnref(copy);++*patched;return 1;
}
static int bird_patch_tree63(void *node,unsigned depth,unsigned *budget,unsigned *patched){
 if(!node||depth>64u||!*budget)return 0;--*budget;
 /* Prevent CPU far/small-feature culling before the sky vertex shader runs.
  * These are the two exclusively owned instances, never world/cached nodes. */
 gVapourCull58(node,0);
 if(!bird_patch_program63(node,patched))return 0;
 void *group=vapour_group59(node);if(!group)return 1;
 unsigned count=gNumChildren(group);if(count>256u)return 0;
 for(unsigned i=0;i<count;i++)if(!bird_patch_tree63(gChild(group,i),depth+1u,budget,patched))return 0;
 return 1;
}
static void *bird_prepare63(void *pat,void *model){
 if(!bird_resolve63())return 0;
 /* Establish the verified dynamic asGroup slot before traversing skin/bones. */
 void **vt=*(void ***)pat;NodeCastFn cast=0;memcpy(&cast,vt+WEATHER_AS_GROUP_SLOT,sizeof(cast));
 if(cast==gGroupAsGroup)gVapourGroupSlot59=WEATHER_AS_GROUP_SLOT;
 else if(!cloud_group_dispatch51(pat,&gVapourGroupSlot59))return 0;
 gVapourCull58(pat,0);
 unsigned budget=2048u,patched=0;
 if(!bird_patch_tree63(model,0u,&budget,&patched)||!patched)return 0;
 void *uniform=sky_uniform63("btwBirdFade63");if(!uniform)return 0;
 void *state=gGetOrCreateState(pat);gAddUniform(state,uniform,7u);
 /* Exact exported constructors; storage is conservatively larger than both
  * classes. Native OSG destructor/deallocator owns each referenced object. */
 void *blend=gNew(0x100u);if(!blend){gUnref(uniform);return 0;}
 gBirdBlendCtor63(blend,0x302u,0x303u);gRef(blend);gSetAttr(state,blend,7u);gUnref(blend);
 void *depth=gNew(0x100u);if(!depth){gUnref(uniform);return 0;}
 gBirdDepthCtor63(depth,0x203,0.,1.,0);gRef(depth);gSetAttr(state,depth,7u);gUnref(depth);
 gFlockMode55(state,0x0be2u,7u);gFlockMode55(state,0x0bc0u,6u);
 NativeString bin=flock_string55("DepthSortedBin");gFlockBin55(state,10,&bin,1);
 return uniform;
}
static void bird_set_fade63(void *uniform,float alpha){float value[4]={0,0,0,alpha};gUniformSetVec453(uniform,value);}
#endif
