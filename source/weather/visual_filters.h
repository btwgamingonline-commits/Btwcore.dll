#ifndef BTW_WEATHER_VISUAL_FILTERS_H
#define BTW_WEATHER_VISUAL_FILTERS_H
/* Exact image: BTWmp-Skills-Native.exe / TES3MP 0.8.1, SHA-256
 * e7b08f49d0e3c37820120df5ae252f7f5114cbcafdf76d1a4771c72d042f5977.
 * Include after NativeString, gHost, gMainThread and hook_sites.h.
 * All interceptions replace individual verified E8/E9 instructions. There is
 * no Animation/World entry detour, polling, model replacement, actor mutation,
 * input interception or network work in this unit.
 * See docs/visual_filters_081.md for official source and machine-code proof.
 */
typedef struct {
    int disableBlood;
    int disableSpawnFlashes;
    int disableSpellGlow;
} VisualFilterConfig;
static VisualFilterConfig gVisualConfig;

#define VISUAL_SITE_LIMIT 9u
#define VISUAL_BLOOD_SITE_RVA 0x2727bfu
#define VISUAL_RENDER_SPAWN_RVA 0x042260u
#define VISUAL_SNAPSHOT_ADD_SITE_RVA 0x3de1dau
#define VISUAL_DEDICATED_ADD_RVA 0x3dbc80u
#define VISUAL_SNAPSHOT_GFX_SITE_RVA 0x3dbd71u
#define VISUAL_CREATE_GFX_RVA 0x40ecf0u
#define VISUAL_SPELL_GLOW_RVA 0x04b5c0u
#define VISUAL_ADD_EFFECT_RVA 0x049bf0u

typedef void (*VisualBloodFn)(void *,const NativeString *,const NativeString *,
                              const void *,float,unsigned char);
typedef void (*VisualAddSpellsFn)(void *);
typedef void (*VisualSpellGfxFn)(const void *,const void *);
typedef void (*VisualGlowFn)(void *,const void *,float);
typedef void (*VisualHandsFn)(void *,const NativeString *,int,unsigned char,
                              const NativeString *,const NativeString *);
static VisualBloodFn gVisualBloodOriginal;
static VisualAddSpellsFn gVisualAddSpellsOriginal;
static VisualSpellGfxFn gVisualSpellGfxOriginal;
static VisualGlowFn gVisualGlowOriginal;
static VisualHandsFn gVisualHandsOriginal;
/* The exact native SET/ADD methods execute on the engine main thread. Guard
 * the scope by thread ID so another thread's effect remains unaffected.
 * A counter preserves nesting if synchronous native work re-enters SET. */
static unsigned gVisualSnapshotDepth;

static void visual_blood_hook(void *renderer,const NativeString *model,
                              const NativeString *texture,const void *position,
                              float scale,unsigned char isMagic)
{
    if(gVisualConfig.disableBlood)return;
    gVisualBloodOriginal(renderer,model,texture,position,scale,isMagic);
}

static void visual_snapshot_add_hook(void *player)
{
    if(!gVisualConfig.disableSpawnFlashes||GetCurrentThreadId()!=gMainThread){
        gVisualAddSpellsOriginal(player);return;
    }
    ++gVisualSnapshotDepth;
#if defined(_WIN32)
    /* Run termination cleanup if native C++/SEH unwinds through the wrapper.
     * The PE import library supplies the native __C_specific_handler. */
    __try {gVisualAddSpellsOriginal(player);}
    __finally {--gVisualSnapshotDepth;}
#else
    gVisualAddSpellsOriginal(player);
    --gVisualSnapshotDepth;
#endif
}

static void visual_spawn_gfx_hook(const void *target,const void *effects)
{
    if(gVisualConfig.disableSpawnFlashes&&GetCurrentThreadId()==gMainThread&&
       gVisualSnapshotDepth)return;
    gVisualSpellGfxOriginal(target,effects);
}

static void visual_glow_hook(void *animation,const void *effect,float duration)
{
    if(gVisualConfig.disableSpellGlow)return;
    gVisualGlowOriginal(animation,effect,duration);
}

static void visual_hands_hook(void *animation,const NativeString *model,
                              int effectId,unsigned char loop,
                              const NativeString *bone,const NativeString *texture)
{
    if(gVisualConfig.disableSpellGlow)return;
    gVisualHandsOriginal(animation,model,effectId,loop,bone,texture);
}

/* At most nine sites. Prepare only enabled features: disabled features do
 * not alter native code and impose no wrapper cost. Every target is called
 * directly; only the SET tail-call is wrapped around its original ADD body.
 * Each WeatherSite retains its exact opcode/rel32 bytes for validation and
 * owner-checked restoration by the common installer. */
static unsigned visual_sites(WeatherSite *out)
{
    unsigned n=0;
    gVisualBloodOriginal=(VisualBloodFn)(gHost+VISUAL_RENDER_SPAWN_RVA);
    gVisualAddSpellsOriginal=(VisualAddSpellsFn)(gHost+VISUAL_DEDICATED_ADD_RVA);
    gVisualSpellGfxOriginal=(VisualSpellGfxFn)(gHost+VISUAL_CREATE_GFX_RVA);
    gVisualGlowOriginal=(VisualGlowFn)(gHost+VISUAL_SPELL_GLOW_RVA);
    gVisualHandsOriginal=(VisualHandsFn)(gHost+VISUAL_ADD_EFFECT_RVA);
    if(gVisualConfig.disableBlood)
        site_prepare(out+n++,VISUAL_BLOOD_SITE_RVA,VISUAL_RENDER_SPAWN_RVA,
                     0xe8u,(void *)visual_blood_hook);
    if(gVisualConfig.disableSpawnFlashes){
        site_prepare(out+n++,VISUAL_SNAPSHOT_ADD_SITE_RVA,VISUAL_DEDICATED_ADD_RVA,
                     0xe9u,(void *)visual_snapshot_add_hook);
        site_prepare(out+n++,VISUAL_SNAPSHOT_GFX_SITE_RVA,VISUAL_CREATE_GFX_RVA,
                     0xe8u,(void *)visual_spawn_gfx_hook);
    }
    if(gVisualConfig.disableSpellGlow){
        static const unsigned glowSites[4]={0x34c406u,0x3921a3u,0x3923b2u,0x397523u};
        static const unsigned handsSites[2]={0x4658bdu,0x465a3cu};
        for(unsigned i=0;i<4;++i)
            site_prepare(out+n++,glowSites[i],VISUAL_SPELL_GLOW_RVA,
                         0xe8u,(void *)visual_glow_hook);
        for(unsigned i=0;i<2;++i)
            site_prepare(out+n++,handsSites[i],VISUAL_ADD_EFFECT_RVA,
                         0xe8u,(void *)visual_hands_hook);
    }
    return n;
}
#endif
