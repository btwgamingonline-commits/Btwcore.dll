#ifndef BTW_COMBAT_HAND_CYCLE_H
#define BTW_COMBAT_HAND_CYCLE_H
/* One native controller.  A single hand keeps the old stock path; when both
   thrown buttons are held at the same Ready frame active=3 starts a paired
   cycle.  Combat's release bridge then invokes the native release twice with
   two immutable inventory snapshots. */
typedef struct { int mode, active, last, started; } CombatHandCycle;
static void combat_hand_reset(CombatHandCycle *s){s->mode=0;s->active=0;s->last=0;s->started=0;}
static int combat_hand_choose(CombatHandCycle *s,unsigned held){
 if(s->active)return s->active;
 if(!(held&3))return 0;
 s->active=(held&3)==3?3:(held&1?1:2);
 s->started=0;return s->active;
}
static void combat_hand_finish(CombatHandCycle *s){if(s->started)s->last=s->active;s->active=0;s->started=0;}
static int combat_hand_pressed(const CombatHandCycle *s,unsigned held){
 if(!s->active)return 0;
 if(s->active==3)return (held&3u)==3u;
 return !!(held&(1u<<(s->active-1)));
}
#endif
