#ifndef BTW_WEATHER_BIRDS_POLICY_H
#define BTW_WEATHER_BIRDS_POLICY_H
/* Native local rendering adaptation of MaxYari's supplied BirdsYoink 0.0.1.
 * No Lua runtime, world teleport, packets, creature creation or retained nodes.
 * Fixed storage: O(64) worst-case lookup; at most 8 samples/sec by default. */
#define BIRDS_CAP 64u
typedef unsigned long long BirdClock;
typedef struct {int enabled,height,intervalMs,maxRaysPerSecond;} BirdsConfig;
typedef struct {
    const void *ref,*node;
    unsigned idHash;
    BirdClock seen,ray;
    float offset,targetZ,x,y,z;
    int sampled,rising;
} BirdState;
typedef struct {
    BirdState slots[BIRDS_CAP];
    BirdClock window;
    unsigned rays;
    unsigned long long samples,corrections;
} BirdsState;
static int birds_clamp(int x,int lo,int hi){return x<lo?lo:x>hi?hi:x;}
static BirdsConfig birds_config(int enabled,int height,int interval,int rays) {
    BirdsConfig c={enabled!=0,birds_clamp(height,800,12000),
        birds_clamp(interval,500,10000),birds_clamp(rays,1,16)};
    return c;
}
static unsigned birds_record(const char *p,unsigned n) {
    static const char needle[]="ab01bird";unsigned hash=2166136261u;int found=0;
    if(!p||n<8||n>191)return 0;
    for(unsigned i=0;i<n;++i) {
        unsigned char c=(unsigned char)p[i];if(c>='A'&&c<='Z')c+=32;
        hash=(hash^c)*16777619u;
        if(c=='a'&&i+8<=n) {
            unsigned j=1;
            for(;j<8;++j) {unsigned char d=(unsigned char)p[i+j];if(d>='A'&&d<='Z')d+=32;if(d!=(unsigned char)needle[j])break;}
            if(j==8)found=1;
        }
    }
    return found?(hash?hash:1u):0;
}
static float birds_abs(float x){return x<0?-x:x;}
static BirdState *birds_slot(BirdsState *all,const void *ref,const void *node,unsigned hash,BirdClock now) {
    BirdState *candidate=0;
    for(unsigned i=0;i<BIRDS_CAP;++i) {
        BirdState *b=all->slots+i;
        if(b->ref==ref&&b->node==node&&b->idHash==hash)return b;
        if(!candidate&&(!b->ref||now-b->seen>=5000))candidate=b;
    }
    if(!candidate)return 0;
    *candidate=(BirdState){0};candidate->ref=ref;candidate->node=node;candidate->idHash=hash;candidate->seen=now;
    return candidate;
}
/* sample() returns a distance [0,height], where height denotes no collision.
 * Caller supplies native model-independent physics ray against land/buildings.
 * Input/output z is rendering-only; caller never writes MWWorld::Ptr position. */
typedef float (*BirdSampleFn)(void *context,float x,float y,float visualZ,float height);
static int birds_sample_turn(BirdsState *all,const BirdsConfig *cfg,BirdState *bird,BirdClock now) {
    BirdState *oldest=0;
    for(unsigned i=0;i<BIRDS_CAP;++i) {
        BirdState *q=all->slots+i;
        if(!q->ref||now-q->seen>=5000)continue;
        if(q->sampled&&now-q->ray<(BirdClock)cfg->intervalMs)continue;
        if(!oldest||q->ray<oldest->ray)oldest=q;
    }
    return oldest==bird;
}
static float birds_move(BirdsState *all,const BirdsConfig *cfg,BirdState *b,
                        BirdClock now,float x,float y,float z,BirdSampleFn sample,void *context) {
    BirdClock elapsed=now-b->seen;
    if(elapsed>=5000||birds_abs(x-b->x)>8192.f||birds_abs(y-b->y)>8192.f||birds_abs(z-b->z)>8192.f) {
        b->offset=0;b->sampled=0;b->rising=0;
    }
    b->seen=now;b->x=x;b->y=y;b->z=z;
    float visual=z+b->offset;
    if(!all->rays||now-all->window>=1000) {all->window=now;all->rays=0;}
    if((!b->sampled||now-b->ray>=(BirdClock)cfg->intervalMs)&&
       all->rays<(unsigned)cfg->maxRaysPerSecond&&sample&&birds_sample_turn(all,cfg,b,now)) {
        ++all->rays;++all->samples;b->ray=now;
        float d=sample(context,x,y,visual,(float)cfg->height);
        /* Reject NaN/invalid ray values; treat no hit as clear sky. */
        if(d>=0&&d<(float)cfg->height) {
            float goal=visual+(float)cfg->height-d;
            if(goal>z+4.f*(float)cfg->height)goal=z+4.f*(float)cfg->height;
            if(!b->sampled) {b->offset+=goal-visual;visual=goal;++all->corrections;}
            else if(d<300.f+(float)(b->idHash%301u)&&!b->rising) {b->targetZ=goal;b->rising=1;}
        }
        b->sampled=1;
    }
    if(b->rising) {
        float gap=b->targetZ-visual;
        if(gap<=100.f)b->rising=0;
        else {float t=(float)(elapsed>250?250:elapsed)/5000.f;b->offset+=gap*t;visual=z+b->offset;}
    }
    /* Bound cosmetic displacement after pathological server teleports. */
    if(b->offset>4.f*(float)cfg->height)b->offset=4.f*(float)cfg->height;
    if(b->offset<0)b->offset=0;
    return z+b->offset;
}
#endif
