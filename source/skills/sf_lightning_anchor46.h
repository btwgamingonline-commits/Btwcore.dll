#ifndef BTW_SF_LIGHTNING_ANCHOR46_H
#define BTW_SF_LIGHTNING_ANCHOR46_H
/* Initial segments alone originate on the LIVE caster. A camera ray supplies
 * an aim point, never an emitter position. Child/chain segments keep their
 * previous contact origin. No scene pointer or aim result survives the cast. */
#define SF46_CAMERA_RAY_RVA 0x03db30u
typedef struct {
 unsigned char hit,pad[3];float normal[3],point[3];unsigned char align[4];
 SfPtr object;int refNum,contentFile;float ratio;unsigned char tail[4];
} Sf46AimRay;
_Static_assert(sizeof(Sf46AimRay)==0x48,"RenderingManager::RayResult ABI");
_Static_assert(offsetof(Sf46AimRay,point)==0x10,"ray world-space point");
typedef void *(*Sf46RayFn)(void*,Sf46AimRay*,float,float,float,unsigned char,unsigned char);
#ifndef SF46_NATIVE
#define SF46_NATIVE(type,rva) ((type)(host+(rva)))
#endif
static int sf46_camera_target(float point[3]){
 static const unsigned char sig[]={0x48,0x8b,0xc4,0x53,0x55,0x56,0x57,0x41,0x54,0x41,0x56,0x41,0x57,0x48,0x81,0xec,0xe0,0x00,0x00,0x00};
 if(!readable(host+SF46_CAMERA_RAY_RVA,sizeof(sig))||memcmp(host+SF46_CAMERA_RAY_RVA,sig,sizeof(sig)))return 0;
 void *world=current_world();if(!readable(world,0xb68))return 0;
 void *render=*(void**)((char*)world+0xb60);if(!readable(render,0x28))return 0;
 Sf46AimRay ray;memset(&ray,0,sizeof(ray));
 /* Unlike the command marker, an electrical attack MUST include actors. */
 SF46_NATIVE(Sf46RayFn,SF46_CAMERA_RAY_RVA)(render,&ray,.5f,.5f,SF22_BEAM_RANGE,1,0);
 if(!ray.hit)return 0;
 for(int i=0;i<3;i++){if(!sf22_finite(ray.point[i]))return 0;point[i]=ray.point[i];}return 1;
}
static int sf_lightning_anchor_initial(void *mgr,unsigned char *state,const SfPtr *caster,void *localCast,float spreadDegrees){
 if(!readable(mgr,0x20)||!readable(state,0x100)||state[0x70])return 0;
 void *node=*(void**)state,*physics=*(void**)((char*)mgr+0x18);
 if(!readable(node,0x128)||!physics)return 0;
 float start[3],dir[3];if(!sf_lightning_target_position(caster,start)){if(!sf_ptr_position(caster,start))return 0;/* sf_ptr_position already includes the torso +64. */}
 sf_forward_from_node(node,dir);
 if(localCast){
  float target[3];if(sf46_camera_target(target)){
   float aimed[3];for(int i=0;i<3;i++)aimed[i]=target[i]-start[i];
   float distance=sf_len3(aimed);
   if(distance>.5f&&distance<=SF22_BEAM_RANGE+512.f&&sf_norm3(aimed)){
    float a=spreadDegrees*.01745329251994329577f;
    sf_rotate_xy(aimed,sf_cos_poly(a),sf_sin_poly(a),dir);
   }
  }
 }
 for(int i=0;i<3;i++)if(!sf22_finite(dir[i]))return 0;
 int id=*(int*)(state+0x1c);
 void *p=SF46_NATIVE(void*(*)(void*,int),SF_GET_PROJECTILE_RVA)(physics,id);
 if(!readable(p,0x180)||!*((unsigned char*)p+0x8a))return 0;
 SF46_NATIVE(void(*)(void*,const float*),SF_PROJECTILE_SETPOS_RVA)(p,start);
 sf_set_node_position(node,start);sf_set_node_direction(node,dir);
 /* Update the SAME origin/orientation sent by ordinary casts and SFP7. This
    happens before copying origins[] and before the first collision sweep. */
 if(localCast&&readable((char*)localCast+SF_CAST_PROJECTILE_ORIGIN,7*sizeof(float))){
  float *po=(float*)((char*)localCast+SF_CAST_PROJECTILE_ORIGIN);
  for(int i=0;i<3;i++)po[i]=start[i];
  double q[4];sf_quat_from_forward(dir,q);for(int i=0;i<4;i++)po[i+3]=(float)q[i];
 }
 return 1;
}
#endif
