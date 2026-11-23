#ifndef BTW_PALMFX_POLICY22_H
#define BTW_PALMFX_POLICY22_H
/* Cosmetic state only. A plan never changes draw state, mana or either cast.
   The caller executes every removal before any addition or native pose play. */
#define PALM22_RIGHT_ID 0x42575010
#define PALM22_LEFT_ID  0x42575011
#define PALM22_CAP 64
#define PALM22_BOOTSTRAP_SECONDS .24f
enum { PALM22_NONE=0,PALM22_FIRE=1,PALM22_FROST=2,PALM22_SHOCK=3,PALM22_POISON=4 };
enum { PALM22_UNSEEN=0,PALM22_WAIT_EQUIP=1,PALM22_EQUIPPING=2,PALM22_READY=3 };
typedef struct { int phase,attached[2]; float elapsed; } Palm22State;
typedef struct { unsigned remove,add; int elements[2]; } Palm22Plan;
static int palm22_equal_ascii(const char *a,const char *b){
 if(!a||!b)return 0;for(;;a++,b++){unsigned char x=(unsigned char)*a,y=(unsigned char)*b;
  if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)return 0;if(!x)return 1;}
}
static int palm22_owned_id(int id){return id==PALM22_RIGHT_ID||id==PALM22_LEFT_ID;}
static Palm22Plan palm22_clear_plan(Palm22State *s){
 Palm22Plan p={0};for(unsigned h=0;h<2;h++){if(s->attached[h])p.remove|=1u<<h;s->attached[h]=0;}return p;
}
static Palm22Plan palm22_before_plan(Palm22State *s,int eligible,const char *group,const char *start){
 Palm22Plan p={0};
 if(!eligible){p=palm22_clear_plan(s);s->phase=PALM22_UNSEEN;s->elapsed=0;return p;}
 /* Switching a weapon into magic also has an old-weapon unequip segment.
    Wait for the subsequent spell equip, not an arbitrary wall-clock timeout. */
 if(palm22_equal_ascii(start,"unequip start")){
  p=palm22_clear_plan(s);s->phase=PALM22_WAIT_EQUIP;s->elapsed=0;return p;
 }
 if(palm22_equal_ascii(group,"spellcast")&&palm22_equal_ascii(start,"equip start")){
  p=palm22_clear_plan(s);s->phase=PALM22_EQUIPPING;s->elapsed=0;return p;
 }
 /* Native and Combat both enter a cast only after the weapon-ready gate.
    No hand is disabled or queued by this observer. */
 if(s->phase==PALM22_UNSEEN&&(palm22_equal_ascii(group,"spellcast")||
    palm22_equal_ascii(group,"cbcastright")||palm22_equal_ascii(group,"cbcastleft"))&&
    (palm22_equal_ascii(start,"target start")||palm22_equal_ascii(start,"touch start")||
     palm22_equal_ascii(start,"self start")))s->phase=PALM22_READY;
 return p;
}
static Palm22Plan palm22_after_plan(Palm22State *s,int eligible,float dt,int equipExists,float complete,const int desired[2]){
 Palm22Plan p={0};
 if(!eligible){p=palm22_clear_plan(s);s->phase=PALM22_UNSEEN;s->elapsed=0;return p;}
 if(dt==dt&&dt>0.f&&dt<100.f)s->elapsed+=dt;
 if(s->phase==PALM22_WAIT_EQUIP)return p;
 if(s->phase==PALM22_EQUIPPING){
  if(equipExists&&(complete!=complete||complete<.9999f))return p;
  /* A missing state can mean auto-disable after the native equip completed.
     A zero-time call must not turn an equip request into an instant orb. */
  if(!equipExists&&s->elapsed<=0.f)return p;
  s->phase=PALM22_READY;
 }
 if(s->phase==PALM22_UNSEEN){
  if(equipExists&&(complete!=complete||complete<.9999f))return p;
  if(s->elapsed<PALM22_BOOTSTRAP_SECONDS)return p;s->phase=PALM22_READY;
 }
 for(unsigned h=0;h<2;h++){
  int d=desired[h];if(d<PALM22_NONE||d>PALM22_POISON)d=PALM22_NONE;p.elements[h]=d;
  if(d==s->attached[h])continue;
  if(s->attached[h])p.remove|=1u<<h;
  if(d)p.add|=1u<<h;
  s->attached[h]=d;
 }
 return p;
}
/* Preserve the caller's existing prefix and every unrelated ESM effect ID.
   The vector remains owned/allocated by the engine; no capacity change. */
static unsigned palm22_filter_ids(int *ids,unsigned count,unsigned first){
 if(first>count)return count;unsigned out=first;
 for(unsigned i=first;i<count;i++)if(!palm22_owned_id(ids[i]))ids[out++]=ids[i];
 return out;
}
#endif
