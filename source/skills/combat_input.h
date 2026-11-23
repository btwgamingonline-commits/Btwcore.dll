#ifndef BTW_COMBAT_INPUT_H
#define BTW_COMBAT_INPUT_H
/* Button edges are buffered once per hand. Held inputs refill only at native Ready.
   Native controller owns charge/hit/follow. The mapping is explicit and shared:
   physical LMB is the native primary/right hand, physical RMB is the native
   secondary/left hand. One native controller; paired mode calls both native hits
   at its hit key. */
#define COMBAT_HAND_RIGHT 1
#define COMBAT_HAND_LEFT  2
#define COMBAT_BUTTON_LMB COMBAT_HAND_RIGHT
#define COMBAT_BUTTON_RMB COMBAT_HAND_LEFT
typedef struct { unsigned held, queued; int first, active, started; } CombatInput;
static void combat_button(CombatInput *q,int hand,int down){
 unsigned bit=1u<<(hand-1);
 if(down){if(!(q->held&bit)){if(!q->queued)q->first=hand;q->queued|=bit;}q->held|=bit;}
 else q->held&=~bit;
}
/* Called only after native recovery. A release never manufactures another swing. */
static void combat_repeat_ready(CombatInput *q){
 if(!q->active&&q->held){
  if(!q->queued)q->first=(q->held&1u)?1:2;
  q->queued|=q->held;
 }
}
/* Full-charge completion comes from Animation::getInfo, not a wall-clock timer. */
static int combat_repeat_pressed(int requested,int upperState,int chargeComplete){
 if(!requested)return 0;
 if(upperState==5&&chargeComplete)return 0;
 /* Recover/hit/cast must observe released input. Ready (3) restarts next cycle. */
 return upperState>=3&&upperState<=5;
}
static int combat_begin(CombatInput *q){
 if(q->active||!q->queued)return 0;
 int hand=(q->queued&(1u<<(q->first-1)))?q->first:((q->queued&1)?1:2);
 q->queued&=~(1u<<(hand-1));q->first=hand==1?2:1;q->active=hand;q->started=0;return hand;
}
static int combat_pressed(const CombatInput *q){
 return q->active?(!q->started||!!(q->held&(1u<<(q->active-1)))):!!q->queued;
}
static void combat_finish(CombatInput *q){q->active=0;q->started=0;}
static void combat_cancel(CombatInput *q){q->queued=0;q->active=0;q->started=0;}
#endif
