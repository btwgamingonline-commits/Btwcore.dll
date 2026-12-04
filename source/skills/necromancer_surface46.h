#ifndef BTW_NECROMANCER_SURFACE46_H
#define BTW_NECROMANCER_SURFACE46_H
/* RenderingManager::castRay: native MODEL-space scene segment, unlike the
   projection-space cursor ray. The RC46 ABI test checks the shipped EXE. */
#define BTW_N46_SCENE_RAY_RVA 0x03dd50u
#define BTW_N46_PAT_VTABLE_RVA 0x7910a0u
#define BTW_N46_DIRTY_BOUND_IAT 0x78a5a0u
#define BTW_N46_EFFECT_MAX 128u
typedef void *(*BtwN46SceneRayFn)(void *,BtwN44Ray *,const float *,const float *,unsigned char,unsigned char);
static double sf_n46_sqrt(double x){double r=x>1.?x:1.;for(int i=0;i<20;i++)r=(r+x/r)*.5;return r;}
static int sf_n46_normal(const float input[3],float n[3]){
 if(!sf_n44_finite3(input))return 0;
 double d=0;for(int i=0;i<3;i++)d+=(double)input[i]*input[i];
 if(!(d>=.25&&d<=4.))return 0;double len=sf_n46_sqrt(d);
 for(int i=0;i<3;i++)n[i]=(float)(input[i]/len);
 /* Ground placement: reject walls/undersides rather than orienting the
    marker through an adjacent wall or ceiling. */
 return n[2]>=.2f;
}
static int sf_n46_surface_abi(void){
 static const unsigned char ray[]={0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x6c,0x24,0x20,0x56,0x57,0x41,0x54,0x41,0x56,0x41,0x57,0x48,0x81,0xec,0xc0,0,0,0};
 return sf_n44_signature(BTW_N46_SCENE_RAY_RVA,ray,sizeof(ray))&&
  readable(host+BTW_N46_PAT_VTABLE_RVA,8)&&readable(host+BTW_N46_DIRTY_BOUND_IAT,8);
}
static int sf_n46_effect_keys(void *manager,void **keys,size_t *count){
 *count=0;if(!readable(manager,0x10))return 0;
 size_t expected=*(size_t*)((char*)manager+8);if(expected>=BTW_N46_EFFECT_MAX)return 0;
 void *head=*(void**)manager;if(!readable(head,0x20))return 0;
 void *node=*(void**)head;
 while(node!=head){
  if(!readable(node,0x28)||*((unsigned char*)node+0x19)||*count>=expected)return 0;
  keys[(*count)++]=*(void**)((char*)node+0x20);
  void *right=*(void**)((char*)node+0x10);if(!readable(right,0x20))return 0;
  if(!*((unsigned char*)right+0x19)){
   node=right;unsigned hops=0;
   for(;;){if(!readable(node,0x20)||++hops>BTW_N46_EFFECT_MAX)return 0;void *left=*(void**)node;if(!readable(left,0x20))return 0;if(*((unsigned char*)left+0x19))break;node=left;}
  }else{
   void *parent=*(void**)((char*)node+8);unsigned hops=0;
   while(parent!=head){if(!readable(parent,0x20)||++hops>BTW_N46_EFFECT_MAX)return 0;if(node!=*(void**)((char*)parent+0x10))break;node=parent;parent=*(void**)((char*)parent+8);}
   node=parent;
  }
 }
 return *count==expected;
}
static void *sf_n46_new_effect(void **before,size_t b,void **after,size_t a){
 void *found=0;for(size_t i=0;i<a;i++){int old=0;for(size_t j=0;j<b;j++)if(after[i]==before[j])old=1;
  if(!old){if(found)return 0;found=after[i];}}
 return found;
}
static void sf_n46_rotate(const double q[4],float x,float y,float out[3]){
 /* Unit quaternion applied to a point in the authored marker's XY plane. */
 double tx=-2.*q[2]*y,ty=2.*q[2]*x,tz=2.*(q[0]*y-q[1]*x);
 out[0]=(float)(x+q[3]*tx+q[1]*tz-q[2]*ty);
 out[1]=(float)(y+q[3]*ty+q[2]*tx-q[0]*tz);
 out[2]=(float)(q[3]*tz+q[0]*ty-q[1]*tx);
}
static int sf_n46_surface_marker(void *world,const float point[3],const float inputNormal[3]){
 float n[3];if(!sf_n46_normal(inputNormal,n)||!sf_n46_surface_abi())return 0;
 void *render=*(void**)((char*)world+0xb60);if(!readable(render,0xe8))return 0;
 void *manager=*(void**)((char*)render+0xe0),*before[BTW_N46_EFFECT_MAX],*after[BTW_N46_EFFECT_MAX];size_t b=0,a=0;
 if(!sf_n46_effect_keys(manager,before,&b)||b+1>=BTW_N46_EFFECT_MAX)return 0;
 /* +Z -> surface normal. Keep the original mesh, finite lifetime and depth
    testing. A horizontal plane at centre Z clips into exterior slopes. */
 double q[4]={-n[1],n[0],0.,1.+n[2]},ql=sf_n46_sqrt(2.*(1.+n[2]));
 for(int i=0;i<4;i++)q[i]/=ql;
 float lift=2.f;
 /* Collision height and visible terrain LOD need not coincide. Cover the
    original camera-visible centre without adding this lift to the AI goal. */
 if(sfN53AimRenderValid){
  float visualHeight=0;for(int i=0;i<3;i++)visualHeight+=(sfN53AimRenderPoint[i]-point[i])*n[i];
  if(visualHeight+2.f>lift)lift=visualHeight+2.f;
 }
 static const float circle[16][2]={{1,0},{.9238795f,.3826834f},{.7071068f,.7071068f},{.3826834f,.9238795f},{0,1},{-.3826834f,.9238795f},{-.7071068f,.7071068f},{-.9238795f,.3826834f},{-1,0},{-.9238795f,-.3826834f},{-.7071068f,-.7071068f},{-.3826834f,-.9238795f},{0,-1},{.3826834f,-.9238795f},{.7071068f,-.7071068f},{.9238795f,-.3826834f}};
 /* Sixteen bounded probe positions only when a command is placed. Radius 37 covers
    the existing ring/pointers. Ray direction follows the surface normal,
    preserving the intended surface on slopes, bridges and indoor floors.
    RC53 uses at most two physics rays and one scene fallback per position. */
 for(int k=0;k<16;k++){
  float v[3],nearFrom[3],from[3],to[3];sf_n46_rotate(q,circle[k][0]*37.f,circle[k][1]*37.f,v);
  for(int i=0;i<3;i++){nearFrom[i]=point[i]+v[i]+n[i]*2.f;from[i]=point[i]+v[i]+n[i]*48.f;to[i]=point[i]+v[i]-n[i]*12.f;}
  BtwN44Ray hit;memset(&hit,0,sizeof(hit));
  /* Prefer support at/below the clicked tangent plane. This preserves ground
     beneath an overhead bridge; retry higher only for a protruding bump. */
  if(!sf_n53_physics_ray(world,nearFrom,to,&hit)&&!sf_n53_physics_ray(world,from,to,&hit))
   BTW_N44_NATIVE(BtwN46SceneRayFn,BTW_N46_SCENE_RAY_RVA)(render,&hit,from,to,1,1);
  float hn[3];if(!hit.hit||!sf_n44_finite3(hit.point)||!sf_n46_normal(hit.normal,hn))continue;
  float facing=0,height=0;for(int i=0;i<3;i++){facing+=hn[i]*n[i];height+=(hit.point[i]-point[i]-v[i])*n[i];}
  if(facing>=.35f&&height>=-12.f&&height<=48.f&&height+2.f>lift)lift=height+2.f;
 }
 float draw[3];for(int i=0;i<3;i++)draw[i]=point[i]+n[i]*lift;
 NativeString model=borrowed("meshes\\btw\\necromancer44\\command_marker.nif"),empty=borrowed("");
 BTW_N44_NATIVE(BtwN44EffectFn,BTW_N44_SPAWN_EFFECT_RVA)(world,&model,&empty,draw,1.f,0);
 /* EffectManager retains ownership. Select only the newly spawned PAT and
    release every local pointer before returning; no per-frame node access. */
 if(!sf_n46_effect_keys(manager,after,&a))return 1;
 void *node=sf_n46_new_effect(before,b,after,a);
 if(!readable(node,0x158)||*(void**)node!=host+BTW_N46_PAT_VTABLE_RVA)return 1;
 for(int i=0;i<3;i++)*(double*)((char*)node+0xf0+i*8)=draw[i];
 for(int i=0;i<4;i++)*(double*)((char*)node+0x108+i*8)=q[i];
 void (*dirty)(void*)=0;memcpy(&dirty,host+BTW_N46_DIRTY_BOUND_IAT,sizeof(dirty));if(dirty)dirty(node);
 return 1;
}
#endif
