#ifndef BTW_PARTY_HEALTH183_H
#define BTW_PARTY_HEALTH183_H

#define BTW_HEALTH_CRYSTAL183 "textures/btw_skills/enemy_fortify181.png"

typedef struct {int position, start, width;} BtwHealthBar183;

static inline BtwHealthBar183 btw_health_bar183(float hp,float base,float reserve,float capacity,int inner){
 if(!(base>0.f)||!(hp>=1.f)||inner<=0)return (BtwHealthBar183){0};
 if(!(capacity>0.f))capacity=0.f;
 if(!(reserve>0.f))reserve=0.f;
 if(reserve>capacity)reserve=capacity;
 if(reserve>hp)reserve=hp;
 float red=hp-reserve;
 if(red>base)red=base;
 float total=base+capacity;
 int from=(int)(red/total*inner+.5f);
 int end=(int)((red+reserve)/total*inner+.5f);
 return (BtwHealthBar183){(int)(red/total*10000.f+.5f),from,end-from};
}
#endif
