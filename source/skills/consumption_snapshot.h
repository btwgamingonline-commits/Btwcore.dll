#ifndef BTW_CONSUMPTION_SNAPSHOT_H
#define BTW_CONSUMPTION_SNAPSHOT_H
/* Recover the last eight accepted use kinds from one sparse server snapshot.
   A GUI rebuild never rewinds this cursor. Epoch changes mean a new login. */
#define BTW_CONSUME_WINDOW 8u
#define BTW_CONSUME_SEQ_MAX 2000000000u
typedef struct { unsigned epoch,sequence; } BtwConsumeCursor;
static unsigned btw_consume_snapshot(BtwConsumeCursor *cursor,unsigned epoch,unsigned sequence,unsigned kind,unsigned trail,unsigned out[BTW_CONSUME_WINDOW]){
 if(!cursor||!out||!epoch||epoch>BTW_CONSUME_SEQ_MAX||sequence>BTW_CONSUME_SEQ_MAX||trail>255u)return 0;
 if(sequence&&((kind!=1u&&kind!=2u)||kind!=(trail&1u)+1u))return 0;
 if(!sequence&&(kind||trail))return 0;
 if(cursor->epoch!=epoch){cursor->epoch=epoch;cursor->sequence=0;}
 if(!sequence){cursor->sequence=0;return 0;} /* accepted login/reset baseline */
 if(sequence==cursor->sequence)return 0;
 unsigned delta;
 if(sequence>cursor->sequence)delta=sequence-cursor->sequence;
 else if(cursor->sequence>=BTW_CONSUME_SEQ_MAX-BTW_CONSUME_WINDOW&&sequence<=BTW_CONSUME_WINDOW)delta=BTW_CONSUME_SEQ_MAX-cursor->sequence+sequence;
 else return 0; /* stale snapshot must not rewind a live session */
 unsigned count=delta<BTW_CONSUME_WINDOW?delta:BTW_CONSUME_WINDOW;
 for(unsigned i=0;i<count;i++)out[i]=((trail>>(count-i-1u))&1u)+1u;
 cursor->sequence=sequence;return count;
}
#endif
