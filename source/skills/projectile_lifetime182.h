#ifndef BTW_PROJECTILE_LIFETIME182_H
#define BTW_PROJECTILE_LIFETIME182_H

/* A bounded sample of engine state, in seconds of simulated motion. */
typedef struct {
 float position[3];
 float stationary;
 unsigned sampled;
} SfProjectileMotion182;

static int sf_valid_projectile_position182(const float p[3]){
 for(unsigned i=0;i<3;i++)if(!(p[i]>=-1.e10f&&p[i]<=1.e10f))return 0;
 return 1;
}
static int sf_valid_projectile_origin182(const float origin[7]){
 if(!sf_valid_projectile_position182(origin))return 0;
 float squared=0.f;
 for(unsigned i=3;i<7;i++)squared+=origin[i]*origin[i];
 return squared>.5f&&squared<1.5f;
}
static int sf_projectile_stalled182(SfProjectileMotion182 *motion,const float p[3],float elapsed){
 if(!sf_valid_projectile_position182(p))return 1;
 if(!motion->sampled){
  motion->sampled=1;
  for(unsigned i=0;i<3;i++)motion->position[i]=p[i];
  return 0;
 }
 float moved=0.f;
 for(unsigned i=0;i<3;i++){
  float d=p[i]-motion->position[i];moved+=d*d;
 }
 if(moved>=.015625f){
  for(unsigned i=0;i<3;i++)motion->position[i]=p[i];
  motion->stationary=0.f;
 }else motion->stationary+=elapsed;
 return motion->stationary>=3.f;
}
static int sf_new_projectile_id182(int previous,int next){return next>=0&&next!=previous;}
#endif
