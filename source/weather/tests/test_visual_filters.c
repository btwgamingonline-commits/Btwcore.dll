/* Portable integration tests of the actual wrappers/descriptor preparation.
 * gcc -std=c11 -O2 -Wall -Wextra -Werror test_visual_filters.c -o test_visual_filters
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef struct {const char *ptr;unsigned char pad[8];size_t size,capacity;} NativeString;
typedef struct {
    unsigned rva,targetRva;unsigned char opcode;void *replacement;
    unsigned char original[5],patched[5];unsigned char *relay;int installed;
} WeatherSite;
static unsigned char fakeHost[0x500000];
static unsigned char *gHost=fakeHost;
static unsigned gMainThread=77,threadId=77;
static unsigned GetCurrentThreadId(void){return threadId;}
static void site_prepare(WeatherSite *s,unsigned r,unsigned t,unsigned char op,void *fn)
{memset(s,0,sizeof(*s));s->rva=r;s->targetRva=t;s->opcode=op;s->replacement=fn;}
#include "../visual_filters.h"

static int bloodCalls,addCalls,gfxCalls,glowCalls,handsCalls,nest;
static int animationToken,effectToken,positionToken;
static NativeString model,texture,bone;
static void native_blood(void *r,const NativeString *m,const NativeString *t,
                         const void *p,float scale,unsigned char magic)
{assert(r==&animationToken&&m==&model&&t==&texture&&p==&positionToken);
 assert(scale==0.75f&&magic==1);++bloodCalls;}
static void native_gfx(const void *p,const void *f)
{assert(p==&positionToken&&f==&effectToken);++gfxCalls;}
static void native_add(void *p)
{assert(p==&positionToken);++addCalls;
 if(nest){nest=0;visual_snapshot_add_hook(p);}
 visual_spawn_gfx_hook(p,&effectToken);}
static void native_glow(void *a,const void *f,float d)
{assert(a==&animationToken&&f==&effectToken&&d==1.5f);++glowCalls;}
static void native_hands(void *a,const NativeString *m,int id,unsigned char loop,
                         const NativeString *b,const NativeString *t)
{assert(a==&animationToken&&m==&model&&id==-1&&loop==0&&b==&bone&&t==&texture);++handsCalls;}
static void blood(void)
{visual_blood_hook(&animationToken,&model,&texture,&positionToken,0.75f,1);}
static void glow(void){visual_glow_hook(&animationToken,&effectToken,1.5f);}
static void hands(void)
{visual_hands_hook(&animationToken,&model,-1,0,&bone,&texture);}

int main(void)
{
    gVisualBloodOriginal=native_blood;gVisualAddSpellsOriginal=native_add;
    gVisualSpellGfxOriginal=native_gfx;gVisualGlowOriginal=native_glow;
    gVisualHandsOriginal=native_hands;
    blood();assert(bloodCalls==1);gVisualConfig.disableBlood=1;
    blood();assert(bloodCalls==1);gVisualConfig.disableBlood=0;
    blood();assert(bloodCalls==2);

    visual_snapshot_add_hook(&positionToken);
    assert(addCalls==1&&gfxCalls==1&&gVisualSnapshotDepth==0);
    gVisualConfig.disableSpawnFlashes=1;
    visual_snapshot_add_hook(&positionToken);
    assert(addCalls==2&&gfxCalls==1&&gVisualSnapshotDepth==0);
    /* The packet ADD path calls native add directly. Its GFX stays visible. */
    native_add(&positionToken);
    assert(addCalls==3&&gfxCalls==2&&gVisualSnapshotDepth==0);
    nest=1;visual_snapshot_add_hook(&positionToken);
    assert(addCalls==5&&gfxCalls==2&&gVisualSnapshotDepth==0);
    threadId=78;visual_snapshot_add_hook(&positionToken);
    assert(addCalls==6&&gfxCalls==3&&gVisualSnapshotDepth==0);
    /* A simultaneous foreign-thread event is not a main-thread SET effect. */
    gVisualSnapshotDepth=1;visual_spawn_gfx_hook(&positionToken,&effectToken);
    assert(gfxCalls==4);gVisualSnapshotDepth=0;threadId=77;
    for(int i=0;i<100000;++i)visual_snapshot_add_hook(&positionToken);
    assert(addCalls==100006&&gfxCalls==4&&gVisualSnapshotDepth==0);
    native_add(&positionToken);assert(gfxCalls==5);

    glow();hands();assert(glowCalls==1&&handsCalls==1);
    gVisualConfig.disableSpellGlow=1;glow();hands();
    assert(glowCalls==1&&handsCalls==1);
    gVisualConfig.disableSpellGlow=0;glow();hands();
    assert(glowCalls==2&&handsCalls==2);

    const unsigned expectedRva[VISUAL_SITE_LIMIT]={0x2727bf,0x3de1da,0x3dbd71,
        0x34c406,0x3921a3,0x3923b2,0x397523,0x4658bd,0x465a3c};
    const unsigned expectedTarget[VISUAL_SITE_LIMIT]={0x42260,0x3dbc80,0x40ecf0,
        0x4b5c0,0x4b5c0,0x4b5c0,0x4b5c0,0x49bf0,0x49bf0};
    WeatherSite sites[VISUAL_SITE_LIMIT];
    for(unsigned mask=0;mask<8;++mask){
        gVisualConfig=(VisualFilterConfig){!!(mask&1),!!(mask&2),!!(mask&4)};
        unsigned count=visual_sites(sites);
        assert(count==((mask&1)?1u:0u)+((mask&2)?2u:0u)+((mask&4)?6u:0u));
        unsigned cursor=0;
        for(unsigned i=0;i<VISUAL_SITE_LIMIT;++i){
            unsigned bit=i==0?1u:i<3?2u:4u;
            if(!(mask&bit))continue;
            assert(sites[cursor].rva==expectedRva[i]&&
                   sites[cursor].targetRva==expectedTarget[i]&&
                   sites[cursor].opcode==(i==1?0xe9u:0xe8u)&&sites[cursor].replacement);
            ++cursor;
        }
        assert(cursor==count);
    }
    puts("PASS: visual filters forward exact arguments; blood/glow toggles; SET-only flashes; ADD and foreign threads retained; nested SET; 100000 snapshots; all eight option combinations and nine rel32 sites.");
    return 0;
}
