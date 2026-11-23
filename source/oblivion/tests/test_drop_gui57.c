/* Production native adapter + dedicated MyGUI view with bounded GUI doubles.
 * Actual PE imports/exports and the EXE callback chain are checked separately. */
#define main legacy_main
#define GetProcAddress legacy_GetProcAddress
#define GetModuleHandleW legacy_GetModuleHandleW
#include "test_drop_native.c"
#undef main
#undef GetProcAddress
#undef GetModuleHandleW
static unsigned char guiImage[512];
static int guiHashGood=1,inventoryOpen=1,modalAdds,modalRemoves,destroyed,widgetCount;
static const char *missingExport;
static int readbackFail64;
static int epochGlobal=10,readyGlobal,quantityGlobal,retryGlobal,kindGlobal;
int BTWSkills_InventoryOpen57(void){return inventoryOpen;}
static int oblivion_check_module57(HMODULE module,const unsigned char *hash){CHECK(module==guiImage&&hash[0]==0xf9);return guiHashGood;}
HMODULE GetModuleHandleW(const wchar_t *);
FARPROC GetProcAddress(HMODULE,const char *);
#include "../drop_gui57.h"
int vsnprintf(char *,size_t,const char *,__builtin_va_list);
int _snprintf(char *out,size_t n,const char *format,...){__builtin_va_list a;__builtin_va_start(a,format);int r=vsnprintf(out,n,format,a);__builtin_va_end(a);return r;}
typedef struct { void *vtable; OblGuiRect57 rect; int visible,enabled,child; char text[256]; } MockWidget;
static MockWidget widgets[6];
static int layoutLoaded63=0,layoutAvailable63=1,layoutToken63,resourceToken63,layoutInfo63[8];
static OblGuiVector63 layoutData63={layoutInfo63,layoutInfo63+8,layoutInfo63+8};static OblGuiPoint57 mousePoint;static int guiToken,inputToken;
static int extended_global(const char *name,int *out){
 if(!globalsAvailable)return 0;
 if(!strcmp(name,"btw_ob_dropepoch"))*out=epochGlobal;
 else if(!strcmp(name,"btw_ob_dropready"))*out=readyGlobal;
 else if(!strcmp(name,"btw_ob_dropqty"))*out=quantityGlobal;
 else if(!strcmp(name,"btw_ob_droperror"))*out=retryGlobal;
 else if(!strcmp(name,"btw_ob_dropkind"))*out=kindGlobal;
 else return global(name,out);
 return 1;
}
static void *gui_instance57(void){return &guiToken;}
static void *input_instance57(void){return &inputToken;}
static void *new_widget57(int x,int y,int w,int h,int child){
 CHECK(widgetCount<6);MockWidget *out=&widgets[widgetCount++];memset(out,0,sizeof(*out));
 out->vtable=child ? (void *)(executable+(widgetCount<=4?0x7e24b8u:0x7e22d0u)) : (void *)(guiImage+0x100);out->rect=(OblGuiRect57){x,y,w,h};out->enabled=out->visible=1;out->child=child;return out;
}
static void *root57(void *gui,const OblDropString *type,const OblDropString *skin,int x,int y,int w,int h,unsigned align,const OblDropString *layer,const OblDropString *name){
 CHECK(gui==&guiToken);CHECK(!strcmp(layer->data.small,"Popup"));return new_widget57(x,y,w,h,0);
}
static void *child57(void *parent,const OblDropString *type,const OblDropString *skin,int x,int y,int w,int h,unsigned align,const OblDropString *name){
 CHECK(parent==&widgets[0]);return new_widget57(x,y,w,h,1);
}
static const char *text63(const OblDropString*s){return s->capacity<16?s->data.small:s->data.heap;}
static void *resources63(void){return &resourceToken63;}
static void *layouts63(void){return &layoutToken63;}
static unsigned char load63(void *manager,const OblDropString *file){
 CHECK(manager==&resourceToken63&&!strcmp(text63(file),"btw_drop_confirm.layout"));
 if(!layoutAvailable63)return 0;layoutLoaded63=1;return 1;
}
static void *layout63(const void *manager,const OblDropString *file,unsigned char throws){
 CHECK(manager==&layoutToken63&&!strcmp(text63(file),"btw_drop_confirm.layout")&&!throws);
 return layoutLoaded63?&layoutInfo63:0;
}
static const OblGuiVector63 *data63(const void *layout){CHECK(layout==&layoutInfo63);return &layoutData63;}
static void *create63(void *layout,const void *info,const OblDropString*prefix,void *parent,unsigned char templ){
 CHECK(layout==&layoutInfo63&&info==layoutInfo63&&!prefix->size&&!parent&&!templ);
 new_widget57(0,0,460,226,0);new_widget57(16,12,428,30,1);new_widget57(16,48,428,48,1);
 new_widget57(16,100,428,48,1);new_widget57(16,168,204,34,1);new_widget57(240,168,204,34,1);
 return &widgets[0];
}
static void *find63(void *parent,const OblDropString *name){
 CHECK(parent==&widgets[0]);const char *names[]={"BTWDropTitle63","BTWDropState63","BTWDropCount63","BTWDropConfirmButton63","BTWDropCancelButton63"};
 for(unsigned i=0;i<5;i++)if(!strcmp(text63(name),names[i]))return &widgets[i+1];
 return 0;
}
static void visible57(void *w,unsigned char v){((MockWidget *)w)->visible=v;}
static unsigned char get_visible64(const void *w){return readbackFail64==1?0:((const MockWidget *)w)->visible;}
static unsigned char get_inherited64(const void *w){CHECK(w==&widgets[0]);return readbackFail64!=2;}
static float get_alpha64(const void *w){CHECK(w==&widgets[0]);return readbackFail64==3?0.f:1.f;}
static void *get_layer64(const void *layer){CHECK(layer==(const char*)&widgets[0]+0x1e0u);return readbackFail64==4?0:&guiToken;}
static void enabled57(void *w,unsigned char v){((MockWidget *)w)->enabled=v;}
static void coord57(void *w,int x,int y,int width,int height){((MockWidget *)w)->rect=(OblGuiRect57){x,y,width,height};}
static void font57(void *w,int h){(void)w;CHECK(h==16||h==20);}
static void align57(void *w,unsigned a){(void)w;CHECK(a==10);}
static void ustring57(void *out,const char *p){CHECK(strlen(p)<256);memcpy(out,p,strlen(p)+1);}
static void destroy_string57(void *p){(void)p;}
static void caption57(void *w,const void *p){CHECK(strlen(p)<256);memcpy(((MockWidget *)w)->text,p,strlen(p)+1);}
static void property57(void *w,const OblDropString *key,const OblDropString *value){CHECK(w!=&widgets[0]);}
static void add_modal57(void *input,void *w){CHECK(input==&inputToken&&w==&widgets[0]);modalAdds++;}
static void remove_modal57(void *input,void *w){CHECK(input==&inputToken&&w==&widgets[0]);modalRemoves++;}
static void destroy_widget57(void *gui,void *w){CHECK(gui==&guiToken&&w==&widgets[0]);destroyed++;}
static int view_width57(void *gui){CHECK(gui==&guiToken);return 1280;}
static int view_height57(void *gui){CHECK(gui==&guiToken);return 720;}
static const OblGuiRect57 *rect57(void *crop){static const OblGuiRect57 invalid={0,0,0,0};return readbackFail64==5?&invalid:crop;}
static int left57(void *crop){MockWidget *w=(MockWidget *)((char *)crop-8);return w->rect.left+(w->child?widgets[0].rect.left:0);}
static int top57(void *crop){MockWidget *w=(MockWidget *)((char *)crop-8);return w->rect.top+(w->child?widgets[0].rect.top:0);}
static const OblGuiPoint57 *mouse57(void *input){CHECK(input==&inputToken);return &mousePoint;}
HMODULE GetModuleHandleW(const wchar_t *name){if(name&&name[0]=='M')return guiImage;return legacy_GetModuleHandleW(name);}
FARPROC GetProcAddress(HMODULE module,const char *name){
 CHECK(module==guiImage);if(missingExport&&strstr(name,missingExport))return 0;
#define API57(key,fn) if(strstr(name,key))return(FARPROC)fn
 API57("getInstance@Gui@",gui_instance57);API57("getInstance@InputManager@",input_instance57);
 API57("getInstance@ResourceManager@",resources63);API57("getInstance@LayoutManager@",layouts63);
 API57("load@ResourceManager@",load63);API57("getByName@LayoutManager@",layout63);
 API57("getLayoutData@ResourceLayout@",data63);API57("createWidget@ResourceLayout@",create63);API57("findWidget@Widget@",find63);
 API57("setVisible@Widget@",visible57);API57("setEnabled@Widget@",enabled57);API57("setCoord@Widget@",coord57);
 API57("getVisible@Widget@",get_visible64);API57("getInheritedVisible@Widget@",get_inherited64);
 API57("getAlpha@Widget@",get_alpha64);API57("getLayer@LayerItem@",get_layer64);
 API57("setFontHeight@",font57);API57("setTextAlign@",align57);API57("??0UString@",ustring57);API57("??1UString@",destroy_string57);
 API57("setCaption@",caption57);API57("setProperty@",property57);API57("addWidgetModal@",add_modal57);API57("removeWidgetModal@",remove_modal57);
 API57("destroyWidget@Gui@",destroy_widget57);API57("getViewWidth@",view_width57);API57("getViewHeight@",view_height57);
 API57("getCoord@",rect57);API57("getAbsoluteLeft@",left57);API57("getAbsoluteTop@",top57);API57("getMousePosition@",mouse57);
#undef API57
 CHECK(0);return 0;
}
static void custom_fixture57(void){
 fixture();gOblDropGlobal=extended_global;epochGlobal=10;readyGlobal=0;quantityGlobal=2;retryGlobal=0;inventoryOpen=1;
}
static void position57(void *widget){void *crop=(char *)widget+8;mousePoint.x=left57(crop)+20;mousePoint.y=top57(crop)+15;}
static void click57(void *widget){position57(widget);CHECK(BTWOblivion_UIInput57(2));CHECK(BTWOblivion_UIInput57(1));}
static void metadata57(void){seqGlobal=(int)gOblDropPending.seq;nonceGlobal=91;countGlobal=2;quantityGlobal=2;}
static void server_ready57(void){readyGlobal=nonceGlobal;clockTime+=250;obl_drop_tick();}
static int send_after_gui59(const char *command){
 CHECK(gOblGuiVisible57&&gOblGuiModal57&&widgets[0].visible);
 return send_command(command);
}
int main(void){
 CHECK(legacy_main()==0);regionCount=0;gOblDropNextSeq=0;
 allow(executable,sizeof(executable));allow(page,sizeof(page));allow(hud,sizeof(hud));allow(drag,sizeof(drag));
 allow(reference,sizeof(reference));allow(player,sizeof(player));allow(items,sizeof(items));allow(guiImage,sizeof(guiImage));allow(widgets,sizeof(widgets));allow(&layoutData63,sizeof(layoutData63));
 *(unsigned *)(guiImage+0x3c)=0x80;*(unsigned *)(guiImage+0x80+24+56)=sizeof(guiImage);
 gOblDropHost=executable;
 guiHashGood=0;CHECK(!obl_drop_gui_prepare57());guiHashGood=1;
 missingExport="addWidgetModal@";CHECK(!obl_drop_gui_prepare57());missingExport=0;
 CHECK(obl_drop_gui_prepare57());
 layoutAvailable63=0;CHECK(!og57_create()&&!gOblGuiRoot57&&widgetCount==0);
 layoutAvailable63=1;clockTime+=2100;CHECK(og57_create()&&layoutLoaded63&&widgetCount==6);
 CHECK(!widgets[0].visible&&!widgets[4].visible&&!widgets[4].enabled);
 CHECK(widgets[1].vtable==executable+0x7e24b8u&&widgets[4].vtable==executable+0x7e22d0u);
 CHECK(og57_alive(&widgets[1])&&og57_alive(&widgets[4]));
 widgets[1].vtable=executable+0x7e24c0u;CHECK(!og57_alive(&widgets[1]));widgets[1].vtable=executable+0x7e24b8u;
 printf("PASS RC63 actual ResourceLayout API path, missing resource fail-closed/backoff, waiting/Confirm XML defaults\n");
 host_fixture();gOblDropStatus=0;failProtectAt=0;CHECK(obl_drop_prepare(executable,send_command,marker,ready,log_message));CHECK(obl_drop_activate());
 custom_fixture57();gOblDropSend=send_after_gui59;click_drop();CHECK(gOblGuiVisible57&&gOblGuiModal57&&widgetCount==6&&modalAdds==1);
 CHECK(!widgets[4].visible&&!widgets[4].enabled&&widgets[5].visible);CHECK(strstr(widgets[2].text,"Синхронизация"));
 metadata57();readyGlobal=91;obl_drop_tick_forced(1);CHECK(!widgets[4].visible&&!gOblDropPending.canConfirm);
 click57(gOblGuiYes57);CHECK(sends==1); /* Matching ready/globals without SET cannot Confirm. */
 readyGlobal=0;obl_drop_set_hook(player);CHECK(sends==2&&gOblDropPending.ackSent&&!widgets[4].visible);
 click57(gOblGuiYes57);CHECK(sends==2); /* Applied count + sent ACK is still insufficient. */
 int ackBefore=sends;clockTime+=1100;obl_drop_tick();
 CHECK(sends==ackBefore+1&&strstr(sent[sends-1],"/btwodropready ")&&!widgets[4].visible);
 printf("PASS RC59 lost Lua Ready: idempotent ACK retries; no timeout enables Confirm\n");
 server_ready57();CHECK(widgets[4].visible&&widgets[4].enabled&&strstr(widgets[3].text,"2"));
 int before=sends;click57(gOblGuiYes57);CHECK(sends==before+1&&strstr(sent[sends-1],"/btwodropconfirm ")==sent[sends-1]);
 CHECK(gOblDropPending.submitted==1&&!widgets[4].visible&&!widgets[5].visible);click57(gOblGuiYes57);CHECK(sends==before+1);complete();CHECK(!gOblGuiVisible57&&modalRemoves==1);
 printf("PASS custom GUI: hidden Confirm until applied SET + matching server ready, explicit one-time confirmation\n");
 custom_fixture57();click_drop();metadata57();obl_drop_set_hook(player);server_ready57();CHECK(widgets[4].visible);
 position57(gOblGuiYes57);CHECK(BTWOblivion_UIInput57(2));nonceGlobal=92;readyGlobal=0;countGlobal=5;quantityGlobal=5;
 CHECK(BTWOblivion_UIInput57(1));CHECK(!widgets[4].visible&&gOblDropPending.submitted==0&&sends==2);
 native_item(items,"potion_test",5,-1,0xbf800000u,"");obl_drop_set_hook(player);CHECK(sends==3&&!widgets[4].visible);
 server_ready57();CHECK(widgets[4].visible);CHECK(BTWOblivion_UIInput57(1));CHECK(sends==3); /* Old press cannot confirm fresh count. */
 click57(gOblGuiCancel57);CHECK(strstr(sent[sends-1],"/btwodropcancel ")==sent[sends-1]&&!gOblGuiVisible57);complete();
 printf("PASS count/nonce changes hide confirmation immediately and revoke an earlier mouse press\n");
 custom_fixture57();click_drop();epochGlobal=9;obl_drop_tick_forced(1);
 CHECK(gOblDropPending.seq&&gOblDropPending.serverEpoch==0);
 epochGlobal=10;metadata57();obl_drop_set_hook(player);server_ready57();CHECK(gOblDropPending.canConfirm);complete();
 custom_fixture57();click_drop();click57(gOblGuiCancel57);CHECK(!gOblGuiVisible57&&gOblDropPending.submitted==2);complete();
 custom_fixture57();click_drop();metadata57();quantityGlobal=56;obl_drop_set_hook(player);server_ready57();CHECK(!widgets[4].visible);complete();
 custom_fixture57();click_drop();metadata57();obl_drop_set_hook(player);server_ready57();position57(gOblGuiYes57);
 globalsAvailable=0;CHECK(BTWOblivion_UIInput57(2));CHECK(BTWOblivion_UIInput57(1));CHECK(!widgets[4].visible&&gOblDropPending.submitted==0);
 globalsAvailable=1;complete();
 printf("PASS Cancel while waiting, forged quantity, and loss of current approval never expose/execute Confirm\n");
 custom_fixture57();click_drop();metadata57();obl_drop_set_hook(player);server_ready57();
 coreReady=0;click57(gOblGuiYes57);CHECK(!widgets[4].visible&&!gOblDropPending.canConfirm&&!gOblDropPending.submitted);
 coreReady=1;complete();
 custom_fixture57();click_drop();metadata57();obl_drop_set_hook(player);server_ready57();
 int reads=globalReads;for(int i=0;i<10000;i++)CHECK(BTWOblivion_UIInput57(3));CHECK(globalReads==reads);
 threadId=99;CHECK(!BTWOblivion_UIInput57(2));threadId=7;
 inventoryOpen=0;clockTime+=250;obl_drop_tick();CHECK(!gOblGuiVisible57&&gOblDropPending.submitted==2);complete();
 custom_fixture57();click_drop();metadata57();obl_drop_set_hook(player);server_ready57();epochGlobal=11;obl_drop_tick_forced(1);CHECK(!gOblDropPending.seq&&!gOblGuiVisible57);
 custom_fixture57();click_drop();metadata57();*(int *)(player+0x120)=1;
 obl_drop_set_hook(player);server_ready57();CHECK(gOblDropPending.canConfirm&&widgets[4].visible);
 native_item(items,"unrelated_quest_reward",12345,-1,0xbf800000u,"");
 obl_drop_set_hook(player);CHECK(gOblDropPending.canConfirm&&widgets[4].visible);complete();
 custom_fixture57();kindGlobal=1;click_drop();metadata57();obl_drop_set_hook(player);server_ready57();
 CHECK(gOblDropPending.canConfirm&&widgets[4].visible&&strstr(widgets[1].text,"Уничтожить квестовый"));
 CHECK(strstr(widgets[2].text,"будет уничтожен")&&strstr(widgets[3].text,"Будет уничтожено"));complete();
 custom_fixture57();kindGlobal=2;click_drop();metadata57();obl_drop_set_hook(player);server_ready57();CHECK(!gOblDropPending.canConfirm&&!widgets[4].visible);complete();
 kindGlobal=0;
 custom_fixture57();coreReady=0;click_drop();
 CHECK(gOblGuiVisible57&&!widgets[4].visible&&sends==0&&gOblDropPending.seq);
 coreReady=1;clockTime+=2100;obl_drop_tick();CHECK(sends==1&&gOblGuiVisible57&&!widgets[4].visible);complete();
 custom_fixture57();sendSuccess=0;click_drop();
 CHECK(gOblGuiVisible57&&!widgets[4].visible&&gOblDropPending.seq&&!gOblDropPending.requestSent);
 click57(gOblGuiCancel57);CHECK(!gOblGuiVisible57&&!gOblDropPending.seq&&sends==0);
 printf("PASS RC58 targeted ADD barrier ignores unrelated pickups; transport failure opens window and Cancel closes without packets\n");
 // The old test double put every vtable inside MyGUIEngine.dll and masked
 // TES3MP's native EXE factory subclasses. These fixtures now model both.
 for(int failure=1;failure<=5;failure++){
  custom_fixture57();readbackFail64=failure;click_drop();
  CHECK(gOblDropPending.seq&&!gOblDropPending.requestSent&&!gOblGuiVisible57&&!sends&&!badDeletes);
  clockTime+=2100;obl_drop_tick();CHECK(!sends&&!gOblDropPending.requestSent);
  coreReady=0;inventoryOpen=0;clockTime+=250;obl_drop_tick();
  CHECK(!gOblDropPending.seq&&!sends); // No ghost server cancellation when no window was visible.
  readbackFail64=0;
  custom_fixture57();readbackFail64=failure;click_drop();CHECK(!sends&&!gOblDropPending.requestSent);
  readbackFail64=0;clockTime+=2100;obl_drop_tick();
  CHECK(sends==1&&gOblDropPending.requestSent&&og64_view_ready());complete();
 }
 custom_fixture57();click_drop();metadata57();obl_drop_set_hook(player);server_ready57();CHECK(gOblDropPending.canConfirm);
 readbackFail64=3;obl_drop_tick_forced(1);CHECK(!gOblDropPending.canConfirm&&!gOblGuiVisible57);
 readbackFail64=0;obl_drop_tick_forced(1);CHECK(gOblDropPending.canConfirm&&og64_view_ready());complete();
 printf("PASS RC64 EXE TextBox/Button factories; five native readback failures block initial/retried requests, local inventory-close before handshake, recovery and Confirm visibility revalidation\n");

 /* RC103: real catalog ID, real production view, same SET/Ready/click barrier. */
 custom_fixture57();kindGlobal=1;
 string((OblDropString*)(reference+0x28),"misc_skull_llevule");
 native_item(items,"misc_skull_llevule",2,-1,0xbf800000u,"");
 click_drop();CHECK(sends==1&&og64_view_ready()&&!gOblDropPending.canConfirm);
 CHECK(strstr(widgets[2].text,"будет уничтожен")&&!widgets[4].visible&&!badDeletes);
 metadata57();server_ready57();CHECK(!widgets[4].visible&&sends==1);
 obl_drop_set_hook(player);server_ready57();CHECK(widgets[4].visible&&gOblDropPending.destroy==1);
 click57(gOblGuiYes57);CHECK(gOblDropPending.submitted==1&&!widgets[4].visible);
 /* A changed count after the click must reopen, ACK, then require a NEW click. */
 nonceGlobal=92;readyGlobal=0;countGlobal=1;quantityGlobal=1;
 clockTime+=250;obl_drop_tick();CHECK(!gOblDropPending.submitted&&!widgets[4].visible);
 native_item(items,"misc_skull_llevule",1,-1,0xbf800000u,"");
 obl_drop_set_hook(player);server_ready57();CHECK(widgets[4].visible&&!gOblDropPending.submitted);
 int confirmedSends103=sends;click57(gOblGuiYes57);CHECK(sends==confirmedSends103+1);complete();
 for(int q103=0;q103<1000;q103++){
  custom_fixture57();kindGlobal=q103%2;
  const char*id103=q103%2?"$generated_quest":"misc_skull_llevule";
  string((OblDropString*)(reference+0x28),id103);native_item(items,id103,2,-1,0xbf800000u,"");
  click_drop();CHECK(og64_view_ready()&&sends==1&&!widgets[4].visible);
  metadata57();obl_drop_set_hook(player);server_ready57();CHECK(gOblDropPending.canConfirm&&widgets[4].visible);
  CHECK(gOblDropPending.destroy==kindGlobal);
  click57(gOblGuiCancel57);CHECK(gOblDropPending.submitted==2&&!badDeletes);complete();
  CHECK(!gOblGuiVisible57&&widgetCount==6);
 }
 kindGlobal=0;
 printf("PASS RC103 static/generated quest GUI: warning, count/Ready barrier, changed-confirm nonce, explicit reclick,1000 cancel/replay lifetimes, no native debit\n");
 CHECK(obl_drop_shutdown());obl_drop_gui_shutdown57();CHECK(destroyed==1&&!gOblGuiRoot57&&modalAdds==modalRemoves);
 printf("PASS GUI lifetime, main-thread ownership, epoch/disconnect cancellation, and zero state polling on mouse motion\n");
 return 0;
}
