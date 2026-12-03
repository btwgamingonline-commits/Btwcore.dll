#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../source/skills/projectile_lifetime182.h"
#include "../source/skills/cast_hand_sync_codec.h"
typedef struct { short effectId; signed char skill,attribute; int range,area,duration,magnMin,magnMax; } SfEnam;
#include "../source/skills/sf_lightning_policy22.h"
#include "../source/skills/sf_lightning_trace22.h"

static void check_beam(const float start[3],const float end[3]){
 double q[4],scale[3];
 assert(sf22_beam_transform224(start,end,q,scale));
 assert(scale[0]==1.&&scale[2]==1.);
 double tip=SF22_BEAM_MESH_LENGTH*scale[1];
 /* Image of the mesh tip after rotating its local +Y axis. */
 double direction[]={2*(q[0]*q[1]-q[3]*q[2]),1-2*(q[0]*q[0]+q[2]*q[2]),2*(q[1]*q[2]+q[3]*q[0])};
 for(int i=0;i<3;i++)assert(fabs(start[i]+tip*direction[i]-end[i])<.0001);
}
typedef struct {
 float position[3],impact[3];
 int hit,beamCount,cleanupCount;
} BeamTrace;
static void sweep(void *context,const float *requested){
 BeamTrace *trace=context;
 memcpy(trace->position,trace->hit?trace->impact:requested,sizeof(trace->position));
}
static void position(void *context,float *out){
 BeamTrace *trace=context;
 memcpy(out,trace->position,sizeof(trace->position));
}
static int active(void *context){return !((BeamTrace *)context)->hit;}
static void cleanup(void *context){((BeamTrace *)context)->cleanupCount++;}
static void beam(void *context,const float *start,const float *end){
 BeamTrace *trace=context;
 assert(memcmp(end,trace->position,sizeof(trace->position))==0);
 check_beam(start,end);
 trace->beamCount++;
}
static void test_lightning(void){
 const float start[]={15.f,45.f,70.f};
 const float ends[][3]={{15,245,70},{15,-155,70},{15.01f,-155,70.001f},{3010,809,97},{15,45,140}};
 for(unsigned i=0;i<sizeof(ends)/sizeof(ends[0]);i++)check_beam(start,ends[i]);
 double q[4],scale[3];
 assert(!sf22_beam_transform224(start,start,q,scale));
 assert(!sf22_beam_transform224(start,(float[]){NAN,45,70},q,scale));
 assert(!sf22_beam_transform224(start,(float[]){15,4047,70},q,scale));
 const Sf22TraceOps ops={sweep,position,active,cleanup,beam};
 BeamTrace trace={.impact={36,90,82},.hit=1};
 float actual[3],next[3];
 assert(sf22_trace(&ops,&trace,start,ends[3],actual)==1);
 assert(actual[0]==36&&trace.beamCount==1&&!trace.cleanupCount);
 trace.hit=0;
 assert(sf22_trace(&ops,&trace,actual,ends[3],next)==0);
 assert(next[0]==ends[3][0]&&trace.beamCount==2&&trace.cleanupCount==1);
 puts("PASS lightning beam: physical endpoint, next segment, miss, stretch and antipodal rotation");
}

int main(void){
 test_lightning();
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
