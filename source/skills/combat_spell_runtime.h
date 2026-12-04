#ifndef BTW_COMBAT_SPELL_RUNTIME_H
#define BTW_COMBAT_SPELL_RUNTIME_H
/* Two independent native-paid spell cycles. Shared native selection is scoped
   inside Core bridge; per-hand immutable IDs survive GUI changes during a cast. */
typedef struct {int phase,range;ULONGLONG retry;float speed;char spell[192];} CombatSpellHand;
static CombatSpellHand gSpellHands[2];
static char gSpellBindings[2][192];
static int (*gSpellBindingsRead)(char*,int,char*,int);
static int (*gSpellSelected)(char*,int),(*gSpellPrepare)(const void*,const char*,int*);
static int (*gSpellStart)(const void*,const char*),(*gSpellRelease)(const void*,const char*);
static float (*gSpellSpeed)(void);
static int gSpellBridgeReady;
/* Skills owns the SFC7 transport; Combat resolves this callback from the
   already-loaded unified Core. A zero callback keeps standalone Combat safe. */
extern void (*gSpellVisualNotify)(const void *,int,int,int,int);
static void combat_spell_resolve_visual_notify(void){
 if(gSpellVisualNotify)return;HMODULE core=GetModuleHandleW(L"BTWCore.dll");if(!core)return;
 FARPROC p=GetProcAddress(core,"BTWSkills_NotifyCastVisual");memcpy(&gSpellVisualNotify,&p,sizeof(gSpellVisualNotify));
}
static void combat_spell_notify(const void *actor,int hand,int range,float speed,int phase);
/* 1 while the left Spellforge assignment is allowed to run beside a native
   right-hand weapon. This is intentionally separate from hand-cycle mode 2,
   which belongs to physical left/right throwing. */
static int gSpellMixedMode;
static int combat_spell_active_mask(void){return (gSpellHands[0].phase?1:0)|(gSpellHands[1].phase?2:0);}
static int combat_spell_available(void){return gSpellBridgeReady;}
static void combat_spell_resolve(void){
 if(gSpellBridgeReady)return;
 HMODULE core=GetModuleHandleW(L"BTWCore.dll");if(!core)return;
 int (*ready)(void)=(int(*)(void))GetProcAddress(core,"BTWCombatSpell_Ready");
 if(!ready||!ready())return;
 gSpellBindingsRead=(int(*)(char*,int,char*,int))GetProcAddress(core,"BTWCombatSpell_GetBindings");
 gSpellSelected=(int(*)(char*,int))GetProcAddress(core,"BTWCombatSpell_GetSelected");
 gSpellPrepare=(int(*)(const void*,const char*,int*))GetProcAddress(core,"BTWCombatSpell_Prepare");
 gSpellStart=(int(*)(const void*,const char*))GetProcAddress(core,"BTWCombatSpell_Start");
 gSpellRelease=(int(*)(const void*,const char*))GetProcAddress(core,"BTWCombatSpell_Release");
 gSpellSpeed=(float(*)(void))GetProcAddress(core,"BTWCombatSpell_Speed");
 /* Exact native hit-state gate: CC+ec None=0, Block=0x36. */
 static const unsigned char gate[]={0x41,0x8b,0x86,0xec,0x00,0x00,0x00,0x85,0xc0};
 gSpellBridgeReady=gSpellBindingsRead&&gSpellSelected&&gSpellPrepare&&gSpellStart&&gSpellRelease&&gSpellSpeed&&
  readable(gHost+0x46514c,sizeof(gate))&&!memcmp(gHost+0x46514c,gate,sizeof(gate));
}
static void spell_group(NativeString *s,int h){ns_make_sso(s,h?"cbcastleft":"cbcastright");}
static void combat_spell_cancel(void *cc,int clear){
 for(int h=0;h<2;h++){
  if(gSpellHands[h].phase){
   if(cc)combat_spell_notify((const void*)((char*)cc+CC_PTR_OFF),h,gSpellHands[h].range,gSpellHands[h].speed,3);
   if(cc){NativeString group;spell_group(&group,h);((AnimDisableFn)(gHost+0x4d3f0))(*(void**)((char*)cc+CC_ANIM_OFF),&group);}
  }
  memset(&gSpellHands[h],0,sizeof(gSpellHands[h]));
 }
 gSpellMixedMode=0;
 gMixedSpellHeld=0;
 if(clear)memset(gSpellBindings,0,sizeof(gSpellBindings));
}
static int combat_spell_refresh_bindings(void){
 if(!gSpellBindingsRead||!gSpellBindingsRead(gSpellBindings[0],192,gSpellBindings[1],192)){
  memset(gSpellBindings,0,sizeof(gSpellBindings));return 0;
 }
 return 1;
}
/* The left Spellforge assignment may coexist with a right native weapon.
   Do not allow a physical left item into this path: it owns RMB and its
   attachment/release semantics must remain exclusive. */
static int combat_spell_left_ready(void *player){
 combat_spell_resolve();
 if(!gEnableMixedSpell||!gSpellBridgeReady||!player||player_draws_spell(player))return 0;
 PtrABI pp,right,left;void *inv=player_inventory(player,&pp);
 if(!inv||ptr_draw_state(&pp)!=1||slot_ptr(inv,SLOT_LEFT,&left))return 0;
 short rt=-1;
 if(!slot_ptr(inv,SLOT_RIGHT,&right)||!weapon_info(&right,&rt,0))return 0;
 if(!is_onehand(rt)&&!is_twohand(rt)&&!eligible_thrown_ptr(&right))return 0;
 if(is_twohand(rt)&&!gEnableMixedTwoHand)return 0;
 return combat_spell_refresh_bindings()&&gSpellBindings[1][0]!=0;
}
static int combat_spell_mode(void){
 combat_spell_resolve();
 combat_spell_resolve_visual_notify();
 gSpellMixedMode=0;
 if(!gSpellBridgeReady||!gEnableOffhand||!gLocalPlayer)return 0;
 int mixed=combat_spell_left_ready(gLocalPlayer);
 if(!mixed&&!player_draws_spell(gLocalPlayer))return 0;
 /* Hydrate only authoritative, learned Spellforge assignments. No stale chat
    bindings after class change, reset or reconnect. Active casts are snapshots. */
 if(!combat_spell_refresh_bindings())return 0;
 gSpellMixedMode=mixed;
 if(gSpellHands[0].phase||gSpellHands[1].phase||gSpellBindings[0][0]||gSpellBindings[1][0])return 1;
 char selected[192];return gSpellSelected(selected,sizeof(selected));
}
static int spell_segment(void *anim,int h,int follow){
 static const char *ranges[]={"self","touch","target"};
 CombatSpellHand *s=&gSpellHands[h];NativeString group,start,stop;char a[24],b[24];
 spell_group(&group,h);_snprintf(a,sizeof(a),"%s %s",ranges[s->range],follow?"release":"start");
 _snprintf(b,sizeof(b),"%s %s",ranges[s->range],follow?"stop":"release");
 ns_make_sso(&start,a);ns_make_sso(&stop,b);
 int priority[4]={1,7,h?8:0,h?0:8};
 /* Native Priority_WeaponLowerBody=1 preserves locomotion (5), jump (4),
    swim (3), sneak (2). Torso=Weapon(7); authored body follows either active
    hand while each clavicle/arm remains independently clocked. */
 /* Distinct vectors avoid Animation::play erasing the other hand. */
 ((AnimDisableFn)(gHost+0x4d3f0))(anim,&group);
 /* FP clips contain only the selected arm.  Do not include the torso mask in
    first person: the camera inherits Spine roll and turns every left cast
    into a full-screen Z rotation.  Third person retains the authored torso
    sway for the same stance family as melee and throw. */
 int firstPerson=*(unsigned *)((char *)anim+0x4c8)!=0;
 gAnimPlayOriginal(anim,&group,priority,firstPerson?(h?4:8):(h?6:10),0,s->speed,&start,&stop,0.f,0,0);
 return gAnimGetInfoOriginal(anim,&group,0,0)!=0;
}
/* Kept beside the production update body so portable cycle tests can compile
   the exact notification call site without Windows/Core dependencies. */
void (*gSpellVisualNotify)(const void *,int,int,int,int)=0;
static void combat_spell_notify(const void *actor,int hand,int range,float speed,int phase){
 if(gSpellVisualNotify)gSpellVisualNotify(actor,hand,range,(int)(speed*100.f+.5f),phase);
}
static void combat_spell_update(void *cc,int enabled){
 int st=*(int*)((char*)cc+CC_UPPER_STATE_OFF),hit=*(int*)((char*)cc+0xec);
 int mixed=gSpellMixedMode;
 if(!enabled||!combat_gameplay_input()||(mixed?(st<3||st>8):(st!=3))||(hit!=0&&hit!=0x36)){combat_spell_cancel(cc,0);return;}
 void *anim=*(void**)((char*)cc+CC_ANIM_OFF);PtrABI *actor=(PtrABI*)((char*)cc+CC_PTR_OFF);
 ULONGLONG now=GetTickCount64();
 /* In mixed mode only the left assignment is a spell.  LMB remains entirely
    native and therefore cannot spend the selected spell or fire it on hit. */
 unsigned held=mixed?(gMixedSpellHeld?2u:0u):((gPrimaryAttack?1u:0u)|(gSecondaryAttack?2u:0u));
 for(int h=0;h<2;h++){
  if(mixed&&h==0)continue;
  CombatSpellHand *s=&gSpellHands[h];NativeString group;spell_group(&group,h);
  if(s->phase){
   if(s->phase==1&&now<s->retry)continue;
   float complete=0.f;
   if(!gAnimGetInfoOriginal(anim,&group,&complete,0)){
   combat_spell_notify(actor,h,s->range,s->speed,3);s->phase=0;s->retry=now+500;log_line("CAST CANCEL: independent arm animation was removed.");continue;
   }
   if(complete>=1.f){
    if(s->phase==1){
     /* -1 means no local event yet. 0 means local event done/send pending.
        Never retry a performed cast, even if its packet could not be sent. */
     int result=gSpellRelease(actor,s->spell);if(result<0){s->retry=now+100;continue;}
     combat_spell_notify(actor,h,s->range,s->speed,2);
     s->phase=2;if(!spell_segment(anim,h,1)){s->phase=0;s->retry=now+500;}
    }else{((AnimDisableFn)(gHost+0x4d3f0))(anim,&group);s->phase=0;}
   }
   continue;
  }
  if(!(held&(1u<<h))||now<s->retry)continue;
  char id[192]={0};
  if(gSpellBindings[h][0])memcpy(id,gSpellBindings[h],sizeof(id));
  else if(!gSpellSelected(id,sizeof(id)))continue;
  if(!gSpellPrepare(actor,id,&s->range)){s->retry=now+500;continue;}
  memcpy(s->spell,id,sizeof(s->spell));s->speed=gSpellSpeed();
  if(!(s->speed>=.1f&&s->speed<=10.f))s->speed=1.f;
  /* Verify KF before charging mana. No frame advances between this and Start. */
  if(!spell_segment(anim,h,0)){s->retry=now+1000;log_line("CAST REFUSED: cbcastleft/cbcastright KF missing; install RC12.17 animations.");continue;}
  if(!gSpellStart(actor,s->spell)){
   ((AnimDisableFn)(gHost+0x4d3f0))(anim,&group);s->retry=now+500;continue;
  }
  s->phase=1;s->retry=0;combat_spell_notify(actor,h,s->range,s->speed,1);
 }
}
/* Assignments are selected in Spellforge and persisted by the server. */
#endif
