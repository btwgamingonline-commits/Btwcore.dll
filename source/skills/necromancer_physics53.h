#ifndef BTW_NECROMANCER_PHYSICS53_H
#define BTW_NECROMANCER_PHYSICS53_H
/* TES3MP 0.8.1 Bullet support queries. RenderingManager's OSG segment can
 * intersect placed meshes while missing the terrain height field. The native
 * result has POSITION before NORMAL; it is not RenderingManager::RayResult. */
#define BTW_N53_PHYSICS_RAY_RVA 0x319fd0u
#define BTW_N53_PHYSICS_VTABLE_RVA 0x7bc028u
typedef struct {
 unsigned char hit,pad[3];float point[3],normal[3];
 unsigned char alignPtr[4];SfPtr object;
} BtwN53PhysicsRay;
typedef struct {void *begin,*end,*capacity;} BtwN53EmptyVector;
_Static_assert(sizeof(BtwN53PhysicsRay)==0x38,"TES3MP Physics RayCastingResult");
_Static_assert(offsetof(BtwN53PhysicsRay,point)==4,"physics position precedes normal");
_Static_assert(offsetof(BtwN53PhysicsRay,normal)==0x10,"physics world normal");
typedef void *(*BtwN53PhysicsRayFn)(void *,BtwN53PhysicsRay *,const float *,const float *,const SfPtr *,BtwN53EmptyVector *,int,int);
static int sf_n53_physics_abi(void){
 static const unsigned char getter[]={0x48,0x8b,0x81,0x50,0x0b,0,0,0xc3};
 static const unsigned char ray[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
 return sf_n44_signature(0x26a690u,getter,sizeof(getter))&&sf_n44_signature(BTW_N53_PHYSICS_RAY_RVA,ray,sizeof(ray));
}
static int sf_n53_physics_ray(void *world,const float from[3],const float to[3],BtwN44Ray *out){
 if(!out||!sf_n44_finite3(from)||!sf_n44_finite3(to)||!readable(world,0xb58))return 0;
 void *physics=*(void**)((char*)world+0xb50);
 if(!readable(physics,8)||*(void**)physics!=host+BTW_N53_PHYSICS_VTABLE_RVA||!sf_n53_physics_abi())return 0;
 BtwN53PhysicsRay hit;SfPtr ignore={0};BtwN53EmptyVector targets={0};memset(&hit,0,sizeof(hit));
 /* World|Door|HeightMap = 1|2|8. Exclude actors, projectiles and water;
  * ClosestNotMeRayResultCallback still selects bridges/rocks before land. */
 BTW_N44_NATIVE(BtwN53PhysicsRayFn,BTW_N53_PHYSICS_RAY_RVA)(physics,&hit,from,to,&ignore,&targets,11,255);
 if(!hit.hit||!sf_n44_finite3(hit.point)||!sf_n44_finite3(hit.normal))return 0;
 float n2=0;for(int i=0;i<3;i++)n2+=hit.normal[i]*hit.normal[i];if(!(n2>=.25f&&n2<=4.f))return 0;
 memset(out,0,sizeof(*out));out->hit=1;
 memcpy(out->point,hit.point,12);memcpy(out->normal,hit.normal,12);return 1;
}
static int sf_n53_support(void *world,const float point[3],BtwN44Ray *out){
 /* A short segment about the actual crosshair hit avoids selecting an
  * overhead bridge when the player clicked the ground below it. */
 float from[3]={point[0],point[1],point[2]+8.f};
 float to[3]={point[0],point[1],point[2]-16.f};
 return sf_n53_physics_ray(world,from,to,out);
}
#endif
