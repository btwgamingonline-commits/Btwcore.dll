#ifndef BTW_SF_ELEMENTAL_PROFILE22_H
#define BTW_SF_ELEMENTAL_PROFILE22_H
#include <stddef.h>
/* Existing Mage strike/orb records deliberately use a zero-magnitude first
   elemental effect for their appearance, followed by weakness + poison.
   Recognize the exact structure of 60 current catalog records; do not rewrite gameplay
   effects or reinterpret arbitrary mixed spells. See btwSkillEffects.lua. */
static int sf22_spellforge_element_marker(const SfEnam *effects,size_t count){
 if(!effects||count!=3)return 0;
 int marker=effects[0].effectId;
 if((marker!=14&&marker!=15&&marker!=16)||effects[0].duration!=1||effects[0].magnMin||effects[0].magnMax||
    effects[1].effectId!=35||effects[2].effectId!=27||effects[1].duration!=3||effects[2].duration!=3)return 0;
 for(unsigned i=0;i<3;i++)if(effects[i].range!=2||effects[i].skill!=-1||effects[i].attribute!=-1||
    effects[i].area!=effects[0].area||effects[i].magnMin!=effects[i].magnMax)return 0;
 int weak=effects[1].magnMin,poison=effects[2].magnMin,area=effects[0].area;
 if(weak<=0||weak>1250||poison!=weak*2)return 0;
 if(area==40)return weak%125==0&&weak/125<=10?marker:0;
 if(weak>250||weak%25)return 0;
 static const int areas[10]={2,3,4,5,6,7,8,9,10,12};
 return area==areas[weak/25-1]?marker:0;
}
#endif
