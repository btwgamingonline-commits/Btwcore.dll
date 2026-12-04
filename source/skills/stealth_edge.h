#ifndef BTW_STEALTH_EDGE_H
#define BTW_STEALTH_EDGE_H
/* Client crouch edges, with sequence-qualified acknowledgements. No per-frame
   packets. Retry only an unacknowledged command, at most once per 1.5 seconds. */
typedef struct { int desired,pending,blocked; unsigned sequence;
 unsigned long long nextAttempt; } BtwStealthEdge;
static void btw_stealth_observe(BtwStealthEdge *s,int crouched,int reenter){
 crouched=crouched!=0;
 if(s->desired!=crouched||(crouched&&reenter)){
  s->desired=crouched;s->pending=1;s->blocked=0;s->sequence=0;s->nextAttempt=0;
 }
}
static int btw_stealth_due(const BtwStealthEdge *s,unsigned long long now){
 return s->pending&&now>=s->nextAttempt;
}
static void btw_stealth_sent(BtwStealthEdge *s,unsigned seq,unsigned long long now,int ok){
 if(ok)s->sequence=seq;
 s->nextAttempt=now+1500;
}
static void btw_stealth_ack(BtwStealthEdge *s,int state,unsigned seq){
 if(!s->sequence||seq!=s->sequence)return; /* Older edge or another session. */
 s->pending=0;s->blocked=state!=s->desired;
}
#endif
