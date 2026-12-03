#include "damage_math134.h"
#include "forge_policy49.h"

int BTWCombat_PreviewWeapon134(const void*,int,float[2]);
int BTWCombat_PreviewWeaponHands166(const void*,int,float[2],short[2]);
int BTWCombat_PreviewSkill166(const void*,int,int,float*);

/* The locally authenticated profile does not depend on the menu or on the
   spelling of the local player name. Remote profiles use the existing epoch. */
unsigned BTWSkills_MageRanks224(const void*ptr){
    if(!ptr||!host||!enabled||!uiThread||GetCurrentThreadId()!=uiThread||
       !readable(ptr,sizeof(SfPtr))||!sf_critical_profile_abi68())return 0;
    const SfPtr*a=ptr;SfPtr own={0};int epoch=0,version=0,bits=0,ranks=0;
    if(!a->mRef||!global("btw_ce68",&epoch)||epoch<=0||epoch>8388607)return 0;
    if(sf_world_player_ptr(&own)&&own.mRef==a->mRef){
        if(!global("btw_critver101",&version)||version!=epoch)return 0;
        if(global("btw_mage_ranks224",&ranks)&&sf_mage_ranks_valid224(ranks))return (unsigned)ranks;
        if(!global("btw_mage134",&bits))return 0;
    }else{
        if(!CRIT68_NATIVE(unsigned char(*)(const SfPtr*),0x3df000u)(a))return 0;
        void *p=CRIT68_NATIVE(void*(*)(const SfPtr*),0x3deb30u)(a);
        char suffix[64],key[96];if(!sf_critical_name_key68(p,suffix))return 0;
        _snprintf(key,sizeof(key),"btw_cv68_%s",suffix);
        if(!global(key,&version)||version!=epoch)return 0;
        _snprintf(key,sizeof(key),"btw_mr68_%s",suffix);
        if(global(key,&ranks)&&sf_mage_ranks_valid224(ranks))return (unsigned)ranks;
        _snprintf(key,sizeof(key),"btw_cm68_%s",suffix);
        if(!global(key,&bits))return 0;
    }
    return bits>=0&&bits<=7?sf_mage_legacy_ranks224((unsigned)bits):0u;
}

enum PreviewKind {
    P_NONE,P_SPELL,P_SPELL_VOLLEY,P_WEAVE,P_ELEMENT,P_PROJECTILE,
    P_ARROW,P_ARROW_VOLLEY,P_CONVERT,P_WEAPON,P_PAIR,P_THROWN_PAIR,
    P_FORGE,P_SLAM,P_TRAP,P_CRITICAL,P_FISTS,P_HOLY_FIST,
    P_BLOOD_BLADE,P_POISON_EDGE,P_SHIELD_SHOCK,P_SUMMON,P_UNAVAILABLE,
    P_COUNTER,P_SMITH_HANDS,P_SMITH_FLAME,P_VAMPIRISM,P_EXECUTION,P_TRAP_BONUS,P_POISON_MASTERY
};
enum PreviewElement { P_PHYSICAL, P_FIRE, P_POISON, P_SHOCK, P_FROST, P_MAGIC, P_DRAIN, P_ABSORB, P_SUN, P_RESTORE, P_COLORS };
static const char *const previewColor134[P_COLORS]={
    "#F3C95E","#FF685B","#91E36F","#F6D257","#7FBCFF","#D9AFFF","#E7A0BC","#F6A7DE","#F3D59D","#FF404A"
};
static const char *const previewElement134[P_COLORS]={
    "Физический","Огонь","Яд","Молния","Холод","Магия","Истощение здоровья","Поглощение здоровья","Солнечный урон","Восстановление"
};
static const char *const previewHand134[]={"Правая рука","Левая рука"};

static int preview_kind(int c,int n){
    if(c<0||c>=9||n<0||n>=skillCounts[c]||skillHidden81[c][n])return P_NONE;
    if(leechSkillNode212[c]==n+1)return P_VAMPIRISM;
    if(criticalChanceNodes68[c]==n+1||criticalPowerNodes68[c]==n+1)return P_CRITICAL;
    if(skillDamageCasts[c][n])return P_PROJECTILE;
    if(n==sf_weaving_node(c))return P_WEAVE;
    if(n+1==meleePairNodes[c])return P_PAIR;
    if(n+1==sweepNodes[c])return P_FORGE;
    static const unsigned char nodes[9][31]={
        { [13]=P_FISTS,[14]=P_HOLY_FIST },
        { [0]=P_SPELL,[1]=P_SPELL,[2]=P_SPELL,[3]=P_SPELL,[4]=P_SPELL,[5]=P_SPELL,[6]=P_SPELL,[7]=P_SPELL,
          [8]=P_SPELL_VOLLEY,[9]=P_SPELL,[14]=P_ELEMENT,[15]=P_ELEMENT,[16]=P_ELEMENT },
        { [0]=P_SUMMON,[1]=P_SUMMON,[2]=P_SUMMON,[3]=P_SUMMON,[21]=P_SUMMON,[24]=P_SUMMON,[25]=P_SUMMON,[26]=P_SUMMON },
        { [0]=P_WEAPON,[1]=P_WEAPON,[2]=P_WEAPON,[3]=P_BLOOD_BLADE,[4]=P_WEAPON,[5]=P_WEAPON,
          [10]=P_WEAPON,[11]=P_WEAPON,[12]=P_WEAPON,[13]=P_WEAPON,[26]=P_WEAPON },
        { [1]=P_SHIELD_SHOCK,[9]=P_COUNTER },
        { [0]=P_SMITH_HANDS,[1]=P_WEAPON,[10]=P_WEAPON,[11]=P_WEAPON,[12]=P_SLAM,[15]=P_WEAPON,[16]=P_SMITH_FLAME },
        { [0]=P_ARROW,[1]=P_ARROW,[2]=P_ARROW,[3]=P_ARROW,[4]=P_ARROW,[5]=P_ARROW,[6]=P_ARROW,[7]=P_ARROW,
          [8]=P_ARROW_VOLLEY,[9]=P_ARROW,[10]=P_CONVERT,[11]=P_CONVERT,[12]=P_CONVERT,[20]=P_THROWN_PAIR },
        { [1]=P_WEAPON,[2]=P_POISON_EDGE,[3]=P_WEAPON,[5]=P_VAMPIRISM,[6]=P_ARROW_VOLLEY,[7]=P_TRAP,
          [8]=P_EXECUTION,[9]=P_TRAP_BONUS,[10]=P_TRAP,[12]=P_TRAP,[14]=P_WEAPON,[20]=P_THROWN_PAIR },
        { [3]=P_POISON_MASTERY,[10]=P_SPELL_VOLLEY,[11]=P_SPELL,[12]=P_WEAPON,[17]=P_SPELL }
    };
    return c==6&&!nodes[c][n]?P_ARROW:nodes[c][n];
}
static void preview_number134(char*b,size_t cap,int color,float lo,float hi){
    if(!(lo>=0.f&&hi>=lo&&hi<1.e8f))return;
    unsigned l=(unsigned)(lo*10.f+.5f),h=(unsigned)(hi*10.f+.5f);
    APPEND(b,cap,"%s%u",previewColor134[color],l/10);
    if(l%10)APPEND(b,cap,",%u",l%10);
    if(h!=l){
        APPEND(b,cap,"-%u",h/10);
        if(h%10)APPEND(b,cap,",%u",h%10);
    }
    APPEND(b,cap,"#FFFFFF");
}
typedef struct {float lo,hi;} PreviewAmount;
static void preview_row(char*b,size_t cap,int color,float lo,float hi){
    APPEND(b,cap,"\n%s: ",previewElement134[color]);
    preview_number134(b,cap,color,lo,hi);
}
static int preview_effect(short id){
    switch(id){
    case SF_FIRE134:return P_FIRE;
    case SF_POISON134:return P_POISON;
    case SF_SHOCK134:return P_SHOCK;
    case SF_FROST134:return P_FROST;
    case SF_DRAIN134:return P_DRAIN;
    case SF_DAMAGE134:return P_MAGIC;
    case SF_ABSORB134:return P_ABSORB;
    case SF_SUN134:return P_SUN;
    default:return -1;
    }
}
static float preview_effect_time(short id,int sec){
    /* DrainHealth is a temporary reduction, while SunDamage is conditional
       on outdoor light. Neither is a guaranteed repeated health loss. */
    return id==SF_DRAIN134||sec<=0?1.f:(float)sec;
}
static const short previewMageEffects[]={SF_FIRE134,SF_FROST134,SF_SHOCK134};
static unsigned preview_mage_ranks(int changed,int rank){
    unsigned ranks=0;
    for(int i=0;i<3;i++){
        int level=i==changed?rank:levels[1][14+i];
        if(level>0&&level<=10)ranks|=(unsigned)level<<(4*i);
    }
    return ranks;
}
static int preview_print_amounts(char*b,size_t cap,const PreviewAmount a[P_COLORS]){
    int wrote=0;
    for(int i=0;i<P_COLORS;i++)if(a[i].hi>0.f&&a[i].hi<1.e8f){
        preview_row(b,cap,i,a[i].lo,a[i].hi);wrote=1;
    }
    return wrote;
}
static void preview_read_spell(const SfEffectList*fx,unsigned ranks,int targetOnly,int onlyEffect,float mult,PreviewAmount out[P_COLORS]){
    if(!fx)return;
    /* cb_spell_record has already checked the range, count and memory of ENAM. */
    for(const SfEnam*e=fx->begin;e!=fx->end;e++){
        if(e->range<1||e->range>2||(targetOnly&&e->range!=2)||(onlyEffect>=0&&e->effectId!=onlyEffect)||
           e->magnMin<0||e->magnMax<e->magnMin||e->magnMax>100000||e->duration<0||e->duration>86400)continue;
        int color=preview_effect(e->effectId);
        if(color<0)continue;
        float scale=sf_mage_damage224(preview_effect_time(e->effectId,e->duration),ranks,e->effectId)*mult;
        out[color].lo+=e->magnMin*scale;out[color].hi+=e->magnMax*scale;
    }
}
typedef struct {
    const SfEffectList *effects[2];
    char name[2][96];
} PreviewHands;
static void preview_load_hands(PreviewHands *hands){
    char ids[2][192]={{0}};
    BTWCombatSpell_GetBindings(ids[0],192,ids[1],192);
    if(!ids[0][0])BTWCombatSpell_GetSelected(ids[0],192);
    for(int i=0;i<2;i++){
        const char *record=ids[i][0]?cb_spell_local_record(ids[i]):0;
        if(!record)continue;
        hands->effects[i]=(const SfEffectList*)(record+0x50);
        const char *name=sf_native_string_data((const NativeString*)(record+0x30));
        const char *label=name&&name[0]?name:ids[i];
        size_t count=strlen(label);
        if(count>=sizeof(hands->name[i])){
            count=sizeof(hands->name[i])-1;
            while(count&&((unsigned char)label[count]&0xc0)==0x80)count--;
        }
        memcpy(hands->name[i],label,count);
    }
}
static int preview_hand_spells(char*b,size_t cap,const PreviewHands*hands,unsigned ranks,int targetOnly,int onlyEffect,float mult){
    int shown=0;
    for(int i=0;i<2;i++){
        if(!hands->effects[i])continue;
        PreviewAmount out[P_COLORS]={0};
        APPEND(b,cap,"\n%s · %s",previewHand134[i],hands->name[i]);
        preview_read_spell(hands->effects[i],ranks,targetOnly,onlyEffect,mult,out);
        if(!preview_print_amounts(b,cap,out))APPEND(b,cap,"\nПодходящего урона нет.");
        shown=1;
    }
    return shown;
}
static void preview_missile(char*b,size_t cap,float v,const int ranks[3],float mult){
    float d[4];sf_arrow_damage134(v,ranks,d);
    for(int i=0;i<4;i++)if((i==0&&v==0.f)||d[i]>0.f)preview_row(b,cap,i,d[i]*mult,d[i]*mult);
}
static void preview_weapon_hands(char*b,size_t cap,const float w[2],const short types[2],const int ranks[3],float mult){
    for(int hand=0;hand<2;hand++)if(w[hand]>=0.f){
        APPEND(b,cap,"\n%s",previewHand134[hand]);
        if(ranks&&types[hand]>=9)preview_missile(b,cap,w[hand],ranks,mult);
        else preview_row(b,cap,P_PHYSICAL,w[hand]*mult,w[hand]*mult);
    }
}
static unsigned preview_summons(const SfPtr*own,float*lo,float*hi){
    if(!sfN44Ready||!own->mRef)return 0;
    void*world=current_world();if(!world)return 0;
    int ids[BTW_N44_MAX_OWNED];unsigned count=sf_n44_owned_ids(sf_n44_actor_stats(own),ids),shown=0;
    *lo=*hi=0.f;
    for(unsigned i=0;i<count;i++){
        SfPtr actor={0};
        BTW_N44_NATIVE(BtwN44FindActorFn,BTW_N44_FIND_ACTOR_RVA)(world,&actor,ids[i]);
        if(!actor.mRef||actor.mRef==own->mRef||!BTWCombat_ActorAlive(&actor))continue;
        void*stats=sf_n44_actor_stats(&actor);
        if(!readable(stats,0x210)||*(int*)((char*)stats+0x208)!=ids[i])continue;
        float w[2];if(!BTWCombat_PreviewWeapon134(&actor,5,w))continue;
        for(int hand=0;hand<2;hand++)if(w[hand]>=0.f){
            if(!shown||w[hand]<*lo)*lo=w[hand];
            if(!shown||w[hand]>*hi)*hi=w[hand];
            shown++;
        }
    }
    return shown;
}
static int preview_desc134(char*b,size_t cap,int c,int n,int rank,int max){
    int type=preview_kind(c,n);

    int isCurrent=currentClass==c+1;
    int isCritical=type==P_CRITICAL,critChance=isCritical&&criticalChanceNodes68[c]==n+1;
    int ownedSpells=(type==P_VAMPIRISM&&c==1)||type==P_SPELL||type==P_WEAVE||type==P_SPELL_VOLLEY||type==P_ELEMENT||(isCritical&&c!=2&&c!=6);
    int weapon=type==P_ARROW||type==P_ARROW_VOLLEY||type==P_CONVERT||type==P_WEAPON||type==P_PAIR||
               type==P_THROWN_PAIR||type==P_FORGE||type==P_SLAM||type==P_TRAP||type==P_BLOOD_BLADE||
               type==P_POISON_EDGE||type==P_UNAVAILABLE||type==P_SMITH_HANDS||type==P_SMITH_FLAME||
               type==P_VAMPIRISM||type==P_EXECUTION||type==P_TRAP_BONUS||(isCritical&&c!=2);
    int projectile=c==6||type==P_ARROW||type==P_ARROW_VOLLEY||type==P_CONVERT||type==P_THROWN_PAIR;
    int melee=type==P_FORGE||type==P_BLOOD_BLADE;
    int summon=type==P_SUMMON||(isCritical&&c==2);
    int mode=type==P_SLAM?2:(type==P_TRAP||type==P_TRAP_BONUS)?3:
             (type==P_THROWN_PAIR||(c==7&&type==P_ARROW_VOLLEY))?7:projectile?1:melee?0:
             type==P_PAIR?(meleePairModes[c]==1?8:6):4;
    SfPtr own={0};
    int haveActor=(weapon||summon||type==P_FISTS||type==P_HOLY_FIST)&&sf_world_player_ptr(&own);
    float w[2]={-1.f,-1.f},minionLo=0.f,minionHi=0.f;
    short weaponTypes[2]={-1,-1};
    int haveWeapon=haveActor&&weapon&&BTWCombat_PreviewWeaponHands166(&own,mode,w,weaponTypes);
    if(type==P_SLAM&&!isCurrent)w[1]=-1.f;
    float fists=0.f;
    int unarmed=haveActor&&(type==P_FISTS||type==P_HOLY_FIST)&&BTWCombat_PreviewSkill166(&own,26,1,&fists);
    unsigned minions=haveActor&&summon?preview_summons(&own,&minionLo,&minionHi):0;
    PreviewHands hands={0};
    if(ownedSpells)preview_load_hands(&hands);
    int arrows[3]={levels[c][10],levels[c][11],levels[c][12]};
    for(int stage=0;stage<(rank<max?2:1);stage++){
        int lv=rank+stage;
        APPEND(b,cap,"\n\n%s (%d)",stage?"Следующий уровень":"Сейчас",lv);
        if(!lv){APPEND(b,cap,"\nНе изучено");continue;}
        const char *value=skillRankText211[c][n][lv-1];
        if(value&&*value)APPEND(b,cap,"\n%s",value);
        if(!type)continue;
        if(type==P_SHIELD_SHOCK||type==P_COUNTER){
            int spirit=0;
            float amount=(float)(type==P_COUNTER?10*lv:10+(40*(lv-1)+4)/9);
            preview_row(b,cap,P_SHOCK,amount*3.f,amount*3.f);
            if(global("btw_spirit205",&spirit)&&spirit>0&&spirit<=50){
                amount=(float)(int)(amount*(1.f+.01f*spirit)+.5f)*3.f;
                APPEND(b,cap,"\nСо Стойкостью духа:");
                preview_row(b,cap,P_SHOCK,amount,amount);
            }
            continue;
        }
        float mult=1.f;
        if(isCritical){
            int chance=critChance?lv:levels[c][criticalChanceNodes68[c]-1];
            int power=critChance?levels[c][criticalPowerNodes68[c]-1]:lv;
            float pct=chance?(200+((chance-1)*2300+4)/9)*.01f:0.f;
            if(c==2)pct*=2.f;
            APPEND(b,cap,"\nШанс крита: ");preview_number134(b,cap,P_PHYSICAL,pct,pct);APPEND(b,cap,"%%");
            APPEND(b,cap,", множитель x");mult=chance?1.f+(1.f+.25f*power)*(c==2?2.f:1.f):1.f;preview_number134(b,cap,P_PHYSICAL,mult,mult);
            if(!chance&&c!=6)continue;
        }
        if(c==6)mult=sf_archer_damage205(mult,n==17?lv:levels[c][17]);
        if(type==P_PROJECTILE||type==P_POISON_MASTERY){
            unsigned mastery=c==1?preview_mage_ranks(-1,0):0;
            int castRank=type==P_POISON_MASTERY?levels[8][16]:lv;
            if(!castRank){APPEND(b,cap,"\nИзучите Отравление для расчёта урона.");continue;}
            int poison=c==8?(type==P_POISON_MASTERY?lv:levels[c][3]):0;
            for(const SkillDamageCast*d=skillDamageCasts[c][type==P_POISON_MASTERY?16:n];d->effect;++d){
                int color=preview_effect(d->effect);
                float base=(float)d->ranks[castRank-1],perSecond=sf_mage_damage224(base,mastery,d->effect);
                if(poison&&d->effect==27)perSecond*=1.f+.1f*poison;
                int seconds=d->duration[castRank-1]?d->duration[castRank-1]:d->seconds;
                float damage=perSecond*preview_effect_time(d->effect,seconds);
                if(color<0||damage<=0.f)continue;
                preview_row(b,cap,color,damage,damage);
                int weak=d->weakness[castRank-1];
                if(weak){
                    APPEND(b,cap," · ");
                    preview_number134(b,cap,color,perSecond,perSecond);
                    APPEND(b,cap,"/с на %d с",seconds);
                    if(perSecond>base)APPEND(b,cap,c==8?" · Бодрящий настрой +%u%%":" · мастерство +%u%%",
                                             c==8?(unsigned)(10*poison):sf_mage_bonus224(mastery,d->effect));
                    APPEND(b,cap,"\nУязвимость +%d%% · радиус %d",weak,d->area[castRank-1]);
                    float exposed=damage*(1.f+.01f*weak);
                    APPEND(b,cap,"\nПри полной уязвимости от этого удара: ");
                    preview_number134(b,cap,color,exposed,exposed);
                }
            }
        }else if(type==P_HOLY_FIST||type==P_FISTS){
            const int mastery=type==P_FISTS?lv:levels[0][13];
            const int blessing=type==P_HOLY_FIST?lv:levels[0][14];
            if(unarmed&&mastery){
                int base=(int)((fists+50*mastery)*.1f+.5f);
                if(base<1)base=1;
                APPEND(b,cap,"\nДоп. урон здоровью с учётом навыка: ");
                preview_number134(b,cap,P_PHYSICAL,(float)(base+5*blessing),(float)(base+5*blessing));
            }else if(blessing){
                preview_row(b,cap,P_PHYSICAL,5.f*blessing,5.f*blessing);
            }
        }else if(type==P_BLOOD_BLADE||type==P_POISON_EDGE){
            if(haveWeapon)preview_weapon_hands(b,cap,w,weaponTypes,0,1.f);
            if(type==P_POISON_EDGE)preview_row(b,cap,P_POISON,150.f*lv*lv,150.f*lv*lv);
        }else if(summon){
            if(minions){
                APPEND(b,cap,"\nПопадание оружием у живых приспешников:");
                preview_row(b,cap,P_PHYSICAL,minionLo*mult,minionHi*mult);
            }else if(isCurrent)APPEND(b,cap,"\nУрон экипировки появится при активном вооружённом приспешнике.");
        }else if(type==P_VAMPIRISM){
            int shown=0;
            for(int hand=0;hand<2;hand++){
                float lo=w[hand],hi=w[hand];
                if(c==1&&hands.effects[hand]){
                    PreviewAmount amounts[P_COLORS]={0};
                    preview_read_spell(hands.effects[hand],preview_mage_ranks(-1,0),0,-1,1.f,amounts);
                    lo=hi=0.f;
                    for(int elem=0;elem<P_COLORS;elem++)if(elem!=P_DRAIN){
                        lo+=amounts[elem].lo;hi+=amounts[elem].hi;
                    }
                }
                if(hi<=0.f)continue;
                shown=1;
                APPEND(b,cap,"\n%s",previewHand134[hand]);
                if(c!=1)preview_row(b,cap,P_PHYSICAL,lo,hi);
                APPEND(b,cap,"\nЗа попадание, %s: ",c==1?"магия":c==4?"здоровье и магия (каждое)":"здоровье");
                lo=sf_thief_drain205(lo,lv);hi=sf_thief_drain205(hi,lv);
                preview_number134(b,cap,P_RESTORE,lo,hi);
                APPEND(b,cap,"\nДля вампира: ");
                preview_number134(b,cap,P_RESTORE,2.f*lo,2.f*hi);
            }
            if(!shown){
                APPEND(b,cap,"\nЗа 100 единиц нанесённого урона: ");
                preview_number134(b,cap,P_RESTORE,(float)lv,(float)lv);
                APPEND(b,cap,"\nДля вампира: ");
                preview_number134(b,cap,P_RESTORE,(float)lv*2.f,(float)lv*2.f);
            }
        }else if(type==P_EXECUTION){
            if(haveWeapon)for(int hand=0;hand<2;hand++)if(w[hand]>=0.f){
                APPEND(b,cap,"\n%s",previewHand134[hand]);
                preview_row(b,cap,P_PHYSICAL,w[hand],w[hand]);
                APPEND(b,cap,"\nУрон по цели ниже 50%% здоровья: ");
                float damage=w[hand]*sf_thief_execute205(lv);
                preview_number134(b,cap,P_PHYSICAL,damage,damage);
            }
        }else if(type==P_TRAP||type==P_TRAP_BONUS||type==P_SLAM||type==P_SMITH_HANDS||type==P_SMITH_FLAME){
            if(!haveWeapon){
                if(type==P_SLAM)APPEND(b,cap,"\nБонус огня навыка: +%d.",30*lv);
                continue;
            }
            float base=w[0]+(w[1]>=0.f?w[1]:0.f);
            if(type==P_TRAP||type==P_TRAP_BONUS){
                const int nodes[]={7,10,12},colors[]={P_PHYSICAL,P_FIRE,P_POISON};
                const int shadow=type==P_TRAP_BONUS?lv:levels[7][9];
                for(int i=0;i<3;i++)if(type==P_TRAP_BONUS||n==nodes[i]){
                    int trapRank=type==P_TRAP?lv:levels[7][nodes[i]];
                    if(!trapRank)continue;
                    float damage=sf_thief_trap205(sf_trap_damage134(base,trapRank),shadow);
                    preview_row(b,cap,colors[i],damage,damage);
                    if(levels[7][8]>0){
                        damage*=sf_thief_execute205(levels[7][8]);
                        APPEND(b,cap,", с Казнью ");
                        preview_number134(b,cap,colors[i],damage,damage);
                    }
                }
            }else {
                int hands=type==P_SMITH_HANDS?lv:levels[5][0];
                int flame=type==P_SMITH_FLAME?lv:levels[5][16];
                int slam=type==P_SLAM?lv:levels[5][12];
                APPEND(b,cap,"\nУрон экипированного оружия: ");
                preview_number134(b,cap,P_PHYSICAL,base,base);
                if(type!=P_SLAM)for(int hand=0;hand<2;hand++)if(w[hand]>=0.f){
                    float fire=0.f,physical=sf_smith_convert205(sf_smith_power205(w[hand],hands),flame,&fire);
                    APPEND(b,cap,"\n%s",previewHand134[hand]);
                    preview_row(b,cap,P_PHYSICAL,physical,physical);
                    if(fire>0.f)preview_row(b,cap,P_FIRE,fire,fire);
                }
                if(slam>0&&weaponTypes[0]>=0&&weaponTypes[0]<=8){
                    float meleeBase=w[0]+(weaponTypes[1]>=0&&weaponTypes[1]<=8&&w[1]>=0.f?w[1]:0.f);
                    float physical,fire;
                    sf_smith_slam205(meleeBase,slam,hands,flame,&physical,&fire);
                    APPEND(b,cap,"\nГнев Даэдра");
                    preview_row(b,cap,P_PHYSICAL,physical,physical);
                    preview_row(b,cap,P_FIRE,fire,fire);
                }
            }
        }else{
            if(haveWeapon){
                if(type==P_CONVERT)arrows[n-10]=lv;
                if(type==P_FORGE)mult=forge49_damage(lv);
                if((type==P_PAIR||type==P_THROWN_PAIR)&&lv<5){
                    float right[2]={w[0],-1.f};preview_weapon_hands(b,cap,right,weaponTypes,0,mult);
                }else preview_weapon_hands(b,cap,w,weaponTypes,c==6?arrows:0,mult);
            }
            if(ownedSpells){
                int changed=type==P_ELEMENT?n-14:-1;
                unsigned mask=c==1?preview_mage_ranks(changed,lv):0;
                int targetOnly=type==P_SPELL||type==P_SPELL_VOLLEY;
                if(!preview_hand_spells(b,cap,&hands,mask,targetOnly,changed<0?-1:previewMageEffects[changed],mult)&&!haveWeapon)
                    APPEND(b,cap,"\nВыберите боевое заклинание в книге или назначьте его на руку.");
            }
        }
    }
    return 1;
}
