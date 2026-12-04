#include "../source/client/BTWAuction.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
static uint64_t timeMs;
static int sends,modal,online=1;
static char last[400],previous[400],anteprevious[400],oldest[400];
static int failPlayerAck;
static uint64_t clockFn(void *p){(void)p;return timeMs;}
static int login(void *p){(void)p;return online;}
static int sendFn(void *p,const char *s){(void)p;sends++;snprintf(oldest,sizeof(oldest),"%s",anteprevious);snprintf(anteprevious,sizeof(anteprevious),"%s",previous);snprintf(previous,sizeof(previous),"%s",last);snprintf(last,sizeof(last),"%s",s);return !(failPlayerAck&&strstr(s,"ack ")&&s[strlen(s)-1]=='p');}
static void draw(void *p,const BAFrame *f){(void)p;(void)f;}
static void modalFn(void *p,int on){(void)p;modal=on;}
static int resolve(void *p,BAItem *i){(void)p;strcpy(i->name,"Русское имя");return 1;}
static void done(void *p){(void)p;}
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}}while(0)
static const BAFrame *f;
static void row(const char *s){CHECK(BTWAuction_ServerMessage(s,strlen(s)));}
static void reply(const char *format,...){
 char tail[1500],s[1800];unsigned sid,req;va_list v;
 CHECK(sscanf(last,"/btwauction %u %u",&sid,&req)==2);
 va_start(v,format);vsnprintf(tail,sizeof(tail),format,v);va_end(v);
 snprintf(s,sizeof(s),"@BA2|7|%u|%s",req,tail);row(s);
}
static void init(void){
 BTWAuction_Shutdown();timeMs=0;sends=modal=failPlayerAck=0;online=1;
 BAHost h={sizeof(h),BA_ABI,0,clockFn,login,sendFn,draw,modalFn,resolve,done};
 BAHost old=h;old.abi=0x10000;CHECK(!BTWAuction_Initialize(&old));
 CHECK(BTWAuction_Initialize(&h));CHECK(BTWAuction_GetABI()==0x20000);CHECK(BTWAuction_GetVersion()==0x200);
 BTWAuction_Tick();CHECK(!strcmp(last,"/btwauctionready 2"));row("@BA2|0|0|V|2");
 CHECK(BTWAuction_Action(BA_OPEN,0));CHECK(modal&&strstr(last,"0 1 hello2"));f=BTWAuction_GetFrame();
}
static void begin(unsigned sync){reply("B|1|0|0|1|1|1|1|10000000000|0|0|0|0|%u",sync);}
static void inventory(void){reply("I|1|1|3|69726f6e5f73776f7264|-1|-1||0");}
static void market(unsigned mode,unsigned secs,unsigned hasBid,unsigned mine,unsigned myBid,unsigned minBid,unsigned bids,unsigned version){
 reply("M|1|4|%u|1|250|1|416c696365|69726f6e5f73776f7264|73|12.5|77696e676564207477696c69676874|%u|0|%u|%u|%u|%u|%u|%u",version,mine,mode,secs,hasBid,myBid,minBid,bids);
}
static void complete(unsigned mode,unsigned secs,unsigned hasBid,unsigned mine,unsigned myBid,unsigned minBid,unsigned bids,unsigned version,unsigned sync){
 begin(sync);inventory();market(mode,secs,hasBid,mine,myBid,minBid,bids,version);reply("Z");CHECK(f->ready&&!f->pending);
}
static void fixed(void){
 init();begin(0);inventory();reply("Z");CHECK(!f->ready); /* Missing market never publishes. */
 market(0,0,0,0,0,0,0,1);reply("Z");
 CHECK(f->balances[0]==10000000000ull&&f->marketCount==1&&f->inventoryCount==1);
 CHECK(!strcmp(f->market[0].name,"Русское имя"));CHECK(f->market[0].charge==73&&f->market[0].enchantmentCharge==12.5);
 CHECK(!BTWAuction_Action(BA_CONFIRM,0));CHECK(BTWAuction_Action(BA_SELECT_MARKET,0));CHECK(BTWAuction_Action(BA_PREPARE,0));
 CHECK(strstr(last,"quote buy 4 1 0 0 0 0 0"));
 row("@BA2|8|2|Q|33|buy|4|1|1|250|1|20|69726f6e5f73776f7264|0|0|250");CHECK(!f->quoteToken);
 reply("Q|33|buy|4|1|1|250|1|20|69726f6e5f73776f7264|0|0|250");CHECK(f->quoteToken==33);
 CHECK(!BTWAuction_Action(BA_SELECT_INVENTORY,0));CHECK(BTWAuction_Action(BA_CONFIRM,0));CHECK(strstr(last,"confirm 33"));
 int before=sends;char original[400];strcpy(original,last);timeMs=1501;BTWAuction_Tick();CHECK(sends==before+1&&!strcmp(last,original));
 reply("D|7478");CHECK(!f->pending&&!f->quoteToken);
 begin(0);CHECK(f->pending);inventory();reply("Z");CHECK(f->pending);market(0,0,0,0,0,0,0,1);reply("Z");CHECK(!f->pending);
 CHECK(BTWAuction_Action(BA_SELECT_INVENTORY,0));CHECK(!BTWAuction_SetOffer(0,1,1));CHECK(!BTWAuction_SetOffer(1,0,1));CHECK(!BTWAuction_SetOffer(1,1,6));
 CHECK(BTWAuction_SetOffer(2,123,5));CHECK(BTWAuction_Action(BA_PREPARE,0));CHECK(strstr(last,"quote sell 1 0 2 123 5 0 0"));
 reply("Q|34|sell|0|0|2|123|5|20|69726f6e5f73776f7264|0|0|0");
 timeMs+=21000;BTWAuction_Tick();CHECK(!f->quoteToken);CHECK(!BTWAuction_Action(BA_CONFIRM,0));
}
static void bid(void){
 init();complete(1,900,1,0,0,263,1,2,0);
 CHECK(BTWAuction_Action(BA_SELECT_MARKET,0));CHECK(f->price==263&&f->currency==1);
 CHECK(BTWAuction_SetOffer(1,262,1));CHECK(!BTWAuction_Action(BA_PREPARE,0));
 CHECK(BTWAuction_SetOffer(1,300,1));CHECK(BTWAuction_Action(BA_PREPARE,0));CHECK(strstr(last,"quote bid 4 2 0 300 1 0 0"));
 reply("Q|41|bid|4|2|1|300|1|20|69726f6e5f73776f7264|1|900|300");
 CHECK(f->quoteKind==4&&f->quoteDebit==300&&f->quotePrice==300&&f->quoteMode==1);
 CHECK(BTWAuction_Action(BA_CONFIRM,0));reply("D|7478");
 complete(1,895,1,0,1,315,2,3,0);CHECK(f->market[0].myBid);
 CHECK(BTWAuction_Action(BA_SELECT_MARKET,0));CHECK(f->price==315);CHECK(BTWAuction_Action(BA_PREPARE,0));
 reply("Q|42|bid|4|3|1|315|1|20|69726f6e5f73776f7264|1|895|15");
 CHECK(f->quoteDebit==15&&f->quotePrice==315);CHECK(BTWAuction_Action(BA_CANCEL,0));CHECK(strstr(last,"cancel 42"));reply("D|");
 /* Competing bid changes version, invalidating the old selection. */
 complete(1,890,1,0,0,350,3,4,0);CHECK(!f->selectionSource);
 CHECK(BTWAuction_Action(BA_SELECT_MARKET,0));timeMs=890001;BTWAuction_Tick();CHECK(f->market[0].endsIn==0);
 /* Tick has sent a read refresh. Complete it with already-expired data. */
 complete(1,0,1,0,0,350,3,4,0);CHECK(BTWAuction_Action(BA_SELECT_MARKET,0));CHECK(!BTWAuction_Action(BA_PREPARE,0));
}
static void cancelAndSell(void){
 init();complete(1,800,0,1,0,250,0,1,0);CHECK(BTWAuction_Action(BA_SELECT_MARKET,0));CHECK(BTWAuction_Action(BA_PREPARE,0));CHECK(strstr(last,"quote cancel 4 1"));
 reply("Q|51|cancel|4|1|1|250|1|20|69726f6e5f73776f7264|1|800|0");CHECK(f->quoteKind==3);CHECK(BTWAuction_Action(BA_CANCEL,0));reply("D|");
 complete(1,790,1,1,0,263,1,2,0);CHECK(BTWAuction_Action(BA_SELECT_MARKET,0));CHECK(!BTWAuction_Action(BA_PREPARE,0));
 CHECK(BTWAuction_Action(BA_SELECT_INVENTORY,0));CHECK(!BTWAuction_SetSale(2,3600));CHECK(!BTWAuction_SetSale(1,60));
 CHECK(BTWAuction_SetSale(1,21600));CHECK(BTWAuction_SetOffer(2,100,3));CHECK(BTWAuction_Action(BA_PREPARE,0));CHECK(strstr(last,"quote sell 1 0 2 100 3 1 21600"));
 reply("Q|52|sell|0|0|2|100|3|20|69726f6e5f73776f7264|1|21600|0");CHECK(f->quoteMode==1&&f->quoteDuration==21600);
}
static void sync(void){
 init();complete(0,0,0,0,0,0,0,1,2);CHECK(f->syncSeconds==2);
 CHECK(BTWAuction_Action(BA_SELECT_MARKET,0));CHECK(!BTWAuction_Action(BA_PREPARE,0));CHECK(!BTWAuction_SetOffer(1,100,1));CHECK(!BTWAuction_SetSale(1,900));
 timeMs=2001;BTWAuction_Tick();CHECK(f->syncSeconds==1&&f->pending); /* Wait for authoritative Bsync0, not local clock. */
 complete(0,0,0,0,0,0,0,1,1);CHECK(f->syncSeconds==1);CHECK(!BTWAuction_Action(BA_PREPARE,0));
 timeMs+=1001;BTWAuction_Tick();CHECK(f->pending);complete(0,0,0,0,0,0,0,1,0);
 CHECK(BTWAuction_Action(BA_SELECT_MARKET,0));CHECK(BTWAuction_Action(BA_PREPARE,0));
 reply("Q|53|buy|4|1|1|250|1|20|69726f6e5f73776f7264|0|0|250");CHECK(BTWAuction_Action(BA_CONFIRM,0));
}
static void inventoryAck(void){
 init();complete(0,0,0,0,0,0,0,1,0);
 CHECK(BTWAuction_Action(BA_SELECT_MARKET,0));CHECK(BTWAuction_Action(BA_PREPARE,0));
 char requestCopy[400];strcpy(requestCopy,last);int before=sends;
 row("@BA2|0|0|S|77");CHECK(sends==before&&f->pending); /* Chat cannot acknowledge a SET. */
 CHECK(!BTWAuction_InventoryApplied(0));CHECK(!BTWAuction_InventoryApplied(0x80000000u));CHECK(sends==before);
 CHECK(BTWAuction_InventoryApplied(77));CHECK(sends==before+4&&!strcmp(oldest,"/btwauctionack 77 p")&&!strcmp(anteprevious,"/btwauctionack 77 o")&&!strcmp(previous,"/btwauctionack 77 w")&&!strcmp(last,"/btwauctionack 77 s")&&f->pending);
 timeMs=1501;BTWAuction_Tick();CHECK(!strcmp(last,requestCopy));
 CHECK(BTWAuction_Action(BA_CLOSE,0));before=sends;
 CHECK(BTWAuction_InventoryApplied(78));CHECK(sends==before+4&&!strcmp(oldest,"/btwauctionack 78 p")&&!strcmp(anteprevious,"/btwauctionack 78 o")&&!strcmp(previous,"/btwauctionack 78 w")&&!strcmp(last,"/btwauctionack 78 s")&&!f->visible);
 before=sends;failPlayerAck=1;CHECK(!BTWAuction_InventoryApplied(78));CHECK(sends==before+4&&!strcmp(last,"/btwauctionack 78 s"));failPlayerAck=0;
 online=0;CHECK(!BTWAuction_InventoryApplied(79));BTWAuction_Tick();online=1;BTWAuction_Tick();CHECK(!strcmp(last,"/btwauctionready 2"));
}
static void malformed(void){
 init();CHECK(!BTWAuction_ServerMessage("@BA1|0|0|O",10));begin(0);inventory();
 /* Flag 2 must not complete the staging mask. */
 reply("M|1|4|1|1|250|1|416c696365|69726f6e5f73776f7264|73|12.5||0|0|1|900|2|0|250|1");reply("Z");CHECK(!f->ready);
 market(1,900,0,0,0,250,0,1);reply("Z");CHECK(f->ready);CHECK(BTWAuction_Action(BA_SELECT_MARKET,0));CHECK(BTWAuction_Action(BA_PREPARE,0));
 reply("Q|0|bid|4|1|1|250|1|20|69726f6e5f73776f7264|1|900|250");CHECK(!f->quoteToken&&f->pending);
 reply("Q|55|bid|4|1|1|250|1|20|69726f6e5f73776f7264|1|900|251");CHECK(!f->quoteToken);
 reply("Q|55|bid|4|1|1|250|1|20|69726f6e5f73776f7264|1|900|250");CHECK(f->quoteToken==55);
 char junk[1900];memset(junk,'x',sizeof(junk));memcpy(junk,"@BA2|",5);CHECK(BTWAuction_ServerMessage(junk,sizeof(junk)));
 online=0;BTWAuction_Tick();CHECK(!f->visible&&!f->ready&&!f->quoteToken&&!modal);
}
int main(void){
 fixed();bid();cancelAndSell();sync();inventoryAck();malformed();BTWAuction_Shutdown();
 puts("PASS client: ABI2, complete snapshots, fixed trades, bid confirmation, own raise, cancel restrictions, timers, authoritative sync gate, native inventory ACK isolation, capability handshake, stale sessions, retries, strict bounds");return 0;
}
