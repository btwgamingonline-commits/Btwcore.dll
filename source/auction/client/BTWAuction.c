#include "BTWAuction.h"
#ifdef BTW_AUCTION_EMBEDDED80
void *memcpy(void*,const void*,size_t);
void *memset(void*,int,size_t);
int memcmp(const void*,const void*,size_t);
int strcmp(const char*,const char*);
size_t strlen(const char*);
int _snprintf(char*,size_t,const char*,...);
#define snprintf _snprintf
#else
#include <string.h>
#include <stdio.h>
#include <math.h>
#endif

/* Main-thread state machine. Money and inventory are changed only by the
 * authoritative Lua server after a separately confirmed, versioned quote. */
static BAHost h;
static BAFrame f, stage;
static uint32_t metadataM93,metadataI93;
static int passive128;
int BTWAuction_IsPassiveRefresh128(void){return f.pending&&passive128;}
static uint32_t keepMetadata128(BAItem *next,unsigned count,const BAItem *old,unsigned oldCount,uint32_t ready){
 uint32_t result=0;
 for(unsigned i=0;i<count;i++)for(unsigned j=0;j<oldCount;j++){
  if(!(ready&(1u<<j))||!old[j].icon[0]||next[i].count!=old[j].count||next[i].charge!=old[j].charge||
     next[i].enchantmentCharge!=old[j].enchantmentCharge||strcmp(next[i].refId,old[j].refId)||strcmp(next[i].soul,old[j].soul))continue;
  memcpy(next[i].name,old[j].name,sizeof(next[i].name));
  memcpy(next[i].icon,old[j].icon,sizeof(next[i].icon));
  memcpy(next[i].stats,old[j].stats,sizeof(next[i].stats));result|=1u<<i;break;
 }
 return result;
}
static uint32_t nonce, request, nextRequest, hello, maskM, maskI, staging, attempts;
static unsigned confirmKind135;
static uint64_t sent, quoteExpires, lastRefresh, syncExpires, stageSyncExpires;
static uint64_t syncStarted;
static int refreshRequested, syncLate;
static uint64_t marketExpires[BA_CELLS], stageMarketExpires[BA_CELLS];
static char outgoing[320];
static int remoteOpen113;
static int initialized, syncHolding, capabilityAccepted, capabilitySent, requestFailed90;
static uint64_t capabilityLast;
static unsigned capabilityAttempts226;
typedef struct{uint32_t id,version,category;char ref[161];} BACategoryHint90;
static BACategoryHint90 categoryHints90[64];
static uint32_t categoryPhase90,categoryCursor90,categoryAfter90,categoryRows90;
static uint32_t categoryHintCount90,categoryHintAt90,categoryRequest90,categoryStarted90;
static uint64_t categorySeen90,categoryNext90;
#if defined(BTW_CORE_PRIVATE) && !defined(BA_CATEGORY_RESOLVE90)
unsigned BTWAuctionPreview_Category90(const char*);
#define BA_CATEGORY_RESOLVE90(ref) BTWAuctionPreview_Category90(ref)
#endif
static uint32_t category90(const char*ref){
#ifdef BA_CATEGORY_RESOLVE90
 unsigned n=BA_CATEGORY_RESOLVE90(ref);return n>=1&&n<=15?n:8;
#else
 (void)ref;return 8;
#endif
}
static void categoryReset90(void){
 categoryPhase90=categoryCursor90=categoryAfter90=categoryRows90=0;
 categoryHintCount90=categoryHintAt90=categoryRequest90=categoryStarted90=0;
 categorySeen90=categoryNext90=0;f.categoryPending=0;
}
static int prefix90(const char*s,const char*p){while(*p)if(*s++!=*p++)return 0;return 1;}


static int containsNul80(const char*s,size_t n){for(size_t i=0;i<n;i++)if(!s[i])return 1;return 0;}
static void status(const char *s) { snprintf(f.status, sizeof(f.status), "%s", s); }
static int number(const char *s, uint32_t *out) {
 uint64_t n=0;
 if (!s || !*s) return 0;
 for (; *s; ++s) {
  if (*s<'0' || *s>'9') return 0;
  n=n*10+(unsigned)(*s-'0');
  if (n>2147483647u) return 0;
 }
 *out=(uint32_t)n; return 1;
}
static int wideNumber(const char *s, uint64_t *out) {
 uint64_t n=0;
 if (!s || !*s) return 0;
 for (; *s; ++s) {
  if (*s<'0' || *s>'9') return 0;
  n=n*10+(unsigned)(*s-'0');
  if (n>9007199254740991ull) return 0;
 }
 *out=n; return 1;
}
static int signedNumber(const char *s, int32_t *out) {
 uint32_t n; int neg=*s=='-';
 if (neg) ++s;
 if (!number(s,&n)) return 0;
 *out=neg?-(int32_t)n:(int32_t)n; return 1;
}
static int nibble(char c) {
 if (c>='0'&&c<='9') return c-'0';
 if (c>='a'&&c<='f') return c-'a'+10;
 return -1;
}
static int unhex(const char *s,char *out,size_t cap) {
 size_t n=strlen(s);
 if (n%2 || n/2>=cap) return 0;
 for (size_t i=0;i<n;i+=2) {
  int a=nibble(s[i]),b=nibble(s[i+1]);
  if (a<0 || b<0 || !((a<<4)|b)) return 0;
  out[i/2]=(char)((a<<4)|b);
 }
 out[n/2]=0; return 1;
}
static int decimal(const char *s,double *out) {
 int neg=0,digits=0; double n=0,scale=.1;
 if (*s=='-') { neg=1; ++s; }
 while (*s>='0'&&*s<='9') {
  n=n*10+(*s++-'0'); ++digits; if (n>1.e9) return 0;
 }
 if (!digits) return 0;
 if (*s=='.') {
  ++s; int frac=0;
  while (*s>='0'&&*s<='9') {
   if (++frac>12) return 0;
   n+=(*s++-'0')*scale; scale*=.1;
  }
  if (!frac) return 0;
 }
 if (*s || n>1.e9) return 0;
 *out=neg?-n:n; return 1;
}
static uint32_t secondsLeft(uint64_t deadline,uint64_t now) {
 return now<deadline?(uint32_t)((deadline-now+999)/1000):0;
}
static int duration(uint32_t value) {
 return value==900 || value==3600 || value==21600 || value==86400;
}
static void refreshTimes(uint64_t now) {
 f.syncSeconds=secondsLeft(syncExpires,now);
 if (syncHolding && !f.syncSeconds) f.syncSeconds=1;
 for (unsigned i=0;i<f.marketCount;i++)
  if (f.market[i].mode) f.market[i].endsIn=secondsLeft(marketExpires[i],now);
}
static void requestSend(const char *args) {
 if (!initialized || !h.loggedIn(h.user)) return;
 if (nextRequest>=2147483646u) { status("Переподключитесь к аукциону"); return; }
 passive128=0;request=++nextRequest;
 snprintf(outgoing,sizeof(outgoing),"/btwauction %u %u %s",nonce,request,args);
 requestFailed90=0;f.pending=1; attempts=1; sent=h.milliseconds(h.user); staging=0;
 categoryRequest90=prefix90(args,"index ")?1:prefix90(args,"classify ")?2:0;
 if(categoryRequest90==1){categoryRows90=65;categorySeen90=0;}
 if (!h.send(h.user,outgoing)) status("Запрос ожидает отправки");
}
static void page(void) {
 char b[80];
 snprintf(b,sizeof(b),"page %u %u %u",f.marketPage,f.inventoryPage,f.category);
 refreshRequested=0;
 requestSend(b); lastRefresh=h.milliseconds(h.user);
}
static void categoryAdvance90(void){
 if(categoryAfter90>categoryCursor90){categoryCursor90=categoryAfter90;categoryPhase90=1;}
 else{categoryPhase90=0;f.categoryPending=0;f.marketPage=0;page();}
}
static void categoryStep90(uint64_t now){
 if(!f.categoryPending||!categoryPhase90||now<categoryNext90||f.pending||f.quoteToken||f.syncSeconds)return;
 categoryNext90=now+150;
 if(categoryPhase90==1){char b[64];snprintf(b,sizeof(b),"index %u",categoryCursor90);requestSend(b);}
 else if(categoryHintAt90<categoryHintCount90){
  char b[288];size_t used=0;unsigned n=0;
  used=(size_t)snprintf(b,sizeof(b),"classify");
  while(categoryHintAt90<categoryHintCount90&&n<8){BACategoryHint90*q=&categoryHints90[categoryHintAt90++];
   if(!q->category)q->category=category90(q->ref);
   used+=(size_t)snprintf(b+used,sizeof(b)-used," %u,%u,%u",q->id,q->version,q->category);++n;
  }
  requestSend(b);
 }else categoryAdvance90();
}
static void resolve(BAItem *it) {
 if (!h.resolve(h.user,it) || !it->name[0]) {
  snprintf(it->name,sizeof(it->name),"Неизвестный предмет");
  snprintf(it->icon,sizeof(it->icon),"textures/btwauction/auction_button.png");
  snprintf(it->stats,sizeof(it->stats),"Параметры записи недоступны. ID: %s",it->refId);
  it->model[0]=0;
 }
}
uint32_t BTWAuction_GetABI(void) { return BA_ABI; }
uint32_t BTWAuction_GetVersion(void) { return 0x00000200u; }
int BTWAuction_Initialize(const BAHost *host) {
 if (initialized) return 0;
 if (!host || host->size!=sizeof(BAHost) || host->abi!=BA_ABI || !host->milliseconds ||
     !host->loggedIn || !host->send || !host->render || !host->modal ||
     !host->resolve || !host->shutdown) return 0;
 h=*host; memset(&f,0,sizeof(f)); memset(&stage,0,sizeof(stage));
 f.size=sizeof(f); f.amount=1; f.price=1; f.currency=1; f.offer116[0]=1; f.durationSeconds=3600;
 memset(marketExpires,0,sizeof(marketExpires));
 memset(stageMarketExpires,0,sizeof(stageMarketExpires));
 nonce=request=nextRequest=hello=staging=0;
 sent=quoteExpires=lastRefresh=syncExpires=stageSyncExpires=0;
 syncStarted=0;refreshRequested=syncLate=0;
 syncHolding=capabilityAccepted=capabilitySent=0; capabilityLast=0;capabilityAttempts226=0;
 categoryReset90();requestFailed90=0; initialized=1; return 1;
}
void BTWAuction_Shutdown(void) {
 if (!initialized) return;
 h.modal(h.user,0); h.shutdown(h.user);
 memset(&f,0,sizeof(f)); memset(&h,0,sizeof(h));
 categoryReset90(); remoteOpen113=0;initialized=0; nonce=request=nextRequest=hello=staging=0;
}
const BAFrame *BTWAuction_GetFrame(void) { return &f; }
int BTWAuction_SetOffer(uint32_t amount,uint32_t price,uint32_t currency) {
 if (!initialized) return 0;
 refreshTimes(h.milliseconds(h.user));
 if (f.quoteToken || f.pending || f.syncSeconds || amount<1 || amount>1000000 ||
     price<1 || price>1000000000 || currency<1 || currency>5) return 0;
 f.amount=amount; f.price=price; f.currency=currency; memset(f.offer116,0,sizeof(f.offer116));f.offer116[currency-1]=price; return 1;
}
int BTWAuction_SetCurrency116(uint32_t amount,uint32_t price,uint32_t currency){
 if(!initialized||f.quoteToken||f.pending||f.syncSeconds||amount<1||amount>1000000||price>1000000000||currency<1||currency>5)return 0;
 f.amount=amount;f.price=price;f.currency=currency;f.offer116[currency-1]=price;return 1;
}
int BTWAuction_SetSale(uint32_t mode,uint32_t durationSeconds) {
 if (!initialized) return 0;
 refreshTimes(h.milliseconds(h.user));
 if (f.quoteToken || f.pending || f.syncSeconds || mode>1 || !duration(durationSeconds)) return 0;
 if(mode){unsigned n=0;for(unsigned i=0;i<5;i++)if(f.offer116[i])n++;if(n>1){status("Для нескольких валют выберите фиксированную цену");return 0;}}
 f.saleMode=mode; f.durationSeconds=durationSeconds; return 1;
}
int BTWAuction_InventoryApplied(uint32_t token) {
 if (!initialized || !h.loggedIn(h.user) || token<1 || token>2147483647u) return 0;
 char ack[64]; snprintf(ack,sizeof(ack),"/btwauctionack %u p",token);
 int playerSent=h.send(h.user,ack);
 snprintf(ack,sizeof(ack),"/btwauctionack %u o",token);
 int objectSent=h.send(h.user,ack);
 snprintf(ack,sizeof(ack),"/btwauctionack %u w",token);
 int worldstateSent=h.send(h.user,ack);
 snprintf(ack,sizeof(ack),"/btwauctionack %u s",token);
 int systemSent=h.send(h.user,ack);
 return playerSent && objectSent && worldstateSent && systemSent;
}
int BTWAuction_InventoryFailed(uint32_t token) {
 if (!initialized || !h.loggedIn(h.user) || token<1 || token>2147483647u) return 0;
 char ack[64]; snprintf(ack,sizeof(ack),"/btwauctionack %u f",token);
 return h.send(h.user,ack);
}
int BTWAuction_Action(uint32_t action,uint32_t value) {
 if (!initialized) return 0;
 refreshTimes(h.milliseconds(h.user));
 if (action==BA_OPEN) {
  if (f.visible) return 1;
  if (!h.loggedIn(h.user)) return 0;
  if(!capabilityAccepted&&capabilityAttempts226>=6){capabilityAttempts226=0;capabilitySent=0;}
  categoryReset90();confirmKind135=0;f.category=0; f.visible=1; f.ready=0; f.quoteToken=0; f.selectionSource=0; nonce=0; hello=1;
  refreshRequested=syncLate=syncHolding=0;syncStarted=syncExpires=0;f.syncSeconds=0;
  h.modal(h.user,1); if(!f.visible)return 0; status("Обновление аукциона…"); requestSend("hello2"); return 1;
 }
 if (action==BA_CLOSE) {
  if (f.visible && nonce) requestSend("close");
  f.visible=f.pending=f.ready=f.quoteToken=0; confirmKind135=0;staging=0;categoryReset90(); h.modal(h.user,0); return 1;
 }
 if(action==BA_CATEGORY){
  if(!f.visible||!f.ready||value>4||f.quoteToken||(!f.categoryPending&&f.pending))return 0;
  f.category=value;f.marketPage=0;f.selectionSource=0;
  if(!f.categoryPending)page();
  return 1;
 }
 if (!f.visible || f.pending) return 0;
 if (action==BA_CANCEL) {
  confirmKind135=0;
  if (f.quoteToken) {
   char b[64]; snprintf(b,sizeof(b),"cancel %u",f.quoteToken);
   f.quoteToken=0; requestSend(b);
  }
  return 1;
 }
 if (f.quoteToken && action!=BA_CONFIRM) return 0;
 if (action==BA_CONFIRM) {
  if (f.syncSeconds || !f.quoteToken || h.milliseconds(h.user)>=quoteExpires) return 0;
  char b[64]; snprintf(b,sizeof(b),"confirm %u",f.quoteToken); confirmKind135=f.quoteKind;requestSend(b); return 1;
 }
 if(action==BA_REFRESH&&!f.ready){nonce=0;hello=1;status("Повторное подключение к аукциону…");requestSend("hello2");return 1;}
 if (!f.ready) return 0;
 if (action==BA_SELECT_MARKET || action==BA_SELECT_INVENTORY) {
  if (value>=(action==BA_SELECT_MARKET?f.marketCount:f.inventoryCount)) return 0;
  if(action==BA_SELECT_INVENTORY&&(f.selectionSource!=2||f.selectionIndex!=value)){memset(f.offer116,0,sizeof(f.offer116));f.offer116[0]=1;f.price=1;f.currency=1;}
  f.selectionSource=action==BA_SELECT_MARKET?1:2; f.selectionIndex=value; f.amount=1;
  if (f.selectionSource==1) {
   BAItem *it=&f.market[value];
   f.price=it->mode?it->minBid:it->price; f.currency=it->currency;
  }
  return 1;
 }
 if (action==BA_PREPARE) {
  char b[192]; BAItem *it;
  if (f.syncSeconds) return 0;
  if (f.selectionSource==1 && f.selectionIndex<f.marketCount) {
   it=&f.market[f.selectionIndex];
   if (it->busy) return 0;
   if (it->mine) {
    if (it->hasBid) { status("Лот со ставкой нельзя снять с торгов"); return 0; }
    if (it->mode && !it->endsIn) return 0;
    snprintf(b,sizeof(b),"quote cancel %u %u 0 0 0 0 0",it->id,it->version);
   } else if (it->mode) {
    if (!it->endsIn || !it->minBid || f.price<it->minBid || f.price>1000000000) return 0;
    snprintf(b,sizeof(b),"quote bid %u %u 0 %u %u 0 0",it->id,it->version,f.price,it->currency);
   } else {
    snprintf(b,sizeof(b),"quote buy %u %u 0 0 0 0 0",it->id,it->version);
   }
  } else if (f.selectionSource==2 && f.selectionIndex<f.inventoryCount) {
   it=&f.inventory[f.selectionIndex];
   if (it->blocked || f.amount>it->count) return 0;
   unsigned first=5,n=0;for(unsigned i=0;i<5;i++)if(f.offer116[i]){if(first==5)first=i;n++;}
   if(!n||(f.saleMode&&n>1))return 0;
   snprintf(b,sizeof(b),"quote sell %u 0 %u %u %u %u %u %u %u %u %u %u %u",it->id,f.amount,f.offer116[first],first+1,f.saleMode,f.saleMode?f.durationSeconds:0,category90(it->refId),f.offer116[0],f.offer116[1],f.offer116[2],f.offer116[3],f.offer116[4]);
  } else return 0;
  requestSend(b); return 1;
 }
 if (action==BA_MARKET_PREV) { if (f.marketPage) --f.marketPage; }
 else if (action==BA_MARKET_NEXT) { if ((f.marketPage+1)*BA_CELLS<f.marketTotal) ++f.marketPage; }
 else if (action==BA_INVENTORY_PREV) { if (f.inventoryPage) --f.inventoryPage; }
 else if (action==BA_INVENTORY_NEXT) { if ((f.inventoryPage+1)*BA_CELLS<f.inventoryTotal) ++f.inventoryPage; }
 else if (action!=BA_REFRESH) return 0;
 if(action==BA_REFRESH&&!f.categoryPending)categoryStarted90=0;
 f.selectionSource=0; page(); return 1;
}
int BTWAuction_ServerMessage(const char *input,size_t len) {
 if (!initialized || !input || len<5 || memcmp(input,"@BA2|",5)) return 0;
 if (len>=1800 || containsNul80(input,len)) return 1;
 char text[1800]; memcpy(text,input,len); text[len]=0;
 while (len && (text[len-1]=='\n' || text[len-1]=='\r')) text[--len]=0;
 char *v[32]; unsigned n=0; v[n++]=text;
 for (size_t i=0;i<len;i++) if (text[i]=='|') {
  text[i]=0; if (n==32) return 1; v[n++]=text+i+1;
 }
 if (n<4) return 1;
 uint32_t sid,rid;
 if (!number(v[1],&sid) || !number(v[2],&rid)) return 1;
 if (!strcmp(v[3],"O") && sid==0 && rid==0 && n==4) { remoteOpen113=1; return 1; }
 if (!strcmp(v[3],"X") && sid==0 && rid==0 && n==4) { BTWAuction_Action(BA_CLOSE,0); return 1; }
 if (!strcmp(v[3],"V") && sid==0 && rid==0 && n==5) {
  if (!strcmp(v[4],"2")) capabilityAccepted=1;
  return 1;
 }
 if (!f.visible) return 1;
 if (!strcmp(v[3],"R") && sid==nonce && rid==0) {
  refreshRequested=1;
  return 1;
 }
 if (rid!=request || (!hello && sid!=nonce)) return 1;
 if (!strcmp(v[3],"E") && n==5) {
  char msg[512];
  if (unhex(v[4],msg,sizeof(msg))) {
   status(msg); f.pending=0; f.quoteToken=0; confirmKind135=0;staging=0;
   if(categoryRequest90){categoryReset90();categoryStarted90=1;status("Не удалось определить категории. Закройте и откройте аукцион для повтора.");}
  }
  return 1;
 }
 if(!strcmp(v[3],"F")&&n==5&&!strcmp(v[4],"90")){
  if(!categoryStarted90){categoryStarted90=1;f.categoryPending=1;categoryPhase90=1;categoryCursor90=0;categoryNext90=h.milliseconds(h.user);}
  return 1;
 }
 if(!strcmp(v[3],"T")&&n==6&&categoryRequest90==1){
  uint32_t after,rows;if(!number(v[4],&after)||!number(v[5],&rows)||rows>64||(after&&after<=categoryCursor90))return 1;
  categoryAfter90=after;categoryRows90=rows;categorySeen90=0;categoryHintCount90=categoryHintAt90=0;return 1;
 }
 if(!strcmp(v[3],"K")&&n==9&&categoryRequest90==1){
  uint32_t i,id,version,c;char ref[161];
  if(categoryRows90>64||!number(v[4],&i)||!i||i>categoryRows90||!number(v[5],&id)||id<=categoryCursor90||
     !number(v[6],&version)||!version||!unhex(v[7],ref,sizeof(ref))||!ref[0]||!number(v[8],&c)||c>15)return 1;
  uint64_t bit=1ull<<(i-1);if(categorySeen90&bit)return 1;categorySeen90|=bit;
  if(!c){BACategoryHint90*q=&categoryHints90[categoryHintCount90++];q->id=id;q->version=version;q->category=0;memcpy(q->ref,ref,strlen(ref)+1);}
  return 1;
 }
 if(!strcmp(v[3],"Y")&&n==4&&categoryRequest90==1){
  uint64_t all=categoryRows90>=64?~0ull:(1ull<<categoryRows90)-1;
  if(categoryRows90>64||categorySeen90!=all)return 1;
  f.pending=0;categoryRequest90=0;
  if(categoryHintCount90)categoryPhase90=2;else categoryAdvance90();return 1;
 }
 if(!strcmp(v[3],"U")&&n==4&&categoryRequest90==2){
  f.pending=0;categoryRequest90=0;if(categoryHintAt90>=categoryHintCount90)categoryAdvance90();return 1;
 }
 if (!strcmp(v[3],"B") && n==17) {
  uint32_t fields[7],sync; uint64_t money[5];
  for (unsigned i=0;i<7;i++) if (!number(v[4+i],&fields[i])) return 1;
  for (unsigned i=0;i<5;i++) if (!wideNumber(v[11+i],&money[i])) return 1;
  if (!number(v[16],&sync) || sync>120 || !sid || fields[5]>BA_CELLS || fields[6]>BA_CELLS ||
      fields[5]>fields[3] || fields[6]>fields[4]) return 1;
  stage=f; f.pending=1; stage.marketPage=fields[1]; stage.inventoryPage=fields[2];
  stage.marketTotal=fields[3]; stage.inventoryTotal=fields[4];
  stage.marketCount=fields[5]; stage.inventoryCount=fields[6]; stage.syncSeconds=sync;
  for (unsigned i=0;i<5;i++) stage.balances[i]=money[i];
  memset(stage.market,0,sizeof(stage.market)); memset(stage.inventory,0,sizeof(stage.inventory));
  memset(stageMarketExpires,0,sizeof(stageMarketExpires));
  stageSyncExpires=h.milliseconds(h.user)+(uint64_t)sync*1000;
  maskM=maskI=0; staging=1; nonce=sid; hello=0; return 1;
 }
 if (!strcmp(v[3],"M") && (n==23||n==28) && staging) {
  uint32_t index; BAItem t={0};
  if (!number(v[4],&index) || index<1 || index>stage.marketCount) return 1;
  if (!number(v[5],&t.id) || !t.id || !number(v[6],&t.version) || !t.version ||
      !number(v[7],&t.count) || !t.count || !number(v[8],&t.price) || !t.price || t.price>1000000000 ||
      !number(v[9],&t.currency) || t.currency<1 || t.currency>5 ||
      !unhex(v[10],t.owner,sizeof(t.owner)) || !t.owner[0] || !unhex(v[11],t.refId,sizeof(t.refId)) || !t.refId[0] ||
      !signedNumber(v[12],&t.charge) || t.charge<-1 || t.charge>1000000000 ||
      !decimal(v[13],&t.enchantmentCharge) || !unhex(v[14],t.soul,sizeof(t.soul)) ||
      !number(v[15],&t.mine) || t.mine>1 || !number(v[16],&t.busy) || t.busy>1 ||
      !number(v[17],&t.mode) || t.mode>1 || !number(v[18],&t.endsIn) || t.endsIn>86400 ||
      !number(v[19],&t.hasBid) || t.hasBid>1 || !number(v[20],&t.myBid) || t.myBid>1 ||
      !number(v[21],&t.minBid) || !number(v[22],&t.bidCount)) return 1;
  if ((!t.mode && (t.endsIn || t.hasBid || t.myBid || t.minBid || t.bidCount)) ||
      (t.myBid && !t.hasBid) || (t.hasBid && !t.bidCount) || (!t.hasBid && t.bidCount)) return 1;
  if(n==28){unsigned count=0;for(unsigned i=0;i<5;i++){if(!number(v[23+i],t.costs116+i)||t.costs116[i]>1000000000)return 1;if(t.costs116[i])count++;}if(!count||(t.mode&&count>1))return 1;}
  else t.costs116[t.currency-1]=t.price;
  stageMarketExpires[index-1]=h.milliseconds(h.user)+(uint64_t)t.endsIn*1000;
  snprintf(t.name,sizeof(t.name),"%s",t.refId); stage.market[index-1]=t; maskM|=1u<<(index-1); return 1;
 }
 if (!strcmp(v[3],"I") && n==12 && staging) {
  uint32_t index; BAItem t={0};
  if (!number(v[4],&index) || index<1 || index>stage.inventoryCount) return 1;
  if (!number(v[5],&t.id) || !t.id || !number(v[6],&t.count) || !t.count ||
      !unhex(v[7],t.refId,sizeof(t.refId)) || !t.refId[0] ||
      !signedNumber(v[8],&t.charge) || t.charge<-1 || t.charge>1000000000 ||
      !decimal(v[9],&t.enchantmentCharge) || !unhex(v[10],t.soul,sizeof(t.soul)) ||
      !number(v[11],&t.blocked) || t.blocked>1) return 1;
  snprintf(t.name,sizeof(t.name),"%s",t.refId); stage.inventory[index-1]=t; maskI|=1u<<(index-1); return 1;
 }
 if (!strcmp(v[3],"Z") && n==4 && staging) {
  if (maskM!=(1u<<stage.marketCount)-1 || maskI!=(1u<<stage.inventoryCount)-1) return 1;
  stage.ready=1; stage.pending=0; stage.quoteToken=0;
  if (f.selectionSource==1) {
   if (f.selectionIndex>=stage.marketCount || f.selectionIndex>=f.marketCount ||
       stage.market[f.selectionIndex].id!=f.market[f.selectionIndex].id ||
       stage.market[f.selectionIndex].version!=f.market[f.selectionIndex].version) stage.selectionSource=0;
  } else if (f.selectionSource==2) {
   if (f.selectionIndex>=stage.inventoryCount || f.selectionIndex>=f.inventoryCount) stage.selectionSource=0;
   else {
    BAItem *a=&f.inventory[f.selectionIndex],*b=&stage.inventory[f.selectionIndex];
    if (strcmp(a->refId,b->refId) || strcmp(a->soul,b->soul) || a->charge!=b->charge ||
        a->enchantmentCharge!=b->enchantmentCharge || b->count<f.amount) stage.selectionSource=0;
   }
  }
  metadataM93=keepMetadata128(stage.market,stage.marketCount,f.market,f.marketCount,metadataM93);
  metadataI93=keepMetadata128(stage.inventory,stage.inventoryCount,f.inventory,f.inventoryCount,metadataI93);
  uint64_t now=h.milliseconds(h.user);
  if(stage.syncSeconds&&!syncHolding)syncStarted=now;
  if(!stage.syncSeconds)syncLate=0;
  f=stage; syncExpires=stageSyncExpires; syncHolding=f.syncSeconds!=0;
  memcpy(marketExpires,stageMarketExpires,sizeof(marketExpires));
  refreshTimes(now);staging=0;
  if(!syncLate)status(f.syncSeconds?"Синхронизация инвентаря…":"Выберите лот сверху или предмет из инвентаря снизу");
  return 1;
 }
 if (!strcmp(v[3],"Q") && (n==16||n==21)) {
  uint32_t token,count,price,cur,seconds,id,ver,mode,dur,debit; char ref[161]={0};
  if (!number(v[4],&token) || !token || !number(v[6],&id) || !number(v[7],&ver) ||
      !number(v[8],&count) || !count || !number(v[9],&price) || price>1000000000 ||
      !number(v[10],&cur) || cur<1 || cur>5 || !number(v[11],&seconds) || !seconds || seconds>120 ||
      !unhex(v[12],ref,sizeof(ref)) || !ref[0] || !number(v[13],&mode) || mode>1 ||
      !number(v[14],&dur) || dur>86400 || !number(v[15],&debit) || debit>1000000000) return 1;
  uint32_t kind=!strcmp(v[5],"buy")?1:!strcmp(v[5],"sell")?2:!strcmp(v[5],"cancel")?3:!strcmp(v[5],"bid")?4:0;
  if (!kind || (kind==1 && mode) || (kind==4 && (!mode || debit>price)) ||
      (kind==3 && debit) || (kind==2 && (debit || (mode && !duration(dur))))) return 1;
  uint32_t basket[5]={0};if(n==21){unsigned count116=0;for(unsigned i=0;i<5;i++){if(!number(v[16+i],basket+i)||basket[i]>1000000000)return 1;if(basket[i])count116++;}if(!count116||(mode&&count116>1))return 1;}else basket[cur-1]=price;
  memcpy(f.quote116,basket,sizeof(basket));
  f.quoteToken=token; f.quoteKind=kind; f.quoteCount=count; f.quotePrice=price; f.quoteCurrency=cur;
  f.quoteMode=mode; f.quoteDuration=dur; f.quoteDebit=debit; memcpy(f.quoteRef,ref,sizeof(ref));
  quoteExpires=h.milliseconds(h.user)+(uint64_t)seconds*1000;
  f.quoteSeconds=seconds; f.pending=0; return 1;
 }
 if (!strcmp(v[3],"D") && n==5) {
  /* A completed transaction has a following snapshot. No new trade or
     unrequested page may replace this request before that snapshot ends. */
  if(confirmKind135==2&&v[4][0]){
   /* A successful listing ends selection even when a remainder stays in this slot.
    * A cancelled quote emits an empty D and intentionally keeps the selection. */
   f.selectionSource=0;f.selectionIndex=0;f.amount=1;f.price=1;f.currency=1;
   memset(f.offer116,0,sizeof(f.offer116));f.offer116[0]=1;
  }
  if(!v[4][0])f.pending=0;
  confirmKind135=0;f.quoteToken=0; status("Сервер подтвердил операцию"); return 1;
 }
 return 1;
}
void BTWAuction_Tick(void) {
 if (!initialized) return;
 if(remoteOpen113){remoteOpen113=0;BTWAuction_Action(BA_OPEN,0);}
 uint64_t now=h.milliseconds(h.user);
 refreshTimes(now);
 if (!h.loggedIn(h.user)) {
  if (f.visible) h.modal(h.user,0);
  f.visible=f.ready=f.pending=f.quoteToken=0; confirmKind135=0;nonce=0; staging=0;
  capabilityAccepted=capabilitySent=0;capabilityAttempts226=0;categoryReset90();
 } else if (!capabilityAccepted && capabilityAttempts226<6 && (!capabilitySent || now-capabilityLast>=2000)) {
  /* Capability handshake has its own stream: it must never overwrite a trade
   * request, its retry buffer, or the GUI session nonce. */
  capabilitySent=1; capabilityLast=now;
  ++capabilityAttempts226;
  h.send(h.user,capabilityAttempts226<=3?"/btwauctionready 3":"/btwauctionready 2");
 }
 if (f.visible && f.pending && now-sent>=1500) {
  if (attempts<6) { h.send(h.user,outgoing); sent=now; ++attempts; }
  else { f.pending=0; staging=0; f.quoteToken=0;confirmKind135=0;requestFailed90=1; if(categoryRequest90){categoryReset90();categoryStarted90=1;} status("Нет ответа сервера. Нажмите «Обновить»; повторная покупка защищена сервером."); }
 }
 if (f.quoteToken) {
  f.quoteSeconds=secondsLeft(quoteExpires,now);
  if (!f.quoteSeconds) { f.quoteToken=0; status("Время подтверждения истекло"); }
 }
 if(f.visible&&f.ready)categoryStep90(now);
 if(f.visible&&syncHolding&&!syncLate&&now-syncStarted>=35000){
  syncLate=1;status("Синхронизация задержалась. Можно закрыть и снова открыть аукцион.");
 }
 if (f.visible && f.ready && !f.pending && !f.quoteToken && !f.categoryPending && !requestFailed90 &&
     ((refreshRequested&&now-lastRefresh>=250) ||
      (syncHolding&&!syncLate&&now>=syncExpires&&now-lastRefresh>=1000) ||
      (!syncHolding&&now-lastRefresh>=5000))){page();passive128=f.pending&&!f.syncSeconds;}
 /* RC95 record metadata is read only in the GUI tick, never in chat parsing.
  * At most two previously unresolved rows per frame; cache handles repeats. */
 if(f.visible&&f.ready){unsigned budget=2;
  for(unsigned i=0;i<f.marketCount&&budget;i++)if(!(metadataM93&(1u<<i))){metadataM93|=1u<<i;resolve(f.market+i);--budget;}
  for(unsigned i=0;i<f.inventoryCount&&budget;i++)if(!(metadataI93&(1u<<i))){metadataI93|=1u<<i;resolve(f.inventory+i);--budget;}
 }
 h.render(h.user,&f);
}
#if defined(_WIN32) && !defined(BTW_AUCTION_EMBEDDED80) && !defined(BTW_AUCTION_STATIC)
int __stdcall DllMain(void *module,unsigned reason,void *reserved) {
 (void)module; (void)reason; (void)reserved; return 1;
}
#endif
