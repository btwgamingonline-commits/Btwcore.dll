#ifndef BTW_TRAP_RENDER96_H
#define BTW_TRAP_RENDER96_H
/* Called only by Skills on the guarded engine frame. Owned references, no
 * LiveCellRefs, inventory objects, physics actors or public network objects. */
#define TR96_MAX 32u
#ifndef TR96_SPAWN
#define TR96_SPAWN(w,n,e,p,s) ((void(*)(void*,const NativeString*,const NativeString*,const float*,float,unsigned char))(gHost+0x2728c0))(w,n,e,p,s,0)
#endif
typedef struct{void*parent,*idle,*active;unsigned token,pulse,idleHidden129;ULONGLONG activeUntil;}TrapRender96;
static TrapRender96 tr96[TR96_MAX];
static ULONGLONG trRetry96[TR96_MAX];static unsigned trFailed96[TR96_MAX];
static void(*trMask96)(void*,unsigned);
static const char*trPath96(unsigned kind,int active){
 static const char*p[3][2]={{"meshes\\btw\\traps96\\physical_idle.nif","meshes\\btw\\traps96\\physical_active.nif"},{"meshes\\btw\\traps96\\fire_idle.nif","meshes\\btw\\traps96\\fire_active.nif"},{"meshes\\btw\\traps96\\poison_idle.nif","meshes\\btw\\traps96\\poison_active.nif"}};
 return kind>=1&&kind<=3?p[kind-1][active!=0]:0;
}
static double trScale175(unsigned kind,unsigned level){
 return (kind==2?1.1:2.0)*(1.0+0.6*(double)(level-1)/9.0);
}
static void trRelease96(TrapRender96*s){
 if(s->active){trMask96(s->active,0);fxUnref55(s->active);}
 if(s->idle){trMask96(s->idle,0);if(s->parent)amRemove92(s->parent,s->idle);fxUnref55(s->idle);}
 if(s->parent)fxUnref55(s->parent);memset(s,0,sizeof(*s));
}
static void*trLoad96(void*scene,void**node,const NativeString*name,void*parent){
#ifdef _WIN32
 __try{return amInstance92(scene,node,name,parent);}
 __except(_exception_code()==0xe06d7363u?1:0){*node=0;return 0;}
#else
 return amInstance92(scene,node,name,parent);
#endif
}
#ifndef TR96_MATERIAL
static void trMaterial96(void*scene,void*node){
 unsigned budget=1024;if(!fx_mark_ffp55(node,0,64,&budget))return;
 NativeString prefix;ns_borrow_c(&prefix,"objects");void*own=node;fxRef55(node);fxRecreate55(scene,&own,&prefix,0,1);
 /* Default opaque blend; only an actual additive child overrides it. */
 unsigned programs=0;budget=1024;fx_patch_tree55(node,1u,0u,64,&budget,&programs);
}
#define TR96_MATERIAL(scene,node) trMaterial96(scene,node)
#endif
/* Native EffectManager attaches its new PAT by one addChild to mParentNode.
 * Capture only the appended child. Do not copy and compare its entire map,
 * retain an unrelated effect, or patch multiple children on ambiguity. */
static void*trNewEffect129(void*parent,unsigned before){
 if(!parent||before==~0u||fxChildren55(parent)!=before+1u)return 0;
 void*node=fxChild55(parent,before);return readable(node,8)?node:0;
}
void BTWCombat_Trap96(unsigned index,unsigned token,unsigned kind,unsigned level,const float*pos,unsigned pulse,void*world){
 if(index>=TR96_MAX)return;TrapRender96*s=tr96+index;
 if(!token){if(s->token)trRelease96(s);trRetry96[index]=trFailed96[index]=0;return;}
 if(trFailed96[index]==token&&GetTickCount64()<trRetry96[index])return;
 if(!gInstalled||!world||!pos||kind<1||kind>3||level<1||level>10||!arrow_model_resolve92())return;
 if(!trMask96){HMODULE osg=GetModuleHandleW(L"osg.dll");FARPROC f=GetProcAddress(osg,"?setNodeMask@Node@osg@@QEAAXI@Z");memcpy(&trMask96,&f,sizeof(f));if(!trMask96)return;}
 static const unsigned char parentSig[]={0x49,0x8b,0x4e,0x10,0x48,0x8b,0x01};
 static const unsigned char fxSig[]={0x0f,0xb6,0x44,0x24,0x30,0x48,0x8b,0x89,0x60,0x0b,0,0};
 if(memcmp(gHost+0x70ecb,parentSig,sizeof(parentSig))||memcmp(gHost+0x2728c0,fxSig,sizeof(fxSig))||!readable((char*)world+0xb60,8))return;
 void*render=*(void**)((char*)world+0xb60);if(!readable(render,0xe8))return;void*manager=*(void**)((char*)render+0xe0);if(!readable(manager,0x20))return;
 void*parent=*(void**)((char*)manager+0x10),*resources=*(void**)((char*)manager+0x18);if(!readable(resources,8)||!FX_AS_GROUP55(parent))return;void*scene=*(void**)resources;
 if(s->token&& (s->token!=token||s->parent!=parent))trRelease96(s);
 double scale=trScale175(kind,level);ULONGLONG now=GetTickCount64();
 if(!s->idle){
  void*pat=arNew91(0x158u);if(!pat)return;amPatCtor92(pat);fxRef55(pat);double p[3]={pos[0],pos[1],pos[2]+1},v[3]={scale,scale,scale};amPos92(pat,p);amScale92(pat,v);trMask96(pat,2u);
  NativeString name;ns_borrow_c(&name,trPath96(kind,0));void*model=0;void*result=trLoad96(scene,&model,&name,pat);
  if(result==&model&&model)TR96_MATERIAL(scene,model);
  int ok=result==&model&&model&&amAdd92(parent,pat);if(model)fxUnref55(model);
  if(!ok){fxUnref55(pat);trFailed96[index]=token;trRetry96[index]=now+5000;return;}trFailed96[index]=0;trRetry96[index]=0;s->idle=pat;s->parent=parent;s->token=token;s->pulse=0;fxRef55(parent);
 }
 if(s->active&&now>=s->activeUntil){trMask96(s->active,0);fxUnref55(s->active);s->active=0;}
 /* Fire is a persistent AutoPlay idle model, not a repeatedly restarted FX. */
 if(kind==2)s->pulse=pulse;
 if(kind!=2&&pulse&&pulse!=s->pulse){
  s->pulse=pulse;if(s->active){trMask96(s->active,0);fxUnref55(s->active);s->active=0;}
  if(!s->idleHidden129){trMask96(s->idle,0);s->idleHidden129=1;}
  unsigned before=fxChildren55(parent);
  NativeString name,empty;ns_borrow_c(&name,trPath96(kind,1));ns_borrow_c(&empty,"");
  TR96_SPAWN(world,&name,&empty,pos,(float)scale);
  void*found=trNewEffect129(parent,before);
  if(found){TR96_MATERIAL(scene,found);s->active=found;fxRef55(found);s->activeUntil=now+1650;}
 }
 unsigned hidden=s->active!=0;if(s->idleHidden129!=hidden){trMask96(s->idle,hidden?0:2u);s->idleHidden129=hidden;}
}
void BTWCombat_TrapClear96(void){if(trMask96)for(unsigned i=0;i<TR96_MAX;i++)trRelease96(tr96+i);memset(trRetry96,0,sizeof(trRetry96));memset(trFailed96,0,sizeof(trFailed96));}
/* Native metadata only: server owns Strength, equipment identity/condition,
 * dual-wield permission and final damage. Read no cached raw record pointers. */
int BTWCombat_TrapWeapons96(const void*actor,unsigned*out){
 if(!gInstalled||!actor||!out)return 0;memset(out,0,20u*sizeof(unsigned));void*iv=actor_inventory((const PtrABI*)actor);if(!iv)return 0;
 for(unsigned hand=0;hand<2;hand++){
  PtrABI p;short type;const NativeString*id;if(!slot_ptr(iv,hand?SLOT_LEFT:SLOT_RIGHT,&p)||!weapon_info(&p,&type,&id))continue;
  void*live=ptr_live(&p);if(!readable((char*)live+0x230,8))continue;unsigned char*base=*(unsigned char**)((char*)live+0x230);if(!readable(base,0x40))continue;
  const char*name=ns_data(id);if(!name)continue;unsigned h=2166136261u;for(unsigned i=0;name[i]&&i<240;i++){unsigned char c=name[i];if(c>='A'&&c<='Z')c+=32;h=(h^c)*16777619u;}
  unsigned*q=out+hand*10;q[0]=h%8388607u+1u;q[1]=(unsigned)type;q[2]=*(unsigned short*)(base+10);
  for(unsigned j=0;j<6;j++)q[3+j]=base[22+j];q[9]=1;
 }return 1;
}
#endif
