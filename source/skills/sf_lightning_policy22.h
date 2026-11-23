#ifndef BTW_SF_LIGHTNING_POLICY22_H
#define BTW_SF_LIGHTNING_POLICY22_H
/* Pure policy shared by the DLL adapter and portable host checks. */
#include <stddef.h>
#include <stdint.h>
#include "sf_elemental_profile22.h"
#define SF22_SHOCK_DAMAGE 15
#define SF22_TARGET_RANGE 2
#define SF22_BEAM_RANGE 4000.f
#define SF22_CHAIN_RANGE 1400.f
#define SF22_VISITED_MAX 4
#define SF22_EFFECT_KEYS_MAX 128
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
/* Identify exactly one new renderer-owned key. Ambiguity fails closed. */
static void *sf22_unique_new_key(void *const *before,size_t beforeCount,void *const *after,size_t afterCount){
 if(beforeCount>SF22_EFFECT_KEYS_MAX||afterCount!=beforeCount+1||afterCount>SF22_EFFECT_KEYS_MAX)return 0;
 void *added=0;unsigned found=0;
 for(size_t i=0;i<afterCount;i++){
  if(!after[i])return 0;for(size_t j=0;j<i;j++)if(after[j]==after[i])return 0;int known=0;
  for(size_t k=0;k<beforeCount;k++)if(before[k]==after[i]){known=1;break;}
  if(!known){added=after[i];found++;}
 }
 for(size_t k=0;k<beforeCount;k++){int present=0;for(size_t i=0;i<afterCount;i++)if(before[k]&&before[k]==after[i]){present=1;break;}if(!present)return 0;}
 return found==1?added:0;
}
#endif
