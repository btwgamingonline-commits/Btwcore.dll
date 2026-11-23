#ifndef BTW_MASTERY_DESCRIPTION207_H
#define BTW_MASTERY_DESCRIPTION207_H

#include "../auction/effect_labels95.h"

typedef struct {
    int type,cost;
    unsigned flags;
    const char *name;
    const SfEnam *effects;
    size_t count;
} MasterySpell207;

/* Use the same GMSTs and magnitude units as native MagicEffectList. */
static void mastery_effect207(char *line,size_t cap,const SfEnam *effect,int permanent){
    static const char *const attributes[]={
        "#{sAttributeStrength}","#{sAttributeIntelligence}","#{sAttributeWillpower}","#{sAttributeAgility}",
        "#{sAttributeSpeed}","#{sAttributeEndurance}","#{sAttributePersonality}","#{sAttributeLuck}"
    };
    static const char *const skills[]={
        "#{sSkillBlock}","#{sSkillArmorer}","#{sSkillMediumarmor}","#{sSkillHeavyarmor}","#{sSkillBluntweapon}",
        "#{sSkillLongblade}","#{sSkillAxe}","#{sSkillSpear}","#{sSkillAthletics}","#{sSkillEnchant}",
        "#{sSkillDestruction}","#{sSkillAlteration}","#{sSkillIllusion}","#{sSkillConjuration}","#{sSkillMysticism}",
        "#{sSkillRestoration}","#{sSkillAlchemy}","#{sSkillUnarmored}","#{sSkillSecurity}","#{sSkillSneak}",
        "#{sSkillAcrobatics}","#{sSkillLightarmor}","#{sSkillShortblade}","#{sSkillMarksman}","#{sSkillMercantile}",
        "#{sSkillSpeechcraft}","#{sSkillHandtohand}"
    };
    static const char *const targets[]={"на себя","касанием","на цель"};
    int id=effect->effectId;
    int known=id>=0&&(size_t)id<sizeof(apEffectLabels95)/sizeof(apEffectLabels95[0]);
    unsigned flags=known?apEffectFlags95[id]:0u;
    if(known) APPEND(line,cap,"%s",apEffectLabels95[id]);
    else APPEND(line,cap,"Эффект №%d",id);
    if((flags&1u)&&effect->skill>=0&&(size_t)effect->skill<sizeof(skills)/sizeof(skills[0]))
        APPEND(line,cap," (%s)",skills[effect->skill]);
    if((flags&2u)&&effect->attribute>=0&&(size_t)effect->attribute<sizeof(attributes)/sizeof(attributes[0]))
        APPEND(line,cap," (%s)",attributes[effect->attribute]);
    if(!(flags&8u)){
        int min=effect->magnMin,max=effect->magnMax;
        if(id==84){
            APPEND(line,cap," %.1f",(double)min/10.0);
            if(max!=min) APPEND(line,cap,"–%.1f",(double)max/10.0);
            APPEND(line,cap," × интеллект");
        }else{
            APPEND(line,cap," %d",min);
            if(max!=min) APPEND(line,cap,"–%d",max);
            const char *unit=id==59||(id>=64&&id<=66)?" фт":id==118||id==119?" ур.":
                (id>=28&&id<=36)||(id>=90&&id<=99)||id==40||id==47||id==57||id==68?"%":" пт";
            APPEND(line,cap,"%s",unit);
        }
    }
    if(permanent)return;
    int duration=effect->duration;
    if(!(flags&0x1000u)&&duration<1)duration=1;
    if(!(flags&4u)&&duration>0) APPEND(line,cap," на %d с",duration);
    if(effect->area>0) APPEND(line,cap,", область %d фт",effect->area);
    if(effect->range>=0&&effect->range<=2) APPEND(line,cap,", %s",targets[effect->range]);
}

static void mastery_description207(char *buf,size_t cap,const char *id,const MasterySpell207 *spell){
    static const char *const types[]={
        "Заклинание","Постоянная способность","Моровая болезнь","Обычная болезнь","Проклятие","Великая сила"
    };
    APPEND(buf,cap,"\n%s\n%s",spell->name&&spell->name[0]?spell->name:id,types[spell->type]);
    if(spell->type==0)
        APPEND(buf,cap,", %d маны%s",spell->cost,(spell->flags&4u)?", всегда успешно":"");
    if(spell->type==5) APPEND(buf,cap,", один раз в сутки");
    if(!spell->count) APPEND(buf,cap,"\nЭффекты в записи отсутствуют.");
    int permanent=spell->type>=1&&spell->type<=4;
    for(size_t i=0;i<spell->count;i++){
        char line[320]={0};
        mastery_effect207(line,sizeof(line),spell->effects+i,permanent);
        /* Reserve space for a complete message instead of clipping a tag/UTF-8. */
        if(strlen(buf)+strlen(line)+120>=cap){
            APPEND(buf,cap,"\nЕщё эффектов: %u.",(unsigned)(spell->count-i));
            break;
        }
        APPEND(buf,cap,"\n• %s",line);
    }
}
#endif
