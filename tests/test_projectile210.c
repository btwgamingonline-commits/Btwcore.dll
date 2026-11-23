#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "../source/skills/projectile_lifetime182.h"
#include "../source/skills/cast_hand_sync_codec.h"
int main(void){
 float origin[]={1,2,3,0,0,0,1};
 assert(sf_valid_projectile_origin182(origin));origin[0]=NAN;assert(!sf_valid_projectile_origin182(origin));
 origin[0]=0;origin[6]=0;assert(!sf_valid_projectile_origin182(origin));
 assert(!sf_new_projectile_id182(5,5)&&!sf_new_projectile_id182(5,-1)&&sf_new_projectile_id182(5,6));
 SfProjectileMotion182 state={0};float p[3]={0};
 assert(!sf_projectile_stalled182(&state,p,.5f));p[0]=2;
 for(int i=0;i<6;++i)assert(!sf_projectile_stalled182(&state,p,.5f));
 assert(sf_projectile_stalled182(&state,p,.5f));p[1]=1;assert(!sf_projectile_stalled182(&state,p,.5f));
 for(int h=0;h<2;++h)for(int r=0;r<3;++r)for(int p=1;p<=3;++p){
  BtwCastHandSyncFrame src={h,r,200,p,750001},out={0};char msg[BTW_CAST_HAND_SYNC_TEXT_MAX];
  size_t n=btw_cast_hand_sync_encode(msg,&src);assert(n&&btw_cast_hand_sync_decode(msg,n,&out));
  assert(out.hand==h&&out.range==r&&out.phase==p&&out.sequence==src.sequence);
  assert(!btw_cast_hand_sync_decode(msg,n+1,&out));
 }
 puts("PASS valid origins, duplicate IDs, stalled flight and recovery, 18 hand/range/phase codec round-trips");
}
