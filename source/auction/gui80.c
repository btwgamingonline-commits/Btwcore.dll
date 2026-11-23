/* Embedded MyGUI host for the pinned BTW TES3MP client. All ownership belongs
 * to the GUI thread; fixed caches suppress unchanged property writes. */
#include "../integration/module_api.h"
#include "../skills/win_min.h"
#include "client/BTWAuction.h"
#include "gui80.h"
#include "preview80.h"
#include "../shop/ui_tree.h"
int BTWAuctionNative_Logged80(void);
void BTWAudio119_Play(int id);
/* GUI-thread-only notice queue; the existing chat packet stays visible. */
static unsigned agNotice119,agNoticeAt119;static unsigned agNoticeHashes119[16];
void BTWAuctionGUI_Notice119(const char*text,size_t size);
int BTWAuctionNative_Send80(const char*);
void BTWCore_Log(const char*);
#include "exception93.h"
static const char*agFind128(const char*s,int c){for(;*s;s++)if(*s==c)return s;return 0;}
typedef struct{int x,y,w,h;}AGRect80;
typedef struct{int x,y;}AGPoint80;
typedef struct { const char *key,*value; } AGLayoutProperty;
typedef struct {
 const char *type,*skin,*name;
 short parent,x,y,w,h;
 unsigned short property,count;
} AGLayoutWidget;
#include "layouts.inc"
typedef struct{void*w;char text[512];int textSet,visible,enabled,selected;}AGCache80;
typedef struct{void*w;AGRect80 canonical;}AGGeometry80;
static BYTE*agHost80;static DWORD agThread80;static int agReady80,agModalOwned80,agPressed80,agLastValid80,agDirty80,agBroken80;
static int agLoggedState80;
static int agModeOwned90,agModalAdded90,agReserving90;static unsigned agQueued90;
static void *agCategories90[5],*agTooltip90,*agTooltipText90,*agCharge125,*agChargeText125;
typedef struct{int w,h;}AGSize126;
static void *agTipTitle126,*agTipBacking126,*agQuoteBacking126,*agTipMeasure126;
static void *agQuoteTitle135,*agRootBacking135,*agCoinAmount135[5],*agOfferPulse135[2];
static int agPulseSlot135=-1,agPulseOffer135,agPulseStep135=-1;
static ULONGLONG agPulseStart135;
#define AG_TIP_ROWS130 56u
static void *agTipRows130[AG_TIP_ROWS130],*agTipIcons130[AG_TIP_ROWS130],*agTipLines131[AG_TIP_ROWS130];
static char agTipPaths130[AG_TIP_ROWS130][80];
static int agTipWhite130[AG_TIP_ROWS130],agTipLane130;
static void*(*agMake126)(void*,const BtwUiString*,const BtwUiString*,int,int,int,int,unsigned,const BtwUiString*);
static AGSize126*(*agTextSize126)(void*,AGSize126*);
static void(*agAlpha126)(void*,float),(*agInheritAlpha126)(void*,BYTE);
static void(*agDepth128)(void*,int),(*agColour128)(void*,const float*),(*agTexture128)(void*,const BtwUiString*);
static int agTipWidth126,agTipHeight126,agTipViewport126,agTipHover126;
static void(*agChargeRange125)(void*,size_t),(*agChargePos125)(void*,size_t);
static int agTooltipSet90;
static struct {char name[256],stats[2048];uint32_t amount,costs[5],mode,currency,price,bid,busy,blocked;} agTipKey130;
static ULONGLONG agSearch80,agRetry80;static float agDt80;static int agWidth80,agHeight80,agHover80=-1;
static void*agRoot80,*agHUD80,*agQuote80,*agAmount80,*agPrice80,*agDetails80,*agStatus80,*agBalances80,*agPages80[2],*agQuoteText80,*agPriceCaption80;
static void*agSlots80[28],*agImages80[29],*agFallback80[29],*agLabels80[28],*agNames80[28],*agBid80[14];
static void*agControls80[12],*agCurrency80[5],*agModes80[2],*agDuration80;
static AGCache80 agCache80[448];static unsigned agCacheCount80;static AGGeometry80 agGeometry80[512];static unsigned agGeometryCount80;
static BYTE agBidTint80[14];
static void* agSelection89[28];
static const char*agStage89="idle";
static void agStage92(const char*s){char row[180];agStage89=s;_snprintf(row,sizeof(row),"Auction92 stage: %s",s);row[sizeof(row)-1]=0;BTWCore_Log(row);}
#ifndef AG_WM89
#define AG_WM89(T,R) ((T)(agHost80+(R)))
#endif
#ifdef _WIN32
#define AG_TRY89 __try
#define AG_EXCEPT89 __except(auction_exception93(_exception_code(),_exception_info(),agStage89))
#else
#define AG_TRY89 if(1)
#define AG_EXCEPT89 else
#endif
static void agFailure89(void){char message[180];_snprintf(message,sizeof(message),"Auction90 MyGUI exception at %s; closing auction safely.",agStage89);message[sizeof(message)-1]=0;BTWCore_Log(message);agBroken80=1;}
static BAFrame agLast80;static unsigned agSelectedSource80,agSelectedId80,agSelectedVersion80,agMoney80=1;
static char agIcons80[29][256];
static void*(*agInput80)(void);
static BYTE(*agIsModal80)(void*);
static void*(*agMakeRoot)(void*,const BtwUiString*,const BtwUiString*,int,int,int,int,unsigned,const BtwUiString*,const BtwUiString*);
static void*(*agFind80)(void*,const BtwUiString*);
static void(*agVisible80)(void*,BYTE),(*agEnabled80)(void*,BYTE),(*agButtonSelected80)(void*,BYTE),(*agCoord80)(void*,int,int,int,int),(*agDestroy80)(void*,void*);
static void(*agProp80)(void*,const BtwUiString*,const BtwUiString*),(*agString80)(void*,const char*),(*agStringDestroy80)(void*),(*agEditCaption80)(void*,const void*);
static void(*agCaptionReplace90)(void*,const BtwUiString*);
static void(*agModalAdd80)(void*,void*),(*agModalRemove80)(void*,void*);
static int(*agViewW80)(void*),(*agViewH80)(void*);
static const AGRect80*(*agRect80)(void*);
static const AGPoint80*(*agMouse80)(void*);
static short(*agLeftState80)(int);
static const void*(*agGetCaption80)(const void*);
static const void*(*agGetTextCaption192)(const void*);
static const BtwUiString*(*agUTF880)(const void*);
static const char*agCurrencies80[5]={"Дрейки","Обрывки двемеров","Золотые сферы","Кристаллы магии","Сферы испытаний"};
static const unsigned agDurations80[4]={900,3600,21600,86400};
static const char*agDurationNames80[4]={"15 минут","1 час","6 часов","24 часа"};
static int agReadable80(const void*p,size_t n){MEMORY_BASIC_INFORMATION m;uintptr_t v=(uintptr_t)p;if(!p||!n||v+n<v||VirtualQuery(p,&m,sizeof(m))!=sizeof(m)||m.State!=MEM_COMMIT||(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return 0;return v>=(uintptr_t)m.BaseAddress&&v+n<=(uintptr_t)m.BaseAddress+m.RegionSize;}
static BtwUiString agBorrow80(const char*s){BtwUiString b;memset(&b,0,sizeof(b));b.size=strlen(s);b.capacity=b.size<16?15:b.size;if(b.size<16)memcpy(b.data.small,s,b.size+1);else b.data.heap=(char*)s;return b;}
static void*agWM80(void){void*env=*(void**)(agHost80+0x98a010u);if(!agReadable80(env,32))return 0;void*w=*(void**)((BYTE*)env+24);return agReadable80(w,8)&&*(void**)w==agHost80+0x7a44a0u?w:0;}
static AGCache80*agCached80(void*w){for(unsigned i=0;i<agCacheCount80;i++)if(agCache80[i].w==w)return agCache80+i;if(!w||agCacheCount80>=448)return 0;AGCache80*c=agCache80+agCacheCount80++;memset(c,0,sizeof(*c));c->w=w;c->visible=c->enabled=c->selected=-1;return c;}
static void agShow80(void*w,int visible){AGCache80*c=agCached80(w);if(c&&c->visible!=visible){agVisible80(w,(BYTE)visible);c->visible=visible;}}
static void agEnable80(void*w,int enabled){AGCache80*c=agCached80(w);if(c&&c->enabled!=enabled){agEnabled80(w,(BYTE)enabled);c->enabled=enabled;}}
static void agSelectButton80(void*w,int selected){AGCache80*c=agCached80(w);if(c&&c->selected!=selected){agButtonSelected80(w,(BYTE)selected);c->selected=selected;}}
static void agText80(void*w,const char*s){if(!w)return;AGCache80*c=agCached80(w);size_t n=strlen(s);if(c&&c->textSet&&n<sizeof(c->text)&&!strcmp(c->text,s))return;
 if(w==agAmount80||w==agPrice80){uint64_t text[32];memset(text,0,sizeof(text));agString80(text,s);agEditCaption80(w,text);agStringDestroy80(text);}
 else{BtwUiString text=agBorrow80(s);agCaptionReplace90(w,&text);}
 if(c){c->textSet=n<sizeof(c->text);if(c->textSet)memcpy(c->text,s,n+1);}}
static void agProperty80(void*w,const char*k,const char*v){BtwUiString key=agBorrow80(k),value=agBorrow80(v);agProp80(w,&key,&value);}
static void agIcon89(void*w,const char*path){AG_TRY89 {agProperty80(w,"ImageTexture",path);} AG_EXCEPT89 {BTWCore_Log("Auction90: item icon unavailable; using bundled fallback.");agProperty80(w,"ImageTexture","textures/btwauction/auction_button.png");}}
static void agOpaque126(void*w){
 if(w&&agAlpha126&&agInheritAlpha126){agInheritAlpha126(w,0);agAlpha126(w,1.f);}
}
static void*agFindWidget130(void*root,const char*s){BtwUiString name=agBorrow80(s);return root?agFind80(root,&name):0;}
static void*agWidget80(const char*s){return agFindWidget130(agRoot80,s);}
/* Report the exact failed part. Older layouts were loaded under the same
 * resource name as the current skin, so a successful XML load was ambiguous. */
static void agBindError165(const char*name){
 char msg[160];_snprintf(msg,sizeof(msg),"Auction165 binding unavailable: %s",name);
 msg[sizeof(msg)-1]=0;BTWCore_Log(msg);
}
static void *agRequire165(void *root,const char *name){
 void *w=agFindWidget130(root,name);
 if(!w)agBindError165(name);
 return w;
}

/* Same Widget/CreateWidget contract as the standard layouts, using the
 * shipped design with no resource-path or obsolete layout fallback. */
static int agBuildLayout(void **root,const AGLayoutWidget *items,size_t count,const AGLayoutProperty *properties){
 void *created[256];
 if(!count||count>sizeof(created)/sizeof(created[0]))return 0;
 BtwUiString layer=agBorrow80("Popup");
 for(size_t i=0;i<count;i++){
  const AGLayoutWidget *item=items+i;
  BtwUiString type=agBorrow80(item->type),skin=agBorrow80(item->skin),name=agBorrow80(item->name);
  if(!i){
   *root=agMakeRoot(buGui(),&type,&skin,item->x,item->y,item->w,item->h,10,&layer,&name);
   created[0]=*root;
  }else{
   if(item->parent<0||(size_t)item->parent>=i)return 0;
   created[i]=agMake126(created[item->parent],&type,&skin,item->x,item->y,item->w,item->h,10,&name);
  }
  if(!created[i]){agBindError165(item->name);return 0;}
  if(!i)agVisible80(*root,0);
  for(unsigned j=0;j<item->count;j++){
   const AGLayoutProperty *property=properties+item->property+j;
   agProperty80(created[i],property->key,property->value);
  }
 }
 return 1;
}
static void*agChild128(void*parent,const char*name,const char*type,const char*skin,int x,int y,int w,int h){
 void*widget=agFindWidget130(parent,name);
 if(!widget&&agMake126){
  BtwUiString n=agBorrow80(name),t=agBorrow80(type),sk=agBorrow80(skin);
  widget=agMake126(parent,&t,&sk,x,y,w,h,0,&n);
 }
 if(widget){agProperty80(widget,"NeedMouse","false");agProperty80(widget,"NeedKey","false");agProperty80(widget,"InheritsPick","false");}
 return widget;
}
static void*agSolid128(void*parent,const char*name,int w,int h,int inset){
 void*image=agChild128(parent,name,"ImageBox","ImageBox",0,0,w,h);
 if(image){
  agCoord80(image,inset,inset,w-2*inset,h-2*inset);agOpaque126(image);
  if(agDepth128)agDepth128(image,100); /* MyGUI: greater depth behind sibling content. */
  BtwUiString black=agBorrow80("textures/btwauction/popup_opaque126.png");
  if(agTexture128)agTexture128(image,&black);
  agShow80(image,1);
 }
 return image;
}
static int agCapture80(void*w,unsigned depth){if(!w||depth>16||agGeometryCount80>=sizeof(agGeometry80)/sizeof(*agGeometry80))return 0;const AGRect80*r=agRect80((BYTE*)w+8);if(!r)return 0;agGeometry80[agGeometryCount80++]=(AGGeometry80){w,*r};size_t n=buCount(w);if(n>256)return 0;for(size_t i=0;i<n;i++)if(!agCapture80(buChild(w,i),depth+1))return 0;return 1;}
static void agResize80(void){
 int w=agViewW80(buGui()),h=agViewH80(buGui());
 if(w<=0||h<=0||!agRoot80||(w==agWidth80&&h==agHeight80))return;
 /* The frameless root has no non-client chrome; scale its full rectangle. */
 int cw=agGeometry80[0].canonical.w,ch=agGeometry80[0].canonical.h;
 if(cw<100||ch<100)return;
 /* Reserve a left lane even before hovering, so the shop never shifts
  * under the pointer. At small resolutions keep both windows in view. */
 int lane=w*(w<560?45:30)/100;if(lane>420)lane=420;if(lane<96)lane=96;if(lane>w/2)lane=w/2;
 agTipLane130=lane;
 float scale=(w-lane-28)/(float)cw,t=(h-48)/(float)ch;
 if(t<scale)scale=t;if(scale>1)scale=1;if(scale<.1f)scale=.1f;
 int rw=(int)(cw*scale),rh=(int)(ch*scale);
 for(unsigned i=0;i<agGeometryCount80;i++){
  AGGeometry80*g=agGeometry80+i;if(g->w==agRoot80)continue;
  AGRect80 r=g->canonical;int cw=(int)(r.w*scale),ch=(int)(r.h*scale);
  agCoord80(g->w,(int)(r.x*scale),(int)(r.y*scale),cw>0?cw:1,ch>0?ch:1);
 }
 /* Keep two native pixels of the single classic border even when scaled. */
 if(agRootBacking135&&rw>4&&rh>4)agCoord80(agRootBacking135,2,2,rw-4,rh-4);
 if(agQuoteBacking126){const AGRect80*q=agRect80((BYTE*)agQuote80+8);
  if(q&&q->w>4&&q->h>4)agCoord80(agQuoteBacking126,2,2,q->w-4,q->h-4);}
 agCoord80(agRoot80,lane+(w-lane-rw)/2,(h-rh)/2,rw,rh);agWidth80=w;agHeight80=h;agTipViewport126=0; /* Static capture reset child geometry even at the same scale. */
}
static void agDestroyUI80(void){BTWAuctionPreview_Shutdown80();if(agTooltip90)agDestroy80(buGui(),agTooltip90);if(agRoot80)agDestroy80(buGui(),agRoot80);agRoot80=agQuote80=agAmount80=agPrice80=agTooltip90=agTooltipText90=agCharge125=agChargeText125=0;agTipTitle126=agTipBacking126=agQuoteBacking126=agTipMeasure126=0;memset(agTipLines131,0,sizeof(agTipLines131));memset(agTipRows130,0,sizeof(agTipRows130));memset(agTipIcons130,0,sizeof(agTipIcons130));memset(agTipPaths130,0,sizeof(agTipPaths130));memset(agTipWhite130,0,sizeof(agTipWhite130));agTipHeight126=agTipWidth126=agTipViewport126=0;agTipHover126=-1;agReserving90=0;agTooltipSet90=0;memset(agSlots80,0,sizeof(agSlots80));memset(agSelection89,0,sizeof(agSelection89));memset(agImages80,0,sizeof(agImages80));memset(agFallback80,0,sizeof(agFallback80));memset(agCache80,0,sizeof(agCache80));memset(agIcons80,0,sizeof(agIcons80));memset(agBidTint80,0,sizeof(agBidTint80));agCacheCount80=agGeometryCount80=0;agWidth80=agHeight80=agLastValid80=0;agPressed80=0;agSelectedSource80=agSelectedId80=agSelectedVersion80=0;agMoney80=1;agPulseSlot135=-1;agPulseOffer135=0;agPulseStep135=-1;agQuoteTitle135=agRootBacking135=agOfferPulse135[0]=agOfferPulse135[1]=0;memset(agCoinAmount135,0,sizeof(agCoinAmount135));}
static int agBindTip165(void){
 if(!agBuildLayout(&agTooltip90,agTooltipWidgets,sizeof(agTooltipWidgets)/sizeof(*agTooltipWidgets),agTooltipProperties))return 0;
 agTooltipText90=agRequire165(agTooltip90,"BATooltipText90");if(!agTooltipText90)return 0;
 for(unsigned i=0;i<AG_TIP_ROWS130;i++){
  char name[40];_snprintf(name,sizeof(name),"BATipLine131_%u",i);
  agTipLines131[i]=agRequire165(agTooltip90,name);if(!agTipLines131[i])return 0;
  _snprintf(name,sizeof(name),"BATipRow130_%u",i);
  agTipRows130[i]=agRequire165(agTipLines131[i],name);if(!agTipRows130[i])return 0;
  _snprintf(name,sizeof(name),"BATipRowIcon130_%u",i);
  agTipIcons130[i]=agRequire165(agTipLines131[i],name);if(!agTipIcons130[i])return 0;
 }
 agCharge125=agFindWidget130(agTooltip90,"BAChargeBar125");agChargeText125=agFindWidget130(agTooltip90,"BAChargeText125");
 agTipBacking126=agSolid128(agTooltip90,"BATipBacking126",360,270,2);
 agTipTitle126=agChild128(agTooltip90,"BATipTitle126","TextBox","SandText",10,6,340,20);
 agTipMeasure126=agChild128(agTooltip90,"BATipMeasure126","TextBox","SandText",12,25,336,470);
 if(!agTipBacking126||!agTipTitle126){agBindError165("tooltip background/title");return 0;}
 if(agTipTitle126){const float white[4]={1,1,1,1};agProperty80(agTipTitle126,"TextAlign","HCenter Top");if(agColour128)agColour128(agTipTitle126,white);}
 if(agTipMeasure126){agProperty80(agTipMeasure126,"TextAlign","Left Top");agShow80(agTipMeasure126,0);}
 agOpaque126(agTooltip90);
 for(unsigned i=0;i<AG_TIP_ROWS130;i++){
  agShow80(agTipLines131[i],0);agShow80(agTipRows130[i],0);agShow80(agTipIcons130[i],0);
 }
 agShow80(agTooltipText90,0);agShow80(agTooltip90,0);
 return 1;
}
static void agInitTip165(void){
 unsigned saved=agCacheCount80;
 int ok=0;
 AG_TRY89 {ok=agBindTip165();}
 AG_EXCEPT89 {BTWCore_Log("Auction165: MyGUI failed while creating item details.");}
 if(ok)return;
 /* A half-bound tooltip must never take down the market or its controls. */
 if(!agTooltip90)agTooltip90=BtwUiLookup("BATooltip90",0,0);
 if(agTooltip90)agDestroy80(buGui(),agTooltip90);
 agTooltip90=agTooltipText90=agCharge125=agChargeText125=0;
 agTipBacking126=agTipTitle126=agTipMeasure126=0;
 memset(agTipLines131,0,sizeof(agTipLines131));memset(agTipRows130,0,sizeof(agTipRows130));memset(agTipIcons130,0,sizeof(agTipIcons130));
 agCacheCount80=saved;
 BTWCore_Log("Auction165: item details unavailable; market remains available.");
}
static int agCreateBody89(void){
 if(agRoot80)return 1;
 ULONGLONG now=GetTickCount64();if(agRetry80&&now<agRetry80)return 0;agRetry80=now+2000;
 agStage92("create market widgets");
 if(!agBuildLayout(&agRoot80,agMarketWidgets,sizeof(agMarketWidgets)/sizeof(*agMarketWidgets),agMarketProperties))goto fail;
 agShow80(agRoot80,0);
 agStage92("bind market widgets");
 #define AG_BIND165(dst,name) do{if(!((dst)=agRequire165(agRoot80,(name))))goto fail;}while(0)
 AG_BIND165(agQuote80,"BAQuote80");AG_BIND165(agAmount80,"BAAmount80");
 AG_BIND165(agPrice80,"BAPrice80");AG_BIND165(agStatus80,"BAStatus80");
 AG_BIND165(agBalances80,"BABalances80");AG_BIND165(agPages80[0],"BAMarketPage80");
 AG_BIND165(agPages80[1],"BAInventoryPage80");AG_BIND165(agQuoteText80,"BAQuoteText80");
 AG_BIND165(agPriceCaption80,"BAPriceCaption80");
 agDetails80=agWidget80("BADetails80");agDuration80=agWidget80("BADuration80");
 agModes80[0]=agWidget80("BAFixed80");agModes80[1]=agWidget80("BATimed80");
 const char*controls[12]={0,"BAClose80","BAMarketPrev80","BAMarketNext80","BAInventoryPrev80","BAInventoryNext80",0,0,"BAPrepare80","BAConfirm80","BACancel80","BARefresh80"};
 for(unsigned i=1;i<12;i++)if(controls[i])AG_BIND165(agControls80[i],controls[i]);
 for(unsigned i=0;i<28;i++){
  char n[64];
  _snprintf(n,sizeof(n),"BASlot80_%u",i);AG_BIND165(agSlots80[i],n);
  _snprintf(n,sizeof(n),"BAImage80_%u",i);agImages80[i]=agWidget80(n);
  _snprintf(n,sizeof(n),"BAIcon80_%u",i);AG_BIND165(agFallback80[i],n);
  _snprintf(n,sizeof(n),"BALabel80_%u",i);AG_BIND165(agLabels80[i],n);
  _snprintf(n,sizeof(n),"BAName80_%u",i);agNames80[i]=agWidget80(n);
  _snprintf(n,sizeof(n),"BASelection89_%u",i);agSelection89[i]=agWidget80(n);
  if(i<14){_snprintf(n,sizeof(n),"BABid80_%u",i);agBid80[i]=agWidget80(n);}
 }
 agImages80[28]=agWidget80("BAImage80_28");AG_BIND165(agFallback80[28],"BAIcon80_28");
 for(unsigned i=0;i<5;i++){
  char n[40];_snprintf(n,sizeof(n),"BACurrency80_%u",i);AG_BIND165(agCurrency80[i],n);
  _snprintf(n,sizeof(n),"BACategory90_%u",i);AG_BIND165(agCategories90[i],n);
  _snprintf(n,sizeof(n),"BACoinAmount135_%u",i);agCoinAmount135[i]=agWidget80(n);
 }
 #undef AG_BIND165
 agQuoteTitle135=agWidget80("BAQuoteTitle135");
 agOfferPulse135[0]=agWidget80("BAPricePulse135");agOfferPulse135[1]=agWidget80("BAListPulse135");
 agStage92("capture market geometry");
 const AGRect80 *rootRect=agRect80((BYTE*)agRoot80+8),*quoteRect=agRect80((BYTE*)agQuote80+8);
 if(!rootRect||!quoteRect){agBindError165("market/confirmation dimensions");goto fail;}
 agRootBacking135=agSolid128(agRoot80,"BARootBacking135",rootRect->w,rootRect->h,2);
 agQuoteBacking126=agSolid128(agQuote80,"BAQuoteBacking126",quoteRect->w,quoteRect->h,2);
 agOpaque126(agRoot80);agOpaque126(agQuote80);
 if(agQuoteTitle135&&agColour128){const float white[4]={1,1,1,1};agColour128(agQuoteTitle135,white);}
 if(!agCapture80(agRoot80,0)){agBindError165("market widget geometry tree");goto fail;}
 agStage92("bind item details");agInitTip165();
 agShow80(agQuote80,0);agLastValid80=0;agDirty80=1;agRetry80=0;agStage92("widgets ready");return 1;
 fail:agDestroyUI80();BTWCore_Log("Auction165: required market widget unavailable.");return 0;
}
static int agCreateUI80(void){int ok=0;AG_TRY89 {ok=agCreateBody89();} AG_EXCEPT89 {agFailure89();if(!agRoot80)agRoot80=BtwUiLookup("BAAuctionRoot80",0,0);if(agRoot80)agDestroyUI80();}return ok;}
/* Called only from the integration frame, after the native mouse callback
 * returns. Existing inventory GUI mode is preserved. Gameplay openings own
 * only the ordinary Inventory mode (2), never an invented engine enum. */
static int agGuiMode90(void*w){return w&&AG_WM89(BYTE(*)(void*),0xe3280u)(w)!=0;}
static void agModalBody89(void*user,int on){(void)user;void*wm=agWM80();if(on){
 if(!wm||!agCreateUI80()){agBroken80=1;return;}if(!agModalOwned80){
  agStage92("native inventory mode");if(!agGuiMode90(wm)){AG_WM89(void(*)(void*,int),0xe6510u)(wm,2);agModeOwned90=1;}
  agModalOwned80=1;agShow80(agRoot80,1);agStage92("modal focus");agModalAdd80(agInput80(),agRoot80);agModalAdded90=1;
 }}else{if(agModalAdded90&&agRoot80){agModalRemove80(agInput80(),agRoot80);agModalAdded90=0;}
 if(agModeOwned90&&wm)AG_WM89(void(*)(void*,int,BYTE),0xe6c70u)(wm,2,1);
 if(agPulseSlot135>=0)agShow80(agSelection89[agPulseSlot135],0);
 agShow80(agOfferPulse135[0],0);agShow80(agOfferPulse135[1],0);
 agPulseSlot135=-1;agPulseOffer135=0;agPulseStep135=-1;
 agModeOwned90=agModalOwned80=agPressed80=agReserving90=0;if(agRoot80)agShow80(agRoot80,0);agShow80(agTooltip90,0);}}
static void agModal80(void*user,int on){if(on)BTWCore_Log("Auction90: deferred classic open requested");AG_TRY89 {agModalBody89(user,on);} AG_EXCEPT89 {agFailure89();}
 if(on&&agBroken80){agBroken80=0;BTWAuction_Action(BA_CLOSE,0);}else if(on)BTWCore_Log("Auction90: classic modal ready");}
static uint64_t agMillis80(void*u){(void)u;return GetTickCount64();}
static int agLogged80(void*u){(void)u;return BTWAuctionNative_Logged80();}
static int agTransportFault93;
static int agSend80(void*u,const char*s){(void)u;if(agTransportFault93)return 0;
 const char*previous=agStage89;agStage89="transport packet";BTWCore_Log("Auction93 transport send.begin");int ok=0;
 AG_TRY89 {ok=BTWAuctionNative_Send80(s);} AG_EXCEPT89 {agTransportFault93=1;agBroken80=1;}
 agStage89=previous;BTWCore_Log(ok?"Auction93 transport send.done":"Auction93 transport send.failed");return ok;
}
static int agResolve80(void*u,BAItem*it){(void)u;return BTWAuctionPreview_Resolve80(it);}
static void agShutdown80(void*u){(void)u;agDestroyUI80();}
static const BAItem*agSelected80(const BAFrame*f){if(f->selectionSource==1&&f->selectionIndex<f->marketCount)return f->market+f->selectionIndex;if(f->selectionSource==2&&f->selectionIndex<f->inventoryCount)return f->inventory+f->selectionIndex;return 0;}
/* RC95 hover text uses read-only record metadata, without native item objects.
 * Auction count/price/currency are appended from the current server frame. */
static void agCosts116(char*out,size_t cap,const uint32_t*costs,unsigned currency,unsigned price){
 out[0]=0;unsigned any=0;for(unsigned i=0;i<5;i++)if(costs[i]){size_t n=strlen(out);if(n+1<cap)_snprintf(out+n,cap-n,"%s%u %s",any?" + ":"",costs[i],agCurrencies80[i]);any++;}
 if(!any)_snprintf(out,cap,"%u %s",price,currency>=1&&currency<=5?agCurrencies80[currency-1]:"");
}
/* The metadata and BAItem ABI stay the same. Render the verified charge
 * line with the game's ProgressBar instead of duplicating it in the caption. */
static unsigned agChargeLine125(char*stats,unsigned*current){
 char*line=stats;
 while(*line&&(strlen(line)<13||memcmp(line,"#{sCharges}: ",13)!=0)){
  while(*line&&*line!='\n'&&*line!='\r')line++;
  while(*line=='\n'||*line=='\r')line++;
 }
 if(!*line)return 0;
 char*cur=line+13;unsigned parts[2]={0,0};
 for(unsigned i=0;i<2;i++){
  if(*cur<'0'||*cur>'9')return 0;
  while(*cur>='0'&&*cur<='9'){if(parts[i]>100000000u)return 0;parts[i]=10*parts[i]+(unsigned)(*cur++-'0');}
  if(i==0&&*cur++!='/')return 0;
 }
 if((*cur&&*cur!='\n'&&*cur!='\r')||!parts[1]||parts[0]>parts[1])return 0;
 *current=parts[0];while((*line++=*cur++)){}
 return parts[1];
}
#include "tip_layout130.h"
static int agPassive128(void){
#ifdef _WIN32
 return BTWAuction_IsPassiveRefresh128();
#else
 return 0;
#endif
}
/* Only the selection outline and the two sale-control outlines animate.
 * No change to focus, native EditBox captions, network state or slot layout. */
static void agPulse135(const BAFrame*f,int waiting){
 const BAItem*it=f->visible?agSelected80(f):0;
 int slot=it?(int)f->selectionIndex+(f->selectionSource==2?14:0):-1;
 int offer=it&&f->selectionSource==2&&!it->blocked&&!it->busy&&!waiting;
 ULONGLONG now=GetTickCount64();
 if(slot!=agPulseSlot135){
  if(agPulseSlot135>=0)agShow80(agSelection89[agPulseSlot135],0);
  agPulseSlot135=slot;agPulseStart135=now;agPulseStep135=-1;
  if(slot>=0)agShow80(agSelection89[slot],1);
 }
 if(offer!=agPulseOffer135){
  agPulseOffer135=offer;agShow80(agOfferPulse135[0],offer);agShow80(agOfferPulse135[1],offer);agPulseStep135=-1;
 }
 if(slot<0||!agAlpha126)return;
 int step=waiting?12:(int)(((now-agPulseStart135)/50)%24);
 if(step==agPulseStep135)return;agPulseStep135=step;
 float alpha=.40f+.05f*(float)(step>12?24-step:step);
 if(agSelection89[slot])agAlpha126(agSelection89[slot],alpha);
 if(offer){if(agOfferPulse135[0])agAlpha126(agOfferPulse135[0],alpha);if(agOfferPulse135[1])agAlpha126(agOfferPulse135[1],alpha);}
}
static void agQuoteName135(char*out,size_t cap,const char*name){
 size_t n=0;
 for(;*name&&n+1<cap;name++){
  if(*name=='<'||*name=='>')continue;
  if(*name=='#'){if(n+2>=cap)break;out[n++]='#';}
  out[n++]=*name;
 }
 out[n]=0;
}
static void agRenderBody89(void*user,const BAFrame*f){(void)user;if(agBroken80){agBroken80=0;BTWAuction_Action(BA_CLOSE,0);return;}
 if(!agRoot80&&!f->visible)return;if(f->visible&&!agCreateUI80())return;agShow80(agRoot80,f->visible!=0);
 if(!f->visible){agPulse135(f,1);agShow80(agTooltip90,0);agLastValid80=0;agReserving90=0;return;}void*wm=agWM80();if(agModalOwned80&&!agGuiMode90(wm)){BTWAuction_Action(BA_CLOSE,0);return;}agResize80();
 const AGPoint80*m=agMouse80(agInput80());int hover=-1;if(m)for(unsigned i=0;i<28;i++)if(BtwUiPoint(agSlots80[i],m->x,m->y)){hover=(int)i;break;}
 if(!f->pending&&!f->quoteToken&&!f->syncSeconds)agReserving90=0;agHover90(f,hover,m);
 int waiting=(f->pending&&(!f->ready||!agPassive128()))||f->quoteToken||f->syncSeconds||agReserving90;agPulse135(f,waiting);
 agStage89="update classic captions and icons";
 if(agLastValid80&&!agDirty80&&hover==agHover80&&!memcmp(f,&agLast80,sizeof(*f)))return;
 agShow80(agDetails80,0);agShow80(agDuration80,0);agEnable80(agDuration80,0);for(unsigned j=0;j<2;j++){agShow80(agModes80[j],0);agEnable80(agModes80[j],0);}
 agDirty80=0;agHover80=hover;char text[3072];
 for(unsigned i=0;i<5;i++){agSelectButton80(agCategories90[i],f->category==i);agEnable80(agCategories90[i],f->ready&&!waiting);}
 for(unsigned i=0;i<28;i++){const BAItem*it=i<14?(i<f->marketCount?f->market+i:0):(i-14<f->inventoryCount?f->inventory+i-14:0);agShow80(agSlots80[i],it!=0);if(!it)continue;agText80(agNames80[i],it->name);agShow80(agNames80[i],0);agShow80(agImages80[i],0);agShow80(agFallback80[i],1);if(strcmp(agIcons80[i],it->icon)){agIcon89(agFallback80[i],it->icon);memcpy(agIcons80[i],it->icon,sizeof(agIcons80[i]));}
  if(it->blocked)_snprintf(text,sizeof(text),"Не продаётся");else if(it->busy)_snprintf(text,sizeof(text),"Резерв");else _snprintf(text,sizeof(text),"%u шт.",it->count);text[sizeof(text)-1]=0;agText80(agLabels80[i],text);if(i<14){agShow80(agBid80[i],it->hasBid!=0);if(agBid80[i]&&agBidTint80[i]!=(BYTE)(it->hasBid!=0)){agProperty80(agLabels80[i],"TextColour",it->hasBid?"1 0.82 0.18":"0.82 0.77 0.62");agBidTint80[i]=(BYTE)(it->hasBid!=0);}}agEnable80(agSlots80[i],!waiting);}
 _snprintf(text,sizeof(text),"%u / %u",f->marketPage+1,(f->marketTotal+13)/14?(f->marketTotal+13)/14:1);agText80(agPages80[0],text);_snprintf(text,sizeof(text),"%u / %u",f->inventoryPage+1,(f->inventoryTotal+13)/14?(f->inventoryTotal+13)/14:1);agText80(agPages80[1],text);
 const BAItem*selected=agSelected80(f);int selling=selected&&f->selectionSource==2,bidding=selected&&f->selectionSource==1&&selected->mode&&!selected->mine;
 if(selected){agShow80(agFallback80[28],1);if(strcmp(agIcons80[28],selected->icon)){agIcon89(agFallback80[28],selected->icon);memcpy(agIcons80[28],selected->icon,sizeof(agIcons80[28]));}int changed=agSelectedSource80!=f->selectionSource||agSelectedId80!=selected->id||agSelectedVersion80!=selected->version;if(changed){AGCache80*ca=agCached80(agAmount80),*cp=agCached80(agPrice80);if(ca)ca->textSet=0;if(cp)cp->textSet=0;_snprintf(text,sizeof(text),"%u",selling?1:selected->count);agText80(agAmount80,text);_snprintf(text,sizeof(text),"%u",bidding?selected->minBid:selling?f->price:selected->price);agText80(agPrice80,text);agMoney80=selling?f->currency:selected->currency;agSelectedSource80=f->selectionSource;agSelectedId80=selected->id;agSelectedVersion80=selected->version;}
  agText80(agControls80[8],selling?"Выставить на продажу":selected->mine?(selected->hasBid?"На лоте есть ставка":"Забрать свой лот"):bidding?"Сделать ставку":"Купить лот");
 }else{agShow80(agFallback80[28],0);agText80(agControls80[8],"Выбрать предмет");agSelectedSource80=agSelectedId80=agSelectedVersion80=0;}
 int eligible=selected&&!selected->blocked&&!selected->busy&&!(f->selectionSource==1&&selected->mode&&!selected->endsIn)&&!(selected->mine&&selected->hasBid)&&!(bidding&&(!selected->endsIn||selected->minBid>1000000000u));agEnable80(agControls80[8],eligible&&!waiting);agEnable80(agPrice80,(selling||bidding)&&!waiting);agEnable80(agAmount80,selling&&!waiting);agText80(agPriceCaption80,bidding?"Ваша ставка":"Цена за весь лот");
 if(agMoney80<1||agMoney80>5)agMoney80=1;
 _snprintf(text,sizeof(text),"Баланс: %llu %s",(unsigned long long)f->balances[agMoney80-1],agCurrencies80[agMoney80-1]);agText80(agBalances80,text);for(unsigned i=0;i<5;i++){agEnable80(agCurrency80[i],selling&&!waiting);agSelectButton80(agCurrency80[i],agMoney80==i+1);char label[32];_snprintf(label,sizeof(label),"%u",f->offer116[i]);agText80(agCoinAmount135[i],label);}
 if(f->syncSeconds){_snprintf(text,sizeof(text),"Синхронизация инвентаря: %u сек. Ожидание применения.",f->syncSeconds);agText80(agStatus80,text);}else if(f->categoryPending)agText80(agStatus80,"Определение категорий всех лотов…");else agText80(agStatus80,f->status);
 agShow80(agQuote80,f->quoteToken!=0||agReserving90||f->syncSeconds);
 if((agReserving90||f->syncSeconds)&&!f->quoteToken){agText80(agQuoteTitle135,"");agText80(agQuoteText80,f->syncSeconds?"Синхронизация инвентаря. Ожидайте применения серверного количества.":"Резервирование лота на сервере…\nПодтверждение станет доступно после ответа.");agEnable80(agControls80[9],0);agEnable80(agControls80[10],!f->pending&&!f->syncSeconds);}
 if(f->quoteToken){BAItem q;memset(&q,0,sizeof(q));memcpy(q.refId,f->quoteRef,sizeof(q.refId));q.count=f->quoteCount;q.charge=-1;q.enchantmentCharge=-1;if(!agResolve80(0,&q))memcpy(q.name,"Неизвестный предмет",sizeof("Неизвестный предмет"));char title[520];agQuoteName135(title,sizeof(title),q.name);agText80(agQuoteTitle135,title[0]?title:"Предмет");const char*verb=f->quoteKind==1?"Купить":f->quoteKind==2?"Выставить":f->quoteKind==3?"Вернуть":"Сделать ставку";
 if(f->quoteKind==3)_snprintf(text,sizeof(text),"Вернуть в инвентарь: %u шт.\nПлата не взимается.\nПодтверждение: %u сек.",f->quoteCount,f->quoteSeconds);
 else if(f->quoteKind==4)_snprintf(text,sizeof(text),"%s: %u шт.\nСтавка за весь лот: %u %s\nСписать сейчас: %u. При перебитии сумма вернётся.\nПодтверждение: %u сек.",verb,f->quoteCount,f->quotePrice,f->quoteCurrency>=1&&f->quoteCurrency<=5?agCurrencies80[f->quoteCurrency-1]:"",f->quoteDebit,f->quoteSeconds);
 else {char cost[256];agCosts116(cost,sizeof(cost),f->quote116,f->quoteCurrency,f->quotePrice);_snprintf(text,sizeof(text),"%s: %u шт.\nЦена за весь лот: %s\nВсе указанные валюты оплачиваются вместе.\nПодтверждение: %u сек.",verb,f->quoteCount,cost,f->quoteSeconds);}text[sizeof(text)-1]=0;agText80(agQuoteText80,text);agEnable80(agControls80[9],!f->pending&&!f->syncSeconds&&f->quoteToken&&f->quoteSeconds>0);agEnable80(agControls80[10],!f->pending);}
 agEnable80(agControls80[2],f->ready&&!waiting&&f->marketPage>0);agEnable80(agControls80[3],f->ready&&!waiting&&(uint64_t)(f->marketPage+1)*14<f->marketTotal);agEnable80(agControls80[4],f->ready&&!waiting&&f->inventoryPage>0);agEnable80(agControls80[5],f->ready&&!waiting&&(uint64_t)(f->inventoryPage+1)*14<f->inventoryTotal);agEnable80(agControls80[11],(!f->pending||agPassive128())&&!f->quoteToken);memcpy(&agLast80,f,sizeof(*f));agLastValid80=1;}
static void agRender80(void*user,const BAFrame*f){AG_TRY89 {if(f->visible&&!agLastValid80)agStage92("first frame layout and hover");agRenderBody89(user,f);if(f->visible&&agLastValid80&&agStage89[0]!='i')agStage89="idle";} AG_EXCEPT89 {agFailure89();}}
static unsigned agParse80(void*w){const void*u=agGetCaption80(w);const BtwUiString*s=u?agUTF880(u):0;if(!s||s->size<1||s->size>10)return 0;const char*t=s->capacity<16?s->data.small:s->data.heap;if(!agReadable80(t,(size_t)s->size))return 0;uint64_t n=0;for(size_t i=0;i<s->size;i++){if(t[i]<'0'||t[i]>'9')return 0;n=n*10+(unsigned)(t[i]-'0');if(n>1000000000)return 0;}return(unsigned)n;}
static int agHit80(void*w,int x,int y){if(!w||!BtwUiPoint(w,x,y))return 0;AGCache80*c=agCached80(w);return !c||c->enabled!=0;}
static int agActionAt80(int x,int y,const BAFrame*f){if(agHit80(agControls80[1],x,y))return BA_CLOSE;if(f->quoteToken||agReserving90||f->syncSeconds){if(agHit80(agControls80[9],x,y))return BA_CONFIRM;if(agHit80(agControls80[10],x,y))return BA_CANCEL;return 0;}for(unsigned i=1;i<12;i++)if(i!=6&&i!=7&&agHit80(agControls80[i],x,y))return(int)i+1;for(unsigned i=0;i<5;i++)if(agHit80(agCategories90[i],x,y))return 400+(int)i;for(unsigned i=0;i<28;i++)if(agHit80(agSlots80[i],x,y))return 100+(int)i;for(unsigned i=0;i<5;i++)if(agHit80(agCurrency80[i],x,y))return 200+(int)i;for(unsigned i=0;i<2;i++)if(agHit80(agModes80[i],x,y))return 300+(int)i;if(agHit80(agDuration80,x,y))return 302;return 0;}
static void agActivate80(unsigned action){const BAFrame*f=BTWAuction_GetFrame();if(action>=400&&action<405){BTWAuction_Action(BA_CATEGORY,action-400);return;}
 if(action>=100&&action<128){if(action<114){unsigned n=action-100;if(n>=f->marketCount)return;const BAItem*it=f->market+n;if(it->blocked||it->busy||(it->mine&&it->hasBid))return;
  if(!BTWAuction_Action(BA_SELECT_MARKET,n))return;if(it->mode&&!it->mine&&!BTWAuction_SetOffer(1,it->minBid,it->currency))return;
  if(BTWAuction_Action(BA_PREPARE,0)){agReserving90=1;agDirty80=1;}
 }else BTWAuction_Action(BA_SELECT_INVENTORY,action-114);return;}if(action>=200&&action<205){if(!f->pending&&!f->quoteToken&&!f->syncSeconds&&f->selectionSource==2){if(!BTWAuction_SetCurrency116(agParse80(agAmount80),agParse80(agPrice80),agMoney80))return;
 agMoney80=action-199;AGCache80*c=agCached80(agPrice80);if(c)c->textSet=0;char v[32];_snprintf(v,sizeof(v),"%u",f->offer116[agMoney80-1]);agText80(agPrice80,v);agDirty80=1;}return;}if(action==300||action==301){BTWAuction_SetSale(action-300,f->durationSeconds);return;}if(action==302){unsigned i=0;while(i<4&&agDurations80[i]!=f->durationSeconds)i++;BTWAuction_SetSale(f->saleMode,agDurations80[(i+1)%4]);return;}if(action==BA_CANCEL){agReserving90=0;agDirty80=1;}if(action==BA_PREPARE){const BAItem*s=agSelected80(f);if(f->selectionSource==2){if(!BTWAuction_SetSale(0,f->durationSeconds))return;if(!BTWAuction_SetCurrency116(agParse80(agAmount80),agParse80(agPrice80),agMoney80))return;}else if(s&&s->mode&&!s->mine&&!BTWAuction_SetOffer(1,agParse80(agPrice80),s->currency))return;}BTWAuction_Action(action,0);}
int BTWShop_HasMouseInput163(void);
static int agHudPressed163;
static void *agHudButton(int create){
 (void)create;
 /* Inventory owns creation/lifetime; retain the established auction input path. */
 agHUD80=BtwUiLookup("BTWAuctionInventory190",0,0);
 return agHUD80;
}

#include "craft_ui186.h"
int BTWAuctionGUI_HudInput163(int pressed,int x,int y,int modal){
 if(!agReady80||GetCurrentThreadId()!=agThread80)return 0;
 if(bcInput186(pressed,x,y))return 1;
 const BAFrame *frame=BTWAuction_GetFrame();
 if(frame->visible){
  if(!agModalOwned80||!agRoot80)return 0;
  int action=agActionAt80(x,y,frame);
  if(pressed)agPressed80=action;
  else{
   int armed=agPressed80;agPressed80=0;
   if(armed&&armed==action)agQueued90=(unsigned)action;
  }
  return 1;
 }
 if(modal){agHudPressed163=0;bcUI186.hudArmed=0;return 0;}
 int craftHit=bcProtocol186.ready&&BtwUiPoint(bcHud186(0),x,y);
 if(pressed)bcUI186.hudArmed=craftHit;
 else if(bcUI186.hudArmed){
  bcUI186.hudArmed=0;if(craftHit)bcUI186.queued=BC_OPEN186;return 1;
 }
 if(craftHit)return 1;
 int hit=BtwUiPoint(agHudButton(0),x,y);
 if(pressed){agHudPressed163=hit;return hit;}
 int armed=agHudPressed163;agHudPressed163=0;
 if(armed&&hit)agQueued90=BA_OPEN;
 return armed;
}
int BTWAuctionGUI_Input80(int eventCode){
 if(!agReady80||GetCurrentThreadId()!=agThread80||eventCode<1||eventCode>3)return 0;
 const BAFrame *f=BTWAuction_GetFrame();
 /* The native MyGUI input hook already has the real button, viewport
    coordinates and release ordering. Do not apply the EXE callback twice. */
 if(BTWShop_HasMouseInput163()||eventCode==3)return f->visible!=0||bcUI186.visible;
 const AGPoint80 *mouse=agMouse80(agInput80());
 if(!mouse||!agLeftState80)return 0;
 int down=(agLeftState80(1)&0x8000)!=0;
 if((eventCode==2)!=down)return f->visible!=0||bcUI186.visible;
 return BTWAuctionGUI_HudInput163(down,mouse->x,mouse->y,agIsModal80(agInput80()));
}
/* Exact server success captions only: quotes, player chat, status/errors do not chime.
 * No memory allocation, GUI mutation, engine call or playback in the receive hook. */
void BTWAuctionGUI_Notice119(const char*text,size_t size){
 if(!agReady80||GetCurrentThreadId()!=agThread80||!text||!size||size>=512)return;
 char b[512];memcpy(b,text,size);b[size]=0;while(size&&(b[size-1]=='\n'||b[size-1]=='\r'))b[--size]=0;
 const char*prefix="[Аукцион] Аукцион: ";size_t n=strlen(prefix);if(size<=n||memcmp(b,prefix,n))return;
 const char*p=b+n;unsigned flag=0;
 const char*buy="покупка лота №";const char*sale="лот №";const char*win="вы выиграли лот №";
 if(strlen(p)>=strlen(buy)&&!memcmp(p,buy,strlen(buy))){flag=1;p+=strlen(buy);}else if(strlen(p)>=strlen(sale)&&!memcmp(p,sale,strlen(sale))){flag=2;p+=strlen(sale);}else if(strlen(p)>=strlen(win)&&!memcmp(p,win,strlen(win))){flag=1;p+=strlen(win);}else return;
 const char*digits=p;unsigned long long id=0;while(*p>='0'&&*p<='9'){id=id*10+(unsigned)(*p++-'0');if(id>2147483647u)return;}if(p==digits||!id)return;
 if(flag==2){if(strcmp(p," продан. Оплата зачислена в инвентарь."))return;}
 else if(strcmp(p," завершена. Предмет выдан в инвентарь.")&&strcmp(p,". Предмет выдан в инвентарь."))return;
 unsigned hash=2166136261u;for(const unsigned char*q=(const unsigned char*)b;*q;q++)hash=(hash^*q)*16777619u;if(!hash)hash=1;
 for(unsigned i=0;i<16;i++)if(agNoticeHashes119[i]==hash)return;
 agNoticeHashes119[agNoticeAt119++%16]=hash;agNotice119|=flag;
}
void BTWAuctionGUI_Frame80(float dt){if(!agReady80||GetCurrentThreadId()!=agThread80)return;if(agQueued90){unsigned action=agQueued90;agQueued90=0;char row[100];_snprintf(row,sizeof(row),"Auction92 action=%u",action);BTWCore_Log(row);agActivate80(action);}agDt80=dt;if(agDt80<0||agDt80>.2f)agDt80=0;int logged=BTWAuctionNative_Logged80();unsigned sounds=agNotice119;agNotice119=0;if(logged){if(sounds&1)BTWAudio119_Play(6);if(sounds&2)BTWAudio119_Play(7);}else{memset(agNoticeHashes119,0,sizeof(agNoticeHashes119));agNoticeAt119=0;}if(logged&&!agLoggedState80){agDirty80=1;}ULONGLONG now=GetTickCount64();if(now-agSearch80>=1000||!agSearch80){agSearch80=now;(void)agHudButton(1);if(logged)(void)bcHud186(1);}BTWAuction_Tick();bcFrame186(logged);if(agLoggedState80&&!logged){BTWAuctionPreview_Shutdown80();agLastValid80=0;}agLoggedState80=logged;}
void BTWAuctionGUI_Shutdown80(void){if(!agReady80)return;bcReset186();BTWAuction_Shutdown();agReady80=0;agThread80=0;agRoot80=agHUD80=0;agModalOwned80=agLastValid80=agDirty80=agBroken80=agLoggedState80=agModeOwned90=agModalAdded90=0;agQueued90=agNotice119=agNoticeAt119=0;agHudPressed163=agPressed80=0;memset(agNoticeHashes119,0,sizeof(agNoticeHashes119));}
int BTWAuctionGUI_Start80(void){if(agReady80)return GetCurrentThreadId()==agThread80;HMODULE gui=GetModuleHandleW(L"MyGUIEngine.dll");agHost80=GetModuleHandleW(0);if(!gui||!agHost80||!BtwUiInit(gui))return 0;HMODULE user32=GetModuleHandleW(L"user32.dll");if(!user32)return 0;FARPROC key=GetProcAddress(user32,"GetAsyncKeyState");memcpy(&agLeftState80,&key,sizeof(key));if(!agLeftState80)return 0;
#define AG_GET80(v,n) do{FARPROC p=GetProcAddress(gui,n);memcpy(&v,&p,sizeof(v));if(!v){BTWCore_Log("Auction92 missing MyGUI export: " n);return 0;}}while(0)
 AG_GET80(agMake126,"?createWidgetT@Widget@MyGUI@@QEAAPEAV12@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0HHHHUAlign@2@0@Z");
 AG_GET80(agTextSize126,"?getTextSize@TextBox@MyGUI@@UEBA?AU?$TSize@H@types@2@XZ");
 AG_GET80(agAlpha126,"?setAlpha@Widget@MyGUI@@QEAAXM@Z");AG_GET80(agInheritAlpha126,"?setInheritsAlpha@Widget@MyGUI@@QEAAX_N@Z");
 AG_GET80(agDepth128,"?setDepth@Widget@MyGUI@@QEAAXH@Z");
 AG_GET80(agColour128,"?setTextColour@TextBox@MyGUI@@UEAAXAEBUColour@2@@Z");
 AG_GET80(agTexture128,"?setImageTexture@ImageBox@MyGUI@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z");
 AG_GET80(agChargeRange125,"?setProgressRange@ProgressBar@MyGUI@@QEAAX_K@Z");AG_GET80(agChargePos125,"?setProgressPosition@ProgressBar@MyGUI@@QEAAX_K@Z");
 AG_GET80(agCaptionReplace90,"?setCaptionWithReplacing@TextBox@MyGUI@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z");
 FARPROC textCaption=GetProcAddress(gui,"?getCaption@TextBox@MyGUI@@UEBAAEBVUString@2@XZ");
 memcpy(&agGetTextCaption192,&textCaption,sizeof(agGetTextCaption192));
 AG_GET80(agInput80,"?getInstance@InputManager@MyGUI@@SAAEAV12@XZ");AG_GET80(agIsModal80,"?isModalAny@InputManager@MyGUI@@QEBA_NXZ");AG_GET80(agMakeRoot,"?createWidgetT@Gui@MyGUI@@QEAAPEAVWidget@2@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0HHHHUAlign@2@00@Z");AG_GET80(agFind80,"?findWidget@Widget@MyGUI@@QEAAPEAV12@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z");
 AG_GET80(agVisible80,"?setVisible@Widget@MyGUI@@UEAAX_N@Z");AG_GET80(agEnabled80,"?setEnabled@Widget@MyGUI@@UEAAX_N@Z");AG_GET80(agButtonSelected80,"?setStateSelected@Button@MyGUI@@QEAAX_N@Z");AG_GET80(agCoord80,"?setCoord@Widget@MyGUI@@QEAAXHHHH@Z");AG_GET80(agDestroy80,"?destroyWidget@Gui@MyGUI@@QEAAXPEAVWidget@2@@Z");AG_GET80(agProp80,"?setProperty@Widget@MyGUI@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0@Z");AG_GET80(agString80,"??0UString@MyGUI@@QEAA@PEBD@Z");AG_GET80(agStringDestroy80,"??1UString@MyGUI@@QEAA@XZ");AG_GET80(agEditCaption80,"?setCaption@EditBox@MyGUI@@UEAAXAEBVUString@2@@Z");AG_GET80(agModalAdd80,"?addWidgetModal@InputManager@MyGUI@@QEAAXPEAVWidget@2@@Z");AG_GET80(agModalRemove80,"?removeWidgetModal@InputManager@MyGUI@@QEAAXPEAVWidget@2@@Z");AG_GET80(agViewW80,"?getViewWidth@?$MemberObsolete@VGui@MyGUI@@@MyGUI@@QEBAHXZ");AG_GET80(agViewH80,"?getViewHeight@?$MemberObsolete@VGui@MyGUI@@@MyGUI@@QEBAHXZ");AG_GET80(agRect80,"?getCoord@ICroppedRectangle@MyGUI@@QEBAAEBU?$TCoord@H@types@2@XZ");AG_GET80(agMouse80,"?getMousePosition@InputManager@MyGUI@@QEBAAEBU?$TPoint@H@types@2@XZ");AG_GET80(agGetCaption80,"?getCaption@EditBox@MyGUI@@UEBAAEBVUString@2@XZ");AG_GET80(agUTF880,"?asUTF8@UString@MyGUI@@QEBAAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@XZ");
#undef AG_GET80
 static const BYTE push[]={0x48,0x83,0xec,0x48,0x48,0x8b,0x01,0x4c,0x8d,0x44,0x24,0x20};if(memcmp(agHost80+0xe6510u,push,sizeof(push))||*(void**)(agHost80+0x7a44a0u+9*8)!=agHost80+0xe6c70u||*(void**)(agHost80+0x7a44a0u+14*8)!=agHost80+0xe3280u)return 0;
 BAHost h;memset(&h,0,sizeof(h));h.size=sizeof(h);h.abi=BA_ABI;h.milliseconds=agMillis80;h.loggedIn=agLogged80;h.send=agSend80;h.render=agRender80;h.modal=agModal80;h.resolve=agResolve80;h.shutdown=agShutdown80;if(!BTWAuction_Initialize(&h)){BTWAuctionPreview_Shutdown80();return 0;}agThread80=GetCurrentThreadId();agLoggedState80=BTWAuctionNative_Logged80();agReady80=1;return 1;}
