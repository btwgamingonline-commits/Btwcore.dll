#ifndef BTW_DOOR_PRESENTATION227_H
#define BTW_DOOR_PRESENTATION227_H

/* A door is a short presentation, not a simulation timer. A delayed frame
 * must not jump directly to the invisible end of the camera pulse. The
 * caller keeps a separate hard wall-clock deadline for network recovery. */
typedef struct {
    float elapsed;
    unsigned finalSubmitted;
} DoorTimeline227;

static float door_timeline_advance227(DoorTimeline227 *t,float frameSeconds)
{
    if(t->finalSubmitted)return 1.f;
    if(!(frameSeconds>0.f))return door_unit(t->elapsed/.3f);
    /* At least three visible steps, even after a long frame/stall. */
    const float delta=frameSeconds>.1f?.1f:frameSeconds;
    t->elapsed+=delta;
    float progress=door_unit(t->elapsed/.3f);
    if(progress>=.99999f){progress=1.f;t->finalSubmitted=1;}
    return progress;
}

/* The simulation thread publishes only bounded scalar presentation data.
 * OSG may invoke the existing camera callback on another thread. Never give
 * that callback a borrowed world/actor/node pointer or a locking/spin loop. */
typedef struct {
    unsigned sequence,generation,active,progress,approach[3],observed;
} DoorCameraMailbox227;
typedef struct {
    unsigned generation;
    float progress;
    double approach[3];
} DoorCameraFrame227;

static unsigned door_float_bits227(float value)
{
    unsigned bits;memcpy(&bits,&value,sizeof(bits));return bits;
}
static float door_bits_float227(unsigned bits)
{
    float value;memcpy(&value,&bits,sizeof(value));return value;
}
static void door_camera_publish227(DoorCameraMailbox227 *m,unsigned generation,
    unsigned active,float progress,const double approach[3])
{
    __atomic_add_fetch(&m->sequence,1u,__ATOMIC_SEQ_CST);
    __atomic_store_n(&m->generation,generation,__ATOMIC_SEQ_CST);
    __atomic_store_n(&m->active,active,__ATOMIC_SEQ_CST);
    __atomic_store_n(&m->progress,door_float_bits227(door_unit(progress)),__ATOMIC_SEQ_CST);
    for(unsigned i=0;i<3;++i){
        float v=approach?(float)approach[i]:0.f;
        if(!(v>=-12.001f&&v<=12.001f))v=0.f;
        else if(v>12.f)v=12.f;else if(v< -12.f)v=-12.f;
        __atomic_store_n(&m->approach[i],door_float_bits227(v),__ATOMIC_SEQ_CST);
    }
    __atomic_add_fetch(&m->sequence,1u,__ATOMIC_SEQ_CST);
}
static int door_camera_read227(const DoorCameraMailbox227 *m,DoorCameraFrame227 *out)
{
    const unsigned seq=__atomic_load_n(&m->sequence,__ATOMIC_SEQ_CST);
    if((seq&1u)||!__atomic_load_n(&m->active,__ATOMIC_SEQ_CST))return 0;
    DoorCameraFrame227 f;
    f.generation=__atomic_load_n(&m->generation,__ATOMIC_SEQ_CST);
    f.progress=door_bits_float227(__atomic_load_n(&m->progress,__ATOMIC_SEQ_CST));
    for(unsigned i=0;i<3;++i)
        f.approach[i]=door_bits_float227(__atomic_load_n(&m->approach[i],__ATOMIC_SEQ_CST));
    if(seq!=__atomic_load_n(&m->sequence,__ATOMIC_SEQ_CST)||
        !f.generation||!(f.progress>0.f&&f.progress<1.f))return 0;
    *out=f;return 1;
}
static void door_camera_observed227(DoorCameraMailbox227 *m,unsigned generation)
{
    if(__atomic_load_n(&m->generation,__ATOMIC_SEQ_CST)==generation)
        __atomic_store_n(&m->observed,generation,__ATOMIC_SEQ_CST);
}
static int door_camera_was_observed227(const DoorCameraMailbox227 *m,unsigned generation)
{
    return generation&&__atomic_load_n(&m->observed,__ATOMIC_SEQ_CST)==generation;
}
#endif
