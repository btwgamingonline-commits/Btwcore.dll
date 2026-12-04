#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct __attribute__((packed)){
    short effectId;
    signed char skill,attribute;
    int range,area,duration,magnMin,magnMax;
} SfEnam;

#define APPEND(B,C,...) do { \
    size_t n=strlen(B); \
    if(n+8<C){int written=snprintf(B+n,C-n,__VA_ARGS__);if(written<0||(size_t)written>=C-n)B[n]=0;} \
} while(0)
#include "../source/skills/mastery_description207.h"

int main(void){
    const SfEnam effects[]={
        {79,-1,2,0,0,25,150,250}, /* Attribute and a real range. */
        {83,10,-1,0,0,0,49,49},   /* Fixed skill magnitude. */
        {84,-1,-1,0,0,25,15,20}, /* Native tenths of INT. */
        {93,-1,-1,2,12,7,20,20}, /* Native percentage, target, area and duration. */
        {0,-1,-1,0,0,5,0,0}      /* Water Breathing has no magnitude. */
    };
    char buf[24u*1024u]={0};
    MasterySpell207 spell={1,0,0,"Ранг II · оригинал",effects,3};
    mastery_description207(buf,sizeof(buf),"O_mage_baff_II",&spell);
    assert(strstr(buf,"Ранг II · оригинал")&&strstr(buf,"Постоянная способность"));
    assert(strstr(buf,"#{sEffectFortifyAttribute} (#{sAttributeWillpower}) 150–250 пт"));
    assert(strstr(buf,"#{sEffectFortifySkill} (#{sSkillDestruction}) 49 пт"));
    assert(strstr(buf,"1.5–2.0 × интеллект")&&!strstr(buf,"25 с")&&!strstr(buf,"на себя"));
    spell=(MasterySpell207){5,99,0,0,effects+3,1};buf[0]=0;
    mastery_description207(buf,sizeof(buf),"O_novice_Def",&spell);
    assert(strstr(buf,"O_novice_Def")&&strstr(buf,"один раз в сутки")&&!strstr(buf,"99 маны"));
    assert(strstr(buf,"20% на 7 с, область 12 фт, на цель"));
    spell=(MasterySpell207){0,35,4,"Дыхание",effects+4,1};buf[0]=0;
    mastery_description207(buf,sizeof(buf),"O_Tod",&spell);
    assert(strstr(buf,"35 маны, всегда успешно")&&strstr(buf,"#{sEffectWaterBreathing} на 5 с, на себя"));
    assert(!strstr(buf,"0 пт"));
    spell.count=0;buf[0]=0;
    mastery_description207(buf,sizeof(buf),"O_Tod",&spell);
    assert(strstr(buf,"Эффекты в записи отсутствуют."));
    SfEnam large[64];
    for(size_t i=0;i<64u;++i)large[i]=(SfEnam){79,-1,1,2,1234567,1234567,8765432,9876543};
    spell.effects=large;spell.count=64;buf[0]=0;
    mastery_description207(buf,sizeof(buf),"O_Tod",&spell);
    unsigned count=0;
    for(const char *tag=buf;(tag=strstr(tag,"#{sEffectFortifyAttribute}"));++tag)++count;
    assert(count==64&&!strstr(buf,"Ещё эффектов"));
    puts("PASS mastery display: native ability, power and spell, GMST tags, fixed and ranged magnitudes, units, duration/area/target and 64 effects");
}
