#ifndef BTW_ENEMY_HEALTH181_H
#define BTW_ENEMY_HEALTH181_H

typedef struct { float maximum, current, modifier, fortify; } EnemyHealth181;
typedef struct { EnemyHealth181 before; float reserve; int ready; } EnemyPool181;

static float enemy_clamp181(float value,float limit){
 if(!(value>0.f))return 0.f;
 return value>limit?limit:value;
}
static float enemy_capacity181(EnemyHealth181 s){
 return enemy_clamp181(s.fortify,enemy_clamp181(s.modifier,1.e8f));
}
static int enemy_sample_valid181(EnemyHealth181 s){
 return s.maximum>0.f&&s.maximum<1.e8f&&s.current>-1.e8f&&s.current<1.e8f&&
        s.modifier>-1.e8f&&s.modifier<1.e8f&&s.fortify>=0.f&&s.fortify<1.e8f;
}
/* Native stats expose one current HP value. Account for the current-modifier
 * change before treating a delta as damage. Do not write HP or send packets. */
static float enemy_reserve181(EnemyPool181 *pool,EnemyHealth181 s){
 float cap=enemy_capacity181(s),reserve=cap;
 if(pool->ready){
  float change=cap-enemy_capacity181(pool->before);
  reserve=enemy_clamp181(pool->reserve+change,cap);
  float delta=s.current-pool->before.current-(s.modifier-pool->before.modifier);
  if(delta<0.f)reserve+=delta;
 }
 pool->before=s;pool->ready=1;
 /* Native healing can refill the amount above the ordinary maximum. */
 float overflow=enemy_clamp181(s.current-s.maximum,cap);
 if(reserve<overflow)reserve=overflow;
 float current=enemy_clamp181(s.current,1.e8f);
 pool->reserve=enemy_clamp181(enemy_clamp181(reserve,cap),current);
 return pool->reserve;
}
#endif
