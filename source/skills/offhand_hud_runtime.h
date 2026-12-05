#ifndef BTW_OFFHAND_HUD_RUNTIME_H
#define BTW_OFFHAND_HUD_RUNTIME_H
/* One XML-owned HUD slot. Poll read-only game state at5Hz; mutate widgets only
 * when the displayed state changes. No fallback windows, per-frame textures,
 * input hooks or network requests. Exact EXE/MyGUI are validated by Skills. */
extern int BTWCombat_GetOffhandState71(const void*,void*,int*,int*,int*,void**);
extern void BTWCore_Log(const char*);
#ifndef SF_HUD71_NATIVE
#define SF_HUD71_NATIVE(T,R) ((T)(host+(R)))
#endif
static void *(*sfHudFindChild)(void*,const NativeString*);
typedef struct {
 void *manager,*hud,*root,*box,*image,*magic,*weapon,*chance;
 int mode,value,health,maximum,condition;void *record;SfPtr item;
 char spell[192],failedSpell[192];void*failedRecord;ULONGLONG failedAt;
} SfOffhandHUD;
static SfOffhandHUD sfHud;
static ULONGLONG sfHudPollAt,sfHudBindRetry;
static void *sfHudWorld71,*sfHudManager71,*sfHudWarnRoot71;
static void sf_hud_initialize(HMODULE gui){
 FARPROC fn=GetProcAddress(gui,"?findWidget@Widget@MyGUI@@QEAAPEAV12@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z");
 memcpy(&sfHudFindChild,&fn,sizeof(fn));
}
static int sf_hud_widget71(void*w){
 if(!w||!readable(w,8))return 0;uintptr_t v=(uintptr_t)*(void**)w;
 return gui_ptr((void*)v)||(host&&(v==(uintptr_t)host+0x7e24b8u||v==(uintptr_t)host+0x7e22d0u));
}
static int sf_hud_abi(void){
 static int state;if(state)return state>0;
 struct Check {unsigned rva;const char *bytes;unsigned n;};
 static const struct Check checks[]={
  {0x3bf8d0u,"\x48\x89\x5c\x24\x08\x48\x89\x6c\x24\x10\x48\x89\x74\x24\x18",15},
  {0x1adeb0u,"\x48\x89\x5c\x24\x18\x55\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57",16},
  {0x1ae620u,"\x48\x89\x5c\x24\x18\x48\x89\x74\x24\x20\x57\x48\x83\xec\x60",15},
  {0x26a200u,"\x48\x8d\x41\x28\xc3",5},
  {0x2da78bu,"\x4c\x8b\x01\x49\x8b\x40\x08\x49\x8b\xc8",10},
  {0xdea60u,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x30",10},
  {0xe7551u,"\x48\x8b\x8f\xe8\x00\x00\x00\xe8",8},
  {0x447e10u,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20",10},
  {0x341290u,"\x48\x83\xec\x28\x48\x8b\xca",7}
 };
 state=-1;
 for(unsigned i=0;i<sizeof(checks)/sizeof(checks[0]);++i)
  if(!readable(host+checks[i].rva,checks[i].n)||memcmp(host+checks[i].rva,checks[i].bytes,checks[i].n))return 0;
 state=1;return 1;
}
static int sf_hud_spell_chance(const SfPtr *actor,const char *id){
 if(!sf_hud_abi()||!cb_spell_record(actor,id,0,0))return -1;
 NativeString key=borrowed(id);
 /* Same defaults as native MechanicsManager: cap=true, checkMagicka=true.
    This is the probability getter, NOT MechanicsHelper's random cast roll. */
 float value=SF_HUD71_NATIVE(float(*)(const NativeString*,const SfPtr*,int*,unsigned char,unsigned char),0x3bf8d0u)(&key,actor,0,1,1);
 if(!(value>=0.f))value=0.f;if(value>100.f)value=100.f;return (int)value;
}
/* Store<MagicEffect>::find's verified map layout, searched with bounds and
   readability checks instead of its throwing missing-record branch. */
static void *sf_hud_effect(int id){
 void *world=current_world();if(!world||!sf_hud_abi()||id<0||id>32767)return 0;
 void *store=SF_HUD71_NATIVE(void*(*)(void*),0x26a200u)(world);
 void *map=store?(char*)store+0x9b0:0;if(!readable(map,8))return 0;
 void *head=*(void**)map;if(!readable(head,0x20))return 0;
 void *node=*(void**)((char*)head+8);
 for(unsigned n=0;n<128&&node&&node!=head;n++){
  if(!readable(node,0x28)||*((unsigned char*)node+0x19))return 0;
  int key=*(int*)((char*)node+0x20);
  if(key==id)return (char*)node+0x28;
  node=*(void**)((char*)node+(id<key?0:0x10));
 }
 return 0;
}
static int sf_hud_spell_icon(void *widget,void *record,void *wm){
 if(!readable(record,0x68)||!readable(wm,8))return 0;
 const SfEffectList *fx=(const SfEffectList*)((char*)record+0x50);
 if(!readable(fx->begin,sizeof(SfEnam)))return 0;
 void *effect=sf_hud_effect(fx->begin[0].effectId);
 if(!readable(effect,0x68))return 0;
 const char *icon=sf_native_string_data((const NativeString*)((char*)effect+0x48));
 if(!icon||!icon[0]||strlen(icon)>500)return 0;
 char path[512];size_t cut=0,len=strlen(icon);
 for(size_t i=0;i<len;i++)if(icon[i]=='\\'||icon[i]=='/')cut=i+1;
 memcpy(path,icon,cut);path[cut]='b';path[cut+1]='_';memcpy(path+cut+2,icon+cut,len-cut+1);
 NativeString input=borrowed(path),corrected={0};corrected.capacity=15;
 SF_HUD71_NATIVE(void*(*)(void*,NativeString*,const NativeString*),0xdea60u)(wm,&corrected,&input);
 const char*resolved=sf_native_string_data(&corrected);int ok=resolved&&resolved[0];
 if(ok)SF_HUD71_NATIVE(void(*)(void*,const NativeString*),0x1ae620u)(widget,&corrected);
 SF_HUD71_NATIVE(void(*)(NativeString*),SF_NATIVE_STRING_DTOR_RVA)(&corrected);return ok;
}
static void *sf_hud_find(void *hud,const char *name){
 const char*prefix=sf_native_string_data((const NativeString*)((char*)hud+0x10));
 void*root=*(void**)((char*)hud+8);if(!sfHudFindChild||!prefix||strlen(prefix)>70||!sf_hud_widget71(root))return 0;
 char full[128];_snprintf(full,sizeof(full),"%s%s",prefix,name);NativeString key=borrowed(full);
 void*w=sfHudFindChild(root,&key);if(!w&&prefix[0]){key=borrowed(name);w=sfHudFindChild(root,&key);}return w;
}
static int sf_hud_image_alive(void*w){return readable(w,8)&&*(void**)w==host+0x7af568u;}
static int sf_hud_under71(void*w,void*parent){
 for(unsigned n=0;n<8&&w;n++){
  if(w==parent)return 1;if(!sf_hud_widget71(w)&&!sf_hud_image_alive(w))return 0;
  w=widget_parent(w);
 }return 0;
}
static int sf_hud_complete(void){
 return sf_hud_widget71(sfHud.root)&&sf_hud_widget71(sfHud.box)&&sf_hud_image_alive(sfHud.image)&&
  sf_hud_widget71(sfHud.magic)&&sf_hud_widget71(sfHud.weapon)&&sf_hud_widget71(sfHud.chance)&&
  widget_parent(sfHud.box)==sfHud.root&&sf_hud_under71(sfHud.image,sfHud.box)&&
  widget_parent(sfHud.magic)==sfHud.box&&widget_parent(sfHud.weapon)==sfHud.box&&widget_parent(sfHud.chance)==sfHud.box;
}
static int sf_hud_bind(void*wm){
 void*h=readable((char*)wm+0xe8,8)?*(void**)((char*)wm+0xe8):0;
 if(!readable(h,0x68)||*(void**)h!=host+0x7a9190u)return 0;
 void*root=*(void**)((char*)h+8);if(!sf_hud_widget71(root))return 0;
 if(sfHud.manager==wm&&sfHud.hud==h&&sfHud.root==root&&sf_hud_complete())return 1;
 ULONGLONG now=GetTickCount64();if(sfHud.hud==h&&sfHud.root==root&&now<sfHudBindRetry)return 0;
 sfHudBindRetry=now+1000;
 memset(&sfHud,0,sizeof(sfHud));sfHud.mode=sfHud.value=sfHud.health=sfHud.maximum=-1;
 sfHud.manager=wm;sfHud.hud=h;sfHud.root=root;
 sfHud.box=sf_hud_find(h,"OffhandSpellBox");sfHud.image=sf_hud_find(h,"OffhandSpellImage");
 sfHud.magic=sf_hud_find(h,"OffhandSpellStatus");sfHud.weapon=sf_hud_find(h,"OffhandWeaponStatus");sfHud.chance=sf_hud_find(h,"OffhandSpellChance");
 if(!sf_hud_complete()){
  if(sfHudWarnRoot71!=root){sfHudWarnRoot71=root;BTWCore_Log("HUD71: missing/unsupported offhand widgets; install resources/mygui/openmw_hud.layout from this build.");}
  return 0;
 }
 progress_range(sfHud.magic,100);sfHudWarnRoot71=0;return 1;
}
static void sf_hud_reset(void){
 memset(&sfHud,0,sizeof(sfHud));sfHudPollAt=sfHudBindRetry=0;sfHudWarnRoot71=0;
}
static void sf_hud_hide71(void){
 if(sfHud.mode>0&&sfHud.manager==manager()&&sf_hud_complete())widget_visible(sfHud.box,0);
}
static void sf_hud_left_binding(char*right,int rc,char*left,int lc){
 right[0]=left[0]=0;if(currentClass<1||currentClass>CLASS_COUNT)return;
 int n=sf_weaving_node(currentClass-1);
 if(!sfServerReady||!sfHandEnabled||n<0||n>=SKILL_COUNT||levels[currentClass-1][n]<5)return;
 sf_copy_text(right,(size_t)rc,sfHandRight);sf_copy_text(left,(size_t)lc,sfHandLeft);
}
static int sf_hud_percent71(int value,int maximum){
 if(maximum<=0)return 0;long long p=(long long)value*100/maximum;return p<0?0:p>100?100:(int)p;
}
static void sf_hud_poll(void*wm){
 if(!sfHudFindChild||!sf_hud_abi()||!sf_hud_bind(wm))return;
 SfPtr actor={0},item={0};int health=0,maximum=0,draw=0,kind=-1,mode=0,value=0;void*record=0,*itemRecord=0;
 char right[192]={0},left[192]={0};
 if(sf_world_player_ptr(&actor)){
  kind=BTWCombat_GetOffhandState71(&actor,&item,&health,&maximum,&draw,&itemRecord);
  sf_hud_left_binding(right,sizeof(right),left,sizeof(left));
  if(left[0])record=cb_spell_record(&actor,left,0,0);
  /* Match Combat: a physical left item owns weapon-mode RMB. In spell-ready
     mode the valid weaving assignment is active instead. Shield/light alone
     must not masquerade as a left weapon or an available mixed-hand spell. */
  if(record&&(draw==2||kind==0))mode=1;else if(kind==1)mode=2;
  if(mode==1){value=sf_hud_spell_chance(&actor,left);if(value<0)mode=0;}
  if(mode==2)value=sf_hud_percent71(health,maximum);
 }
 int changed=mode!=sfHud.mode;
 if(mode==1&&(changed||strcmp(left,sfHud.spell)||sfHud.record!=record)){
  ULONGLONG now=GetTickCount64();
  if(sfHud.failedRecord==record&&!strcmp(left,sfHud.failedSpell)&&now-sfHud.failedAt<2000)mode=0;
  else if(!sf_hud_spell_icon(sfHud.image,record,wm)){
   sf_copy_text(sfHud.failedSpell,sizeof(sfHud.failedSpell),left);sfHud.failedRecord=record;sfHud.failedAt=now;mode=0;
  }else{sf_copy_text(sfHud.spell,sizeof(sfHud.spell),left);sfHud.failedSpell[0]=0;sfHud.failedRecord=0;}
 }else if(mode==2&&(changed||sfHud.record!=itemRecord||sfHud.item.mRef!=item.mRef||sfHud.item.mCell!=item.mCell||sfHud.item.mContainerStore!=item.mContainerStore)){
  SF_HUD71_NATIVE(void(*)(void*,const SfPtr*,int),0x1adeb0u)(sfHud.image,&item,0);
 }
 changed=mode!=sfHud.mode;int condition=mode==2&&maximum>0;
 if(changed){widget_visible(sfHud.box,mode!=0);widget_visible(sfHud.magic,mode==1);}
 if(changed||condition!=sfHud.condition)widget_visible(sfHud.weapon,condition);
 if(changed||condition!=sfHud.condition)widget_visible(sfHud.chance,mode==1||condition);
 if(mode==1&&(changed||value!=sfHud.value))progress_pos(sfHud.magic,(unsigned)(value<0?0:value));
 if(condition){
  if(changed||maximum!=sfHud.maximum)progress_range(sfHud.weapon,(unsigned)maximum);
  if(changed||health!=sfHud.health||maximum!=sfHud.maximum)progress_pos(sfHud.weapon,(unsigned)(health<0?0:health>maximum?maximum:health));
 }
 if((mode==1||condition)&&(changed||value!=sfHud.value)){
  char text[16];_snprintf(text,sizeof(text),"%d%%",value<0?0:value);caption(sfHud.chance,text);
 }
 sfHud.mode=mode;sfHud.value=value;sfHud.health=health;sfHud.maximum=maximum;sfHud.condition=condition;
 sfHud.item=item;sfHud.record=mode==1?record:itemRecord;if(mode!=1)sfHud.spell[0]=0;
}
/* The existing native GUI frame bridge calls this AFTER its original frame.
 * It is independent of whether the Skills pane was ever opened. */
void BTWSkills_HUDTick71(void){
 if(!host||!enabled||!BTWCore_IsReady()||(uiThread&&uiThread!=GetCurrentThreadId()))return;
 ULONGLONG now=GetTickCount64();if(sfHudPollAt&&now>=sfHudPollAt&&now-sfHudPollAt<200)return;sfHudPollAt=now;
 if(!uiThread)uiThread=GetCurrentThreadId();void*w=current_world(),*wm=manager();
 if(!w||!wm){if(sfHudWorld71||sfHudManager71){sf_hud_hide71();sf_hud_reset();}sfHudWorld71=sfHudManager71=0;return;}
 if((sfHudWorld71&&sfHudWorld71!=w)||(sfHudManager71&&sfHudManager71!=wm)){sf_hud_hide71();sf_hud_reset();sfHudPollAt=now;}
 sfHudWorld71=w;sfHudManager71=wm;
 poll_state();sf_poll_state();sf_hud_poll(wm);
#ifdef BTW_CORE_PRIVATE
 sf_adrenaline_draw44();
#endif
}
void BTWSkills_HUDShutdown71(void){sf_hud_reset();sfHudWorld71=sfHudManager71=0;}
#endif
