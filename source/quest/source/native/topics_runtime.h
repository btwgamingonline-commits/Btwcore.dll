/* Bounded all-topics delivery on the existing engine-thread Tick. The cursor
 * reports reliably enqueued server progress, not an INFO-filter bypass or a
 * native isKnown() proof. No input hook, worker thread, or per-frame scan. */
#include "topics_catalog.h"
typedef struct {
 int(*readGlobal)(const char*,int*);
 int(*send)(const char*);
 int(*loggedIn)(void);
 int(*dialogueState)(void); /* -1 unavailable, 0 closed, 1 open */
} QTCallbacks;
static QTCallbacks qtCallbacks;
static unsigned qtStatus,qtLoaded,qtSession;
static int qtInitialized,qtCursor,qtHaveCursor,qtHavePoll,qtHaveAttempt;
static ULONGLONG qtLastPoll,qtLastAttempt;
static void qtNewSession(void){
 qtLoaded=qtSession=0;qtCursor=qtHaveCursor=qtHavePoll=qtHaveAttempt=0;
 qtLastPoll=qtLastAttempt=0;qtStatus=qtInitialized?1u:0;
}
static void qtInitialize(QTCallbacks callbacks){qtCallbacks=callbacks;qtInitialized=1;qtNewSession();}
static void qtDispose(void){memset(&qtCallbacks,0,sizeof(qtCallbacks));qtInitialized=0;qtNewSession();}
static void qtTick(ULONGLONG now,int transportReady,unsigned activeNonce){
 if(!qtInitialized)return;
 unsigned interval=(!transportReady||!activeNonce||!(qtStatus&2u)||(qtStatus&(8u|16u|128u)))?1000u:125u;
 if(qtHavePoll&&now>=qtLastPoll&&now-qtLastPoll<interval)return;
 qtLastPoll=now;qtHavePoll=1;
 if(!qtCallbacks.loggedIn||!qtCallbacks.loggedIn()){
  qtNewSession();qtLastPoll=now;qtHavePoll=1;return;
 }
 if(!transportReady||!activeNonce){qtStatus=1u;return;}
 if(activeNonce!=qtSession){
  qtNewSession();qtSession=activeNonce;qtLastPoll=now;qtHavePoll=1;
 }
 qtStatus=3u;
 int dialogue=qtCallbacks.dialogueState?qtCallbacks.dialogueState():-1;
 if(dialogue<0){qtStatus|=128u;return;}if(dialogue){qtStatus|=8u;return;}
 int advertisedNonce=0,cursor=0;
 if(!qtCallbacks.readGlobal||!qtCallbacks.readGlobal("btw_q_topics_nonce",&advertisedNonce)
   ||advertisedNonce<1||(unsigned)advertisedNonce!=activeNonce
   ||!qtCallbacks.readGlobal("btw_q_topics_cursor",&cursor)){qtStatus|=4u;return;}
 /* Compare the sole legal negative value directly: abs(INT_MIN) is undefined. */
 if(cursor<0){
  if(cursor!=-(int)Q_TOPIC_COUNT){qtStatus|=32u;return;}
  qtLoaded=Q_TOPIC_COUNT;qtCursor=(int)Q_TOPIC_COUNT;qtHaveCursor=1;qtStatus|=16u;return;
 }
 if((unsigned)cursor>Q_TOPIC_COUNT||(qtHaveCursor&&cursor<qtCursor)){qtStatus|=32u;return;}
 if(!qtHaveCursor||cursor!=qtCursor){qtCursor=cursor;qtHaveCursor=1;qtHaveAttempt=0;}
 qtLoaded=(unsigned)cursor;qtStatus|=4u;
 if(qtHaveAttempt&&now>=qtLastAttempt&&now-qtLastAttempt<1000)return;
 qtLastAttempt=now;qtHaveAttempt=1;
 char line[192];_snprintf(line,sizeof(line),"/btwquest topics %u %u %s",activeNonce,(unsigned)cursor,Q_PROFILE_DIGEST);
 line[sizeof(line)-1]=0;if(!qtCallbacks.send||!qtCallbacks.send(line))qtStatus|=64u;
}
