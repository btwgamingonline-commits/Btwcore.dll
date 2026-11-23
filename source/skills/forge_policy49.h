#ifndef BTW_FORGE_POLICY49_H
#define BTW_FORGE_POLICY49_H
static int forge49_level(int value){return value<0?0:value>10?10:value;}
static float forge49_reach(int level){return 1.f+.15f*(float)forge49_level(level);}
static float forge49_damage(int level){return 1.f+.05f*(float)forge49_level(level);}
static float forge49_cost(int level){level=forge49_level(level);return level?33.f-3.f*(float)level:0.f;}
static int forge49_guard_ready(int level,float current,float maximum){
 return forge49_level(level)>0&&maximum>0.f&&maximum<1.e30f&&current>=maximum*.2f&&current>=forge49_cost(level)&&current<1.e30f;
}
#endif
