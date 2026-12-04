#include "win_min.h"
BOOL VirtualFree(LPVOID,SIZE_T,DWORD);
int BTWPartyRules_Shutdown118(void);

/*
  BTW Party Rules 1.0 -- TES3MP 0.8.1 exact-build local party protection.

  Scope is intentionally narrow:
  - Do NOT touch BTWCombat.
  - Do NOT alter PartyHUD rendering/protocol.
  - Do NOT add network packets.
  - Use TES3MP's stock MechanicsHelper::isTeamMember(), whose data comes from
    the already synchronized PlayerAlly list.

  Physical attacks:
    incoming PlayerAttack aimed at THIS local player has Attack::isHit cleared
    when the remote attacker is a stock TES3MP team member. The original
    MechanicsHelper::processAttack() still runs, preserving attack/animation
    state while skipping the hit/onHit branch.

  Magic:
    CastSpell::inflict() is filtered only for allied player pairs. Effects that
    directly reduce HEALTH are removed; every other effect is passed through.
    This deliberately allows healing, restore/fortify and other non-health-
    damaging effects between party members, exactly matching the project rule
    "everything that does not take health".
*/

#define RULES_PROCESS_ATTACK_RVA       0x4104f0u
#define RULES_CASTSPELL_INFLICT_RVA    0x394f60u
#define RULES_IS_TEAM_MEMBER_RVA       0x4100a0u
#define RULES_MAIN_GET_RVA             0x46e760u
#define RULES_MAIN_LOCAL_PLAYER_RVA    0x2ad480u
#define RULES_GET_PLAYER_PTR_RVA       0x36a6a0u
#define RULES_GUID_EQUAL_RVA           0x655840u
#define RULES_ATTACK_TARGET_GUID_OFF   0x50u
#define RULES_ATTACK_IS_HIT_OFF        0x104u
#define RULES_ATTACK_MIN_SIZE          0x108u

/* Morrowind/TES3MP ESM::MagicEffect IDs that directly reduce health. */
#define EFFECT_FIRE_DAMAGE             14
#define EFFECT_SHOCK_DAMAGE            15
#define EFFECT_FROST_DAMAGE            16
#define EFFECT_DRAIN_HEALTH            18
#define EFFECT_DAMAGE_HEALTH           23
#define EFFECT_POISON                  27
#define EFFECT_ABSORB_HEALTH           86
#define EFFECT_SUN_DAMAGE              135

typedef void (*RulesProcessAttackFn)(void *,const void *);
typedef void (*RulesCastInflictFn)(void *,const void *,const void *,const void *,int,unsigned char,unsigned char);
typedef unsigned char (*RulesIsTeamMemberFn)(const void *,const void *);
typedef void *(*RulesGetPlayerPtrFn)(void *);
typedef void *(*RulesMainGetFn)(void);
typedef void *(*RulesMainLocalPlayerFn)(void *);
typedef unsigned char (*RulesGuidEqualFn)(const void *,const void *);

typedef struct __attribute__((packed)) {
    short effectId;
    signed char skill,attribute;
    int range,area,duration,magnMin,magnMax;
} RulesEnam;
typedef struct {RulesEnam *begin,*end,*capacity;} RulesEffectList;
_Static_assert(sizeof(RulesEnam)==24,"TES3MP ENAM ABI");

static unsigned char *rulesHost;
static RulesProcessAttackFn rulesProcessAttackOriginal;
static RulesCastInflictFn rulesCastInflictOriginal;
static int rulesReady;
typedef struct {
    void *trampoline;unsigned char *target;unsigned char original[15],jump[15];
    size_t size;DWORD protection;int touched;
} RulesHook118;
static RulesHook118 rulesHooks118[2];

static int rules_readable(const void *p,size_t n){
    MEMORY_BASIC_INFORMATION m;
    if(!p||!n||!VirtualQuery(p,&m,sizeof(m))||m.State!=MEM_COMMIT||(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return 0;
    uintptr_t a=(uintptr_t)p,end=(uintptr_t)m.BaseAddress+m.RegionSize;
    return a<=end&&n<=end-a;
}

static void *rules_make_trampoline(RulesHook118 *h){
    if(h->size<14)return 0;
    unsigned char *t=(unsigned char *)VirtualAlloc(0,h->size+14,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);
    if(!t)return 0;h->trampoline=t;
    memcpy(t,h->original,h->size);unsigned char *j=t+h->size;j[0]=0xff;j[1]=0x25;memset(j+2,0,4);uintptr_t back=(uintptr_t)(h->target+h->size);memcpy(j+6,&back,sizeof(back));
    if(!FlushInstructionCache(GetCurrentProcess(),t,h->size+14))return 0;
    return t;
}
static int rules_patch_jump(RulesHook118 *h,void *hook){
    DWORD old=0,tmp=0;if(!VirtualProtect(h->target,h->size,PAGE_EXECUTE_READWRITE,&old))return 0;
    h->protection=old;h->touched=1;
    memset(h->jump,0x90,h->size);h->jump[0]=0xff;h->jump[1]=0x25;memset(h->jump+2,0,4);memcpy(h->jump+6,&hook,sizeof(hook));
    memcpy(h->target,h->jump,h->size);
    int flushed=FlushInstructionCache(GetCurrentProcess(),h->target,h->size)!=0;
    int protected=VirtualProtect(h->target,h->size,old,&tmp)!=0;
    return flushed&&protected;
}
static int rules_restore118(RulesHook118 *h){
    if(!h->touched)return 1;
    if(!rules_readable(h->target,h->size))return 0;
    if(memcmp(h->target,h->original,h->size)&&memcmp(h->target,h->jump,h->size))return 0;
    DWORD old=0,tmp=0;if(!VirtualProtect(h->target,h->size,PAGE_EXECUTE_READWRITE,&old))return 0;
    memcpy(h->target,h->original,h->size);
    int flushed=FlushInstructionCache(GetCurrentProcess(),h->target,h->size)!=0;
    int protected=VirtualProtect(h->target,h->size,h->protection,&tmp)!=0;
    if(!flushed||!protected)return 0;h->touched=0;return 1;
}

static int rules_attack_targets_local(void *attack){
    if(!attack||!rules_readable(attack,RULES_ATTACK_MIN_SIZE)||!((unsigned char *)attack)[0])return 0;
    RulesMainGetFn getMain=(RulesMainGetFn)(rulesHost+RULES_MAIN_GET_RVA);
    RulesMainLocalPlayerFn getLocal=(RulesMainLocalPlayerFn)(rulesHost+RULES_MAIN_LOCAL_PLAYER_RVA);
    RulesGuidEqualFn guidEqual=(RulesGuidEqualFn)(rulesHost+RULES_GUID_EQUAL_RVA);
    void *mainObj=getMain?getMain():0;
    void *localPlayer=(mainObj&&getLocal)?getLocal(mainObj):0;
    if(!localPlayer||!guidEqual||!rules_readable((unsigned char *)localPlayer+8,16))return 0;
    return guidEqual((unsigned char *)attack+RULES_ATTACK_TARGET_GUID_OFF,(unsigned char *)localPlayer+8)!=0;
}

static int rules_attacker_is_local_ally(const void *attackerPtr){
    if(!attackerPtr||!rules_readable(attackerPtr,24))return 0;
    unsigned char localPtr[24] __attribute__((aligned(16)))={0};
    RulesGetPlayerPtrFn getPlayer=(RulesGetPlayerPtrFn)(rulesHost+RULES_GET_PLAYER_PTR_RVA);
    RulesIsTeamMemberFn isTeam=(RulesIsTeamMemberFn)(rulesHost+RULES_IS_TEAM_MEMBER_RVA);
    if(!getPlayer||!isTeam)return 0;
    void *ret=getPlayer(localPtr);if(!ret)ret=localPtr;
    /* A stale unilateral ally row must not grant immunity after leaving.
       Valid party membership is mirrored by the corrected server script. */
    return isTeam(attackerPtr,ret)!=0&&isTeam(ret,attackerPtr)!=0;
}

static void rules_process_attack_hook(void *attack,const void *attackerPtr){
    if(attack&&rules_readable(attack,RULES_ATTACK_MIN_SIZE)&&
       ((unsigned char *)attack)[RULES_ATTACK_IS_HIT_OFF]&&
       rules_attack_targets_local(attack)&&rules_attacker_is_local_ally(attackerPtr)){
        ((unsigned char *)attack)[RULES_ATTACK_IS_HIT_OFF]=0;
    }
    if(rulesProcessAttackOriginal)rulesProcessAttackOriginal(attack,attackerPtr);
}

static int rules_pair_is_allied(const void *target,const void *caster){
    if(!target||!caster||!rules_readable(target,24)||!rules_readable(caster,24))return 0;
    RulesIsTeamMemberFn isTeam=(RulesIsTeamMemberFn)(rulesHost+RULES_IS_TEAM_MEMBER_RVA);
    return isTeam&&isTeam(caster,target)!=0&&isTeam(target,caster)!=0;
}

static int rules_effect_reduces_health(short id){
    switch(id){
        case EFFECT_FIRE_DAMAGE:
        case EFFECT_SHOCK_DAMAGE:
        case EFFECT_FROST_DAMAGE:
        case EFFECT_DRAIN_HEALTH:
        case EFFECT_DAMAGE_HEALTH:
        case EFFECT_POISON:
        case EFFECT_ABSORB_HEALTH:
        case EFFECT_SUN_DAMAGE:
            return 1;
        default:
            return 0;
    }
}

extern int BTWSkills_CriticalProfile68(const void*,int*,int*,int*);
extern unsigned BTWCombat_CriticalMagicEnter68(const void*,const void*,int,int);
extern void BTWCombat_CriticalMagicLeave68(unsigned);
extern void BTWCombat_MageMagicReflected134(unsigned);
#ifndef RULES_MAGE_REFLECTED134
#define RULES_MAGE_REFLECTED134(token) BTWCombat_MageMagicReflected134(token)
#endif
extern unsigned BTWCombat_ShieldMagicEnter68(const void*);
extern void BTWCombat_ShieldMagicLeave68(unsigned);
extern unsigned BTWCombat_DodgeMagicEnter77(const void*);
extern void BTWCombat_DodgeMagicLeave77(unsigned);
extern int BTWCombat_ArrowMagicActive87(void);
static void rules_native_inflict68(void *self,const void *target,const void *caster,const void *effects,int range,unsigned char reflected,unsigned char exploded){
 int chance=0,power=0,speed=0;BTWSkills_CriticalProfile68(caster,&chance,&power,&speed);
 if(BTWCombat_ArrowMagicActive87())chance=power=0;
 unsigned critical=BTWCombat_CriticalMagicEnter68(target,caster,chance,power);
 if(reflected)RULES_MAGE_REFLECTED134(critical);
 unsigned shield=BTWCombat_ShieldMagicEnter68(target);
 unsigned dodge=BTWCombat_ArrowMagicActive87()?0:BTWCombat_DodgeMagicEnter77(target);
 rulesCastInflictOriginal(self,target,caster,effects,range,reflected,exploded);
 BTWCombat_DodgeMagicLeave77(dodge);BTWCombat_ShieldMagicLeave68(shield);BTWCombat_CriticalMagicLeave68(critical);
}
static void rules_cast_inflict_hook(void *self,const void *target,const void *caster,const void *effects,int range,unsigned char reflected,unsigned char exploded){
    if(!rulesCastInflictOriginal)return;
    if(!effects||!rules_pair_is_allied(target,caster)){
        rules_native_inflict68(self,target,caster,effects,range,reflected,exploded);
        return;
    }

    const RulesEffectList *src=(const RulesEffectList *)effects;
    if(!rules_readable(src,sizeof(*src))||!src->begin||!src->end){
        rules_native_inflict68(self,target,caster,effects,range,reflected,exploded);
        return;
    }
    uintptr_t b=(uintptr_t)src->begin,e=(uintptr_t)src->end;
    if(e<b||(e-b)%sizeof(RulesEnam)){
        rules_native_inflict68(self,target,caster,effects,range,reflected,exploded);
        return;
    }
    size_t count=(size_t)((e-b)/sizeof(RulesEnam));
    if(count==0||count>64||!rules_readable(src->begin,count*sizeof(RulesEnam))){
        rules_native_inflict68(self,target,caster,effects,range,reflected,exploded);
        return;
    }

    RulesEnam kept[64];size_t keep=0;int removed=0;
    for(size_t i=0;i<count;i++){
        if(rules_effect_reduces_health(src->begin[i].effectId)){removed=1;continue;}
        kept[keep++]=src->begin[i];
    }
    if(!removed){
        rules_native_inflict68(self,target,caster,effects,range,reflected,exploded);
        return;
    }
    /* Pure health-damage spell: nothing is applied to the ally. */
    if(!keep)return;

    /* Mixed spell: health-loss effects are removed, all other effects survive. */
    RulesEffectList filtered={kept,kept+keep,kept+keep};
    rules_native_inflict68(self,target,caster,&filtered,range,reflected,exploded);
}

int BTWPartyRules_Initialize(void){
    if(rulesReady)return 1;
    if(rulesHooks118[0].trampoline||rulesHooks118[1].trampoline||rulesHooks118[0].touched||rulesHooks118[1].touched)return 0;
    rulesHost=(unsigned char *)GetModuleHandleW(0);
    if(!rulesHost)return 0;

    unsigned char *attackTarget=rulesHost+RULES_PROCESS_ATTACK_RVA;
    unsigned char *spellTarget=rulesHost+RULES_CASTSPELL_INFLICT_RVA;
    static const unsigned char attackPrologue[14]={0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56};
    static const unsigned char spellPrologue[15]={0x48,0x8b,0xc4,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
    if(!rules_readable(attackTarget,sizeof(attackPrologue))||memcmp(attackTarget,attackPrologue,sizeof(attackPrologue)))return 0;
    if(!rules_readable(spellTarget,sizeof(spellPrologue))||memcmp(spellTarget,spellPrologue,sizeof(spellPrologue)))return 0;

    rulesHooks118[0].target=attackTarget;rulesHooks118[0].size=sizeof(attackPrologue);
    rulesHooks118[1].target=spellTarget;rulesHooks118[1].size=sizeof(spellPrologue);
    memcpy(rulesHooks118[0].original,attackPrologue,sizeof(attackPrologue));
    memcpy(rulesHooks118[1].original,spellPrologue,sizeof(spellPrologue));
    void *atr=rules_make_trampoline(rulesHooks118);
    if(!atr){BTWPartyRules_Shutdown118();return 0;}
    void *str=rules_make_trampoline(rulesHooks118+1);
    if(!str){BTWPartyRules_Shutdown118();return 0;}
    memcpy(&rulesProcessAttackOriginal,&atr,sizeof(atr));
    memcpy(&rulesCastInflictOriginal,&str,sizeof(str));
    if(!rules_patch_jump(rulesHooks118,(void *)&rules_process_attack_hook)
        ||!rules_patch_jump(rulesHooks118+1,(void *)&rules_cast_inflict_hook)){
        BTWPartyRules_Shutdown118();return 0;
    }

    rulesReady=1;
    return 1;
}

int BTWPartyRules_Shutdown118(void){
    rulesReady=0;
    int spell=rules_restore118(rulesHooks118+1),attack=rules_restore118(rulesHooks118);
    /* If either hook may still branch into our code, retain both originals. */
    if(!spell||!attack)return 0;
    for(unsigned i=0;i<2;i++){
        RulesHook118 *h=rulesHooks118+i;
        if(h->trampoline&&!VirtualFree(h->trampoline,0,0x8000u))return 0;
        h->trampoline=0;
        if(i)rulesCastInflictOriginal=0;else rulesProcessAttackOriginal=0;
    }
    memset(rulesHooks118,0,sizeof(rulesHooks118));rulesHost=0;return 1;
}

int BTWPartyRules_Allied102(const void*target,const void*caster){return rulesReady&&rules_pair_is_allied(target,caster);}
