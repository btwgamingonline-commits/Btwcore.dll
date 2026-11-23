#ifndef BTW_ARROW_MODEL92_H
#define BTW_ARROW_MODEL92_H
/* Arrow/bolt-specific animated NIF envelopes. Never alter native ammo material,
 * nodes, launch, collision or damage. Attached nodes die with native projectile. */
typedef struct{void**begin,**end,**capacity;}ArrowPath92;
static void*(*amLocal92)(float*,const ArrowPath92*,unsigned char);
static void*(*amLocalDouble93)(double*,const ArrowPath92*,unsigned char);
static void*amLocalDoubleAdapter93(float*out,const ArrowPath92*p,unsigned char ignore){double m[16];amLocalDouble93(m,p,ignore);for(unsigned i=0;i<16;i++)out[i]=(float)m[i];return out;}
static void(*amPatCtor92)(void*),(*amPos92)(void*,const double*),(*amScale92)(void*,const double*),(*amQuat92)(void*,const double*);
static unsigned char(*amAdd92)(void*,void*),(*amRemove92)(void*,void*);
static void*(*amInstance92)(void*,void**,const NativeString*,void*);
static unsigned amReady92;
static int arrow_model_resolve92(void){
 if(amReady92)return 1;if(!arrow_surface_resolve91())return 0;HMODULE osg=GetModuleHandleW(L"osg.dll");if(!osg)return 0;
#define AM_RESOLVE92(dst,name) do{FARPROC p=GetProcAddress(osg,name);memcpy(&(dst),&p,sizeof(dst));if(!(dst))return 0;}while(0)
 /* This provider uses Matrixf, not an assumed Matrixd return ABI. */
 {FARPROC f=GetProcAddress(osg,"?computeLocalToWorld@osg@@YA?AVMatrixf@1@AEBV?$vector@PEAVNode@osg@@V?$allocator@PEAVNode@osg@@@std@@@std@@_N@Z");memcpy(&amLocal92,&f,sizeof(f));
 if(!amLocal92){f=GetProcAddress(osg,"?computeLocalToWorld@osg@@YA?AVMatrixd@1@AEBV?$vector@PEAVNode@osg@@V?$allocator@PEAVNode@osg@@@std@@@std@@_N@Z");memcpy(&amLocalDouble93,&f,sizeof(f));if(!amLocalDouble93)return 0;amLocal92=amLocalDoubleAdapter93;}}
 AM_RESOLVE92(amPatCtor92,"??0PositionAttitudeTransform@osg@@QEAA@XZ");
 AM_RESOLVE92(amPos92,"?setPosition@PositionAttitudeTransform@osg@@QEAAXAEBVVec3d@2@@Z");
 AM_RESOLVE92(amScale92,"?setScale@PositionAttitudeTransform@osg@@QEAAXAEBVVec3d@2@@Z");
 AM_RESOLVE92(amQuat92,"?setAttitude@PositionAttitudeTransform@osg@@QEAAXAEBVQuat@2@@Z");
 AM_RESOLVE92(amAdd92,"?addChild@Group@osg@@UEAA_NPEAVNode@2@@Z");
 AM_RESOLVE92(amRemove92,"?removeChild@Group@osg@@UEAA_NPEAVNode@2@@Z");
#undef AM_RESOLVE92
 static const unsigned char sig[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x54,0x24,0x10,0x57,0x48,0x83,0xec,0x30};
 if(!readable(gHost+0x4e04a0u,sizeof(sig))||memcmp(gHost+0x4e04a0u,sig,sizeof(sig)))return 0;
 amInstance92=(void*(*)(void*,void**,const NativeString*,void*))(gHost+0x4e04a0u);amReady92=1;return 1;
}
typedef struct{float points[4096][3],direction[3];unsigned count;double longest;}ArrowBounds92;
extern double sqrt(double);
static int arrow_box_tree92(void*node,void**path,unsigned depth,unsigned*budget,ArrowBounds92*cloud){
 if(!node||depth>=32||!*budget)return 0;--*budget;path[depth]=node;
 void*d=ARROW_AS_DRAWABLE91(node);if(d){
  const float*b=arBBox91(d);float lo[4],hi[4],m[16];if(!readable(b,24)||!arrow_bounds91(b,lo,hi,1)||cloud->count>4096-8)return 0;
  ArrowPath92 p={path,path+depth+1,path+depth+1};amLocal92(m,&p,1);
  for(unsigned axis=0;axis<3;axis++){
   double length=0;float v[3];for(unsigned j=0;j<3;j++){v[j]=(b[axis+3]-b[axis])*m[axis*4+j];length+=(double)v[j]*v[j];}
   if(length>cloud->longest){cloud->longest=length;memcpy(cloud->direction,v,12);}
  }
  for(unsigned corner=0;corner<8;corner++){
   float v[3]={b[(corner&1)?3:0],b[(corner&2)?4:1],b[(corner&4)?5:2]};
   for(unsigned j=0;j<3;j++){
    float x=v[0]*m[j]+v[1]*m[4+j]+v[2]*m[8+j]+m[12+j];
    if(!(x>=-1.e7f&&x<=1.e7f))return 0;cloud->points[cloud->count][j]=x;
   }cloud->count++;
  }
 }
 void*g=FX_AS_GROUP55(node);if(g){unsigned n=fxChildren55(g);if(n>128)return 0;for(unsigned i=0;i<n;i++)if(!arrow_box_tree92(fxChild55(g,i),path,depth+1,budget,cloud))return 0;}
 return 1;
}
static int arrow_model_fit92(const ArrowBounds92*cloud,double*pos,double*scale,double*q){
 if(!cloud||!cloud->count||!(cloud->longest>1.e-10&&cloud->longest<=1.e16))return 0;
 double length=sqrt(cloud->longest),d[3];for(unsigned i=0;i<3;i++)d[i]=cloud->direction[i]/length;
 /* Shortest rotation +Y -> the shaft's transformed local long axis. Handles
  * diagonal/rotated NIFs instead of fitting a world-axis bounding sphere. */
 q[0]=d[2];q[1]=0;q[2]=-d[0];q[3]=1+d[1];double norm=0;for(unsigned i=0;i<4;i++)norm+=q[i]*q[i];
 if(norm<1.e-12){q[0]=1;q[1]=q[2]=q[3]=0;}else{norm=sqrt(norm);for(unsigned i=0;i<4;i++)q[i]/=norm;}
 double x=q[0],z=q[2],w=q[3],axes[3][3]={{1-2*z*z,2*w*z,2*x*z},{-2*w*z,1-2*(x*x+z*z),2*w*x},{2*x*z,-2*w*x,1-2*x*x}};
 double lo[3]={0},hi[3]={0};
 for(unsigned n=0;n<cloud->count;n++)for(unsigned axis=0;axis<3;axis++){
  double v=0;for(unsigned j=0;j<3;j++)v+=axes[axis][j]*cloud->points[n][j];
  if(!n||v<lo[axis])lo[axis]=v;if(!n||v>hi[axis])hi[axis]=v;
 }
 length=hi[1]-lo[1];if(!(length>1.e-5&&length<1.e7))return 0;
 for(unsigned j=0;j<3;j++){pos[j]=0;for(unsigned axis=0;axis<3;axis++)pos[j]+=axes[axis][j]*(lo[axis]+hi[axis])*.5;}
 double width=hi[0]-lo[0];if(hi[2]-lo[2]>width)width=hi[2]-lo[2];double radial=width*2.4;
 if(radial<length*.075)radial=length*.075;if(radial>length*.28)radial=length*.28;
 scale[0]=scale[2]=radial;scale[1]=length;return 1;
}
static const char*arrow_model_path92(short type,unsigned kind){
 static const char*paths[2][4]={{"meshes\\btw\\arrows92\\arrow_fire.nif","meshes\\btw\\arrows92\\arrow_poison.nif","meshes\\btw\\arrows92\\arrow_shock.nif","meshes\\btw\\arrows92\\arrow_magic.nif"},{"meshes\\btw\\arrows92\\bolt_fire.nif","meshes\\btw\\arrows92\\bolt_poison.nif","meshes\\btw\\arrows92\\bolt_shock.nif","meshes\\btw\\arrows92\\bolt_magic.nif"}};
 return(type==12||type==13)&&kind>=1&&kind<=4?paths[type-12][kind-1]:0;
}
static int arrow_model_apply92(void*scene,void*parent,short type,unsigned kind){
 const char*name=arrow_model_path92(type,kind);if(!scene||!parent||!name||!arrow_model_resolve92())return 0;
 void*group=FX_AS_GROUP55(parent);unsigned n=group?fxChildren55(group):0;if(!n||n>32)return 0;
 ArrowBounds92 cloud;memset(&cloud,0,sizeof(cloud));unsigned budget=512;void*path[32];
 /* Exclude world PAT itself; bounds and effect placement use its local frame. */
 for(unsigned i=0;i<n;i++)if(!arrow_box_tree92(fxChild55(group,i),path,0,&budget,&cloud))return 0;
 double pos[3],scale[3],q[4];if(!arrow_model_fit92(&cloud,pos,scale,q))return 0;
 void*pat=arNew91(0x158u);if(!pat)return 0;amPatCtor92(pat);fxRef55(pat);fxSetName55(pat,"BTWArrowModel92 fitted animated NIF");
 amPos92(pat,pos);amScale92(pat,scale);amQuat92(pat,q);
 NativeString file;ns_borrow_c(&file,name);void*model=0;void*result=amInstance92(scene,&model,&file,pat);int ok=0;
 if(result==&model&&model){
  unsigned mark=512;if(fx_mark_ffp55(model,0,32,&mark)){
   NativeString prefix;ns_make_sso(&prefix,"objects");void*owned=model;fxRef55(owned);fxRecreate55(scene,&owned,&prefix,0,1);
   unsigned programs=0,steps=512;if(fx_patch_tree55(model,0x302u,1u,32,&steps,&programs)&&programs)ok=amAdd92(group,pat)!=0;
  }
 }
 if(model)fxUnref55(model);fxUnref55(pat);return ok;
}
#endif
