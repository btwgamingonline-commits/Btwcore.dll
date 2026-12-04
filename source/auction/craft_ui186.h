#ifndef BTW_CRAFT_UI186_H
#define BTW_CRAFT_UI186_H
#include "craft_protocol186.h"
#include "craft_layout186.inc"
#include "craft_text186.h"

#define BC_VISIBLE_DETAIL_ROWS186 26u
#define BC_DETAIL_LINES186 256u
#define BC_ITEM_ICON186 "textures/btwauction/auction_button.png"
#define BC_CURRENCY_COUNT186 5u
#define BC_EXCHANGE_SPHERES186 40u

static const char bcChance186[]="Шанс создания 50%";
static const char bcFailure186[]="При неудаче ресурсы расходуются.";
static const char bcDrakeIcon186[]="textures/btwauction/tooltip130/currency_1.png";

typedef struct {unsigned short offset;short effect;unsigned char continued;} BCDetailLine186;

typedef enum {BC_NO_PRICE186,BC_DISASSEMBLE_PRICE186,BC_CREATE_PRICE186,BC_EXCHANGE_PRICE186} BCPriceKind186;
typedef struct {BCPriceKind186 kind;unsigned gold,spheres;} BCPrice186;
typedef struct {
    void *box,*icons[BC_CURRENCY_COUNT186],*amounts[BC_CURRENCY_COUNT186];
    unsigned capacity;
    int exchangeIcon;
} BCCurrencyRows186;

enum {BC_CLOSE186=1,BC_TAB1186,BC_TAB2186,BC_REFRESH186,BC_PREV186,BC_NEXT186,
      BC_ACT186,BC_EXCHANGE186,BC_DETAILPREV186,BC_DETAILNEXT186,BC_OPEN186,
      BC_ACCEPT192,BC_CANCEL192,BC_SLOT186=100};
static const char *const bcControlNames192[]={
    [BC_CLOSE186]="BCClose",[BC_TAB1186]="BCTab1",[BC_TAB2186]="BCTab2",
    [BC_REFRESH186]="BCRefresh",[BC_PREV186]="BCPrev",[BC_NEXT186]="BCNext",
    [BC_ACT186]="BCAct",[BC_EXCHANGE186]="BCExchange",
    [BC_DETAILPREV186]="BCDetailsPrev",[BC_DETAILNEXT186]="BCDetailsNext",
    [BC_ACCEPT192]="BCConfirmAccept",[BC_CANCEL192]="BCConfirmCancel",
};
#define BC_CONTROL_COUNT192 (sizeof(bcControlNames192)/sizeof(*bcControlNames192))

static BCProtocol186 bcProtocol186;
static struct {
    void *root, *widgets[sizeof(agCraft186Widgets)/sizeof(*agCraft186Widgets)], *hud;
    void *controls[BC_CONTROL_COUNT192], *slots[14], *icons[14], *counts[14], *confirmPanel;
    void *description, *measure, *detailTitle, *detailPage, *selectedIcon, *footer;
    BCCurrencyRows186 currencyRows, exchangeRows, confirmRows;
    char exchangeIcon[sizeof(((BAItem *)0)->icon)];
    unsigned slotRows[14], slotCount;
    void *detailText[BC_VISIBLE_DETAIL_ROWS186], *detailIcons[BC_VISIBLE_DETAIL_ROWS186];
    int displayedEffects[BC_VISIBLE_DETAIL_ROWS186];
    unsigned tab, selected, armed, queued, waiting, visible, ownMode;
    struct {unsigned action, tab, nonce, index;} confirm;
    unsigned textPage, textCount, textUsed, receivedPage, effectCount;
    int lineHeight, effectSize;
    char descriptionTitle[256], rawDescription[sizeof(((BAItem *)0)->stats)+320];
    BAEffect126 effects[BA_EFFECT_MAX126];
    BCDetailLine186 detailLines[BC_DETAIL_LINES186];
    char detailCaptions[12288];
    const char *confirmTitle,*confirmVerb;
    char confirmName[256];
    BCPrice186 confirmPrice;
    int width, height, hudArmed, confirmLayoutReady, confirmTop;
    ULONGLONG sent, hello, unlock, quoteUntil;
} bcUI186;
static void *bcFind186(const char *name){
    for(unsigned i=0;i<sizeof(bcUI186.widgets)/sizeof(*bcUI186.widgets);i++)
        if(!strcmp(name,agCraft186Widgets[i].name))return bcUI186.widgets[i];
    return 0;
}
static void bcText186(const char *name,const char *text){
    bcSetCaption186(bcFind186(name),text);
}
static void bcEnabled186(const char *name,int on){
    void *widget=bcFind186(name);if(widget)agEnabled80(widget,(BYTE)on);
}
static void bcDrawDetails186(void);
static void bcReflowDetails186(void);
static void bcDrawDetailTitle186(void);
static void bcShowDetails186(int show);
static void bcLayoutConfirmation186(void);

static int bcCreateCurrencyRows186(BCCurrencyRows186 *rows,const char *name,unsigned count){
    rows->box=bcFind186(name);
    rows->capacity=count;
    rows->exchangeIcon=0;
    char child[48];
    for(unsigned i=0;i<count;i++){
        _snprintf(child,sizeof(child),"%sIcon%u",name,i+1);
        rows->icons[i]=agChild128(rows->box,child,"ImageBox","ImageBox",0,0,16,16);
        _snprintf(child,sizeof(child),"%sAmount%u",name,i+1);
        rows->amounts[i]=agChild128(rows->box,child,"TextBox","SandText",24,0,140,24);
        if(!rows->icons[i]||!rows->amounts[i])return 0;
        agProperty80(rows->amounts[i],"TextAlign","Left VCenter");
        /* Auction order: drakes, dwemer scraps, gold spheres, crystals, trials. */
        char path[80];
        _snprintf(path,sizeof(path),"textures/btwauction/tooltip130/currency_%u.png",i+1);
        agIcon89(rows->icons[i],path);
    }
    agVisible80(rows->box,0);
    return 1;
}

static unsigned bcPriceRows186(BCPrice186 price){
    return price.kind==BC_CREATE_PRICE186?BC_CURRENCY_COUNT186:(price.kind!=BC_NO_PRICE186);
}

static BCPrice186 bcItemPrice186(const BCCell186 *cell,unsigned tab){
    if(!cell)return (BCPrice186){0};
    if(tab==1)return (BCPrice186){BC_DISASSEMBLE_PRICE186,cell->value,0};
    return (BCPrice186){BC_CREATE_PRICE186,cell->gold,cell->spheres};
}

static const char *bcExchangeIcon186(void){
    if(!bcUI186.exchangeIcon[0]){
        /* Any eligible skill sphere represents the shared exchange pool. */
        BAItem sphere={.refId="aaa_nerevar_fallen_2_2",.count=1,.charge=-1,.enchantmentCharge=-1};
        BTWAuctionPreview_Resolve80(&sphere);
        const char *path=sphere.icon[0]?sphere.icon:BC_ITEM_ICON186;
        memcpy(bcUI186.exchangeIcon,path,strlen(path)+1);
    }
    return bcUI186.exchangeIcon;
}

static void bcDrawCurrencyRows186(BCCurrencyRows186 *rows,BCPrice186 price){
    unsigned count=bcPriceRows186(price);
    agVisible80(rows->box,(BYTE)(count!=0));
    if(!count)return;
    int exchange=price.kind==BC_EXCHANGE_PRICE186;
    if(rows->exchangeIcon!=exchange){
        agIcon89(rows->icons[0],exchange?bcExchangeIcon186():bcDrakeIcon186);
        rows->exchangeIcon=exchange;
    }
    for(unsigned i=0;i<rows->capacity;i++){
        int present=i<count;
        agVisible80(rows->icons[i],(BYTE)present);
        agVisible80(rows->amounts[i],(BYTE)present);
        if(!present)continue;
        char amount[48];
        if(exchange)_snprintf(amount,sizeof(amount),"%u из %u",BC_EXCHANGE_SPHERES186,price.spheres);
        else _snprintf(amount,sizeof(amount),"%u",i?price.spheres:price.gold);
        bcSetCaption186(rows->amounts[i],amount);
    }
}

static void bcLayoutCurrencyRows186(const BCCurrencyRows186 *rows,int step){
    int icon=bcUI186.effectSize;
    int left=icon+8;
    int width=BtwUiWidth(rows->box)-left;
    for(unsigned i=0;i<rows->capacity;i++){
        int y=(int)i*step;
        agCoord80(rows->icons[i],0,y+(step-icon)/2,icon,icon);
        agCoord80(rows->amounts[i],left,y,width,step);
    }
}

static void bcDismiss192(void){
    if(bcUI186.confirm.action&&bcUI186.confirmPanel){
        agVisible80(bcUI186.confirmPanel,0);
        agVisible80(bcUI186.footer,1);
        bcShowDetails186(1);
    }
    memset(&bcUI186.confirm,0,sizeof(bcUI186.confirm));
    bcUI186.armed=0;
}
static void bcClose186(void){
    bcDismiss192();
    if(bcUI186.visible&&bcUI186.root)agModalRemove80(agInput80(),bcUI186.root);
    if(bcUI186.ownMode){
        void *wm=agWM80();if(wm)AG_WM89(void(*)(void*,int,BYTE),0xe6c70u)(wm,2,1);
    }
    if(bcUI186.root)agVisible80(bcUI186.root,0);
    bcUI186.visible=bcUI186.ownMode=bcUI186.queued=bcUI186.waiting=0;
    bcUI186.unlock=bcUI186.quoteUntil=0;
    bcProtocol186.page.nonce=0;
}
static void bcReset186(void){
    bcClose186();
    if(bcUI186.root)agDestroy80(buGui(),bcUI186.root);
    bcUI186.root=0;
    memset(bcUI186.widgets,0,sizeof(bcUI186.widgets));
    bcUI186.confirmPanel=0;
    bcUI186.description=bcUI186.measure=bcUI186.detailTitle=bcUI186.detailPage=bcUI186.selectedIcon=0;
    bcUI186.footer=0;
    bcUI186.exchangeIcon[0]=0;
    bcUI186.slotCount=bcUI186.receivedPage=0;
    bcUI186.textPage=bcUI186.textCount=bcUI186.textUsed=bcUI186.effectCount=0;
    bcUI186.descriptionTitle[0]=bcUI186.rawDescription[0]=0;
    bcUI186.selected=bcUI186.waiting=bcUI186.width=bcUI186.height=0;
    bcUI186.hudArmed=0;bcUI186.hello=0;bcUI186.unlock=0;
    unsigned request=bcProtocol186.request;
    memset(&bcProtocol186,0,sizeof(bcProtocol186));
    bcProtocol186.request=request; /* Late replies cannot match a new login. */
}
static int bcCreate186(void){
    if(bcUI186.root)return 1;
    size_t count=sizeof(agCraft186Widgets)/sizeof(*agCraft186Widgets);
    if(!agBuildLayout(&bcUI186.root,agCraft186Widgets,count,agCraft186Properties))goto failed;
    for(unsigned i=0;i<count;i++){
        bcUI186.widgets[i]=agFindWidget130(bcUI186.root,agCraft186Widgets[i].name);
        if(!bcUI186.widgets[i])goto failed;
    }
    for(unsigned i=1;i<BC_CONTROL_COUNT192;i++)
        if(bcControlNames192[i])bcUI186.controls[i]=bcFind186(bcControlNames192[i]);
    char name[32];
    for(unsigned i=0;i<14;i++){
        _snprintf(name,sizeof(name),"BCSlot%u",i);bcUI186.slots[i]=bcFind186(name);
        _snprintf(name,sizeof(name),"BCIcon%u",i);bcUI186.icons[i]=bcFind186(name);
        _snprintf(name,sizeof(name),"BCCount%u",i);bcUI186.counts[i]=bcFind186(name);
    }
    bcUI186.description=bcFind186("BCDescription");
    bcUI186.detailTitle=bcFind186("BCLeftTitle");
    bcUI186.detailPage=bcFind186("BCDetailsPage");
    bcUI186.selectedIcon=bcFind186("BCSelectedIcon");
    bcUI186.measure=bcFind186("BCDetailsMeasure");
    bcUI186.footer=bcFind186("BCFooter");
    bcText186("BCChance",bcChance186);
    if(!bcCreateCurrencyRows186(&bcUI186.currencyRows,"BCCurrencyRows",BC_CURRENCY_COUNT186)
        ||!bcCreateCurrencyRows186(&bcUI186.exchangeRows,"BCExchangeRows",1)
        ||!bcCreateCurrencyRows186(&bcUI186.confirmRows,"BCConfirmCurrencyRows",BC_CURRENCY_COUNT186))goto failed;
    for(unsigned i=0;i<BC_VISIBLE_DETAIL_ROWS186;i++){
        _snprintf(name,sizeof(name),"BCDetailIcon%u",i);
        bcUI186.detailIcons[i]=agChild128(bcUI186.description,name,"ImageBox","ImageBox",0,0,18,18);
        _snprintf(name,sizeof(name),"BCDetailText%u",i);
        bcUI186.detailText[i]=agChild128(bcUI186.description,name,"TextBox","SandText",0,0,256,18);
        if(!bcUI186.detailIcons[i]||!bcUI186.detailText[i])goto failed;
        agProperty80(bcUI186.detailText[i],"TextAlign","Left Top");
        agVisible80(bcUI186.detailIcons[i],0);
        agVisible80(bcUI186.detailText[i],0);
        bcUI186.displayedEffects[i]=-1;
    }
    bcUI186.confirmPanel=bcFind186("BCConfirmPanel");
    agVisible80(bcUI186.confirmPanel,0);
    void *back=bcFind186("BCBacking186");
    if(back&&agDepth128)agDepth128(back,100);
    if(agDepth128){
        agDepth128(bcUI186.confirmPanel,-100);
        agDepth128(bcFind186("BCConfirmBack"),100);
    }
    agOpaque126(bcUI186.root);
    return 1;
failed:
    if(bcUI186.root)agDestroy80(buGui(),bcUI186.root);
    bcUI186.root=0;
    memset(bcUI186.widgets,0,sizeof(bcUI186.widgets));
    return 0;
}
static void bcResize186(void){
    int width=agViewW80(buGui()),height=agViewH80(buGui());
    if(width<=0||height<=0||!bcUI186.root||(width==bcUI186.width&&height==bcUI186.height))return;
    const AGLayoutWidget *root=agCraft186Widgets;
    float scale=(float)(width-16)/(float)root->w;
    float vertical=(float)(height-16)/(float)root->h;
    if(vertical<scale)scale=vertical;if(scale>1.f)scale=1.f;if(scale<=0.f)return;
    unsigned count=sizeof(agCraft186Widgets)/sizeof(*agCraft186Widgets);
    for(unsigned i=0;i<count;i++){
        const AGLayoutWidget *w=agCraft186Widgets+i;
        int x=(int)(w->x*scale),y=(int)(w->y*scale);
        int rw=(int)(w->w*scale),rh=(int)(w->h*scale);
        if(!i){x=(width-rw)/2;y=(height-rh)/2;}
        agCoord80(bcUI186.widgets[i],x,y,rw,rh);
    }
    bcUI186.width=width;bcUI186.height=height;
    bcUI186.confirmLayoutReady=0;
    bcUI186.confirmTop=BtwUiTop(bcUI186.confirmPanel)-BtwUiTop(bcUI186.root);
    /* Resizing widgets in MyGUI does not resize the text. Measure the active
       font and reflow the description and confirmation for the new width. */
    int line=bcMeasure186(bcUI186.measure,"Ag").h;
    bcUI186.lineHeight=line>=12&&line<=48?line:16;
    bcUI186.effectSize=(int)(16.f*scale);
    if(bcUI186.effectSize<10)bcUI186.effectSize=10;
    bcLayoutCurrencyRows186(&bcUI186.currencyRows,BtwUiHeight(bcUI186.currencyRows.box)/(int)BC_CURRENCY_COUNT186);
    bcLayoutCurrencyRows186(&bcUI186.exchangeRows,BtwUiHeight(bcUI186.exchangeRows.box));
    void *title=bcUI186.detailTitle;
    int titleTop=BtwUiTop(title);
    int titleHeight=BtwUiTop(bcUI186.description)-titleTop-4;
    if(titleHeight>0)agCoord80(title,BtwUiLeft(title)-BtwUiLeft(bcUI186.root),titleTop-BtwUiTop(bcUI186.root),
        BtwUiWidth(title),titleHeight);
    bcReflowDetails186();
    bcProtocol186.dirty=1;
    if(bcUI186.confirm.action)bcLayoutConfirmation186();
}
static int bcRequest186(const char *op,unsigned arg,unsigned index){
    char command[140];
    bcDismiss192();
    bcUI186.quoteUntil=0;
    bcProtocol186.page.nonce=0;
    bcProtocol186.request=bcProtocol186.request%2147483646u+1;
    bcProtocol186.completed=bcProtocol186.failed=bcProtocol186.receiving=0;
    bcProtocol186.staging.mask=0;
    if(!strcmp(op,"act"))
        _snprintf(command,sizeof(command),"/btwcraft %u act %u %u %u",bcProtocol186.request,bcUI186.tab,arg,index);
    else{
        _snprintf(command,sizeof(command),"/btwcraft %u page %u %u",bcProtocol186.request,bcUI186.tab,arg);
        bcUI186.selected=bcUI186.textPage=bcUI186.textCount=bcUI186.effectCount=0;
        bcUI186.rawDescription[0]=bcUI186.descriptionTitle[0]=0;
        bcDrawDetailTitle186();
        bcDrawDetails186();
        agVisible80(bcUI186.selectedIcon,0);
    }
    if(!agSend80(0,command)){
        bcProtocol186.dirty=1;
        bcText186("BCStatus","Не удалось отправить запрос. Обновите страницу.");
        return 0;
    }
    bcUI186.waiting=1;bcUI186.sent=GetTickCount64();bcProtocol186.dirty=1;
    bcText186("BCStatus","Синхронизация...");
    return 1;
}
static void bcOpen186(unsigned tab){
    if(!bcProtocol186.ready||!BTWAuctionNative_Logged80())return;
    if(BTWAuction_GetFrame()->visible)BTWAuction_Action(BA_CLOSE,0);
    if(!bcCreate186())return;
    void *wm=agWM80();if(!wm)return;
    bcUI186.tab=tab;bcUI186.selected=0;
    bcProtocol186.page.nonce=0;
    if(!bcUI186.visible){
        if(!agGuiMode90(wm)){AG_WM89(void(*)(void*,int),0xe6510u)(wm,2);bcUI186.ownMode=1;}
        agVisible80(bcUI186.root,1);agModalAdd80(agInput80(),bcUI186.root);bcUI186.visible=1;
    }
    bcUI186.width=0;bcResize186();bcRequest186("page",0,0);
}
static unsigned bcRowsPerPage186(void){
    int line=bcUI186.lineHeight;
    if(line<bcUI186.effectSize)line=bcUI186.effectSize;
    unsigned rows=(unsigned)BtwUiHeight(bcUI186.description)/(unsigned)(line+2);
    if(!rows)return 1;
    return rows<BC_VISIBLE_DETAIL_ROWS186?rows:BC_VISIBLE_DETAIL_ROWS186;
}

static void bcShowDetails186(int show){
    int paging=show&&bcUI186.textCount>bcRowsPerPage186();
    agVisible80(bcUI186.description,(BYTE)show);
    agVisible80(bcUI186.detailPage,(BYTE)paging);
    agVisible80(bcUI186.controls[BC_DETAILPREV186],(BYTE)paging);
    agVisible80(bcUI186.controls[BC_DETAILNEXT186],(BYTE)paging);
}

static void bcDrawDetails186(void){
    unsigned perPage=bcRowsPerPage186();
    unsigned pages=(bcUI186.textCount+perPage-1)/perPage;
    if(!pages)pages=1;
    if(bcUI186.textPage>=pages)bcUI186.textPage=pages-1;
    int icon=bcUI186.effectSize;
    int step=(bcUI186.lineHeight>icon?bcUI186.lineHeight:icon)+2;
    int width=BtwUiWidth(bcUI186.description);
    unsigned first=bcUI186.textPage*perPage;
    for(unsigned i=0;i<BC_VISIBLE_DETAIL_ROWS186;i++){
        unsigned index=first+i;
        void *text=bcUI186.detailText[i],*image=bcUI186.detailIcons[i];
        if(i>=perPage||index>=bcUI186.textCount){
            agVisible80(text,0);
            agVisible80(image,0);
            continue;
        }
        const BCDetailLine186 *row=&bcUI186.detailLines[index];
        int showIcon=row->effect>=0&&(!row->continued||i==0);
        int indent=row->effect>=0?icon+6:0;
        int y=(int)i*step;
        if(showIcon){
            if(bcUI186.displayedEffects[i]!=row->effect){
                char path[80];
                _snprintf(path,sizeof(path),BA_EFFECT_ICON_FORMAT126,(unsigned)row->effect);
                agIcon89(image,path);
                bcUI186.displayedEffects[i]=row->effect;
            }
            agCoord80(image,0,y+(step-icon)/2,icon,icon);
        }
        agVisible80(image,(BYTE)showIcon);
        agCoord80(text,indent,y+(step-bcUI186.lineHeight)/2,width-indent,bcUI186.lineHeight);
        bcSetCaption186(text,bcUI186.detailCaptions+row->offset);
        agVisible80(text,1);
    }
    char caption[32];
    _snprintf(caption,sizeof(caption),"Текст %u / %u",bcUI186.textPage+1,pages);
    bcSetCaption186(bcUI186.detailPage,caption);
    bcShowDetails186(!bcUI186.confirm.action);
    agEnabled80(bcUI186.controls[BC_DETAILPREV186],bcUI186.textPage>0);
    agEnabled80(bcUI186.controls[BC_DETAILNEXT186],bcUI186.textPage+1<pages);
}

static void bcSetWrappedTitle186(void *box,const char *name){
    int width=BtwUiWidth(box),height=BtwUiHeight(box);
    unsigned rows=(unsigned)height/(unsigned)bcUI186.lineHeight;
    if(!rows)rows=1;
    char title[512];
    if(bcWrapCaption186(bcUI186.measure,name,width,title,sizeof(title))>rows){
        char *last=title;
        for(unsigned i=1;i<rows;i++)last=(char *)bcNextLine186(bcLineEnd186(last));
        char clipped[BC_TEXT_LINE186];
        bcFitLine186(bcUI186.measure,last,(size_t)(bcLineEnd186(last)-last),width-bcMeasure186(bcUI186.measure,"...").w,clipped);
        _snprintf(last,sizeof(title)-(size_t)(last-title),"%s...",clipped);
        title[sizeof(title)-1]=0;
    }
    bcSetCaption186(box,title);
}

static void bcDrawDetailTitle186(void){
    const char *name=bcUI186.descriptionTitle[0]?bcUI186.descriptionTitle:"Выберите предмет";
    bcSetWrappedTitle186(bcUI186.detailTitle,name);
}

static int bcStoreDetail186(const char *text,int effect,int continued){
    size_t bytes=strlen(text)+1;
    int full=bcUI186.textCount>=BC_DETAIL_LINES186-1||bcUI186.textUsed+bytes+4>sizeof(bcUI186.detailCaptions);
    if(full){text="...";bytes=4;effect=-1;continued=0;}
    BCDetailLine186 *row=&bcUI186.detailLines[bcUI186.textCount++];
    *row=(BCDetailLine186){(unsigned short)bcUI186.textUsed,(short)effect,(unsigned char)continued};
    memcpy(bcUI186.detailCaptions+bcUI186.textUsed,text,bytes);
    bcUI186.textUsed+=(unsigned)bytes;
    return !full;
}

static void bcReflowDetails186(void){
    bcUI186.textCount=bcUI186.textUsed=0;
    unsigned effectIndex=0;
    int width=BtwUiWidth(bcUI186.description);
    for(const char *raw=bcUI186.rawDescription;*raw;){
        const char *end=bcLineEnd186(raw);
        unsigned offset=(unsigned)(raw-bcUI186.rawDescription);
        int effect=-1;
        if(effectIndex<bcUI186.effectCount&&bcUI186.effects[effectIndex].offset==offset)
            effect=(int)bcUI186.effects[effectIndex++].id;
        char localized[4096];
        size_t bytes=(size_t)(end-raw);
        memcpy(localized,raw,bytes);
        localized[bytes]=0;
        bcLocalize186(bcUI186.measure,localized,sizeof(localized));
        const char *part=localized;
        int continued=0;
        int lane=width-(effect>=0?bcUI186.effectSize+6:0);
        size_t remaining=strlen(part);
        do{
            char line[BC_TEXT_LINE186];
            size_t consumed=bcFitLine186(bcUI186.measure,part,remaining,lane,line);
            if(!bcStoreDetail186(line,effect,continued))goto complete;
            part+=consumed;
            remaining-=consumed;
            continued=1;
        }while(remaining);
        raw=bcNextLine186(end);
    }
complete:
    bcDrawDetails186();
    bcDrawDetailTitle186();
}

static void bcDescribe186(const BAItem *item,int reward){
    const char *name=item->name[0]?item->name:item->refId;
    const char *title=reward?"Полученные ресурсы":name;
    memcpy(bcUI186.descriptionTitle,title,strlen(title)+1);
    int prefix=reward?_snprintf(bcUI186.rawDescription,sizeof(bcUI186.rawDescription),"%s\nКоличество: %u\n\n",name,item->count):0;
    if(prefix<0||(size_t)prefix+sizeof(item->stats)>sizeof(bcUI186.rawDescription))prefix=0;
    memcpy(bcUI186.rawDescription+prefix,item->stats,strlen(item->stats)+1);
    bcUI186.effectCount=BTWAuctionPreview_Effects126(item,bcUI186.effects);
    for(unsigned i=0;i<bcUI186.effectCount;i++)bcUI186.effects[i].offset+=prefix;
    bcUI186.textPage=0;
    bcReflowDetails186();
    agIcon89(bcUI186.selectedIcon,item->icon[0]?item->icon:BC_ITEM_ICON186);
    agVisible80(bcUI186.selectedIcon,1);
}
static int bcAvailable192(ULONGLONG now){
    return !bcUI186.waiting&&bcProtocol186.page.nonce&&bcProtocol186.page.tab==bcUI186.tab
        &&bcUI186.quoteUntil>now&&now>=bcUI186.unlock;
}

static void bcLoadSlots186(BCPage186 *page){
    BAEffect126 effects[BA_EFFECT_MAX126];
    bcUI186.slotCount=0;
    for(unsigned i=0;i<page->count;i++){
        BAItem *item=&page->cells[i].item;
        if(!BTWAuctionPreview_Resolve80(item)||!BTWAuctionPreview_Effects126(item,effects))continue;
        if(!item->name[0])memcpy(item->name,item->refId,strlen(item->refId)+1);
        if(!item->icon[0])memcpy(item->icon,BC_ITEM_ICON186,sizeof(BC_ITEM_ICON186));
        /* Visible cells are compact. Confirm against the original quoted index. */
        unsigned slot=bcUI186.slotCount++;
        bcUI186.slotRows[slot]=i;
        agIcon89(bcUI186.icons[slot],item->icon);
        char count[16];
        _snprintf(count,sizeof(count),"%u",item->count);
        bcSetCaption186(bcUI186.counts[slot],count);
    }
    if(page->count&&!bcUI186.slotCount)bcText186("BCStatus","На странице нет предметов с магическими эффектами.");
}

static void bcRender186(void){
    BCPage186 *p=&bcProtocol186.page;
    char name[32],text[32];
    if(bcUI186.receivedPage){
        bcLoadSlots186(p);
        bcUI186.receivedPage=0;
    }
    for(unsigned i=0;i<14;i++){
        void *slot=bcUI186.slots[i];
        int present=p->tab==bcUI186.tab&&i<bcUI186.slotCount&&!bcUI186.waiting;
        if(slot){agVisible80(slot,(BYTE)present);agEnabled80(slot,(BYTE)present);}
        if(slot&&present)agButtonSelected80(slot,(BYTE)(bcUI186.selected==bcUI186.slotRows[i]+1));
    }
    BCCell186 *selected=bcUI186.selected&&bcUI186.selected<=p->count&&p->tab==bcUI186.tab?p->cells+bcUI186.selected-1:0;
    int create=bcUI186.tab==2;
    bcSetWrappedTitle186(bcFind186("BCName"),selected?selected->item.name:"Выберите предмет");
    bcText186("BCCost",selected?(create?"Стоимость создания":"Стоимость предмета"):"");
    void *hint=bcFind186("BCCraftHint");
    agVisible80(hint,(BYTE)!selected);
    if(!selected)bcSetWrappedTitle186(hint,create?"Выберите артефакт для просмотра эффектов и цены."
        :"Метательное оружие, боеприпасы, квестовые вещи и валюты исключены.");
    bcDrawCurrencyRows186(&bcUI186.currencyRows,bcItemPrice186(selected,bcUI186.tab));
    agVisible80(bcFind186("BCDisassembleNote"),(BYTE)(selected&&!create));
    void *failure=bcFind186("BCFailureNote");
    agVisible80(failure,(BYTE)(selected&&create));
    if(selected&&create)bcSetWrappedTitle186(failure,bcFailure186);
    agVisible80(bcFind186("BCChance"),(BYTE)create);
    int currentPage=p->tab==bcUI186.tab;
    _snprintf(text,sizeof(text),"%u / %u",currentPage?p->page+1:1,currentPage&&p->total?(p->total+13)/14:1);bcText186("BCPage",text);
    int available=bcAvailable192(GetTickCount64());
    bcEnabled186("BCAct",available&&selected);
    bcEnabled186("BCExchange",available&&!create&&p->spheres>=BC_EXCHANGE_SPHERES186);
    bcEnabled186("BCPrev",currentPage&&!bcUI186.waiting&&p->page>0);
    bcEnabled186("BCNext",currentPage&&!bcUI186.waiting&&(p->page+1)*14<p->total);
    bcText186("BCAct",create?"Создать":"Разобрать");
    int showExchange=!create&&currentPage&&!bcUI186.waiting;
    agVisible80(bcFind186("BCExchangeInfo"),(BYTE)showExchange);
    bcDrawCurrencyRows186(&bcUI186.exchangeRows,(BCPrice186){showExchange?BC_EXCHANGE_PRICE186:BC_NO_PRICE186,0,p->spheres});
    agVisible80(bcUI186.controls[BC_EXCHANGE186],(BYTE)!create);
    for(unsigned i=1;i<=2;i++){
        _snprintf(name,sizeof(name),"BCTab%u",i);
        agButtonSelected80(bcFind186(name),(BYTE)(bcUI186.tab==i));
    }
}
static void bcLayoutConfirmation186(void){
    void *panel=bcUI186.confirmPanel;
    int left=BtwUiLeft(panel)-BtwUiLeft(bcUI186.root);
    int top=bcUI186.confirmTop;
    int rootWidth=BtwUiWidth(bcUI186.root),rootHeight=BtwUiHeight(bcUI186.root);
    int maxHeight=rootHeight-top-rootHeight/11;
    int width=BtwUiWidth(bcUI186.description)+12;
    int maxWidth=rootWidth-left*2;
    if(width<220)width=maxWidth<220?maxWidth:220;
    int expanded=rootWidth*2/3;
    if(expanded>maxWidth)expanded=maxWidth;

    int pad=bcUI186.effectSize/2,gap=pad*3/5;
    int lineHeight=bcUI186.lineHeight;
    int buttonHeight=lineHeight+2*gap;
    if(buttonHeight<26)buttonHeight=26;
    int rowHeight=lineHeight+4;
    if(rowHeight<24)rowHeight=24;
    BCPrice186 quote=bcUI186.confirmPrice;
    int rowsHeight=(int)bcPriceRows186(quote)*rowHeight;
    const char *priceTitle="",*note="";
    char craftNote[160];
    if(quote.kind==BC_CREATE_PRICE186){
        _snprintf(craftNote,sizeof(craftNote),"%s\n%s",bcFailure186,bcChance186);
        note=craftNote;
    }else if(quote.kind==BC_DISASSEMBLE_PRICE186){
        priceTitle="Стоимость предмета";
        note="Будет разобрана одна единица.\nНаграда определяется случайно.";
    }else{
        priceTitle="Сферы навыков и атрибутов";
    }
    int acceptWidth=bcMeasure186(bcUI186.measure,bcUI186.confirmVerb).w+16;
    int cancelWidth=bcMeasure186(bcUI186.measure,"Отмена").w+16;
    char heading[128],name[640],priceHeading[128],cost[1024];
    int titleHeight,nameHeight,priceTitleHeight,priceTop,rowsTop,costHeight,costTop,buttonTop,stacked,height;
    for(;;){
        int bodyWidth=width-2*pad;
        titleHeight=(int)bcWrapCaption186(bcUI186.measure,bcUI186.confirmTitle,bodyWidth,heading,sizeof(heading))*lineHeight;
        nameHeight=(int)bcWrapCaption186(bcUI186.measure,bcUI186.confirmName,bodyWidth,name,sizeof(name))*lineHeight;
        priceTitleHeight=(int)bcWrapCaption186(bcUI186.measure,priceTitle,bodyWidth,priceHeading,sizeof(priceHeading))*lineHeight;
        costHeight=(int)bcWrapCaption186(bcUI186.measure,note,bodyWidth,cost,sizeof(cost))*lineHeight;
        stacked=acceptWidth+cancelWidth+gap>bodyWidth;
        priceTop=pad+titleHeight+gap+nameHeight+gap;
        rowsTop=priceTop+(priceTitleHeight?priceTitleHeight+gap:0);
        costTop=rowsTop+rowsHeight+gap;
        buttonTop=costTop+costHeight+(costHeight?gap:0);
        height=buttonTop+buttonHeight+pad+(stacked?buttonHeight+gap:0);
        if(height<=maxHeight||width>=expanded)break;
        width=expanded;
    }
    if(height>maxHeight&&top>4){
        int lift=height-maxHeight;
        if(lift>top-4)lift=top-4;
        top-=lift;
        maxHeight+=lift;
    }
    if(height>maxHeight){
        height=maxHeight;
        buttonTop=height-pad-buttonHeight-(stacked?buttonHeight+gap:0);
        costHeight=buttonTop-costTop-gap;
        if(costHeight<0)costHeight=0;
    }
    int bodyWidth=width-2*pad;
    int leftButton=stacked?bodyWidth:(bodyWidth-gap)/2;
    if(!stacked&&leftButton<acceptWidth)leftButton=acceptWidth;
    if(!stacked&&bodyWidth-gap-leftButton<cancelWidth)leftButton=bodyWidth-gap-cancelWidth;
    void *back=bcFind186("BCConfirmBack"),*title=bcFind186("BCConfirmTitle");
    void *item=bcFind186("BCConfirmItem"),*price=bcFind186("BCConfirmCost");
    void *priceTitleWidget=bcFind186("BCConfirmPriceTitle");
    void *accept=bcUI186.controls[BC_ACCEPT192],*cancel=bcUI186.controls[BC_CANCEL192];
    agCoord80(panel,left,top,width,height);
    agCoord80(back,2,2,width-4,height-4);
    agCoord80(title,pad,pad,bodyWidth,titleHeight);
    agCoord80(item,pad,pad+titleHeight+gap,bodyWidth,nameHeight);
    agCoord80(priceTitleWidget,pad,priceTop,bodyWidth,priceTitleHeight);
    agVisible80(priceTitleWidget,(BYTE)(priceTitleHeight>0));
    agCoord80(bcUI186.confirmRows.box,pad,rowsTop,bodyWidth,rowsHeight);
    bcLayoutCurrencyRows186(&bcUI186.confirmRows,rowHeight);
    bcDrawCurrencyRows186(&bcUI186.confirmRows,quote);
    agCoord80(price,pad,costTop,bodyWidth,costHeight);
    agVisible80(price,(BYTE)(costHeight>0));
    agCoord80(accept,pad,buttonTop,leftButton,buttonHeight);
    if(stacked)agCoord80(cancel,pad,buttonTop+buttonHeight+gap,bodyWidth,buttonHeight);
    else agCoord80(cancel,pad+leftButton+gap,buttonTop,bodyWidth-leftButton-gap,buttonHeight);
    bcSetCaption186(title,heading);
    bcSetCaption186(item,name);
    bcSetCaption186(priceTitleWidget,priceHeading);
    bcSetCaption186(price,cost);
    bcSetCaption186(accept,bcUI186.confirmVerb);
    bcUI186.confirmLayoutReady=1;
}

static void bcPrepare192(unsigned action){
    BCPage186 *page=&bcProtocol186.page;
    if(!bcAvailable192(GetTickCount64()))return;
    unsigned index=action==BC_EXCHANGE186?0:bcUI186.selected;
    BCPrice186 price;
    const char *name,*title,*verb;
    if(action==BC_EXCHANGE186){
        if(bcUI186.tab!=1||page->spheres<BC_EXCHANGE_SPHERES186)return;
        title="Обмен";
        verb="Обменять";
        name="Сфера испытания";
        price=(BCPrice186){BC_EXCHANGE_PRICE186,0,page->spheres};
    }else{
        if(!index||index>page->count)return;
        const BCCell186 *cell=page->cells+index-1;
        name=cell->item.name[0]?cell->item.name:cell->item.refId;
        price=bcItemPrice186(cell,bcUI186.tab);
        if(bcUI186.tab==1){
            title="Разбор предмета";
            verb="Разобрать";
        }else{
            title="Создание предмета";
            verb="Создать";
        }
    }
    BCPrice186 previous=bcUI186.confirmPrice;
    if(!bcUI186.confirmLayoutReady||price.kind!=previous.kind||price.gold!=previous.gold
        ||price.spheres!=previous.spheres||strcmp(name,bcUI186.confirmName)){
        memcpy(bcUI186.confirmName,name,strlen(name)+1);
        bcUI186.confirmPrice=price;
        bcUI186.confirmTitle=title;
        bcUI186.confirmVerb=verb;
        bcLayoutConfirmation186();
    }
    bcUI186.confirm.action=action;
    bcUI186.confirm.tab=bcUI186.tab;
    bcUI186.confirm.nonce=page->nonce;
    bcUI186.confirm.index=index;
    bcShowDetails186(0);
    agVisible80(bcUI186.footer,0);
    agVisible80(bcUI186.confirmPanel,1);
}
static void bcAction186(unsigned action){
    BCPage186 *p=&bcProtocol186.page;
    if(action==BC_OPEN186){bcOpen186(1);return;}
    if(!bcUI186.visible)return;
    if(bcUI186.confirm.action){
        if(action==BC_CANCEL192){bcDismiss192();return;}
        if(action!=BC_ACCEPT192)return;
        unsigned nonce=bcUI186.confirm.nonce,index=bcUI186.confirm.index;
        int valid=bcAvailable192(GetTickCount64())&&nonce==p->nonce&&bcUI186.confirm.tab==bcUI186.tab
            &&(index?index==bcUI186.selected&&index<=p->count:bcUI186.tab==1&&p->spheres>=BC_EXCHANGE_SPHERES186);
        bcDismiss192();
        if(valid)bcRequest186("act",nonce,index);
        else bcText186("BCStatus","Выбор устарел. Обновите страницу.");
        return;
    }
    if(action==BC_CLOSE186){bcClose186();return;}
    if(action==BC_DETAILPREV186){if(bcUI186.textPage)bcUI186.textPage--;bcDrawDetails186();return;}
    if(action==BC_DETAILNEXT186){bcUI186.textPage++;bcDrawDetails186();return;}
    if(bcUI186.waiting)return;
    if(action>=BC_SLOT186&&action<BC_SLOT186+14){
        unsigned slot=action-BC_SLOT186;
        if(p->tab==bcUI186.tab&&slot<bcUI186.slotCount){
            unsigned i=bcUI186.slotRows[slot];
            bcUI186.selected=i+1;bcDescribe186(&p->cells[i].item,0);bcProtocol186.dirty=1;
        }
        return;
    }
    if(action==BC_TAB1186||action==BC_TAB2186){
        bcUI186.tab=action==BC_TAB1186?1:2;bcUI186.selected=0;
        bcRequest186("page",0,0);return;
    }
    if(action==BC_REFRESH186||action==BC_PREV186||action==BC_NEXT186){
        unsigned page=p->page;
        if(action==BC_PREV186){
            if(p->tab!=bcUI186.tab||!page)return;
            page--;
        }else if(action==BC_NEXT186){
            if(p->tab!=bcUI186.tab||(page+1)*14>=p->total)return;
            page++;
        }
        bcUI186.selected=0;bcRequest186("page",page,0);return;
    }
    if(action==BC_ACT186||action==BC_EXCHANGE186)bcPrepare192(action);
}
static int bcInput186(int pressed,int x,int y){
    if(!bcUI186.visible)return 0;
    unsigned action=0;
    if(bcUI186.confirm.action){
        if(BtwUiPoint(bcUI186.controls[BC_ACCEPT192],x,y))action=BC_ACCEPT192;
        else if(BtwUiPoint(bcUI186.controls[BC_CANCEL192],x,y))action=BC_CANCEL192;
    }else{
        for(unsigned i=1;i<=BC_DETAILNEXT186;i++)
            if(BtwUiPoint(bcUI186.controls[i],x,y)){action=i;break;}
        if(!action&&bcProtocol186.page.tab==bcUI186.tab&&!bcUI186.waiting){
            for(unsigned i=0;i<bcUI186.slotCount;i++)
                if(BtwUiPoint(bcUI186.slots[i],x,y)){action=BC_SLOT186+i;break;}
        }
    }
    if(pressed)bcUI186.armed=action;
    else{unsigned armed=bcUI186.armed;bcUI186.armed=0;if(armed&&armed==action)bcUI186.queued=action;}
    return 1;
}
static void *bcHud186(int create){
    (void)create;
    bcUI186.hud=BtwUiLookup("BTWCraftInventory190",0,0);
    return bcUI186.hud;
}

int BTWCraft_ServerMessage186(const char *text,size_t size){
    return bcParse186(&bcProtocol186,text,size);
}
static void bcFrameBody186(int logged){
    ULONGLONG now=GetTickCount64();
    if(!logged){if(bcUI186.root||bcProtocol186.ready)bcReset186();return;}
    if(!bcProtocol186.ready&&(!bcUI186.hello||now-bcUI186.hello>=5000)){
        bcUI186.hello=now;agSend80(0,"/btwcraft ready");
    }
    if(bcProtocol186.open){
        unsigned tab=bcProtocol186.open;bcProtocol186.open=0;
        if(!bcUI186.waiting)bcOpen186(tab);
    }
    if(bcUI186.queued){unsigned action=bcUI186.queued;bcUI186.queued=0;bcAction186(action);}
    if(!bcUI186.visible)return;
    if(BTWAuction_GetFrame()->visible||!agGuiMode90(agWM80())){bcClose186();return;}
    bcResize186();
    if(bcUI186.waiting&&bcProtocol186.completed){
        bcUI186.waiting=0;
        if(bcProtocol186.completed==2){
            BAItem item={0};
            if(bcProtocol186.rewardCount){
                item.count=bcProtocol186.rewardCount;item.charge=-1;item.enchantmentCharge=-1;
                memcpy(item.refId,bcProtocol186.reward,strlen(bcProtocol186.reward)+1);
                BTWAuctionPreview_Resolve80(&item);bcDescribe186(&item,1);
                char reward[320];_snprintf(reward,sizeof(reward),"Получено: %s, %u шт.",item.name[0]?item.name:item.refId,item.count);
                bcText186("BCStatus",reward);
            }else{bcText186("BCStatus","Создание не удалось. Ресурсы израсходованы.");}
            bcUI186.unlock=now+3000;
        }else if(bcProtocol186.failed)bcText186("BCStatus",bcProtocol186.message);
        else{
            bcUI186.receivedPage=1;bcUI186.quoteUntil=now+90000;
            bcText186("BCStatus","");
        }
        bcProtocol186.completed=0;
    }
    if(bcUI186.waiting&&now-bcUI186.sent>15000){
        bcUI186.waiting=0;bcProtocol186.page.nonce=0;bcProtocol186.receiving=0;bcProtocol186.dirty=1;
        bcText186("BCStatus","Ответ задерживается. Обновите страницу для проверки результата.");
    }
    if(bcUI186.unlock&&now>=bcUI186.unlock){
        bcUI186.unlock=0;bcProtocol186.dirty=1;
        if(!bcUI186.waiting){
            bcUI186.selected=0;
            bcRequest186("page",bcProtocol186.page.page,0);
        }
    }
    if(bcUI186.quoteUntil&&now>=bcUI186.quoteUntil){
        bcDismiss192();bcUI186.quoteUntil=0;bcProtocol186.page.nonce=0;bcProtocol186.dirty=1;
        bcText186("BCStatus","Срок выбора истёк. Обновите страницу.");
    }
    if(bcProtocol186.dirty){bcProtocol186.dirty=0;bcRender186();}
}
static void bcFrame186(int logged){
    AG_TRY89 {bcFrameBody186(logged);}
    AG_EXCEPT89 {
        BTWCore_Log("Craft186: native UI exception; closing craft UI.");
        bcClose186();bcProtocol186.page.nonce=0;
    }
}
#endif
