/* Recompiled host uses typed callbacks; no old executable addresses. */
#include "../integration/build_version.h"
static int nativeAttached152,nativeTime152;
static BtwOblivionHost152 nativeHost152;
static unsigned nativeVersion152(void) { return BTW_CORE_VERSION; }
static unsigned nativeValue152(const char* name) {
 int value=0;
 return nativeHost152.global(name,&value)&&value>0?(unsigned)value:0;
}
static unsigned nativeMarker152(void){return nativeValue152("btw_ob_session");}
static unsigned nativeTimeMarker152(void){return reported?nativeMarker152():0;}
static void nativeView152(int phase,int avail,int qty){nativeHost152.view(phase,avail,qty,gOblDropPending.destroy);}
static void nativeReset152(void){
 if(gOblDropPending.seq)obl_drop_clear_pending();
 lastMarker=lastChallenge=attempts=0;reported=0;lastAttemptAt=0;
}
static void nativeTick152(void){
 if(!nativeHost152.connected()){nativeReset152();if(nativeTime152)OblivionTime_Tick();return;}
 unsigned marker=nativeMarker152(),challenge=nativeValue152("btw_ob_challenge");
 if(marker&&challenge){
  if(marker!=lastMarker||challenge!=lastChallenge){
   reported=0;attempts=0;lastAttemptAt=0;lastMarker=marker;lastChallenge=challenge;
  }
  ULONGLONG now=GetTickCount64();
  if(!reported&&attempts<6&&(!lastAttemptAt||now-lastAttemptAt>=2000u)){
   lastAttemptAt=now;send_capability_report(challenge);if(!reported)++attempts;
  }
 }
 if(gOblDropPending.seq)obl_drop_tick();
 if(nativeTime152)OblivionTime_Tick();
}
static void nativeShutdown152(void){
 nativeReset152();if(nativeTime152)OblivionTime_Shutdown();nativeTime152=0;
 nativeAttached152=0;gOblDropNextSeq=0;memset(&nativeHost152,0,sizeof(nativeHost152));
}
static int nativeRequest152(const BtwOblivionItem152* item){
 if(!item||!nativeHost152.connected()||!nativeHost152.inventoryOpen()||
    GetCurrentThreadId()!=gOblDropThread||!item->ref[0]||item->ref[128]||item->soul[128]||item->count<=0)return 0;
 obl_drop_tick_forced(1);
 if(gOblDropPending.seq||gOblDropNextSeq>=2147483647u)return 0;
 OblDropSelection s;
 memcpy(s.refId,item->ref,sizeof(s.refId));memcpy(s.soul,item->soul,sizeof(s.soul));
 s.requested=item->count;s.charge=item->charge;s.enchantmentBits=obl_drop_float_key(item->enchantmentBits);
 unsigned marker=nativeMarker152(),seq=gOblDropNextSeq+1;
 char cmd[OBL_DROP_COMMAND_MAX+1];
 if(!obl_drop_command(&s,marker,seq,cmd))return 0;
 gOblDropNextSeq=seq;memset(&gOblDropPending,0,sizeof(gOblDropPending));
 gOblDropPending.selection=s;gOblDropPending.seq=seq;gOblDropPending.marker=marker;
 gOblDropPending.destroy=obl_drop_quest90(s.refId);gOblDropStatus|=OBL_DROP_STATUS_PENDING;
 obl_drop_tick_forced(1);return 1;
}
static void nativeObserve152(int action,const BtwOblivionItem152* items,unsigned size){
 OblDropPending* p=&gOblDropPending;
 if(!p->seq||GetCurrentThreadId()!=gOblDropThread||action<0||action>2||
    (size&&!items)||size>OBL_DROP_VECTOR_MAX)return;
 unsigned sum=0;int relevant=0;
 for(unsigned i=0;i<size;++i){
  const BtwOblivionItem152* x=items+i;
  if(x->ref[128]||x->soul[128])return;
  if(!obl_drop_id_equal(x->ref,p->selection.refId))continue;
  relevant=1;
  if(action==2||x->charge!=p->selection.charge||
     obl_drop_float_key(x->enchantmentBits)!=p->selection.enchantmentBits||
     !obl_drop_id_equal(x->soul,p->selection.soul))continue;
  if(x->count<0||(unsigned)x->count>2147483647u-sum)return;
  sum+=(unsigned)x->count;
 }
 if(action!=0&&!relevant)return;
 p->canConfirm=0;p->observed=action!=2;p->observedCount=(int)sum;obl_drop_tick_forced(1);
}
void BTWOblivionNative_Attach152(BtwOblivionHost152* b){
 if(!b||b->size!=sizeof(*b)||b->abi!=BTW_OBLIVION152_ABI||!b->global||!b->send||!b->connected||
    !b->inventoryOpen||!b->view||!b->closeView||!b->viewReady||initialized)return;
 if(!nativeAttached152){
  coreModule=GetModuleHandleW(L"BTWCore.dll");
  if(!coreModule)return;
  load_policy_salt();
  if(!make_hardware_digest()||!make_core_file_digest())return;
  nativeHost152=*b;getCoreVersion=nativeVersion152;sendServerCommand=b->send;
  gOblDropSend=b->send;gOblDropReady=b->connected;gOblDropGlobal=b->global;
  gOblDropInventoryOpen=b->inventoryOpen;gOblDropView=nativeView152;
  gOblDropViewClose=b->closeView;gOblDropViewReady=b->viewReady;
  gOblDropThread=GetCurrentThreadId();nativeAttached152=1;
  if(b->clockView)nativeTime152=OblivionTime_AttachNative(b->global,b->connected,nativeTimeMarker152,b->send,b->clockView);
 }
 b->request=nativeRequest152;b->observe=nativeObserve152;b->answer=obl_drop_answer;
 b->tick=nativeTick152;b->reset=nativeReset152;b->shutdown=nativeShutdown152;
}
