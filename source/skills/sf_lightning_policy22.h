#ifndef BTW_SF_LIGHTNING_POLICY22_H
#define BTW_SF_LIGHTNING_POLICY22_H
/* Pure policy shared by the DLL adapter and portable host checks. */
#include <stddef.h>
#include <stdint.h>
#include "sf_elemental_profile22.h"
#define SF22_SHOCK_DAMAGE 15
#define SF22_TARGET_RANGE 2
#define SF22_BEAM_RANGE 4000.f
#define SF22_BEAM_MESH_LENGTH 100.
#define SF22_CHAIN_RANGE 1400.f
#define SF22_VISITED_MAX 4
static int sf22_finite(float v){uint32_t bits=0;__builtin_memcpy(&bits,&v,sizeof(bits));return (bits&0x7f800000u)!=0x7f800000u&&v>=-10000000.f&&v<=10000000.f;}
static int sf22_segment_valid(const float start[3],const float end[3]){
 float d2=0.f;for(int i=0;i<3;i++){if(!sf22_finite(start[i])||!sf22_finite(end[i]))return 0;float d=end[i]-start[i];d2+=d*d;}
 return d2>.25f&&d2<=(SF22_BEAM_RANGE+1.f)*(SF22_BEAM_RANGE+1.f);
}
/* Rotate the beam's native +Y axis precisely, including almost -Y rays.
   Computing 1+Y through X*X+Z*Z avoids cancellation near the antipode. */
static int sf22_beam_quaternion(const float direction[3],double q[4]){
 if(!direction||!q)return 0;
 double d[3];double n2=0.;for(int i=0;i<3;i++){if(!sf22_finite(direction[i]))return 0;d[i]=direction[i];n2+=d[i]*d[i];}
 if(n2<=0.)return 0;double n=__builtin_sqrt(n2);for(int i=0;i<3;i++)d[i]/=n;
 double cross2=d[0]*d[0]+d[2]*d[2];
 if(cross2==0.){q[0]=d[1]<0.?1.:0.;q[1]=q[2]=0.;q[3]=d[1]<0.?0.:1.;return 1;}
 double w=d[1]<0.?cross2/(1.-d[1]):1.+d[1];double scale=1./__builtin_sqrt(cross2+w*w);
 q[0]=d[2]*scale;q[1]=0.;q[2]=-d[0]*scale;q[3]=w*scale;return 1;
}
static int sf22_beam_transform224(const float start[3],const float end[3],double rotation[4],double scale[3]){
 if(!sf22_segment_valid(start,end))return 0;
 float direction[3]={end[0]-start[0],end[1]-start[1],end[2]-start[2]};
 if(!sf22_beam_quaternion(direction,rotation))return 0;
 double dx=direction[0],dy=direction[1],dz=direction[2];
 scale[0]=scale[2]=1.;
 scale[1]=__builtin_sqrt(dx*dx+dy*dy+dz*dz)/SF22_BEAM_MESH_LENGTH;
 return 1;
}
static int sf22_pure_target_shock(const SfEnam *effects,size_t count){
 if(!effects||!count||count>64)return 0;int target=0;
 for(size_t i=0;i<count;i++){
  if(effects[i].range<0||effects[i].range>2)return 0;
  if(effects[i].range==SF22_TARGET_RANGE){if(effects[i].effectId!=SF22_SHOCK_DAMAGE)return 0;target=1;}
 }
 return target;
}
/* Weakness, paralysis and other non-elemental companions do not turn a shock
   spell into a flying orb. Keep genuine multi-element target spells on their
   original native projectile path. The zero-shock + poison catalog records
   are recognized separately by their exact existing profile. */
static int sf22_target_shock_spell(const SfEnam *effects,size_t count){
 if(!effects||!count||count>64)return 0;int shock=0;
 for(size_t i=0;i<count;i++){
  if(effects[i].range<0||effects[i].range>SF22_TARGET_RANGE)return 0;
  if(effects[i].range!=SF22_TARGET_RANGE)continue;
  if(effects[i].effectId==14||effects[i].effectId==16||effects[i].effectId==27)return 0;
  if(effects[i].effectId==SF22_SHOCK_DAMAGE)shock=1;
 }
 return shock;
}
static int sf22_visited(void *const *visited,unsigned count,void *ref){
 if(!ref)return 0;if(count>SF22_VISITED_MAX)count=SF22_VISITED_MAX;
 for(unsigned i=0;i<count;i++)if(visited[i]==ref)return 1;return 0;
}
static int sf22_visit(void **visited,unsigned char *count,void *ref){
 if(!visited||!count||!ref||*count>SF22_VISITED_MAX)return 0;
 if(sf22_visited(visited,*count,ref))return 1;
 if(*count==SF22_VISITED_MAX)return 0;visited[(*count)++]=ref;return 1;
}
static int sf22_chain_candidate(void *ref,void *caster,void *const *visited,unsigned count,int alive){
 return ref&&ref!=caster&&alive&&!sf22_visited(visited,count,ref);
}
#endif
