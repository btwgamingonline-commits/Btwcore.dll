#ifndef BTW_DROP_GUI57_H
#define BTW_DROP_GUI57_H
/* Dedicated MyGUI root. Exact EXE + MyGUI identities are verified before
 * activation. The existing EXE BTWSkills_Load input callback routes clicks;
 * no new hooks, Windows exports, polling input or stock MessageBox are used. */
int BTWSkills_InventoryOpen57(void);
typedef struct { int left, top, width, height; } OblGuiRect57;
typedef struct { int x, y; } OblGuiPoint57;
static void *gOblGuiRoot57, *gOblGuiTitle57, *gOblGuiMessage57, *gOblGuiCount57;
static void *gOblGuiYes57, *gOblGuiCancel57;
static int gOblGuiVisible57, gOblGuiPressed57, gOblGuiModal57;
static int gOblGuiPhase57 = -1, gOblGuiAvailable57 = -2, gOblGuiQuantity57 = -2;
static int gOblGuiWidth57, gOblGuiHeight57;
static int gOblGuiKind78=-1;
static int gOblGuiRenderError64;
static DWORD gOblGuiThread57;
static uintptr_t gOblGuiLo57, gOblGuiHi57;
static void *(*og57_gui)(void), *(*og57_input)(void);
/* Borrow native ResourceLayout/WidgetInfo storage. No returned std::vector is
 * constructed across CRTs: native createWidget recursively reads the XML. */
typedef struct { const void *begin,*end,*capacity; } OblGuiVector63;
static void *(*og63_resources)(void), *(*og63_layouts)(void);
static unsigned char (*og63_load)(void *,const OblDropString *);
static void *(*og63_layout)(const void *,const OblDropString *,unsigned char);
static const OblGuiVector63 *(*og63_data)(const void *);
static void *(*og63_create)(void *,const void *,const OblDropString *,void *,unsigned char);
static void *(*og63_find)(void *,const OblDropString *);
static ULONGLONG gOblGuiRetry63;
static void (*og57_visible)(void *,unsigned char), (*og57_enabled)(void *,unsigned char);
static unsigned char (*og64_get_visible)(const void *), (*og64_get_inherited_visible)(const void *);
static float (*og64_get_alpha)(const void *);
static void *(*og64_get_layer)(const void *);
static void (*og57_coord)(void *,int,int,int,int), (*og57_font)(void *,int), (*og57_align)(void *,unsigned);
static void (*og57_ustring)(void *,const char *), (*og57_destroy_string)(void *), (*og57_caption)(void *,const void *);
static void (*og57_property)(void *,const OblDropString *,const OblDropString *);
static void (*og57_add_modal)(void *,void *), (*og57_remove_modal)(void *,void *), (*og57_destroy_widget)(void *,void *);
static int (*og57_view_width)(void *), (*og57_view_height)(void *), (*og57_left)(void *), (*og57_top)(void *);
static const OblGuiRect57 *(*og57_rect)(void *);
static const OblGuiPoint57 *(*og57_mouse)(void *);
static OblDropString og57_string(const char *p)
{
    OblDropString s; memset(&s,0,sizeof(s)); s.size = strlen(p);
    if (s.size < 16u) { memcpy(s.data.small,p,s.size+1u); s.capacity=15u; }
    else { s.data.heap=(char *)p; s.capacity=s.size; }
    return s;
}
static int og57_alive(void *p)
{
    if (!obl_drop_readable(p,8u)) return 0;
    uintptr_t vtable=(uintptr_t)*(void **)p;
    if (vtable>=gOblGuiLo57 && vtable<gOblGuiHi57) return 1;
    /* TES3MP 0.8.1 Gui::registerAllWidgets replaces MyGUI's TextBox/Button
     * factories with FontWrapper subclasses compiled into the EXE. The host
     * SHA is pinned before activation. Its primary vtables have Widget at
     * offset 0 (RTTI COL 8499b0/849610); do not trust arbitrary EXE vtables.
     * Source: components/widgets/widgets.cpp + box.hpp, TES3MP tag 0.8.1. */
    return gOblDropHost && (vtable==(uintptr_t)gOblDropHost+0x7e24b8u
        || vtable==(uintptr_t)gOblDropHost+0x7e22d0u);
}
static int og64_check_widget(void *p,const char *name)
{
    if (og57_alive(p)) return 1;
    if (gOblDropLog) {
        char message[192];
        _snprintf(message,sizeof(message),"DROP64 ERROR: layout widget %s missing or has an unrecognized native vtable; GUI not shown, item retained.",name);
        message[sizeof(message)-1u]=0;
        gOblDropLog(message);
    }
    return 0;
}
static int og64_view_ready(void)
{
    if (GetCurrentThreadId()!=gOblGuiThread57 || !gOblGuiVisible57 || !og57_alive(gOblGuiRoot57)) return 0;
    if (!og64_get_visible(gOblGuiRoot57) || !og64_get_inherited_visible(gOblGuiRoot57)
        || !(og64_get_alpha(gOblGuiRoot57)>0.001f)
        || !og64_get_layer((char *)gOblGuiRoot57+0x1e0u)) return 0;
    /* Native RTTI: ICroppedRectangle is Widget+8; LayerItem is +0x1e0.
     * Verify native geometry rather than assuming setCoord made it visible. */
    const OblGuiRect57 *rect=og57_rect((char *)gOblGuiRoot57+8);
    return rect && rect->width==460 && rect->height==226
        && gOblGuiWidth57>0 && gOblGuiHeight57>0
        && rect->left>=0 && rect->left<gOblGuiWidth57
        && rect->top>=0 && rect->top<gOblGuiHeight57;
}
static void og57_text(void *w,const char *p)
{
    if (!og57_alive(w)) return;
    uint64_t text[32]; memset(text,0,sizeof(text));
    og57_ustring(text,p); og57_caption(w,text); og57_destroy_string(text);
}
static void og57_no_input(void *w)
{
    OblDropString key=og57_string("NeedMouse"), no=og57_string("false"); og57_property(w,&key,&no);
    key=og57_string("NeedKey"); og57_property(w,&key,&no);
    key=og57_string("InheritsPick"); og57_property(w,&key,&no);
}
static void *og63_widget(const char *name){
    OblDropString key=og57_string(name);return og63_find(gOblGuiRoot57,&key);
}
static void og57_hide(void)
{
    if (gOblGuiModal57 && og57_alive(gOblGuiRoot57)) og57_remove_modal(og57_input(),gOblGuiRoot57);
    gOblGuiModal57=gOblGuiVisible57=gOblGuiPressed57=0;
    if (og57_alive(gOblGuiRoot57)) og57_visible(gOblGuiRoot57,0);
    gOblGuiPhase57=-1;
}
static int og57_create(void)
{
    if (og57_alive(gOblGuiRoot57)) return 1;
    ULONGLONG now=GetTickCount64();
    if(gOblGuiRetry63&&now<gOblGuiRetry63)return 0;
    gOblGuiRetry63=now+2000u;
    OblDropString file=og57_string("btw_drop_confirm.layout"),prefix=og57_string("");
    void *layout=og63_layout(og63_layouts(),&file,0);
    if(!layout){
        if(!og63_load(og63_resources(),&file)){
            if(gOblDropLog)gOblDropLog("DROP63 ERROR: resources/mygui/btw_drop_confirm.layout missing or invalid; item retained. Install the entire client folder.");
            return 0;
        }
        layout=og63_layout(og63_layouts(),&file,0);
    }
    if(!layout)return 0;
    const OblGuiVector63 *data=og63_data(layout);
    if(!obl_drop_readable(data,sizeof(*data))||!data->begin||(uintptr_t)data->begin>=(uintptr_t)data->end||(uintptr_t)data->end>(uintptr_t)data->capacity)return 0;
    gOblGuiRoot57=og63_create(layout,data->begin,&prefix,0,0);
    if (!og64_check_widget(gOblGuiRoot57,"BTWDropConfirm63")) { gOblGuiRoot57=0; return 0; }
    og57_visible(gOblGuiRoot57,0);
    gOblGuiTitle57=og63_widget("BTWDropTitle63");
    gOblGuiMessage57=og63_widget("BTWDropState63");
    gOblGuiCount57=og63_widget("BTWDropCount63");
    gOblGuiYes57=og63_widget("BTWDropConfirmButton63");
    gOblGuiCancel57=og63_widget("BTWDropCancelButton63");
    if (!og64_check_widget(gOblGuiTitle57,"BTWDropTitle63")||!og64_check_widget(gOblGuiMessage57,"BTWDropState63")
        ||!og64_check_widget(gOblGuiCount57,"BTWDropCount63")||!og64_check_widget(gOblGuiYes57,"BTWDropConfirmButton63")
        ||!og64_check_widget(gOblGuiCancel57,"BTWDropCancelButton63")) {
        og57_destroy_widget(og57_gui(),gOblGuiRoot57); gOblGuiRoot57=0; return 0;
    }
    void *labels[3]={gOblGuiTitle57,gOblGuiMessage57,gOblGuiCount57};
    for (unsigned i=0;i<3u;i++) { og57_no_input(labels[i]); og57_font(labels[i],i ? 16 : 20); og57_align(labels[i],10u); }
    og57_text(gOblGuiTitle57,"Выбросить предмет?");
    og57_text(gOblGuiYes57,"Подтвердить"); og57_text(gOblGuiCancel57,"Отмена");
    og57_visible(gOblGuiYes57,0); og57_enabled(gOblGuiYes57,0);
    gOblGuiWidth57=gOblGuiHeight57=0;gOblGuiRetry63=0;
    if(gOblDropLog)gOblDropLog("DROP63 GUI: btw_drop_confirm.layout loaded by native ResourceLayout on Popup; Confirm hidden until Lua count/applied/ready.");
    return 1;
}
static void og57_render(int phase,int available,int quantity)
{
    if (GetCurrentThreadId()!=gOblGuiThread57) return;
    if (!og57_create()) {
        gOblGuiVisible57=0;
        if (gOblGuiRenderError64!=1 && gOblDropLog) gOblDropLog("DROP64 ERROR: MyGUI creation failed; Confirm unavailable, new requests wait for visible GUI recovery.");
        gOblGuiRenderError64=1; return;
    }
    void *gui=og57_gui(); int width=og57_view_width(gui),height=og57_view_height(gui);
    if (width!=gOblGuiWidth57||height!=gOblGuiHeight57) {
        og57_coord(gOblGuiRoot57,width>460?(width-460)/2:0,height>226?(height-226)/2:0,460,226);
        gOblGuiWidth57=width; gOblGuiHeight57=height;
    }
    if (phase!=gOblGuiPhase57 || available!=gOblGuiAvailable57 || quantity!=gOblGuiQuantity57 || gOblGuiKind78!=gOblDropPending.destroy) {
        int destroy=gOblDropPending.destroy;
        og57_text(gOblGuiTitle57,destroy?"Уничтожить квестовый предмет?":"Выбросить предмет?");
        const char *stateText;
        if(destroy) stateText=phase==2 ? "Квестовый предмет будет уничтожен.\nВ мире он не появится." : phase==3 ? "Сохранение уничтожения предмета…" : phase==4 ? "Квестовый предмет будет уничтожен.\nОжидание связи с сервером…" : phase==5 ? "Квестовый предмет будет уничтожен.\nПрименение количества…" : phase==6 ? "Квестовый предмет будет уничтожен.\nОжидание готовности Lua…" : "Квестовый предмет будет уничтожен.\nСинхронизация количества…";
        else stateText=phase==2 ? "Количество проверено. Подтвердите выброс." : phase==3 ? "Сохранение выброса…" : phase==4 ? "Связь с сервером недоступна.\nПовторная отправка запроса…" : phase==5 ? "Количество получено из Lua.\nОжидание применения на клиенте…" : phase==6 ? "Количество применено.\nОжидание статуса готовности Lua…" : "Синхронизация количества…\nОжидание подтверждения сервера.";
        og57_text(gOblGuiMessage57,stateText);
        char count[192]; count[0]=0;
        if (available>=0) _snprintf(count,sizeof(count),destroy?"На сервере: %d\nБудет уничтожено: %d":"На сервере: %d\nБудет выброшено: %d",available,quantity);
        og57_text(gOblGuiCount57,count);
        og57_enabled(gOblGuiYes57,phase==2); og57_visible(gOblGuiYes57,phase==2);
        og57_enabled(gOblGuiCancel57,phase!=3); og57_visible(gOblGuiCancel57,phase!=3);
        gOblGuiPhase57=phase; gOblGuiAvailable57=available; gOblGuiQuantity57=quantity;gOblGuiKind78=destroy;
        gOblGuiPressed57=0; /* A press made while hidden never becomes Confirm. */
    }
    if (!gOblGuiVisible57 || !og64_view_ready()) {
        og57_enabled(gOblGuiRoot57,1);og57_visible(gOblGuiRoot57,1);
        if (!gOblGuiModal57) og57_add_modal(og57_input(),gOblGuiRoot57);
        gOblGuiVisible57=gOblGuiModal57=1;
    }
    if (!og64_view_ready()) {
        if (gOblGuiRenderError64!=2 && gOblDropLog) {
            char message[320]; const OblGuiRect57 *r=og57_rect((char *)gOblGuiRoot57+8);
            _snprintf(message,sizeof(message),"DROP64 ERROR: GUI readback visible=%u inherited=%u alphaVisible=%u layer=%u coord=%d,%d,%d,%d view=%d,%d; new requests wait for visible GUI.",
                (unsigned)og64_get_visible(gOblGuiRoot57),(unsigned)og64_get_inherited_visible(gOblGuiRoot57),
                og64_get_alpha(gOblGuiRoot57)>0.001f,og64_get_layer((char *)gOblGuiRoot57+0x1e0u)!=0,
                r?r->left:0,r?r->top:0,r?r->width:0,r?r->height:0,width,height);
            message[sizeof(message)-1u]=0;
            gOblDropLog(message);
        }
        og57_hide(); gOblGuiRenderError64=2; return;
    }
    if (gOblGuiRenderError64 && gOblDropLog) gOblDropLog("DROP64 GUI: native visible/inherited/alpha/layer/geometry readback recovered; request may proceed.");
    gOblGuiRenderError64=0;
}
static int og57_hit(void *w,int x,int y)
{
    if (!og57_alive(w)) return 0;
    void *crop=(char *)w+8; const OblGuiRect57 *rect=og57_rect(crop);
    int left=og57_left(crop),top=og57_top(crop);
    return rect && x>=left && y>=top && x-left<rect->width && y-top<rect->height;
}
/* Linked internally to the already existing EXE input entry point. */
int BTWOblivion_UIInput57(int eventCode)
{
    if (!gOblGuiVisible57||GetCurrentThreadId()!=gOblGuiThread57) return 0;
    if (eventCode==3) return 1; /* No state polling on mouse motion. */
    obl_drop_tick_forced(1);
    if (!gOblGuiVisible57) return 1;
    const OblGuiPoint57 *p=og57_mouse(og57_input()); if (!p) return 1;
    int hit=gOblDropPending.canConfirm&&og57_hit(gOblGuiYes57,p->x,p->y) ? 1 :
        (!gOblDropPending.submitted&&og57_hit(gOblGuiCancel57,p->x,p->y) ? 2 : 0);
    if (eventCode==2) gOblGuiPressed57=hit;
    else if (eventCode==1) {
        int pressed=gOblGuiPressed57;gOblGuiPressed57=0;
        if (pressed && pressed==hit) (void)obl_drop_answer(pressed==1);
    }
    return 1;
}
static int obl_drop_gui_prepare57(void)
{
    HMODULE gui=GetModuleHandleW(L"MyGUIEngine.dll"); if (!gui) return 0;
    static const BYTE expected[32]={0xf9,0x61,0xea,0x0c,0x48,0x3d,0x00,0xe6,0x69,0x79,0xd4,0xb0,0xbb,0x63,0x00,0x15,0x07,0xb7,0x58,0xe8,0x6b,0xff,0x17,0x34,0x64,0x4d,0x04,0xbb,0x88,0x8c,0xef,0xd7};
    if (!oblivion_check_module57(gui,expected)) return 0;
    gOblGuiLo57=(uintptr_t)gui;
    unsigned char *image=(unsigned char *)gui;unsigned pe=*(unsigned *)(image+0x3c);
    gOblGuiHi57=gOblGuiLo57+*(unsigned *)(image+pe+24+56);
#define OG57(var,name) do { *(FARPROC *)&var=GetProcAddress(gui,name);if (!var) return 0; } while(0)
    OG57(og57_gui,"?getInstance@Gui@MyGUI@@SAAEAV12@XZ");
    OG57(og57_input,"?getInstance@InputManager@MyGUI@@SAAEAV12@XZ");
    OG57(og63_resources,"?getInstance@ResourceManager@MyGUI@@SAAEAV12@XZ");
    OG57(og63_layouts,"?getInstance@LayoutManager@MyGUI@@SAAEAV12@XZ");
    OG57(og63_load,"?load@ResourceManager@MyGUI@@QEAA_NAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z");
    OG57(og63_layout,"?getByName@LayoutManager@MyGUI@@QEBAPEAVResourceLayout@2@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@_N@Z");
    OG57(og63_data,"?getLayoutData@ResourceLayout@MyGUI@@QEBAAEBV?$vector@UWidgetInfo@MyGUI@@V?$allocator@UWidgetInfo@MyGUI@@@std@@@std@@XZ");
    OG57(og63_create,"?createWidget@ResourceLayout@MyGUI@@QEAAPEAVWidget@2@AEBUWidgetInfo@2@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@PEAV32@_N@Z");
    OG57(og63_find,"?findWidget@Widget@MyGUI@@QEAAPEAV12@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z");
    OG57(og57_visible,"?setVisible@Widget@MyGUI@@UEAAX_N@Z"); OG57(og57_enabled,"?setEnabled@Widget@MyGUI@@UEAAX_N@Z");
    OG57(og64_get_visible,"?getVisible@Widget@MyGUI@@QEBA_NXZ");
    OG57(og64_get_inherited_visible,"?getInheritedVisible@Widget@MyGUI@@QEBA_NXZ");
    OG57(og64_get_alpha,"?getAlpha@Widget@MyGUI@@QEBAMXZ");
    OG57(og64_get_layer,"?getLayer@LayerItem@MyGUI@@QEBAPEAVILayer@2@XZ");
    OG57(og57_coord,"?setCoord@Widget@MyGUI@@QEAAXHHHH@Z"); OG57(og57_font,"?setFontHeight@TextBox@MyGUI@@UEAAXH@Z");
    OG57(og57_align,"?setTextAlign@TextBox@MyGUI@@UEAAXUAlign@2@@Z");
    OG57(og57_ustring,"??0UString@MyGUI@@QEAA@PEBD@Z"); OG57(og57_destroy_string,"??1UString@MyGUI@@QEAA@XZ");
    OG57(og57_caption,"?setCaption@TextBox@MyGUI@@UEAAXAEBVUString@2@@Z");
    OG57(og57_property,"?setProperty@Widget@MyGUI@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0@Z");
    OG57(og57_add_modal,"?addWidgetModal@InputManager@MyGUI@@QEAAXPEAVWidget@2@@Z"); OG57(og57_remove_modal,"?removeWidgetModal@InputManager@MyGUI@@QEAAXPEAVWidget@2@@Z");
    OG57(og57_destroy_widget,"?destroyWidget@Gui@MyGUI@@QEAAXPEAVWidget@2@@Z");
    OG57(og57_view_width,"?getViewWidth@?$MemberObsolete@VGui@MyGUI@@@MyGUI@@QEBAHXZ");
    OG57(og57_view_height,"?getViewHeight@?$MemberObsolete@VGui@MyGUI@@@MyGUI@@QEBAHXZ");
    OG57(og57_rect,"?getCoord@ICroppedRectangle@MyGUI@@QEBAAEBU?$TCoord@H@types@2@XZ");
    OG57(og57_left,"?getAbsoluteLeft@ICroppedRectangle@MyGUI@@QEBAHXZ"); OG57(og57_top,"?getAbsoluteTop@ICroppedRectangle@MyGUI@@QEBAHXZ");
    OG57(og57_mouse,"?getMousePosition@InputManager@MyGUI@@QEBAAEBU?$TPoint@H@types@2@XZ");
#undef OG57
    gOblGuiThread57=GetCurrentThreadId();gOblDropView=og57_render;gOblDropViewClose=og57_hide;gOblDropViewReady=og64_view_ready;
    gOblDropInventoryOpen=BTWSkills_InventoryOpen57;
    return 1;
}
static void obl_drop_gui_prewarm61(void){
 if(gOblGuiThread57==GetCurrentThreadId()&&gOblDropInventoryOpen&&gOblDropInventoryOpen()&&!og57_alive(gOblGuiRoot57))
  (void)og57_create();
}
static void obl_drop_gui_shutdown57(void)
{
    og57_hide();
    if (og57_alive(gOblGuiRoot57)) og57_destroy_widget(og57_gui(),gOblGuiRoot57);
    gOblGuiRoot57=gOblGuiYes57=gOblGuiCancel57=gOblGuiTitle57=gOblGuiMessage57=gOblGuiCount57=0;
    gOblDropView=0;gOblDropViewClose=0;gOblDropViewReady=0;gOblDropInventoryOpen=0;gOblGuiThread57=0;
}
#endif
