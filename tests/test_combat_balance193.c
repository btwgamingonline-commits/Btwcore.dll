#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct { short effectId; signed char skill,attribute; int range,area,duration,magnMin,magnMax; } SfEnam;
typedef struct { SfEnam *begin,*end,*capacity; } SfEffectList;
typedef struct { void *mRef; } SfPtr;
typedef struct { const char *data; } NativeString;

#include "../source/skills/skill_catalog.h"
#include "../source/skills/sf_lightning_policy22.h"
#include "../source/skills/combat_loadout_policy.h"

/* Stub only the engine services around the real tooltip. The compiled
   catalogue, per-hand damage calculation and formatting are production code. */
static void *host;
static int enabled,uiThread,sfN44Ready,currentClass,levels[9][31],equippedType=-1;
static unsigned GetCurrentThreadId(void){return 1;}
static int readable(const void *p,size_t len){(void)len;return p!=NULL;}
static int sf_critical_profile_abi68(void){return 0;}
static int global(const char *name,int *value){(void)name;*value=0;return 0;}
static int sf_world_player_ptr(SfPtr *p){
    if(equippedType<0)return 0;
    p->mRef=&equippedType;
    return 1;
}
static int sf_critical_name_key68(void *p,char *out){(void)p;(void)out;return 0;}
#define CRIT68_NATIVE(T,R) ((T)(uintptr_t)(R))
static int BTWCombatSpell_GetBindings(char *r,size_t rcap,char *l,size_t lcap){
    (void)r;(void)rcap;(void)l;(void)lcap;return 0;
}
static int BTWCombatSpell_GetSelected(char *out,size_t cap){(void)out;(void)cap;return 0;}
static const char *cb_spell_local_record(const char *id){(void)id;return NULL;}
static const char *sf_native_string_data(const NativeString *s){return s->data;}
static int sf_weaving_node(int c){return weavingNodes[c]-1;}
#define BTW_N44_MAX_OWNED 16
#define BTW_N44_FIND_ACTOR_RVA 1
#define BTW_N44_NATIVE(T,R) ((T)(uintptr_t)(R))
typedef void (*BtwN44FindActorFn)(void*,SfPtr*,int);
static void *current_world(void){return NULL;}
static void *sf_n44_actor_stats(const SfPtr *p){(void)p;return NULL;}
static unsigned sf_n44_owned_ids(void *stats,int *ids){(void)stats;(void)ids;return 0;}
static int BTWCombat_ActorAlive(const SfPtr *p){(void)p;return 0;}
#define _snprintf snprintf
#define APPEND(B,C,...) do { size_t len=strlen(B); snprintf((B)+len,(C)-len,__VA_ARGS__); } while(0)
#include "../source/skills/damage_tooltip134.h"
int BTWCombat_PreviewWeapon134(const void *p,int mode,float w[2]){
    (void)p;(void)mode;(void)w;return 0;
}
int BTWCombat_PreviewWeaponHands166(const void *p,int mode,float w[2],short t[2]){
    (void)p;(void)mode;
    if(equippedType<0)return 0;
    w[0]=100.f;t[0]=(short)equippedType;
    return 1;
}
int BTWCombat_PreviewSkill166(const void *p,int skill,int effective,float *value){
    (void)p;(void)skill;(void)effective;(void)value;return 0;
}

static SfEnam target_effect(short effect,int duration,int area,int magnitude){
    return (SfEnam){effect,-1,-1,2,area,duration,magnitude,magnitude};
}

static void test_elemental(void){
    const int area[]={2,3,4,5,6,7,8,9,10,12};
    const short damage[]={14,16,15},weakness[]={28,29,30};
    const char *names[]={"Огонь","Холод","Молния"};
    currentClass=2;
    for(int i=0;i<3;i++){
        int node=10+i;
        assert(skillMaxLevels[1][14+i]==10);
        const SkillDamageCast *d=skillDamageCasts[1][node];
        assert(d&&d->effect==damage[i]&&d->seconds==3&&d[1].effect==0);
        for(int rank=0;rank<10;rank++){
            assert(d->ranks[rank]==50*(rank+1)&&d->weakness[rank]==25*(rank+1)&&d->area[rank]==area[rank]);
            SfEnam current[]={target_effect(weakness[i],3,d->area[rank],d->weakness[rank]),
                              target_effect(damage[i],3,d->area[rank],d->ranks[rank])};
            assert(sf22_target_shock_spell(current,2)==(i==2));
            assert(sf22_spellforge_element_marker(current,2)==0);
            SfEnam old[]={target_effect(damage[i],1,d->area[rank],0),
                          target_effect(35,3,d->area[rank],d->weakness[rank]),
                          target_effect(27,3,d->area[rank],d->ranks[rank])};
            assert(!sf22_target_shock_spell(old,3)&&sf22_spellforge_element_marker(old,3)==damage[i]);
            SfEffectList fx={current,current+2,current+2};
            PreviewAmount a[P_COLORS]={0};
            unsigned profile=(unsigned)(rank+1)<<(4*i);
            unsigned bonus=20u+5u*(unsigned)rank;
            preview_read_spell(&fx,profile,1,-1,1.f,a);
            assert(fabsf(a[preview_effect(damage[i])].hi-1.5f*(rank+1)*(100+bonus))<.001f&&a[P_POISON].hi==0.f);
            assert(sf_mage_bonus224(profile,damage[(i+1)%3])==0);
            assert(sf_mage_damage224(100.f,0xaaau,weakness[i])==100.f);
        }
        char tip[3200]={0};
        assert(preview_desc134(tip,sizeof(tip),1,node,10,10));
        assert(strstr(tip,names[i])&&strstr(tip,"1500")&&strstr(tip,"5250")&&!strstr(tip,"Яд"));
        memset(tip,0,sizeof(tip));
        levels[1][14+i]=1;
        assert(preview_desc134(tip,sizeof(tip),1,node,9,10));
        assert(strstr(tip,"Сейчас")&&strstr(tip,"Следующий уровень")&&strstr(tip,"1800"));
        assert(strstr(tip,"600#FFFFFF/с на 3 с"));
        assert(strstr(tip,"6300")&&strstr(tip,"радиус 12")&&strstr(tip,"мастерство +20%"));
        memset(tip,0,sizeof(tip));
        levels[1][14+i]=10;
        assert(preview_desc134(tip,sizeof(tip),1,node,10,10));
        assert(strstr(tip,"825#FFFFFF/с на 3 с")&&strstr(tip,"мастерство +65%"));
        levels[1][14+i]=0;
    }
    assert(sf_mage_legacy_ranks224(7u)==0x111u);
    assert(sf_mage_ranks_valid224(0xaaau)&&!sf_mage_ranks_valid224(0xbu));
    assert(!sf_mage_ranks_valid224(0xbbbu)&&!sf_mage_ranks_valid224(-1));
    assert(preview_kind(3,19)==P_NONE);
    assert(preview_kind(3,22)==P_FORGE);
    assert(meleeTempoNodes[3]==2&&meleeTempoNodes[4]==7&&meleeTempoNodes[5]==19);
    puts("PASS compiled catalogue, actual tooltip, mastery calculation and lightning beam classification");
}

static void test_weapon_loadout(void){
    const int light=BTW_ITEM_LIGHT,shield=BTW_ITEM_SHIELD,launcher=BTW_ITEM_LAUNCHER;
    assert(btw_weapon_kind(9)==launcher&&btw_weapon_kind(10)==launcher);
    assert(!btw_loadout_allowed(launcher,light)&&!btw_loadout_allowed(light,launcher));
    assert(btw_loadout_allowed(BTW_ITEM_EMPTY,light)&&!btw_loadout_allowed(BTW_ITEM_ONEHAND,light));
    for(int k=BTW_ITEM_ONEHAND;k<=BTW_ITEM_THROWN;k++)
        assert(!btw_loadout_allowed(k,light)&&!btw_loadout_allowed(light,k));
    assert(btw_heavy_shield_id216("HARD_tower")&&btw_heavy_shield_id216("hArD_Bone"));
    assert(!btw_heavy_shield_id216("ebony tower shield")&&!btw_heavy_shield_id216("HARD"));
    assert(fabsf(sf_guard_health216(100.f,1)-96.f)<.01f);
    assert(fabsf(sf_guard_health216(150.f,10)-90.f)<.01f);
    assert(sf_guard_health216(100.f,0)==100.f);
    assert(btw_loadout_allowed(BTW_ITEM_ONEHAND,shield)&&!btw_loadout_allowed(BTW_ITEM_TWOHAND,shield));
    assert(!btw_loadout_allowed(launcher,shield)&&!btw_loadout_allowed(BTW_ITEM_THROWN,shield));
    assert(btw_shield_conflict74(BTW_ITEM_EMPTY,1)&&!btw_shield_conflict74(BTW_ITEM_EMPTY,0));
    assert(btw_pair_weapon_allowed(2,0,BTW_ITEM_TWOHAND,BTW_ITEM_TWOHAND)&&
           !btw_pair_weapon_allowed(1,0,BTW_ITEM_TWOHAND,BTW_ITEM_ONEHAND));
    puts("PASS client loadout rules for range, lights, shields, fists and dual wield");
}

static void test_party_combat_previews(void){
    float physical=0.f,fire=0.f;
    sf_smith_slam205(100.f,10,1,10,&physical,&fire);
    assert(fabsf(physical-26.25f)<.001f&&fabsf(fire-416.625f)<.001f);
    assert(fabsf(sf_smith_power205(100.f,1)-105.f)<.001f);
    assert(fabsf(sf_smith_power205(100.f,10)-150.f)<.001f);
    assert(sf_archer_damage205(100.f,10)==150.f);
    assert(sf_thief_execute205(1)==1.25f&&sf_thief_execute205(10)==3.25f);
    assert(sf_thief_trap205(100.f,10)==150.f);

    char tip[3200]={0};
    currentClass=6;equippedType=3;
    levels[5][0]=1;levels[5][12]=levels[5][16]=10;
    assert(preview_desc134(tip,sizeof(tip),5,12,10,10)&&strstr(tip,"#FF685B416,6#FFFFFF"));
    memset(tip,0,sizeof(tip));
    assert(preview_desc134(tip,sizeof(tip),5,16,10,10)&&strstr(tip,"Гнев Даэдра")&&strstr(tip,"416,6"));

    currentClass=7;equippedType=9;levels[6][17]=10;
    for(int n=0;n<skillCounts[6];n++)if(!skillHidden81[6][n]){
        assert(preview_kind(6,n)!=P_NONE);
        memset(tip,0,sizeof(tip));
        assert(preview_desc134(tip,sizeof(tip),6,n,1,10));
    }
    memset(tip,0,sizeof(tip));
    assert(preview_desc134(tip,sizeof(tip),6,17,10,10)&&strstr(tip,"150"));

    currentClass=8;equippedType=11;
    memset(tip,0,sizeof(tip));
    assert(preview_desc134(tip,sizeof(tip),7,5,10,10)&&strstr(tip,"#FF404A10#FFFFFF"));
    memset(tip,0,sizeof(tip));
    assert(preview_desc134(tip,sizeof(tip),7,8,10,10)&&strstr(tip,"325"));

    currentClass=5;
    memset(tip,0,sizeof(tip));
    assert(preview_desc134(tip,sizeof(tip),4,9,10,10)&&strstr(tip,"300 за 3 с"));
    memset(tip,0,sizeof(tip));
    assert(preview_desc134(tip,sizeof(tip),4,1,2,10)&&strstr(tip,"42 за 3 с"));

    currentClass=9;levels[8][3]=10;
    memset(tip,0,sizeof(tip));
    assert(preview_desc134(tip,sizeof(tip),8,16,10,10)&&strstr(tip,"3000")&&strstr(tip,"10500"));
    puts("PASS damage formulas and live tooltip totals for defender, smith, archer, thief and alchemist");
}

static void test_skills_two_ranks(void){
    char tip[3200];
    unsigned visible=0;
    for(int c=0;c<9;c++)for(int n=0;n<skillCounts[c];n++)if(!skillHidden81[c][n]){
        int cap=skillMaxLevels[c][n];
        visible++;
        for(int r=0;r<=cap;r++){
            memset(tip,0,sizeof(tip));
            assert(preview_desc134(tip,sizeof(tip),c,n,r,cap));
            assert(strstr(tip,"Сейчас (") && (strstr(tip,"Следующий уровень (")!=NULL)==(r<cap));
            assert(!strstr(tip,"подготовка")&&!strstr(tip,"сервер добавляет")&&!strstr(tip,"???"));
        }
    }
    currentClass=1;equippedType=-1;
    memset(tip,0,sizeof(tip));
    assert(preview_desc134(tip,sizeof(tip),0,14,1,10)&&strstr(tip,"Урон здоровью +5")&&strstr(tip,"Урон здоровью +10"));
    printf("PASS %u visible skills, every rank, two-rank display and unarmed damage without gear\n",visible);
}
int main(void){
    test_skills_two_ranks();

    test_elemental();
    test_weapon_loadout();
    test_party_combat_previews();
    assert(skillBookOnly[2]==((1u<<0)|(1u<<1)|(1u<<2)|(1u<<25)|(1u<<26)));
    assert(skillBookOnly[4]==(1u<<11));
    for(int c=0;c<9;c++){
        if(c!=1&&c!=2&&c!=4&&c!=6)assert(!skillBookOnly[c]);
    }
    assert(skillBookOnly[1]==((1u<<17)|(1u<<19)));
    assert(skillBookOnly[6]==(1u<<14));
    assert(skillMaxLevels[1][5]==2);
    char tip[3200];
    for(int c=0;c<9;c++){
        memset(tip,0,sizeof(tip));currentClass=c+1;equippedType=3;
        assert(preview_desc134(tip,sizeof(tip),c,leechSkillNode212[c]-1,9,10));
        assert(strstr(tip,"#FF404A9#FFFFFF")&&strstr(tip,"#FF404A10#FFFFFF")&&strstr(tip,"#FF404A20#FFFFFF"));
        if(c!=1)assert(strstr(tip,"#F3C95E100#FFFFFF"));
    }
    puts("PASS book spell flags, nine colored restoration previews, current and next ranks");
    return 0;
}
