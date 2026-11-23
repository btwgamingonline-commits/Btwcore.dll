#ifndef BTW_BEST_ATTACK_POLICY82_H
#define BTW_BEST_ATTACK_POLICY82_H
/* TES3MP 0.8.1 CharacterController::getBestAttack: integer averages and
 * native tie order. This selects a TYPE, not maximum charge or a fake hit. */
static unsigned btw_best_attack82(const unsigned char damage[6]){
 unsigned chop=(damage[0]+damage[1])/2u,slash=(damage[2]+damage[3])/2u,thrust=(damage[4]+damage[5])/2u;
 if(slash==chop&&slash==thrust)return 1;
 if(thrust>=chop&&thrust>=slash)return 2;
 return slash>=chop&&slash>=thrust?1u:0u;
}
static int btw_best_unlocked82(int level){return level==3;}
#endif
