/* Compiled by test_netsync_replay.py against the production movement code. */
static void advance(PlayerSmoothState *s,float dt,ULONGLONG now){
#ifdef BASELINE_NETSYNC
    unsigned steps=(unsigned)(dt/.05f)+1u;
    PositionABI shown={0},direction={0};
    for(unsigned i=0;i<steps;i++)smooth_target(s,dt/steps,now,&shown,&direction);
#else
    present_frame(s,dt,now);
#endif
}

static void receive(PlayerSmoothState *s,const PositionABI *position,const PositionABI *direction,ULONGLONG now){
    if(snapshot_changed(s,position,direction))observe_snapshot(s,position,direction,now);
}

static unsigned noise_seed;
static unsigned replay_seed=17219u;
static unsigned random_value(void){
    noise_seed=noise_seed*1664525u+1013904223u;
    return noise_seed>>8;
}

static float segment(int t,int start,int end){
    return f_clamp((float)(t-start),0.f,(float)(end-start))*.001f;
}

static void pose(int t,PositionABI *p,PositionABI *d){
    *p=(PositionABI){0};
    *d=(PositionABI){0};
    p->pos[0]=255.f*segment(t,700,1600)+500.f*segment(t,1600,4100)
        -400.f*segment(t,4400,5200)+180.f*segment(t,8050,9500);
    p->pos[1]=320.f*segment(t,5200,6000);
    p->rot[2]=remainderf(3.f+.8f*segment(t,925,2400),6.28318530718f);
    if((t>=700&&t<4100)||(t>=8050&&t<9500))d->pos[1]=1.f;
    if(t>=4400&&t<5200)d->pos[1]=-1.f;
    if(t>=5200&&t<6000)d->pos[0]=1.f;
}

static void replay(const char *name,int streamMs,int drawMs,int latency,int jitter,int retransmission,int outage){
    PlayerSmoothState s={0};
    PositionABI p={0},d={0};
    enum { end=10700 };
    int delivered[end+1];
    int count=0,lastArrival=0;
    noise_seed=replay_seed;
    gStats=(BTWNetSyncStats){0};

    for(int sent=0;sent<=end;sent+=streamMs){
        int arrival=sent+latency;
        unsigned sample=random_value();
        if(jitter)arrival+=(int)(sample%(unsigned)(2*jitter+1))-jitter;
        if((int)(random_value()%100u)<retransmission)arrival+=95+(int)(random_value()%56u);
        if(outage&&sent>=2680&&sent<2935&&arrival<3000)arrival=3000;
        if(arrival<lastArrival)arrival=lastArrival;
        delivered[count++]=arrival;
        lastArrival=arrival;
    }

    int pending=0, now=0;
    hard_reset(&s,&p,&d,1000000u);
    for(unsigned frame=0;now<end;frame++){
        const int framePeriods[]={5,11,34,19,53,8,16,11,8};
        int step=drawMs?drawMs:framePeriods[frame%9u];
        now+=step;
        int observed=-1;
        while(pending<count&&delivered[pending]<=now){
            observed=pending*streamMs;
            pending++;
        }
        if(observed>=0){
            pose(observed,&p,&d);
            receive(&s,&p,&d,1000000u+(unsigned)now);
        }
        advance(&s,step*.001f,1000000u+(unsigned)now);
        assert(isfinite(s.presentedPos[0])&&isfinite(s.presentedPos[1])&&isfinite(s.playheadMs));
        printf("%s,%d,%.6f,%.6f,%.3f,%llu\n",name,now,
            s.presentedPos[0],s.presentedPos[1],s.playheadMs-1000000.,gStats.predictedFrames);
    }
}

#ifndef BASELINE_NETSYNC
static void test_timeline(void){
    PlayerSmoothState s={0};
    PositionABI p={0},d={0};
    gStats=(BTWNetSyncStats){0};
    d.pos[1]=1.f;
    hard_reset(&s,&p,&d,1000);
    for(unsigned t=1010;t<=1300;t+=10){
        p.pos[0]=(t-1000)*.6f;
        receive(&s,&p,&d,t);
        advance(&s,.01f,t);
    }
    assert(s.timelineCount==31&&s.presentedPos[0]<p.pos[0]);
    double previous=s.playheadMs;
    for(unsigned t=1310;t<2200;t+=10){
        advance(&s,.01f,t);
        assert(s.playheadMs>=previous);
        previous=s.playheadMs;
    }
    assert(s.playheadMs==1420.&&gStats.predictedFrames>0);
    assert(s.presentedPos[0]>=p.pos[0]&&s.presentedPos[0]<=p.pos[0]+80.001f);

    float frozen=s.presentedPos[0];
    p.pos[0]=frozen+42.f;
    receive(&s,&p,&d,2200);
    assert(s.timelineCount==1&&s.historyCount==0);
    advance(&s,.01f,2200);
    assert(s.presentedPos[0]>frozen&&s.presentedPos[0]<frozen+1.f);
    d.pos[1]=0.f;
    receive(&s,&p,&d,2210);
    for(unsigned t=2210;t<=3200;t+=10)advance(&s,.01f,t);
    assert(s.presentedPos[0]==p.pos[0]);
    assert(movement_length(s.presentedVelocity)==0.f);

    p.pos[0]+=1200.f;
    receive(&s,&p,&d,3210);
    assert(s.timelineCount==1&&s.presentedPos[0]==p.pos[0]);
    assert(gStats.hardResets==1u);

    d.pos[1]=1.f;
    for(unsigned t=3220;t<=4200;t+=10){
        float base=p.pos[0];
        p.pos[0]=base+2.f;
        receive(&s,&p,&d,t);
        unsigned count=s.timelineCount;
        p.pos[0]=base+3.f;
        receive(&s,&p,&d,t);
        assert(s.timelineCount==count);
        assert(timeline_at(&s,s.timelineCount-1)->position[0]==p.pos[0]);
    }
    assert(s.timelineCount==TIMELINE_CAPACITY);
    TimelineTarget target;
    (void)timeline_target(&s,.01f,4200.,&target);
    assert(isfinite(target.position[0])&&isfinite(target.velocity[0]));

    hard_reset(&s,&p,&d,5000);
    p.pos[0]+=6.f;
    receive(&s,&p,&d,5010);
    p.pos[0]+=6.f;
    receive(&s,&p,&d,5020);
    p.pos[0]-=3.f;
    receive(&s,&p,&d,5030);
    memcpy(target.position,p.pos,sizeof(target.position));
    assert(timeline_predict(&s,timeline_at(&s,3),5060.,&target));
    assert(target.velocity[0]<0.f&&target.position[0]<p.pos[0]);
}

static ULONGLONG fixtureNow=1000;
static unsigned fixtureThread=1;
static unsigned nativeCalls,moveCalls,rotateCalls;
static float lastScenePosition[3];
static double lastSceneRotation[4];
static double fixtureQuaternion[4];

static ULONGLONG GetTickCount64(void){return fixtureNow;}
static DWORD GetCurrentThreadId(void){return fixtureThread;}
static int readable(const void *p,size_t n){return p!=NULL&&n>0;}

#include "remote_movement53.h"

static void fixture_move(void *renderer,const NetSyncPtr *ptr,const NetSyncVec *p){
    (void)renderer;(void)ptr;
    moveCalls++;
    memcpy(lastScenePosition,p->value,sizeof(lastScenePosition));
}
static void fixture_rotate(void *renderer,const NetSyncPtr *ptr,const double *q){
    (void)renderer;(void)ptr;
    rotateCalls++;
    memcpy(lastSceneRotation,q,sizeof(lastSceneRotation));
}
static void fixture_update(void *player,float dt){
    nativeCalls++;
    if(dt>=.1f)return;
    const NetSyncPtr *ptr=(const NetSyncPtr *)((char *)player+REFERENCE_OFF+8);
    const PositionABI *raw=(const PositionABI *)((char *)player+POSITION_OFF);
    NetSyncVec move={{raw->pos[0],raw->pos[1],raw->pos[2]}};
    netsync_render_move_hook(NULL,ptr,&move);
    netsync_render_rotate_hook(NULL,ptr,fixtureQuaternion);
}

static void test_remote_hook(void){
    _Alignas(8) unsigned char ref[0x190]={0};
    _Alignas(8) unsigned char player[REFERENCE_OFF+32]={0};
    uintptr_t refValidity=1;
    void *renderNode=ref;
    memcpy(ref+8,&refValidity,sizeof(refValidity));
    memcpy(ref+0x188,&renderNode,sizeof(renderNode));
    memcpy(player+REFERENCE_OFF,&renderNode,sizeof(renderNode));
    NetSyncPtr *ptr=(NetSyncPtr *)(player+REFERENCE_OFF+8);
    *ptr=(NetSyncPtr){ref,(void *)0x1000,NULL};
    PositionABI *p=(PositionABI *)(player+POSITION_OFF);
    PositionABI *d=(PositionABI *)(player+DIRECTION_OFF);
    d->pos[1]=1.f;
    gInstalled=gEnabled=1;
    gUpdateOriginal=fixture_update;
    gRenderMoveOriginal=fixture_move;
    gRenderRotateOriginal=fixture_rotate;
    fixtureQuaternion[2]=sin(3.13/2.);
    fixtureQuaternion[3]=cos(3.13/2.);
    netsync_update_hook(player,.016f);
    assert(moveCalls==1&&rotateCalls==1&&lastScenePosition[0]==0.f);
    for(unsigned i=1;i<=25;i++){
        fixtureNow+=16;
        p->pos[0]=i*5.f;
        unsigned char before[sizeof(player)];
        memcpy(before,player,sizeof(player));
        netsync_update_hook(player,.016f);
        assert(memcmp(before,player,sizeof(player))==0);
    }
    assert(lastScenePosition[0]>80.f&&lastScenePosition[0]<p->pos[0]);
    fixtureQuaternion[2]=sin(-3.13/2.);
    fixtureQuaternion[3]=cos(-3.13/2.);
    fixtureNow+=16;
    netsync_update_hook(player,.016f);
    assert(fabs(lastSceneRotation[2])>.999); /* crossed +/- pi by the short arc */
    double norm=0.;
    for(int i=0;i<4;i++)norm+=lastSceneRotation[i]*lastSceneRotation[i];
    assert(fabs(norm-1.)<1e-12);

    fixtureNow+=16;
    ptr->cell=(void *)0x2000;
    p->pos[0]=20000.f;
    netsync_update_hook(player,.016f);
    assert(lastScenePosition[0]==20000.f);
    p->pos[0]=20020.f;
    fixtureNow+=160;
    unsigned moves=moveCalls;
    netsync_update_hook(player,.16f);
    assert(moveCalls==moves&&nativeCalls==29); /* native low FPS guard */
    fixtureNow+=16;
    fixtureThread=2;
    netsync_update_hook(player,.016f);
    assert(lastScenePosition[0]==p->pos[0]);
    fixtureThread=1;
    gEnabled=0;

    NetSyncVec native={{600.f,40.f,3.f}};
    netsync_render_move_hook(NULL,ptr,&native);
    assert(lastScenePosition[0]==600.f&&lastScenePosition[1]==40.f);
    gEnabled=1;
    /* An unmatched NPC gets the native transform even if this hook is live. */
    NetSyncPtr npc={ref,(void *)0x3000,NULL};
    netsync_render_move_hook(NULL,&npc,&native);
    assert(lastScenePosition[0]==600.f&&lastScenePosition[1]==40.f);
}
#endif

static void benchmark(void){
    enum { actors=128, frames=6500 };
    static PlayerSmoothState tracks[actors];
    struct timespec start,end;
    PositionABI p={0},d={0};
    d.pos[1]=1.f;
    for(unsigned i=0;i<actors;i++)hard_reset(&tracks[i],&p,&d,1000);
    clock_gettime(CLOCK_MONOTONIC,&start);
    for(unsigned i=0;i<frames;i++){
        for(unsigned n=0;n<actors;n++){
            p.pos[0]=i*4.f+n;
            p.pos[1]=i*.4f;
            receive(&tracks[n],&p,&d,1016u+i*16u);
            advance(&tracks[n],.016f,1016u+i*16u);
        }
    }
    clock_gettime(CLOCK_MONOTONIC,&end);
    double elapsed=(end.tv_sec-start.tv_sec)*1e9+(end.tv_nsec-start.tv_nsec);
    printf("%zu,%.1f,%.6f\n",sizeof(PlayerSmoothState),elapsed/(actors*frames),tracks[actors-1].presentedPos[0]);
}

int main(int argc,char **argv){
    if(argc==2&&strcmp(argv[1],"bench")==0){benchmark();return 0;}
    if(argc==2)replay_seed=(unsigned)strtoul(argv[1],NULL,10);
#ifndef BASELINE_NETSYNC
    test_timeline();
    test_remote_hook();
#endif
    replay("clean_60",16,16,25,0,0,0);
    replay("clean_30",33,33,25,0,0,0);
    replay("jitter_100rtt",16,16,50,22,2,0);
    replay("jitter_200rtt",33,0,100,38,5,0);
    replay("burst_pause",16,7,50,18,2,1);
    return 0;
}
