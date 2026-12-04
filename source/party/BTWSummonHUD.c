#include "../integration/module_api.h"
#include "win_min.h"
int _vsnprintf(char *,size_t,const char *,__builtin_va_list);
static int safe_format(char *out,size_t cap,const char *fmt,...){
    if(!cap)return -1;__builtin_va_list args;__builtin_va_start(args,fmt);
    int r=_vsnprintf(out,cap,fmt,args);__builtin_va_end(args);out[cap-1]=0;return r;
}
#define _snprintf safe_format

typedef struct {union {char small[16];char *heap;} data;uint64_t size,capacity;} NativeString;
_Static_assert(sizeof(NativeString)==32,"MSVC string ABI");

/*
  BTW Summon HUD 1.0
  Separate from the proven PartyHUD 1.2.x renderer on purpose.
  It consumes only btw_s_* ClientScriptGlobals that the server sends to the
  summoner himself. No summon state is shown to other players.
*/
#define SUMMON_MAX 4
#define SUMMON_NAME_MAX_BYTES 48
#define SUMMON_ROW_H 38
#define PARTY_ROW_H 64
#define SUMMON_FALLBACK_BAR_W 65
#define SUMMON_FALLBACK_BAR_H 12
#define SUMMON_ROOT_W 220

typedef struct {int active,hpc,hpm,hpb,hpx;char name[SUMMON_NAME_MAX_BYTES+1];} SummonSlot;

static unsigned char *host;
static int ready,failed;static volatile int initializing;
static uintptr_t guiLo,guiHi;
static DWORD uiThread;
static ULONGLONG lastPoll;
static int lastMeta=-1,lastStats=-1,lastCount=-1;
static int lastX=-100000,lastY=-100000,lastW=-1,lastH=-1;
static void *root,*slotRoot[SUMMON_MAX],*slotName[SUMMON_MAX],*hpBar[SUMMON_MAX],*hpText[SUMMON_MAX],*hpCrystal[SUMMON_MAX];
static SummonSlot cache[SUMMON_MAX];
static int barW=SUMMON_FALLBACK_BAR_W,barH=SUMMON_FALLBACK_BAR_H,rootW=SUMMON_ROOT_W;

static void *(*gui_instance)(void);
static void *(*gui_find_widget)(void *,const NativeString *,unsigned char);
static void *(*create_root)(void *,const NativeString *,const NativeString *,int,int,int,int,unsigned,const NativeString *,const NativeString *);
static void *(*create_widget)(void *,const NativeString *,const NativeString *,int,int,int,int,unsigned,const NativeString *);
static void (*widget_visible)(void *,unsigned char),(*set_coord)(void *,int,int,int,int),(*font_height)(void *,int),(*text_align)(void *,unsigned);
static void (*ustring_ctor)(void *,const char *),(*ustring_dtor)(void *),(*text_caption)(void *,const void *),(*edit_set_caption)(void *,const void *);
static void (*progress_range)(void *,size_t),(*progress_pos)(void *,size_t),(*property)(void *,const NativeString *,const NativeString *);
static int (*view_height)(void *),(*absolute_left)(void *),(*absolute_top)(void *),(*crop_width)(void *),(*crop_height)(void *);

static int readable(const void *p,size_t n){MEMORY_BASIC_INFORMATION m;if(!p||!n||!VirtualQuery(p,&m,sizeof(m))||m.State!=MEM_COMMIT||(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return 0;uintptr_t a=(uintptr_t)p,end=(uintptr_t)m.BaseAddress+m.RegionSize;return a<=end&&n<=end-a;}
static NativeString borrowed(const char *text){NativeString s={0};s.size=strlen(text);if(s.size<16){memcpy(s.data.small,text,s.size+1);s.capacity=15;}else{s.data.heap=(char *)text;s.capacity=s.size;}return s;}
static int widget_alive(void *w){if(!w||!readable(w,16))return 0;uintptr_t v=(uintptr_t)*(void **)w;return v>=guiLo&&v<guiHi;}
static void set_no_input(void *w){if(!w)return;NativeString k=borrowed("NeedMouse"),v=borrowed("false");property(w,&k,&v);k=borrowed("NeedKey");property(w,&k,&v);k=borrowed("InheritsPick");property(w,&k,&v);}
static void *make(void *parent,const char *type,const char *skin,const char *name,int x,int y,int w,int h){NativeString t=borrowed(type),s=borrowed(skin),n=borrowed(name);void *v=create_widget(parent,&t,&s,x,y,w,h,0,&n);if(v)set_no_input(v);return v;}
static void *crop_this(void *w){return w?(char *)w+8:0;}
static void *find_widget(const char *name){if(!gui_find_widget||!gui_instance)return 0;NativeString n=borrowed(name);return gui_find_widget(gui_instance(),&n,0);}
static int w_left(void *w){return w&&absolute_left?absolute_left(crop_this(w)):0;}
static int w_top(void *w){return w&&absolute_top?absolute_top(crop_this(w)):0;}
static int w_width(void *w){return w&&crop_width?crop_width(crop_this(w)):0;}
static int w_height(void *w){return w&&crop_height?crop_height(crop_this(w)):0;}
static void caption_text(void *w,const char *text){if(!w||!widget_alive(w))return;unsigned char u[256] __attribute__((aligned(16)))={0};ustring_ctor(u,text);text_caption(w,u);ustring_dtor(u);}
static void caption_edit(void *w,const char *text){if(!w||!widget_alive(w))return;unsigned char u[256] __attribute__((aligned(16)))={0};ustring_ctor(u,text);edit_set_caption(w,u);ustring_dtor(u);}

static int global(const char *name,int *out){void *e=*(void **)(host+0x98a010);if(!readable(e,8))return 0;void *world=*(void **)e;if(!readable(world,8)||*(void **)world!=host+0x7b7268||!readable(*(void **)world,0x120))return 0;void **vt=*(void ***)world;NativeString s=borrowed(name);if(!((unsigned char (*)(void *,const NativeString *))vt[0xf8/8])(world,&s))return 0;*out=((int (*)(void *,const NativeString *))vt[0x118/8])(world,&s);return 1;}
static int read_name(int slot,char *out,int cap){char key[48];int len=0;_snprintf(key,sizeof(key),"btw_s_n%dl",slot+1);if(!global(key,&len)||len<0||len>SUMMON_NAME_MAX_BYTES){out[0]=0;return 0;}int pos=0,parts=(len+2)/3;for(int i=1;i<=parts&&pos<cap-1;i++){int v=0;_snprintf(key,sizeof(key),"btw_s_n%d_%d",slot+1,i);if(!global(key,&v)||v<0){out[0]=0;return 0;}for(int b=0;b<3&&pos<len&&pos<cap-1;b++){out[pos++]=(char)(v&255);v/=256;}}out[pos]=0;return 1;}

#define GET(v,n) do{FARPROC f=GetProcAddress(gui,n);memcpy(&v,&f,sizeof(v));if(!v)return 0;}while(0)
static int init(void){
    host=(unsigned char *)GetModuleHandleW(0);if(!host)return 0;
    HMODULE gui=GetModuleHandleW(L"MyGUIEngine.dll");if(!gui)return 0;
    int peoff=*(int *)((char *)gui+0x3c);DWORD imageSize=*(DWORD *)((char *)gui+peoff+0x50);guiLo=(uintptr_t)gui;guiHi=guiLo+imageSize;
    GET(gui_instance,"?getInstance@Gui@MyGUI@@SAAEAV12@XZ");GET(gui_find_widget,"?findWidgetT@Gui@MyGUI@@QEAAPEAVWidget@2@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@_N@Z");
    GET(create_root,"?createWidgetT@Gui@MyGUI@@QEAAPEAVWidget@2@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0HHHHUAlign@2@00@Z");GET(create_widget,"?createWidgetT@Widget@MyGUI@@QEAAPEAV12@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0HHHHUAlign@2@0@Z");
    GET(widget_visible,"?setVisible@Widget@MyGUI@@UEAAX_N@Z");GET(set_coord,"?setCoord@Widget@MyGUI@@QEAAXHHHH@Z");GET(font_height,"?setFontHeight@TextBox@MyGUI@@UEAAXH@Z");GET(text_align,"?setTextAlign@TextBox@MyGUI@@UEAAXUAlign@2@@Z");
    GET(ustring_ctor,"??0UString@MyGUI@@QEAA@PEBD@Z");GET(ustring_dtor,"??1UString@MyGUI@@QEAA@XZ");GET(text_caption,"?setCaption@TextBox@MyGUI@@UEAAXAEBVUString@2@@Z");GET(edit_set_caption,"?setCaption@EditBox@MyGUI@@UEAAXAEBVUString@2@@Z");
    GET(progress_range,"?setProgressRange@ProgressBar@MyGUI@@QEAAX_K@Z");GET(progress_pos,"?setProgressPosition@ProgressBar@MyGUI@@QEAAX_K@Z");GET(property,"?setProperty@Widget@MyGUI@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0@Z");
    GET(view_height,"?getViewHeight@?$MemberObsolete@VGui@MyGUI@@@MyGUI@@QEBAHXZ");GET(absolute_left,"?getAbsoluteLeft@ICroppedRectangle@MyGUI@@QEBAHXZ");GET(absolute_top,"?getAbsoluteTop@ICroppedRectangle@MyGUI@@QEBAHXZ");GET(crop_width,"?getWidth@ICroppedRectangle@MyGUI@@QEBAHXZ");GET(crop_height,"?getHeight@ICroppedRectangle@MyGUI@@QEBAHXZ");
    return 1;
}


#include "party_health_widgets183.h"
int BTWQuest_PartyLogged126(void);
static void reset_refs(void){root=0;for(int i=0;i<SUMMON_MAX;i++){slotRoot[i]=slotName[i]=hpBar[i]=hpText[i]=hpCrystal[i]=0;memset(&cache[i],0,sizeof(cache[i]));}lastMeta=lastStats=-1;lastCount=-1;lastX=lastY=-100000;lastW=lastH=-1;}
static int build_ui(void){
    void *health=find_widget("HealthFrame");int vh=view_height(gui_instance()),x=13;
    if(health&&widget_alive(health)){int hw=w_width(health),hh=w_height(health);if(hw>=32&&hw<=256)barW=hw;if(hh>=6&&hh<=40)barH=hh;x=w_left(health);}
    rootW=barW+155;if(rootW<SUMMON_ROOT_W)rootW=SUMMON_ROOT_W;
    int height=SUMMON_MAX*SUMMON_ROW_H;
    NativeString t=borrowed("Widget"),s=borrowed(""),layer=borrowed("HUD"),n=borrowed("BTWSummonHUDRoot");
    root=create_root(gui_instance(),&t,&s,x,4,rootW,height,0,&layer,&n);if(!root)return 0;set_no_input(root);widget_visible(root,0);
    for(int i=0;i<SUMMON_MAX;i++){
        char id[48];int yy=(SUMMON_MAX-1-i)*SUMMON_ROW_H;
        _snprintf(id,sizeof(id),"BTWSummonSlot%d",i+1);slotRoot[i]=make(root,"Widget","",id,0,yy,rootW,SUMMON_ROW_H-1);if(!slotRoot[i])return 0;
        _snprintf(id,sizeof(id),"BTWSummonName%d",i+1);slotName[i]=make(slotRoot[i],"EditBox","NormalText",id,0,0,rootW-4,18);if(slotName[i]){font_height(slotName[i],14);text_align(slotName[i],10);}
        _snprintf(id,sizeof(id),"BTWSummonHP%d",i+1);hpBar[i]=make(slotRoot[i],"ProgressBar","MW_EnergyBar_Red",id,0,20,barW,barH);if(hpBar[i]){progress_range(hpBar[i],100);progress_pos(hpBar[i],0);}
        _snprintf(id,sizeof(id),"BTWSummonFortify%d",i+1);hpCrystal[i]=party_crystal183(slotRoot[i],id,20,barH);
        _snprintf(id,sizeof(id),"BTWSummonHPText%d",i+1);hpText[i]=make(slotRoot[i],"TextBox","SandText",id,barW+7,19,rootW-barW-11,14);if(hpText[i])font_height(hpText[i],12);
        widget_visible(slotRoot[i],0);
    }
    (void)vh;return 1;
}

static void position_root(int summonCount){
    if(!root||!widget_alive(root))return;
    void *health=find_widget("HealthFrame");int vh=view_height(gui_instance()),x=13,healthTop=vh-54;
    if(health&&widget_alive(health)){x=w_left(health);healthTop=w_top(health);}
    int partyCount=0;if(!global("btw_p_count",&partyCount))partyCount=0;if(partyCount<0)partyCount=0;if(partyCount>3)partyCount=3;
    int gap=8;
    int h=SUMMON_MAX*SUMMON_ROW_H;
    int y=healthTop-gap-partyCount*PARTY_ROW_H-h;
    if(y<4)y=4;
    if(x!=lastX||y!=lastY||rootW!=lastW||h!=lastH){set_coord(root,x,y,rootW,h);lastX=x;lastY=y;lastW=rootW;lastH=h;}
    (void)summonCount;
}

static void apply_slot(int i,const SummonSlot *p){
    if(i<0||i>=SUMMON_MAX||!slotRoot[i]||!p)return;
    if(!p->active){widget_visible(slotRoot[i],0);return;}
    widget_visible(slotRoot[i],1);
    char title[128],stat[64];const char *nm=p->name[0]?p->name:"Призванное существо";
    _snprintf(title,sizeof(title),"Призыв: %s",nm);caption_edit(slotName[i],title);
    party_health_draw183(hpBar[i],hpCrystal[i],20,barW,barH,p->hpc,p->hpm,p->hpb,p->hpx,0);
    _snprintf(stat,sizeof(stat),"HP %d/%d",p->hpc,p->hpm+p->hpx);caption_text(hpText[i],stat);
}

BTW_MODULE_API void BTWSummonHUD_Tick(void){
    if(failed)return;if(!ready){if(initializing)return;initializing=1;ready=init();initializing=0;if(!ready){failed=1;return;}}
    if(uiThread&&uiThread!=GetCurrentThreadId())return;uiThread=GetCurrentThreadId();
    void *env=*(void **)(host+0x98a010);if(!readable(env,8)){if(widget_alive(root))widget_visible(root,0);return;}void *world=*(void **)env;if(!readable(world,8)||*(void **)world!=host+0x7b7268){if(widget_alive(root))widget_visible(root,0);return;}
    if(!BTWQuest_PartyLogged126()){
        if(widget_alive(root))widget_visible(root,0);
        lastMeta=lastStats=lastCount=-1;return;
    }
    if(root&&!widget_alive(root))reset_refs();if(!root&&!build_ui())return;
    int count=0;if(!global("btw_s_count",&count)){widget_visible(root,0);return;}if(count<0)count=0;if(count>SUMMON_MAX)count=SUMMON_MAX;position_root(count);
    if(GetTickCount64()-lastPoll<200)return;lastPoll=GetTickCount64();
    int meta=0,stats=0;if(!global("btw_s_meta",&meta)||!global("btw_s_stats",&stats)){widget_visible(root,0);return;}
    int metaChanged=(meta!=lastMeta)||(count!=lastCount),statsChanged=(stats!=lastStats)||(count!=lastCount);if(!metaChanged&&!statsChanged)return;
    if(metaChanged){for(int i=0;i<SUMMON_MAX;i++){char key[32];int a=0;_snprintf(key,sizeof(key),"btw_s_a%d",i+1);global(key,&a);cache[i].active=a;if(!read_name(i,cache[i].name,sizeof(cache[i].name)))cache[i].name[0]=0;}}
    if(statsChanged){
        int fx=0;global("btw_p_hpfx",&fx);
        for(int i=0;i<SUMMON_MAX;i++){
            SummonSlot *p=cache+i;char key[32];
            _snprintf(key,sizeof(key),"btw_s_hpc%d",i+1);global(key,&p->hpc);
            _snprintf(key,sizeof(key),"btw_s_hpm%d",i+1);global(key,&p->hpm);
            p->hpb=p->hpx=0;
            if(fx){
                _snprintf(key,sizeof(key),"btw_s_hpb%d",i+1);global(key,&p->hpb);
                _snprintf(key,sizeof(key),"btw_s_hpx%d",i+1);global(key,&p->hpx);
                if(p->hpb<0||p->hpx<0||p->hpb>p->hpx||p->hpx>7999999)p->hpb=p->hpx=0;
            }
        }
    }
    lastMeta=meta;lastStats=stats;lastCount=count;
    for(int i=0;i<SUMMON_MAX;i++){if(i>=count)cache[i].active=0;apply_slot(i,&cache[i]);}
    widget_visible(root,count>0);
}

int BTWSummonHUD_Initialize(void){if(ready)return 1;if(failed)return 0;if(initializing)return 0;initializing=1;ready=init();initializing=0;if(!ready)failed=1;return ready;}
