#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../birds_policy.h"
static unsigned checks,rayCalls;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#x);exit(1);}}while(0)
static float distance;
static float ray(void *unused,float x,float y,float z,float height) {
    (void)unused;(void)x;(void)y;(void)z;(void)height;++rayCalls;return distance;
}
int main(void) {
    CHECK(birds_record("ab01bird_01",11));CHECK(birds_record("XX_AB01BIRD_02",13));
    CHECK(!birds_record("cliff racer",11));CHECK(!birds_record("ab01bir",7));
    CHECK(!birds_record(0,100));CHECK(!birds_record("ab01bird",192));
    BirdsConfig cfg=birds_config(1,3000,1000,8);
    CHECK(birds_config(1,-1,0,100).height==800);CHECK(birds_config(0,99999,100000,-5).maxRaysPerSecond==1);
    BirdsState all={0};BirdState *b=birds_slot(&all,(void *)1,(void *)2,123,1000);
    distance=100.f;float z=birds_move(&all,&cfg,b,1000,20,30,100,ray,0);
    CHECK(z==3000.f&&b->offset==2900.f&&rayCalls==1); /* instant first correction */
    for(unsigned i=1;i<1000;++i)birds_move(&all,&cfg,b,1000+i,20,30,100,ray,0);
    CHECK(rayCalls==1); /* one bird, never a per-frame ray */
    distance=3000.f;z=birds_move(&all,&cfg,b,2000,21,32,100,ray,0);
    CHECK(z==3000.f&&rayCalls==2);
    distance=100.f;z=birds_move(&all,&cfg,b,3000,21,32,-2000,ray,0);
    CHECK(b->rising&&z>900.f&&z<3800.f); /* slow emergency lift */
    float before=z;
    z=birds_move(&all,&cfg,b,3250,21,32,-2000,ray,0);CHECK(z>before);
    distance=3000.f;z=birds_move(&all,&cfg,b,4000,40000,32,4000,ray,0);
    CHECK(z==4000.f&&!b->rising); /* teleport discards old cosmetic offset */
    BirdsState budget={0};rayCalls=0;distance=3000.f;
    for(unsigned frame=0;frame<2000;++frame) {
        unsigned long long now=10000+frame;
        for(unsigned i=0;i<64;++i) {
            BirdState *q=birds_slot(&budget,(void *)(size_t)(i+1),(void *)(size_t)(i+100),i+1,now);
            CHECK(q!=0);birds_move(&budget,&cfg,q,now,0,0,3000,ray,0);
        }
    }
    CHECK(rayCalls==16);CHECK(birds_slot(&budget,(void *)1000,(void *)1001,1,12000)==0);
    for(unsigned frame=2000;frame<16000;++frame) {
        unsigned long long now=10000+frame;
        for(unsigned i=0;i<64;++i) {
            BirdState *q=birds_slot(&budget,(void *)(size_t)(i+1),(void *)(size_t)(i+100),i+1,now);
            birds_move(&budget,&cfg,q,now,0,0,3000,ray,0);
        }
    }
    CHECK(rayCalls==128);
    for(unsigned i=0;i<64;++i)CHECK(budget.slots[i].sampled&&budget.slots[i].ray>=18000);
    CHECK(birds_slot(&budget,(void *)1000,(void *)1001,1,32000)!=0);
    BirdsState bad={0};b=birds_slot(&bad,(void *)1,(void *)2,123,1);distance=NAN;
    CHECK(birds_move(&bad,&cfg,b,1,0,0,100,ray,0)==100);
    printf("PASS birds: %u assertions; initial lift, smooth recovery, record matching, teleport reset, fixed 64 slots, 128 rays / 16 seconds across 1024000 updates, fair sampling for all 64 birds, invalid ray.\n",checks);
    return 0;
}
