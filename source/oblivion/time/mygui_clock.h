#ifndef OBLIVION_TIME_GUI_H
#define OBLIVION_TIME_GUI_H
/* MyGUI export adapter for the supplied engine, not hard-coded GUI RVAs.
   openmw_hud.layout: HUD layer, HealthFrame under its _Main root.
   TextBox/SandText is the native HUD font/skin used by WeaponSpellName. */
static void *(*guiInstance)(void);
static void *(*guiFindChild)(void*,const OtString*);
static void *(*guiCreateChild)(void*,const OtString*,const OtString*,int,int,int,int,unsigned,const OtString*);
static void *(*guiFind)(void*,const OtString*,unsigned char);
static void *(*guiCreate)(void*,const OtString*,const OtString*,int,int,int,int,unsigned,const OtString*,const OtString*);
static void (*guiDestroy)(void*,void*),(*guiVisible)(void*,unsigned char),(*guiCoord)(void*,int,int,int,int),(*guiProperty)(void*,const OtString*,const OtString*);
static unsigned char (*guiGetVisible)(const void*);
static void *(*guiParent)(const void*);
static int (*guiLeft)(const void*),(*guiTop)(const void*),(*guiWidth)(const void*),(*guiCropHeight)(const void*),(*guiFontHeight)(const void*);
static void (*guiFont)(void*,const OtString*),(*guiHeight)(void*,int),(*guiAlign)(void*,unsigned),(*guiCaption)(void*,const void*);
static const OtString*(*guiGetFont)(const void*);
static void (*guiUString)(void*,const char*),(*guiUDestroy)(void*);
static uintptr_t guiLo,guiHi;
static int guiReady,hudEnabled=1,showSeconds=1,gap=2,fontSize=0,offsetX=0,offsetY=0;
static char lastCaption[16];
static int ot_widget(void*w){if(!ot_readable(w,8))return 0;uintptr_t p=(uintptr_t)*(void**)w;return (p>=guiLo&&p<guiHi)||(host&&(p==(uintptr_t)host+0x7e24b8u||p==(uintptr_t)host+0x7e22d0u));}
static unsigned hudState74;
static void ot_hud_state74(unsigned state,const char*text){if(hudState74!=state){hudState74=state;ot_log(text);}}
static void*ot_hud74(void){
 if(!host||!ot_readable(host+0x98a010,8))return 0;
 void*e=*(void**)(host+0x98a010);if(!ot_readable(e,32))return 0;
 void*w=*(void**)((char*)e+0x18);if(!ot_readable(w,0xf0)||*(void**)w!=host+0x7a44a0)return 0;
 void*h=*(void**)((char*)w+0xe8);
 if(!ot_readable(h,0x30)||*(void**)h!=host+0x7a9190||!ot_widget(*(void**)((char*)h+8)))return 0;
 return h;
}
static void *ot_find(const char*name){
 void*h=ot_hud74();
 if(h&&guiFindChild){
  const OtString*prefix=(const OtString*)((char*)h+0x10);
  if(prefix->size<=70&&prefix->capacity>=prefix->size){
   const char*text=prefix->capacity<16?prefix->data.small:prefix->data.heap;
   if(ot_readable(text,prefix->size+1)){
    char key[128];size_t len=strlen(name);
    if(prefix->size+len<sizeof(key)){
     memcpy(key,text,prefix->size);memcpy(key+prefix->size,name,len+1);
     OtString n=ot_borrowed(key);void*w=guiFindChild(*(void**)((char*)h+8),&n);if(w)return w;
    }
   }
  }
  OtString n=ot_borrowed(name);void*w=guiFindChild(*(void**)((char*)h+8),&n);if(w)return w;
 }
 if(strcmp(name,"BTWOblivionPcClock"))return 0;
 OtString n=ot_borrowed(name);return guiFind(guiInstance(),&n,0);
}
static int ot_visible(void*w){for(unsigned i=0;i<16&&w;i++){if(!ot_widget(w)||!guiGetVisible(w))return 0;w=guiParent(w);}return w==0;}
static void ot_property(void*w,const char*key,const char*value){OtString k=ot_borrowed(key),v=ot_borrowed(value);guiProperty(w,&k,&v);}
#define OT_GUI(fn,sym) do{FARPROC p=GetProcAddress(gui,sym);memcpy(&fn,&p,sizeof(fn));if(!fn){ot_log("REFUSED HUD: missing MyGUI export " sym);return 0;}}while(0)
static int ot_gui_init(void){
 HMODULE gui=GetModuleHandleW(L"MyGUIEngine.dll");if(!gui)return 0;
 static const unsigned char expected[32]={0xf9,0x61,0xea,0x0c,0x48,0x3d,0x00,0xe6,0x69,0x79,0xd4,0xb0,0xbb,0x63,0x00,0x15,0x07,0xb7,0x58,0xe8,0x6b,0xff,0x17,0x34,0x64,0x4d,0x04,0xbb,0x88,0x8c,0xef,0xd7};
 if(!ot_hash_module(gui,expected)){ot_log("REFUSED HUD: MyGUI SHA256 mismatch.");return 0;}
 unsigned char*b=gui;unsigned pe=*(unsigned*)(b+0x3c);guiLo=(uintptr_t)b;guiHi=guiLo+*(unsigned*)(b+pe+0x50);
 OT_GUI(guiInstance,"?getInstance@Gui@MyGUI@@SAAEAV12@XZ");
 OT_GUI(guiFind,"?findWidgetT@Gui@MyGUI@@QEAAPEAVWidget@2@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@_N@Z");
 OT_GUI(guiCreate,"?createWidgetT@Gui@MyGUI@@QEAAPEAVWidget@2@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0HHHHUAlign@2@00@Z");
 OT_GUI(guiFindChild,"?findWidget@Widget@MyGUI@@QEAAPEAV12@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z");
 OT_GUI(guiCreateChild,"?createWidgetT@Widget@MyGUI@@QEAAPEAV12@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0HHHHUAlign@2@0@Z");
 OT_GUI(guiDestroy,"?destroyWidget@Gui@MyGUI@@QEAAXPEAVWidget@2@@Z");
 OT_GUI(guiVisible,"?setVisible@Widget@MyGUI@@UEAAX_N@Z");OT_GUI(guiGetVisible,"?getVisible@Widget@MyGUI@@QEBA_NXZ");OT_GUI(guiParent,"?getParent@Widget@MyGUI@@QEBAPEAV12@XZ");
 OT_GUI(guiCoord,"?setCoord@Widget@MyGUI@@QEAAXHHHH@Z");OT_GUI(guiProperty,"?setProperty@Widget@MyGUI@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0@Z");
 OT_GUI(guiLeft,"?getAbsoluteLeft@ICroppedRectangle@MyGUI@@QEBAHXZ");OT_GUI(guiTop,"?getAbsoluteTop@ICroppedRectangle@MyGUI@@QEBAHXZ");OT_GUI(guiWidth,"?getWidth@ICroppedRectangle@MyGUI@@QEBAHXZ");
 OT_GUI(guiCropHeight,"?getHeight@ICroppedRectangle@MyGUI@@QEBAHXZ");
 OT_GUI(guiGetFont,"?getFontName@TextBox@MyGUI@@QEBAAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@XZ");OT_GUI(guiFont,"?setFontName@TextBox@MyGUI@@UEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z");
 OT_GUI(guiFontHeight,"?getFontHeight@TextBox@MyGUI@@UEBAHXZ");OT_GUI(guiHeight,"?setFontHeight@TextBox@MyGUI@@UEAAXH@Z");OT_GUI(guiAlign,"?setTextAlign@TextBox@MyGUI@@UEAAXUAlign@2@@Z");
 OT_GUI(guiCaption,"?setCaption@TextBox@MyGUI@@UEAAXAEBVUString@2@@Z");OT_GUI(guiUString,"??0UString@MyGUI@@QEAA@PEBD@Z");OT_GUI(guiUDestroy,"??1UString@MyGUI@@QEAA@XZ");
 guiReady=1;return 1;
}
static void ot_gui_tick(void){
 if(!guiReady){ot_hud_state74(1,"HUD WAIT: MyGUI adapter unavailable; timer detector continues.");return;}
 void*clock=ot_find("BTWOblivionPcClock"),*health=ot_find("HealthFrame");
 if(!hudEnabled){if(ot_widget(clock))guiVisible(clock,0);ot_hud_state74(2,"HUD DISABLED: OblivionClock.Visible=0; timer detector continues.");return;}
 if(!ot_widget(health)){if(ot_widget(clock))guiVisible(clock,0);ot_hud_state74(3,"HUD WAIT: native HealthFrame is not bound yet.");return;}
 if(!ot_visible(health)){if(ot_widget(clock))guiVisible(clock,0);ot_hud_state74(4,"HUD HIDDEN: native health HUD is hidden.");return;}
 if(clock&&!ot_widget(clock))return;
 if(!clock){OtString type=ot_borrowed("TextBox"),skin=ot_borrowed("SandText"),layer=ot_borrowed("HUD"),name=ot_borrowed("BTWOblivionPcClock");void*h=ot_hud74();void*root=h?*(void**)((char*)h+8):0;
 clock=root&&guiCreateChild?guiCreateChild(root,&type,&skin,0,0,90,24,0,&name):guiCreate(guiInstance(),&type,&skin,0,0,90,24,0,&layer,&name);
 if(!ot_widget(clock)){ot_hud_state74(5,"HUD WAIT: clock widget creation failed.");return;}ot_property(clock,"NeedMouse","false");ot_property(clock,"NeedKey","false");ot_property(clock,"InheritsPick","false");guiAlign(clock,2|8);lastCaption[0]=0;}
 void*sample=ot_find("WeaponSpellName");int height=fontSize?fontSize:16;
 if(ot_widget(sample)){const OtString*f=guiGetFont(sample);if(f&&f->size>0&&f->size<128)guiFont(clock,f);if(!fontSize){int h=guiFontHeight(sample);if(h>=10&&h<=48)height=h;}}
 guiHeight(clock,height);
 /* Reserve the entire name row even when the native label is hidden or
  * absent in a custom layout. A positive offset cannot invade that row. */
 int healthTop=guiTop((char*)health+8),nameTop=healthTop-28;
 if(ot_widget(sample)){int top=guiTop((char*)sample+8);if(top<nameTop)nameTop=top;}
 int safeBottom=nameTop-(gap>8?gap:8);
 int x=guiLeft((char*)health+8)+offsetX,y=safeBottom-height-4+(offsetY<0?offsetY:0);
 int width=guiWidth((char*)health+8);if(width<90)width=90;if(width>240)width=240;
 void*parent=guiParent(clock);if(ot_widget(parent)){x-=guiLeft((char*)parent+8);y-=guiTop((char*)parent+8);}
 if(y<0){guiVisible(clock,0);return;}
 guiCoord(clock,x,y,width,height+4);guiVisible(clock,1);
 ot_hud_state74(6,"HUD SHOWN: PC clock bound above native WeaponSpellName.");
 SYSTEMTIME time;GetLocalTime(&time);char text[16];if(showSeconds)_snprintf(text,sizeof(text),"%02u:%02u:%02u",time.wHour,time.wMinute,time.wSecond);else _snprintf(text,sizeof(text),"%02u:%02u",time.wHour,time.wMinute);
 if(strcmp(text,lastCaption)){unsigned char u[256] __attribute__((aligned(16)))={0};guiUString(u,text);guiCaption(clock,u);guiUDestroy(u);memcpy(lastCaption,text,strlen(text)+1);}
}
static void ot_gui_shutdown(void){if(guiReady){void*w=ot_find("BTWOblivionPcClock");if(ot_widget(w))guiDestroy(guiInstance(),w);}guiReady=0;hudState74=0;lastCaption[0]=0;}
#endif
