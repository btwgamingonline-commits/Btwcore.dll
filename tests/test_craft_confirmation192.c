/* Compile on a POSIX test host. Uses the production craft UI and wire parser. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../source/auction/preview80.h"
#include "../source/auction/effect_labels95.h"
#include "../source/auction/effect_scan126.h"
unsigned BTWAuctionPreview_Effects126(const BAItem *item,BAEffect126 out[BA_EFFECT_MAX126]){
    return btw_effect_scan126(item,out);
}

typedef unsigned char BYTE;
typedef unsigned long long ULONGLONG;
typedef struct {int w,h;} AGSize126;
typedef struct {const char *key,*value;} AGLayoutProperty;
typedef struct {
    const char *type,*skin,*name;
    int parent,x,y,w,h;
    unsigned property,count;
} AGLayoutWidget;
typedef struct {
    union {char small[16]; char *heap;} data;
    uint64_t size,capacity;
} BtwUiString;
typedef struct {
    const char *type;
    char name[48],texture[256];
    int parent,x,y,w,h,visible,enabled,white;
    char caption[4096];
} Widget;

static Widget widgets[192];
static size_t widgetCount;
static ULONGLONG now=100;
static int width=1024,height=768,lookups,sends,modal,captionReads;
static int fontHeight=16,glyphWidth=8,measures,textureWrites;
static char command[140];
static BAFrame auctionFrame;
#define _snprintf snprintf
#define AG_TRY89 if(1)
#define AG_EXCEPT89 else
#define AG_WM89(type,rva) simulatedMode

static void simulatedMode(void *self,int mode,...) {(void)self;(void)mode;}
static ULONGLONG GetTickCount64(void){return now;}
static void *agWM80(void){return (void*)1;}
static int agGuiMode90(void *wm){return wm!=0;}
static void *buGui(void){return (void*)1;}
static void *agInput80(void){return (void*)1;}
static int agViewW80(void *gui){(void)gui;return width;}
static int agViewH80(void *gui){(void)gui;return height;}
static int BTWAuctionNative_Logged80(void){return 1;}
const BAFrame *BTWAuction_GetFrame(void){return &auctionFrame;}
int BTWAuction_Action(uint32_t type,uint32_t arg){(void)type;(void)arg;return 0;}
static void BTWCore_Log(const char *message){(void)message;}
static void agOpaque126(void *widget){assert(widget);}
static void (*agDepth128)(void*,int);
static void agVisible80(void *widget,BYTE on){assert(widget);((Widget*)widget)->visible=on;}
static void agEnabled80(void *widget,BYTE on){assert(widget);((Widget*)widget)->enabled=on;}
static void agModalAdd80(void *input,void *widget){assert(input&&widget&&!modal);++modal;}
static void agModalRemove80(void *input,void *widget){assert(input&&widget&&modal==1);--modal;}
static void agButtonSelected80(void *widget,BYTE on){assert(widget);(void)on;}
static void agIcon89(void *widget,const char *path){
    Widget *view=widget;
    assert(!strcmp(view->type,"ImageBox"));
    snprintf(view->texture,sizeof(view->texture),"%s",path);
    ++textureWrites;
}
static void agProperty80(void *widget,const char *key,const char *value){assert(widget&&key&&value);}
static void agDestroy80(void *gui,void *widget){assert(gui&&widget);widgetCount=0;}
static void *BtwUiLookup(const char *name,int a,int b){(void)name;(void)a;(void)b;return 0;}
static int agReadable80(const void *address,size_t size){return address&&size;}
static void agCoord80(void *widget,int x,int y,int w,int h){
    Widget *view=widget;view->x=x;view->y=y;view->w=w;view->h=h;
}
static const char *textOf(const BtwUiString *value){
    return value->capacity<16?value->data.small:value->data.heap;
}
static BtwUiString agBorrow80(const char *text){
    BtwUiString value={0};value.size=strlen(text);
    value.capacity=value.size<16?15:value.size;
    if(value.size<16)memcpy(value.data.small,text,value.size+1);
    else value.data.heap=(char*)text;
    return value;
}
static void agCaptionReplace90(void *widget,const BtwUiString *caption){
    Widget *view=widget;
    assert(!strcmp(view->type,"TextBox")||!strcmp(view->type,"Button"));
    const char *text=textOf(caption);
    static const char *const translations[][2]={
        {"#{sWeight}","Вес"},{"#{sEffectFireDamage}","Урон огнём"},
        {"#{sEffectRestoreHealth}","Восстановление здоровья"},
        {"#{sEffectWaterBreathing}","Водное дыхание"},
    };
    size_t bytes=0;
    for(const char *p=text;*p;){
        const char *chunk=p;
        size_t consumed=1,length=1;
        for(unsigned i=0;i<sizeof(translations)/sizeof(*translations);i++){
            size_t tagLen=strlen(translations[i][0]);
            if(!strncmp(p,translations[i][0],tagLen)){
                chunk=translations[i][1];consumed=tagLen;length=strlen(chunk);break;
            }
        }
        assert(bytes+length<sizeof(view->caption));
        memcpy(view->caption+bytes,chunk,length);
        bytes+=length;
        p+=consumed;
    }
    view->caption[bytes]=0;
}
static AGSize126 *textSize(void *widget,AGSize126 *size){
    const Widget *view=widget;
    int columns=0;
    *size=(AGSize126){0,fontHeight};
    for(const unsigned char *p=(const unsigned char *)view->caption;*p;p++){
        if(*p=='\n'){
            if(columns>size->w)size->w=columns;
            columns=0;size->h+=fontHeight;
        }else if((*p&0xc0)!=0x80){
            if(*p=='#'&&p[1]=='#')p++;
            columns+=glyphWidth;
        }
    }
    if(columns>size->w)size->w=columns;
    measures++;
    return size;
}
static AGSize126 *(*agTextSize126)(void *,AGSize126 *)=textSize;
static const void *textCaption(const void *widget){
    const Widget *view=widget;assert(!strcmp(view->type,"TextBox"));
    ++captionReads;
    return view->caption;
}
static const void *(*agGetTextCaption192)(const void*)=textCaption;
static const BtwUiString *agUTF880(const void *caption){
    static BtwUiString value;value=agBorrow80(caption);return &value;
}
static void *agFindWidget130(void *root,const char *name){
    assert(root==widgets);++lookups;
    for(size_t i=0;i<widgetCount;i++)if(!strcmp(widgets[i].name,name))return widgets+i;
    return 0;
}
static int agBuildLayout(void **root,const AGLayoutWidget *layout,size_t count,const AGLayoutProperty *props){
    assert(count<sizeof(widgets)/sizeof(*widgets));
    widgetCount=count;
    for(size_t i=0;i<count;i++){
        const AGLayoutWidget *item=layout+i;
        widgets[i]=(Widget){.type=item->type,.parent=item->parent,.x=item->x,.y=item->y,.w=item->w,.h=item->h,.visible=1,.enabled=1};
        snprintf(widgets[i].name,sizeof(widgets[i].name),"%s",item->name);
        for(unsigned j=0;j<item->count;j++){
            const AGLayoutProperty *property=props+item->property+j;
            if(!strcmp(property->key,"Caption")){
                BtwUiString caption=agBorrow80(property->value);
                agCaptionReplace90(widgets+i,&caption);
            }
            if(!strcmp(property->key,"Visible"))widgets[i].visible=!strcmp(property->value,"true");
            if(!strcmp(property->key,"TextColour"))widgets[i].white=!strcmp(property->value,"1 1 1");
        }
    }
    *root=widgets;
    return 1;
}
static void *agChild128(void *parent,const char *name,const char *type,const char *skin,int x,int y,int w,int h){
    assert(parent&&skin&&widgetCount<sizeof(widgets)/sizeof(*widgets));
    assert(!agFindWidget130(widgets,name));
    Widget *view=widgets+widgetCount++;
    *view=(Widget){.type=type,.parent=(int)((Widget *)parent-widgets),.x=x,.y=y,.w=w,.h=h,.visible=1,.enabled=1};
    snprintf(view->name,sizeof(view->name),"%s",name);
    return view;
}
static void absolute(const Widget *view,int *x,int *y){
    *x=*y=0;
    for(const Widget *p=view;p;p=p->parent<0?NULL:widgets+p->parent){*x+=p->x;*y+=p->y;}
}
static int BtwUiLeft(void *widget){int x,y;absolute(widget,&x,&y);return x;}
static int BtwUiTop(void *widget){int x,y;absolute(widget,&x,&y);return y;}
static int BtwUiWidth(void *widget){return ((Widget *)widget)->w;}
static int BtwUiHeight(void *widget){return ((Widget *)widget)->h;}
static int BtwUiPoint(void *widget,int x,int y){
    Widget *view=widget;
    if(!view)return 0;
    for(const Widget *p=view;p;p=p->parent<0?NULL:widgets+p->parent)if(!p->visible)return 0;
    int left,top;absolute(view,&left,&top);
    return x>=left&&x<left+view->w&&y>=top&&y<top+view->h;
}
static int agSend80(void *user,const char *text){
    (void)user;++sends;snprintf(command,sizeof(command),"%s",text);return 1;
}
int BTWAuctionPreview_Resolve80(BAItem *item){
    if(!strcmp(item->refId,"aaa_nerevar_fallen_2_2")){
        strcpy(item->icon,"icons/sphere-skill.dds");
        return 1;
    }
    if(!strcmp(item->refId,"unknown"))return 0;
    if(!strcmp(item->refId,"plain")){
        strcpy(item->name,"Обычный клинок");
        strcpy(item->icon,"icons/plain.dds");
        strcpy(item->stats,"#{sWeight}: 14.0\n#{sItemCastWhenStrikes}");
        return 1;
    }
    if(!strcmp(item->refId,"icon"))strcpy(item->icon,"icons/enchanted.dds");
    strcpy(item->name,"Древний клинок");
    strcpy(item->stats,"#{sWeight}: 14.0\r\n#{sEffectFireDamage} 12–27 на 10 с, на цель\n"
        "#{sEffectRestoreHealth} 50 пт на 20 с\n#{sEffectWaterBreathing}");
    return 1;
}
#include "../source/auction/craft_ui186.h"
#include "../source/auction/layouts.inc"

static void click(const char *name){
    const Widget *control=bcFind186(name);assert(control);
    int x,y;absolute(control,&x,&y);
    x+=control->w/2;y+=control->h/2;
    assert(bcInput186(1,x,y)&&bcInput186(0,x,y));
    bcFrameBody186(1);
}
static void wire(const char *body){
    char packet[192];
    snprintf(packet,sizeof(packet),"@BC1|%u|%s\n",bcProtocol186.request,body);
    assert(BTWCraft_ServerMessage186(packet,strlen(packet)));
}
static void page(unsigned tab){
    wire(tab==1?"B|1|0|1|42|55|1":"B|2|0|1|42|0|1");
    wire("I|1|696c|1|-1|-1.000000000||15000|19|1276315|1");
    wire("Z");bcFrameBody186(1);
}

static void checkEffects(void){
    BAItem item={0};
    BAEffect126 effects[BA_EFFECT_MAX126];
    for(unsigned id=0;id<143;id++){
        snprintf(item.stats,sizeof(item.stats),"#{sWeight}: 5\r\n%s 20\nБез эффекта",apEffectLabels95[id]);
        assert(BTWAuctionPreview_Effects126(&item,effects)==1);
        assert(effects[0].id==id&&!strncmp(item.stats+effects[0].offset,apEffectLabels95[id],strlen(apEffectLabels95[id])));
    }
    memset(item.stats,'a',sizeof(item.stats));
    assert(BTWAuctionPreview_Effects126(&item,effects)==0);
    memcpy(item.stats,"#{sEffectFireDamage}\r\n",22);
    assert(BTWAuctionPreview_Effects126(&item,effects)==1&&effects[0].id==14);
    strcpy(item.stats,"#{sEffectFireDamage\n}\n#{sEffectRestoreHealth}");
    assert(BTWAuctionPreview_Effects126(&item,effects)==1&&effects[0].id==75);
}
static unsigned shownIcons(void){
    unsigned count=0;
    for(unsigned i=0;i<BC_VISIBLE_DETAIL_ROWS186;i++)count+=((Widget *)bcUI186.detailIcons[i])->visible!=0;
    return count;
}
static int hasIcon(const char *path){
    for(unsigned i=0;i<BC_VISIBLE_DETAIL_ROWS186;i++){
        const Widget *image=bcUI186.detailIcons[i];
        if(image->visible&&!strcmp(image->texture,path))return 1;
    }
    return 0;
}
static void checkGridIcons(int expected){
    const AGLayoutWidget *reference=NULL;
    for(unsigned i=0;i<sizeof(agMarketWidgets)/sizeof(*agMarketWidgets);i++){
        if(!strcmp(agMarketWidgets[i].name,"BAIcon80_0")){reference=agMarketWidgets+i;break;}
    }
    assert(reference&&reference->w==24&&reference->h==24);
    for(unsigned i=0;i<14;i++){
        const Widget *slot=bcUI186.slots[i],*icon=bcUI186.icons[i],*label=bcUI186.counts[i];
        assert(icon->w==expected&&icon->h==expected&&icon->w<=reference->w);
        assert(abs(slot->w-2*icon->x-icon->w)<=2);
        assert(icon->y>=0&&icon->y+icon->h<label->y);
        assert(label->y+label->h<=slot->h);
    }
    const Widget *selected=bcUI186.selectedIcon;
    assert(selected->w==expected&&selected->h==expected);
}
static void checkDetailsGeometry(void){
    const Widget *area=bcUI186.description;
    for(unsigned i=0;i<BC_VISIBLE_DETAIL_ROWS186;i++){
        const Widget *text=bcUI186.detailText[i],*image=bcUI186.detailIcons[i];
        if(!text->visible)continue;
        AGSize126 size;
        textSize((void *)text,&size);
        assert(size.w<=text->w&&size.h<=text->h&&text->x+text->w<=area->w&&text->y+text->h<=area->h);
        if(image->visible){
            assert(image->w==bcUI186.effectSize&&image->h==image->w);
            assert(image->x+image->w<text->x&&image->y+image->h<=area->h);
        }
    }
}
static void checkCaptionFits(Widget *widget){
    AGSize126 size;
    textSize(widget,&size);
    if(size.w>widget->w||size.h>widget->h)
        fprintf(stderr,"%s at %dx%d: text %dx%d, widget %dx%d\n%s\n",widget->name,width,height,size.w,size.h,widget->w,widget->h,widget->caption);
    assert(size.w<=widget->w&&size.h<=widget->h);
}
static const char *auctionCurrencyTexture(unsigned index){
    char name[32];
    snprintf(name,sizeof(name),"BACoinIcon135_%u",index);
    for(unsigned i=0;i<sizeof(agMarketWidgets)/sizeof(*agMarketWidgets);i++){
        const AGLayoutWidget *widget=agMarketWidgets+i;
        if(strcmp(widget->name,name))continue;
        assert(widget->w==16&&widget->h==16);
        for(unsigned j=0;j<widget->count;j++){
            const AGLayoutProperty *prop=agMarketProperties+widget->property+j;
            if(!strcmp(prop->key,"ImageTexture"))return prop->value;
        }
    }
    assert(0);
    return "";
}
static void checkCurrencyRows(const BCCurrencyRows186 *rows,unsigned count,const char *gold,const char *spheres,int exchange){
    const Widget *box=rows->box;
    assert(box->visible==(count!=0));
    if(!count)return;
    int prevBottom=0;
    for(unsigned i=0;i<rows->capacity;i++){
        const Widget *icon=rows->icons[i];
        Widget *amount=rows->amounts[i];
        assert(icon->visible==(i<count)&&amount->visible==(i<count));
        if(i>=count)continue;
        assert(!strcmp(icon->texture,exchange?"icons/sphere-skill.dds":auctionCurrencyTexture(i)));
        assert(!strcmp(amount->caption,i?spheres:gold));
        assert(icon->w==bcUI186.effectSize&&icon->h==icon->w);
        assert(icon->x+icon->w<amount->x&&amount->x+amount->w<=box->w);
        assert(amount->y>=prevBottom&&icon->y>=amount->y&&icon->y+icon->h<=amount->y+amount->h);
        prevBottom=amount->y+amount->h;
        assert(prevBottom<=box->h);
        checkCaptionFits(amount);
    }
}
static void checkFooter(void){
    Widget *chance=bcFind186("BCChance"),*prev=bcFind186("BCPrev"),*page=bcFind186("BCPage"),*next=bcFind186("BCNext");
    Widget *details=bcFind186("BCDetailsPage"),*act=bcFind186("BCAct"),*status=bcFind186("BCStatus");
    Widget *name=bcFind186("BCName"),*heading=bcFind186("BCCost"),*currency=bcUI186.currencyRows.box;
    assert(chance->visible&&!strcmp(chance->caption,"Шанс создания 50%")&&!strcmp(act->caption,"Создать"));
    assert(name->white&&BtwUiTop(name)==BtwUiTop(heading)&&BtwUiLeft(name)+name->w<BtwUiLeft(heading));
    checkCaptionFits(name);checkCaptionFits(heading);
    checkCaptionFits(chance);checkCaptionFits(page);
    assert(BtwUiTop(bcUI186.description)+BtwUiHeight(bcUI186.description)<=BtwUiTop(details));
    assert(BtwUiTop(details)==BtwUiTop(page)&&BtwUiTop(page)==BtwUiTop(act));
    assert(BtwUiLeft(details)+details->w<BtwUiLeft(prev));
    assert(BtwUiLeft(heading)==BtwUiLeft(currency)&&BtwUiTop(heading)+heading->h<=BtwUiTop(currency));
    assert(BtwUiTop(currency)+currency->h<=BtwUiTop(chance)&&BtwUiLeft(chance)+chance->w>BtwUiLeft(act));
    assert(BtwUiTop(chance)+chance->h<=BtwUiTop(page));
    assert(prev->y==page->y&&page->y==next->y&&prev->x+prev->w<=page->x&&page->x+page->w<=next->x);
    assert(BtwUiLeft(next)+next->w<BtwUiLeft(act)&&BtwUiTop(next)+next->h<=BtwUiTop(status));
}
static void checkConfirmationGeometry(void){
    const Widget *root=bcUI186.root,*panel=bcUI186.confirmPanel;
    assert(panel->visible&&panel->x>=0&&panel->x<=12&&panel->x+panel->w<=root->w);
    assert(panel->y>=0&&panel->y+panel->h<=root->h);
    const char *names[]={
        "BCConfirmTitle","BCConfirmItem","BCConfirmPriceTitle","BCConfirmCurrencyRows",
        "BCConfirmCost","BCConfirmAccept","BCConfirmCancel"
    };
    const Widget *previous=NULL;
    for(unsigned i=0;i<sizeof(names)/sizeof(*names);i++){
        Widget *control=bcFind186(names[i]);
        if(!control->visible)continue;
        assert(control->x>=0&&control->y>=0&&control->x+control->w<=panel->w&&control->y+control->h<=panel->h);
        if(strcmp(control->type,"Widget"))checkCaptionFits(control);
        if(previous&&previous->y+previous->h>control->y)assert(previous->x+previous->w<=control->x);
        previous=control;
    }
}

int main(void){
    checkEffects();
    bcProtocol186.ready=1;
    bcOpen186(2);
    assert(modal==1&&sends==1&&strstr(command,"page 2 0"));
    assert(!((Widget*)bcUI186.confirmPanel)->visible);
    page(2);
    checkCurrencyRows(&bcUI186.currencyRows,0,NULL,NULL,0);
    click("BCSlot0");
    assert(captionReads==4&&!strcmp(((Widget *)bcUI186.detailText[0])->caption,"Вес: 14.0"));
    assert(shownIcons()==3&&!((Widget *)bcUI186.detailIcons[0])->visible);
    assert(hasIcon("textures/btwauction/tooltip130/effect_014.png"));
    assert(hasIcon("textures/btwauction/tooltip130/effect_075.png"));
    assert(hasIcon("textures/btwauction/tooltip130/effect_000.png"));
    assert(bcUI186.effectSize==16);
    checkGridIcons(24);
    checkDetailsGeometry();
    checkFooter();
    checkCurrencyRows(&bcUI186.currencyRows,5,"1276315","19",0);
    assert(!strcmp(((Widget*)bcFind186("BCNext"))->caption,">"));
    int initialLookups=lookups;
    click("BCAct");checkConfirmationGeometry();
    checkCurrencyRows(&bcUI186.confirmRows,5,"1276315","19",0);
    click("BCConfirmCancel");
    int initialMeasures=measures,initialWrites=textureWrites;
    for(int i=0;i<1000;i++){
        click("BCAct");
        assert(((Widget*)bcUI186.confirmPanel)->visible);
        assert(!((Widget *)bcUI186.description)->visible);
        assert(!((Widget *)bcUI186.footer)->visible);
        assert(strstr(((Widget*)bcFind186("BCConfirmItem"))->caption,"Древний клинок"));
        assert(strstr(((Widget*)bcFind186("BCConfirmCost"))->caption,"50%"));
        click("BCTab1");assert(bcUI186.tab==2);
        click("BCConfirmCancel");
        assert(!bcUI186.confirm.action&&!((Widget*)bcUI186.confirmPanel)->visible);
        assert(((Widget *)bcUI186.description)->visible&&((Widget *)bcUI186.footer)->visible);
    }
    assert(sends==1&&lookups==initialLookups&&initialMeasures==measures&&initialWrites==textureWrites);

    click("BCAct");
    width=640;height=480;fontHeight=22;glyphWidth=11;bcFrameBody186(1);
    assert(bcUI186.confirm.nonce==42&&bcUI186.confirm.index==1);
    checkConfirmationGeometry();
    checkDetailsGeometry();
    assert(bcUI186.effectSize==13);
    checkGridIcons(19);
    checkCurrencyRows(&bcUI186.confirmRows,5,"1276315","19",0);
    click("BCConfirmCancel");
    checkFooter();
    strcpy(bcProtocol186.page.cells[0].item.name,"Древний двуручный клинок рыцаря из северного форта под знаком вечного пламени");
    bcProtocol186.page.cells[0].spheres=100;
    bcProtocol186.page.cells[0].gold=10000000;
    click("BCSlot0");
    checkCurrencyRows(&bcUI186.currencyRows,5,"10000000","100",0);
    checkFooter();checkCaptionFits(bcFind186("BCFailureNote"));
    Widget *title=bcUI186.detailTitle;
    AGSize126 measuredTitle;
    textSize(title,&measuredTitle);
    assert(measuredTitle.w<=title->w&&measuredTitle.h<=title->h&&strstr(title->caption,"..."));
    click("BCAct");
    checkConfirmationGeometry();
    const char *price=((Widget *)bcFind186("BCConfirmCost"))->caption;
    assert(strstr(price,"50%")&&strstr(price,"расходуются"));
    checkCurrencyRows(&bcUI186.confirmRows,5,"10000000","100",0);
    initialMeasures=measures;initialWrites=textureWrites;
    for(int i=0;i<1000;i++)bcFrameBody186(1);
    assert(sends==1&&lookups==initialLookups&&initialMeasures==measures&&initialWrites==textureWrites);
    click("BCConfirmAccept");
    assert(sends==2&&strstr(command,"act 2 42 1")&&bcUI186.waiting);
    click("BCAct");assert(sends==2);
    wire("D|696c|1");bcFrameBody186(1);
    assert(strstr(((Widget*)bcFind186("BCStatus"))->caption,"Получено"));
    assert(shownIcons()==3&&!strcmp(bcUI186.descriptionTitle,"Полученные ресурсы"));
    now+=3001;bcFrameBody186(1);
    assert(sends==3&&strstr(command,"page 2 0"));
    page(2);click("BCSlot0");click("BCAct");
    now+=90001;bcFrameBody186(1);
    assert(!bcUI186.confirm.action&&!bcProtocol186.page.nonce&&sends==3);
    click("BCTab1");assert(sends==4);page(1);
    assert(!((Widget *)bcFind186("BCChance"))->visible);
    checkCurrencyRows(&bcUI186.exchangeRows,1,"40 из 55",NULL,1);
    checkCaptionFits(bcFind186("BCExchangeTitle"));
    click("BCSlot0");click("BCAct");checkConfirmationGeometry();
    checkCurrencyRows(&bcUI186.confirmRows,1,"15000",NULL,0);
    checkCurrencyRows(&bcUI186.currencyRows,1,"15000",NULL,0);
    assert(strstr(((Widget *)bcFind186("BCConfirmCost"))->caption,"случайно"));
    click("BCConfirmCancel");
    bcProtocol186.page.spheres=2147483647u;
    bcProtocol186.dirty=1;bcFrameBody186(1);
    checkCurrencyRows(&bcUI186.exchangeRows,1,"40 из 2147483647",NULL,1);
    click("BCExchange");assert(bcUI186.confirm.action==BC_EXCHANGE186);
    checkConfirmationGeometry();
    checkCurrencyRows(&bcUI186.confirmRows,1,"40 из 2147483647",NULL,1);
    click("BCConfirmAccept");assert(sends==5&&strstr(command,"act 1 42 0"));

    BAItem longStats={0},plain={0};
    strcpy(longStats.name,"Древний клинок с несколькими эффектами");
    for(unsigned i=0;i<26;i++)
        strcat(longStats.stats,"#{sEffectRestoreHealth} 12–27 пт на 11 с, касанием\n");
    bcDescribe186(&longStats,0);
    assert(bcUI186.effectCount==26&&bcUI186.textCount>26);
    unsigned pages=(bcUI186.textCount+bcRowsPerPage186()-1)/bcRowsPerPage186();
    assert(pages>1);
    for(unsigned i=0;i<pages;i++){
        assert(bcUI186.textPage==i&&shownIcons()>0);
        checkDetailsGeometry();
        if(i+1<pages)click("BCDetailsNext");
    }
    width=1920;height=1080;fontHeight=16;glyphWidth=8;bcFrameBody186(1);
    checkDetailsGeometry();
    checkGridIcons(24);
    strcpy(plain.stats,"#{sWeight}: 2\nБез зачарования");
    bcDescribe186(&plain,0);
    assert(shownIcons()==0&&!((Widget *)bcFind186("BCDetailsPage"))->visible);
    agGetTextCaption192=NULL;
    bcDescribe186(&longStats,0);
    assert(shownIcons()>0&&hasIcon("textures/btwauction/tooltip130/effect_075.png"));
    bcReset186();assert(modal==0&&!widgetCount&&!bcUI186.visible);

    width=640;height=480;fontHeight=22;glyphWidth=11;
    bcProtocol186.ready=1;
    bcOpen186(2);
    wire("B|2|0|15|77|0|14");
    for(unsigned i=1;i<=14;i++){
        char item[128];
        snprintf(item,sizeof(item),"I|%u|706c61696e|1|-1|-1.000000000||15000|19|1276315|1",i);
        wire(item);
    }
    wire("Z");bcFrameBody186(1);
    assert(!bcUI186.slotCount&&!((Widget *)bcFind186("BCSlot0"))->visible);
    assert(strstr(((Widget *)bcFind186("BCStatus"))->caption,"нет предметов с магическими эффектами"));
    checkCaptionFits(bcFind186("BCStatus"));
    assert(((Widget *)bcFind186("BCNext"))->enabled&&!strcmp(((Widget *)bcFind186("BCPage"))->caption,"1 / 2"));
    int before=sends;
    click("BCNext");assert(sends==before+1&&strstr(command,"page 2 1"));
    wire("B|2|1|15|78|0|1");
    wire("I|1|696c|1|-1|-1.000000000||15000|19|1276315|1");
    wire("Z");bcFrameBody186(1);
    assert(((Widget *)bcFind186("BCPrev"))->enabled&&!((Widget *)bcFind186("BCNext"))->enabled);
    assert(!strcmp(((Widget *)bcFind186("BCPage"))->caption,"2 / 2"));
    checkFooter();
    click("BCNext");assert(sends==before+1);
    click("BCPrev");assert(sends==before+2&&strstr(command,"page 2 0"));

    wire("B|2|0|4|79|0|4");
    wire("I|1|706c61696e|1|-1|-1.000000000||15000|19|1276315|1");
    wire("I|2|69636f6e|1|-1|-1.000000000||26000|29|2400000|1");
    wire("I|3|756e6b6e6f776e|1|-1|-1.000000000||30000|33|3000000|1");
    wire("I|4|696c|1|-1|-1.000000000||40000|43|4100000|1");
    wire("Z");bcFrameBody186(1);
    assert(sends==before+2&&bcUI186.slotCount==2);
    assert(!strcmp(((Widget *)bcUI186.icons[0])->texture,"icons/enchanted.dds"));
    assert(!strcmp(((Widget *)bcUI186.icons[1])->texture,BC_ITEM_ICON186));
    assert(!((Widget *)bcUI186.slots[2])->visible&&!((Widget *)bcUI186.slots[2])->enabled);
    click("BCSlot2");assert(!bcUI186.selected);
    click("BCSlot0");assert(bcUI186.selected==2);
    checkCurrencyRows(&bcUI186.currencyRows,5,"2400000","29",0);
    click("BCSlot1");assert(bcUI186.selected==4);
    assert(!strcmp(((Widget *)bcUI186.selectedIcon)->texture,BC_ITEM_ICON186));
    checkCurrencyRows(&bcUI186.currencyRows,5,"4100000","43",0);
    click("BCAct");assert(bcUI186.confirm.index==4);
    checkCurrencyRows(&bcUI186.confirmRows,5,"4100000","43",0);
    click("BCConfirmAccept");assert(sends==before+3&&strstr(command,"act 2 79 4"));
    bcReset186();assert(modal==0&&!widgetCount);

    bcProtocol186.ready=1;
    bcOpen186(1);
    wire("B|1|0|2|80|0|2");
    wire("I|1|706c61696e|1|-1|-1.000000000||15000|19|1276315|1");
    wire("I|2|696c|1|-1|-1.000000000||40000|43|4100000|1");
    wire("Z");bcFrameBody186(1);
    assert(bcUI186.slotCount==1);
    click("BCSlot0");assert(bcUI186.selected==2);
    checkCurrencyRows(&bcUI186.currencyRows,1,"40000",NULL,0);
    bcReset186();assert(modal==0&&!widgetCount);
    puts("PASS all 143 effect IDs, localized and wrapped rows, pagination, viewport resize, reward and stale icon cleanup");
    puts("PASS all 14 rendered icon boxes and the selected item match the auction's 24px icon size and scale down at 640x480");
    puts("PASS right-side price, chance and catalog controls, white item name, and left-side description pager");
    puts("PASS filter in both tabs, correct original quote after compaction, empty page navigation, and default icons");
    puts("PASS left-side confirmation at 640x480 with 22px font, create/disassemble/exchange totals, expiry, one send per confirmation");
    puts("PASS 1000 cancels reuse layout: no native search, font measurements, texture changes or sends");
}
