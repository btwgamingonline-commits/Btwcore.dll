/* TES3MP 0.8.1 delivers player position reliably in order. The update hook
   sees only the latest state for a frame, with no wire timestamp or sequence.
   All times in this ring are local observation times. */
#define TIMELINE_PREDICTION_MS 120u
#define TIMELINE_MIN_DELAY_MS 50.f
#define TIMELINE_MAX_DELAY_MS 220.f

typedef struct {
    float position[3];
    float velocity[3];
} TimelineTarget;

static float movement_length(const float v[3]){
    return __builtin_sqrtf(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);
}

static void movement_limit(float v[3], float limit){
    float squared=v[0]*v[0]+v[1]*v[1]+v[2]*v[2];
    if(squared<=limit*limit)return;
    float scale=limit/__builtin_sqrtf(squared);
    for(int i=0;i<3;i++)v[i]*=scale;
}

static int snapshot_changed(const PlayerSmoothState *s, const PositionABI *p, const PositionABI *d){
    if(!s->initialized)return 1;
    for(int i=0;i<3;i++){
        if(f_abs(p->pos[i]-s->rawPosition.pos[i])>.0001f||
           f_abs(angle_delta(p->rot[i],s->rawPosition.rot[i]))>.00001f||
           f_abs(d->pos[i]-s->rawDirection.pos[i])>.00001f||
           f_abs(d->rot[i]-s->rawDirection.rot[i])>.00001f)return 1;
    }
    return 0;
}

static const TimelineSample *timeline_at(const PlayerSmoothState *s, unsigned i){
    return &s->timeline[(s->timelineHead+TIMELINE_CAPACITY-s->timelineCount+i)%TIMELINE_CAPACITY];
}

static void timeline_push(PlayerSmoothState *s, const PositionABI *p, const PositionABI *d, ULONGLONG now){
    unsigned index=s->timelineHead;
    if(s->timelineCount&&timeline_at(s,s->timelineCount-1)->time==now){
        index=(index+TIMELINE_CAPACITY-1)%TIMELINE_CAPACITY;
    }else{
        s->timelineHead=(index+1)%TIMELINE_CAPACITY;
        if(s->timelineCount<TIMELINE_CAPACITY)s->timelineCount++;
    }
    TimelineSample *sample=&s->timeline[index];
    sample->time=now;
    memcpy(sample->position,p->pos,sizeof(sample->position));
    sample->moving=max3abs(d->pos[0],d->pos[1],d->pos[2])>=.001f;
    s->rawPosition=*p;
    s->rawDirection=*d;
    s->lastSnapshotMs=now;
}

static void timeline_reseed(PlayerSmoothState *s, const PositionABI *p, const PositionABI *d, ULONGLONG now){
    s->timelineCount=0;
    s->timelineHead=0;
    s->playheadReady=0;
    s->historyCount=0;
    s->historyHead=0;
    s->avgGapMs=16.67f;
    s->jitterMs=0.f;
    timeline_push(s,p,d,now);
}

static void hard_reset(PlayerSmoothState *s, const PositionABI *p, const PositionABI *d, ULONGLONG now){
    s->rotationReady=0;
    s->rotationAdvanced=0;
    timeline_reseed(s,p,d,now);
    memcpy(s->presentedPos,p->pos,sizeof(s->presentedPos));
    memset(s->presentedVelocity,0,sizeof(s->presentedVelocity));
    memset(s->guideVelocity,0,sizeof(s->guideVelocity));
    s->lastSeenMs=now;
    s->initialized=1;
}

static void observe_snapshot(PlayerSmoothState *s, const PositionABI *p, const PositionABI *d, ULONGLONG now){
    float change[3];
    for(int i=0;i<3;i++)change[i]=p->pos[i]-s->rawPosition.pos[i];
    if(!s->initialized||now<s->lastSnapshotMs||movement_length(change)>(float)cfgTeleportDistance){
        hard_reset(s,p,d,now);
        gStats.hardResets++;
        return;
    }

    ULONGLONG gap=now-s->lastSnapshotMs;
    if(gap>gStats.maxObservedGapMs)
        gStats.maxObservedGapMs=gap>0xffffffffu?0xffffffffu:(unsigned)gap;
    /* A long idle or receive pause is a new segment of the stream. Preserve
       the scene pose and correction velocity, but discard stale cadence. */
    float pauseMs=f_clamp(4.f*s->avgGapMs+2.f*s->jitterMs,250.f,600.f);
    if((double)gap>pauseMs){
        timeline_reseed(s,p,d,now);
    }else{
        if(gap){
            unsigned window=(unsigned)cfgAverageWindow;
            s->gapHistory[s->historyHead]=(float)gap;
            s->historyHead=(s->historyHead+1)%window;
            if(s->historyCount<window)s->historyCount++;
            float sum=0.f, mad=0.f;
            for(unsigned i=0;i<s->historyCount;i++)sum+=s->gapHistory[i];
            s->avgGapMs=sum/(float)s->historyCount;
            for(unsigned i=0;i<s->historyCount;i++)mad+=f_abs(s->gapHistory[i]-s->avgGapMs);
            float measured=mad/(float)s->historyCount;
            /* Keep the response to a burst until its snapshots have played. */
            if(measured>=s->jitterMs)s->jitterMs=measured;
            else s->jitterMs+=(measured-s->jitterMs)*(float)gap/(500.f+(float)gap);
        }
        timeline_push(s,p,d,now);
    }
    gStats.snapshots++;
}

static void timeline_segment_velocity(const TimelineSample *a, const TimelineSample *b, float v[3]){
    float rate=1000.f/(float)(b->time-a->time);
    for(int i=0;i<3;i++)v[i]=(b->position[i]-a->position[i])*rate;
    movement_limit(v,(float)cfgMaxVelocity);
}

static int timeline_predict(const PlayerSmoothState *s, const TimelineSample *latest, double cursor, TimelineTarget *target){
    if(s->timelineCount<2||!latest->moving)return 0;
    const TimelineSample *previous=timeline_at(s,s->timelineCount-2);
    const TimelineSample *first=timeline_at(s,s->timelineCount>4?s->timelineCount-4:0);
    float velocity[3];
    timeline_segment_velocity(first,latest,velocity);
    float dot=0.f;
    for(int i=0;i<3;i++)dot+=velocity[i]*(latest->position[i]-previous->position[i]);
    if(dot<=0.f)timeline_segment_velocity(previous,latest,velocity);

    /* Fade the extrapolated velocity continuously to zero. Limit travel as
       well as time, and use that same limit throughout the prediction. */
    const float horizon=(float)TIMELINE_PREDICTION_MS*.001f;
    movement_limit(velocity,80.f/(horizon*.5f));
    float age=f_clamp((float)(cursor-(double)latest->time)*.001f,0.f,horizon);
    float remaining=1.f-age/horizon;
    float travel=age*(1.f+remaining)*.5f;
    for(int i=0;i<3;i++){
        target->position[i]+=velocity[i]*travel;
        target->velocity[i]=velocity[i]*remaining;
    }
    return age<horizon&&movement_length(velocity)>.001f;
}

static int timeline_target(PlayerSmoothState *s, float dt, double now, TimelineTarget *target){
    const TimelineSample *latest=timeline_at(s,s->timelineCount-1);
    const TimelineSample *oldest=timeline_at(s,0);
    float delay=f_clamp(1.25f*s->avgGapMs+1.6f*s->jitterMs,TIMELINE_MIN_DELAY_MS,TIMELINE_MAX_DELAY_MS);
    double desired=now-delay;
    double cursor=desired;
    if(s->playheadReady){
        double step=dt*1000.;
        float rate=f_clamp(1.f+(float)(desired-(s->playheadMs+step))/500.f,.85f,1.15f);
        cursor=s->playheadMs+step*rate;
    }

    /* Stop the chronology with the prediction. An outage must not consume
       time beyond the newest playable sample, even as real time advances. */
    double limit=(double)latest->time+TIMELINE_PREDICTION_MS;
    if(now<limit)limit=now;
    if(cursor>limit)cursor=limit;
    if(s->playheadReady&&cursor<s->playheadMs)cursor=s->playheadMs;
    s->playheadReady=1;
    s->playheadMs=cursor;

    memset(target->velocity,0,sizeof(target->velocity));
    if(cursor<=(double)oldest->time){
        memcpy(target->position,oldest->position,sizeof(target->position));
        return 0;
    }
    if(cursor>(double)latest->time){
        memcpy(target->position,latest->position,sizeof(target->position));
        return timeline_predict(s,latest,cursor,target);
    }

    unsigned left=0,right=s->timelineCount-1;
    while(right-left>1){
        unsigned mid=(left+right)/2;
        if(cursor>(double)timeline_at(s,mid)->time)left=mid;
        else right=mid;
    }
    const TimelineSample *a=timeline_at(s,left),*b=timeline_at(s,right);
    float alpha=(float)((cursor-(double)a->time)/(double)(b->time-a->time));
    for(int i=0;i<3;i++)target->position[i]=a->position[i]+(b->position[i]-a->position[i])*alpha;
    timeline_segment_velocity(a,b,target->velocity);
    return 0;
}

static void present_target(PlayerSmoothState *s, const TimelineTarget *target, float dt){
    float error[3], correction[3];
    float restSpeed=(float)cfgRestSpeedX100*.01f;
    int stationary=movement_length(target->velocity)<restSpeed;
    /* A released burst distorts velocity measured from arrival times. Use
       stronger damping while it is active and settle promptly at rest. */
    float jitter=stationary?0.f:f_clamp(s->jitterMs,0.f,40.f);
    float guideSec=((float)cfgVelocityGuideMs+10.f*jitter)*.001f;
    float catchupSec=((float)cfgCatchupMs+8.f*jitter)*.001f;
    float guideGain=dt/(dt+guideSec);
    for(int i=0;i<3;i++){
        s->guideVelocity[i]+=(target->velocity[i]-s->guideVelocity[i])*guideGain;
        error[i]=target->position[i]-s->presentedPos[i];
        float midpointError=error[i]-.5f*dt*s->guideVelocity[i];
        correction[i]=midpointError/catchupSec;
    }

    float distance=movement_length(error);
    float guideSpeed=movement_length(s->guideVelocity);
    float restDistance=(float)cfgRestDistanceX100*.01f;
    if(stationary&&distance<=restDistance&&guideSpeed<=restSpeed){
        memcpy(s->presentedPos,target->position,sizeof(s->presentedPos));
        memset(s->presentedVelocity,0,sizeof(s->presentedVelocity));
        return;
    }

    /* Follow the buffered motion, then spend a separate, limited velocity
       budget on correction. A constant-speed segment needs no catch-up lag. */
    movement_limit(correction,120.f+guideSpeed*.5f);
    float desired[3];
    for(int i=0;i<3;i++)desired[i]=s->guideVelocity[i]+correction[i];
    movement_limit(desired,(float)cfgMaxVelocity);
    float currentSpeed=movement_length(s->presentedVelocity);
    float accel=movement_length(desired)<currentSpeed?(float)cfgDeceleration:(float)cfgAcceleration;
    float delta[3];
    for(int i=0;i<3;i++)delta[i]=desired[i]-s->presentedVelocity[i];
    movement_limit(delta,accel*dt);

    float step[3], toward=0.f;
    for(int i=0;i<3;i++){
        step[i]=(s->presentedVelocity[i]+.5f*delta[i])*dt;
        toward+=step[i]*error[i];
    }
    if(stationary&&distance>0.f&&toward>=distance*distance){
        memcpy(s->presentedPos,target->position,sizeof(s->presentedPos));
        memset(s->presentedVelocity,0,sizeof(s->presentedVelocity));
        return;
    }
    for(int i=0;i<3;i++){
        s->presentedVelocity[i]+=delta[i];
        s->presentedPos[i]+=step[i];
    }
}

static void present_frame(PlayerSmoothState *s, float dt, ULONGLONG now){
    unsigned steps=(unsigned)(dt/.05f)+1u;
    float step=dt/(float)steps;
    int predicting=0;
    for(unsigned i=0;i<steps;i++){
        double substepTime=(double)now-(double)(steps-1-i)*step*1000.;
        TimelineTarget target;
        predicting|=timeline_target(s,step,substepTime,&target);
        present_target(s,&target,step);
    }
    if(predicting)gStats.predictedFrames++;
    if(predicting)gStatus|=STATUS_PREDICTING;
    else gStatus&=~STATUS_PREDICTING;
}
