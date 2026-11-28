#include "../integration/module_api.h"
#ifndef BTW_COMBAT_SPELL_BRIDGE_H
#define BTW_COMBAT_SPELL_BRIDGE_H
/* TES3MP 0.8.1, shipped EXE SHA256 e7b08f49d0e3c37820120df5ae252f7f5114cbcafdf76d1a4771c72d042f5977.
   Native callsite evidence: controller 4652b6 GUI selected getter vslot230,
   4652d0 Spells setter; WindowManager vslot 0x230 getter / selected setter
   vslot 0x238;
   startSpellCast2730a0 class slot30/stats gettere0450;
   hasSpell36d1c0 resolves ESM pointer via36b350 and searches learned map;
   World::castSpell25fdf0; resetCast411b40 called at4655bf.
   Included by BTWSkills_native.c AFTER the native Spellforge hook definitions. */
static int cb_spell_busy;
static int cb_spell_abi(void){ static const unsigned char sig0[]={0x48,0x8d,0x81,0x98,0x00,0x00,0x00,0xc3};
 static const unsigned char sig1[]={0x40,0x53,0x48,0x83,0xec,0x30,0x48,0x8b,0xda,0x48,0x8d,0x51,0x20,0x48,0x8b,0xcb};
 static const unsigned char sig2[]={0x40,0x53,0x48,0x83,0xec,0x30,0x48,0x8b,0xd9,0x66,0xc7,0x81};
 static const unsigned char sig3[]={0x4c,0x8b,0xdc,0x53,0x55,0x41,0x57,0x48,0x83,0xec,0x70,0x48};
 static const unsigned char sig4[]={0x4c,0x8b,0x81,0x30,0x02,0x00,0x00};
 static const unsigned char sig5[]={0xe8,0x7f,0xe1,0xff,0xff};
 static const unsigned char sig6[]={0x48,0x8b,0x05,0x49,0x18,0x5c,0x00,0xc3,0xcc,0xcc};
 static const unsigned char sig7[]={0x48,0x8b,0x41,0x18,0xc3};
 static const unsigned char playerSig[]={0x48,0x8b,0x81,0x38,0x02,0x00,0x00,0x48,0x89,0x42,0x08};
 static const unsigned char soundSig[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57,0x48,0x83,0xec,0x20,0x41};
 if(!host||!readable(host+0x397de0,sizeof(soundSig))||memcmp(host+0x397de0,soundSig,sizeof(soundSig)))return 0;
 static const unsigned char breakSlot[]={0x4c,0x8b,0x81,0x08,0x06,0x00,0x00};
 if(!host||!readable(host+0x465174,sizeof(breakSlot))||memcmp(host+0x465174,breakSlot,sizeof(breakSlot)))return 0;
 if(!readable(host+0x29ef50,sizeof(playerSig))||memcmp(host+0x29ef50,playerSig,sizeof(playerSig)))return 0;
 if(!readable(host+0xe0450,sizeof(sig0))||memcmp(host+0xe0450,sig0,sizeof(sig0)))return 0;
 if(!readable(host+0x1e4860,sizeof(sig1))||memcmp(host+0x1e4860,sig1,sizeof(sig1)))return 0;
 if(!readable(host+0x411b40,sizeof(sig2))||memcmp(host+0x411b40,sig2,sizeof(sig2)))return 0;
 if(!readable(host+0x2f55b0,sizeof(sig3))||memcmp(host+0x2f55b0,sig3,sizeof(sig3)))return 0;
 if(!readable(host+0x4652a5,sizeof(sig4))||memcmp(host+0x4652a5,sig4,sizeof(sig4)))return 0;
 if(!readable(host+0x36d1cc,sizeof(sig5))||memcmp(host+0x36d1cc,sig5,sizeof(sig5)))return 0;
 if(!readable(host+0x3c87c0,sizeof(sig6))||memcmp(host+0x3c87c0,sig6,sizeof(sig6)))return 0;
 if(!readable(host+0x11eeb0,sizeof(sig7))||memcmp(host+0x11eeb0,sig7,sizeof(sig7)))return 0;
 static const unsigned char castSig[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x20,0x55,0x56,0x57};
 static const unsigned char setter[]={0x48,0x83,0xc1,0x20,0x48,0x3b,0xca};
 static const unsigned char has[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9};
 return host&&readable(host+0x36d1c0,sizeof(has))&&!memcmp(host+0x36d1c0,has,sizeof(has))&&!memcmp(host+0x36ef10,setter,sizeof(setter))&&!memcmp(host+0x25fdf0,castSig,sizeof(castSig));
}
/* OpenMW/TES3MP keeps the selected spell in two places: CreatureStats::Spells
   drives casting, while WindowManager owns the HUD/title state.  vslot 0x230
   is the verified getter used by the shipped controller; the TES3MP 0.8.1
   vslot 0x238 setter receives the spell string AND its integer chance. The native
   mechanics tick recomputes the success chance for the stock HUD.  Validate
   the table entry at runtime so a different executable fails closed. */
static int cb_spell_window_selection(void *wm,const NativeString *key){
 if(!wm||!key||!readable(wm,0x270))return 0;void **vt=*(void ***)wm;if(!vt||!readable(vt,0x270))return 0;
 void *fn=vt[(key->size?0x238:0x268)/sizeof(void*)];if(!fn)return 0;MEMORY_BASIC_INFORMATION mi;
 if(!VirtualQuery(fn,&mi,sizeof(mi))||mi.State!=MEM_COMMIT||(mi.Protect&(PAGE_NOACCESS|PAGE_GUARD))||!(mi.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY)))return 0;
 if(!key->size){((void(*)(void*))fn)(wm);return 1;}
 SfPtr actor={0};const char *id=sf_native_string_data(key);
 if(!id||!sf_world_player_ptr(&actor))return 0;
 int chance=sf_hud_spell_chance(&actor,id);if(chance<0)return 0;
 ((void(*)(void*,const NativeString*,int))fn)(wm,key,chance);return 1;
}
static void *cb_spell_stats(const void *actor){
 if(!actor||!readable(actor,sizeof(SfPtr))||!((SfPtr*)actor)->mRef)return 0;
 void *lp=sf_local_player(),*cast=((void *(*)(const void*))(host+0x40fb20))(actor);
 if(!lp||cast!=(char*)lp+SF_LOCAL_CAST_OFFSET)return 0;
 void *ref=((const SfPtr*)actor)->mRef;if(!readable(ref,16))return 0;
 void *cl=*(void**)((char*)ref+8);if(!readable(cl,8)||!readable(*(void**)cl,0x38))return 0;
 return ((void*(*)(void*,const void*))(*(void***)cl)[6])(cl,actor);
}

/* TES3MP's spell book uses record addresses as keys. Before a dynamic SPELL
   shadows a record, let the engine remove the old address, then attach the
   new address to the same locally learned ID. No ownership is inferred
   from the received definition. */
static void (*sf_spell_override_original)(const void *);
static void sf_override_learned_spell(const void *record){
 const NativeString *key=(const NativeString *)((const char *)record+0x10);
 const char *id=sf_native_string_data(key);
 void *world=current_world();
 if(!world||!id||!key->size||id[key->size]){
  sf_spell_override_original(record);return;
 }
 const void *existing=((void*(*)(void*,const NativeString*))(host+0x2f55b0))((char*)world+0x768,key);
 SfPtr actor={0};
 void *stats=existing&&sf_world_player_ptr(&actor)?cb_spell_stats(&actor):0;
 void *spells=stats?((void*(*)(void*))(host+0xe0450))(stats):0;
 if(!readable(spells,0x40)||!((unsigned char(*)(void*,const NativeString*))(host+0x36d1c0))(spells,key)){
  sf_spell_override_original(record);return;
 }

 const NativeString *selected=(const NativeString *)((const char*)spells+0x20);
 const char *chosen=sf_native_string_data(selected);
 int wasSelected=chosen&&selected->size==key->size&&!memcmp(chosen,id,key->size);
 ((void(*)(void*,const NativeString*))(host+0x36eaa0))(spells,key);
 sf_spell_override_original(record);
 /* Even if the incoming override was invalid, the original definition
    still exists and the player keeps the spell and the selection. */
 ((void(*)(void*,const NativeString*))(host+0x36c9a0))(spells,key);
 if(wasSelected)((void(*)(void*,const NativeString*))(host+0x36ef10))(spells,key);
}

static int sf_install_learned_spell_override(void){
 static const unsigned char call[]={0x48,0x8b,0xcf,0xe8,0x05,0xed,0x01,0x00,0x48,0x81,0xc7,0xc0};
 static const unsigned char prologue[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20,0x41,0x56};
 static const unsigned char add[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9,0x48,0x8b,0xca,0xe8,0x9f,0xe9,0xff,0xff};
 static const unsigned char remove[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x83,0xec,0x20};
 const unsigned rva=0x41a7e0u;
 if(!cb_spell_abi()||!sig_at(0x3fbad3u,call,sizeof(call))||!sig_at(rva,prologue,sizeof(prologue))||
    !sig_at(0x36c9a0u,add,sizeof(add))||!sig_at(0x36eaa0u,remove,sizeof(remove)))return 0;
 void *trampoline=sf_make_trampoline(host+rva,sizeof(prologue));
 if(!trampoline)return 0;
 memcpy(&sf_spell_override_original,&trampoline,sizeof(trampoline));
 if(sf_patch_jump(host+rva,sizeof(prologue),sf_override_learned_spell))return 1;
 sf_spell_override_original=0;
 VirtualFree(trampoline,0,0x8000u);
 return 0;
}

static void *cb_spell_record(const void *actor,const char *id,int *range,void **outStats){
 if(!cb_spell_abi()||!id||!id[0])return 0;size_t len=strlen(id);if(len>191)return 0;
 void *stats=cb_spell_stats(actor),*world=current_world();if(!world||!readable(stats,0xd8))return 0;
 NativeString key=borrowed(id);
 /* search, not find: stale/removed records must never throw native exceptions. */
 void *spell=((void*(*)(void*,const NativeString*))(host+0x2f55b0))((char*)world+0x768,&key);
 if(!readable(spell,0x68)||*(int*)spell!=0)return 0;
 void *spells=((void*(*)(void*))(host+0xe0450))(stats);
 if(!((unsigned char(*)(void*,const NativeString*))(host+0x36d1c0))(spells,&key))return 0;
 const SfEffectList *fx=(const SfEffectList*)((char*)spell+0x50);
 uintptr_t b=(uintptr_t)fx->begin,e=(uintptr_t)fx->end;
 if(!b||e<=b||(e-b)%sizeof(SfEnam)||(e-b)/sizeof(SfEnam)>64||!readable((void*)b,e-b))return 0;
 int r=fx->begin[0].range;if(r<0||r>2)return 0;if(range)*range=r;if(outStats)*outStats=stats;return spell;
}
/* GUI requests run without a cached CharacterController. Resolve the current
   world player each time, then use the same record/possession checks as casting. */
static void *cb_spell_local_record(const char *id){
 if(!cb_spell_abi()||!id||!id[0])return 0;
 void *world=current_world();SfPtr actor={0};
 void *player=world&&readable((char*)world+0xb48,8)?*(void**)((char*)world+0xb48):0;
 if(!player||!readable(player,8))return 0;
 ((void*(*)(void*,SfPtr*))(host+0x29ef50))(player,&actor);
 return cb_spell_record(&actor,id,0,0);
}
static int cb_spell_is_regular_id(const char *id){return cb_spell_local_record(id)!=0;}
static int cb_spell_display_name(const char *id,char *out,int cap){
 if(!out||cap<2)return 0;out[0]=0;void *spell=cb_spell_local_record(id);if(!spell)return 0;
 const char *name=sf_native_string_data((const NativeString*)((char*)spell+0x30));
 sf_copy_text(out,(size_t)cap,name&&name[0]?name:"Без названия");return 1;
}
/* Server-persisted assignment is read on the game thread. No native object or
   borrowed GUI string crosses the Core/Combat boundary. */
BTW_MODULE_API int BTWCombatSpell_GetBindings(char *right,int capRight,char *left,int capLeft){
 if(!right||capRight<192||!left||capLeft<192)return 0;
 right[0]=left[0]=0;
 int nodeId=sf_weaving_node(currentClass-1)+1;
 if(!sfHandEnabled||!serverReady||!nodeId||levels[currentClass-1][nodeId-1]<5)return 0;
 sf_copy_text(right,(size_t)capRight,sfHandRight);
 sf_copy_text(left,(size_t)capLeft,sfHandLeft);
 return 1;
}
BTW_MODULE_API int BTWCombatSpell_Ready(void){return cb_spell_abi();}
/* Persisted Spellforge right-hand assignment is the native selected spell.
   Update both the stats record and WindowManager so vanilla cast state,
   spell-window title and the first HUD SpellWidget agree.  The native
   mechanics update owns the stock chance bar.  The left assignment remains
   Combat-owned and never replaces this single native slot. */
static int cb_spell_set_native_selection(const char *id){
 if(!cb_spell_abi()||!id)return 0;
 void *world=current_world();
 void *player=world&&readable((char*)world+0xb48,8)?*(void**)((char*)world+0xb48):0;
 if(!player||!readable(player,8))return 0;
 SfPtr actor={0};((void*(*)(void*,SfPtr*))(host+0x29ef50))(player,&actor);
 void *stats=cb_spell_stats(&actor);if(!stats)return 0;
 if(id[0]&&!cb_spell_record(&actor,id,0,0))return 0;
 void *spells=((void*(*)(void*))(host+0xe0450))(stats);if(!spells)return 0;
 NativeString key=borrowed(id);
 ((void(*)(void*,const NativeString*))(host+0x36ef10))(spells,&key);
 void *env=((void*(*)(void))(host+0x3c87c0))();
 void *wm=env?((void*(*)(void*))(host+0x11eeb0))(env):0;
 if(!cb_spell_window_selection(wm,&key))return 0;
 sf_copy_text(sfSelectedSpell,sizeof(sfSelectedSpell),id);
 return 1;
}
BTW_MODULE_API int BTWCombatSpell_Prepare(const void *actor,const char *id,int *range){return cb_spell_record(actor,id,range,0)!=0;}
BTW_MODULE_API int BTWCombatSpell_GetSelected(char *out,int cap){
 if(!out||cap<2||!cb_spell_abi())return 0;out[0]=0;
 void *env=((void*(*)(void))(host+0x3c87c0))();if(!readable(env,0x20))return 0;
 void *wm=((void*(*)(void*))(host+0x11eeb0))(env);if(!readable(wm,8)||!readable(*(void**)wm,0x238))return 0;
 NativeString selected;memset(&selected,0,sizeof(selected));selected.capacity=15;
 ((void*(*)(void*,NativeString*))(*(void***)wm)[0x230/8])(wm,&selected);
 const char *s=sf_native_string_data(&selected);int ok=s&&selected.size>0&&selected.size<=191&&selected.size<(uint64_t)cap;
 if(ok){
  void *world=current_world();SfPtr actor={0};
  void *player=world&&readable((char*)world+0xb48,8)?*(void**)((char*)world+0xb48):0;
  if(!player||!readable(player,8))ok=0;
  else{((void*(*)(void*,SfPtr*))(host+0x29ef50))(player,&actor);ok=cb_spell_record(&actor,s,0,0)!=0;}
 }
 if(ok)sf_copy_text(out,(size_t)cap,s);((void(*)(NativeString*))(host+0x3d670))(&selected);return ok;
}
/* Temporary OWNED copy: never keep borrowed pointers through native string mutations.
   No GUI selection changes, and each hand's ID is restored before the next operation. */
static int cb_spell_action(const void *actor,const char *id,int release){
 void *stats=0;if(cb_spell_busy||!cb_spell_record(actor,id,0,&stats))return release?-1:0;
 void *world=current_world(),*lp=sf_local_player();if(!world||!lp)return release?-1:0;
 SfCastLayout *cast=(SfCastLayout*)((char*)lp+SF_LOCAL_CAST_OFFSET);
 /* Flush any prior native event before this action may replace the shared Cast slot. */
 if(cast->shouldSend){if(!sf_send_cast_packet(lp))return release?-1:0;cast->shouldSend=0;cast->instant=0;}
 NativeString old;memset(&old,0,sizeof(old));old.capacity=15;
 void *spells=((void*(*)(void*))(host+0xe0450))(stats);
 ((void*(*)(void*,NativeString*))(host+0x1e4860))(spells,&old);
 NativeString key=borrowed(id);char oldSf[192];memcpy(oldSf,sfSelectedSpell,sizeof(oldSf));sf_copy_text(sfSelectedSpell,sizeof(sfSelectedSpell),id);
 cb_spell_busy=1;((void(*)(void*,const NativeString*))(host+0x36ef10))(spells,&key);
 int ok;
 if(!release){((void(*)(void*,const void*))(*(void***)world)[0x608/8])(world,actor);ok=((unsigned char(*)(void*,const void*))(host+SF_START_SPELL_CAST_RVA))(world,actor);sfExpectSpellcastAnim=0;
  if(ok){
   /* Native controller callsites 46561b/465633: constructor and casting sound.
      This is not the VFX_Hands attachment loop and creates no spell effects. */
   unsigned char obj[0x90] __attribute__((aligned(16)));SfPtr target={0};memset(obj,0,sizeof(obj));
   ((void(*)(void*,const void*,const void*,unsigned char,unsigned char))(host+SF_CASTSPELL_CTOR_RVA))(obj,actor,&target,0,0);
   ((void(*)(void*,const NativeString*,unsigned char))(host+0x397de0))(obj,&key,0);
   ((void(*)(void*))(host+SF_NATIVE_STRING_DTOR_RVA))(obj+0x58);
   ((void(*)(void*))(host+SF_NATIVE_STRING_DTOR_RVA))(obj+0x38);
  }
 }
 else{
  ((void(*)(void*))(host+0x411b40))(cast);
  ((void(*)(void*,const char*,size_t))(host+0x3da10))(&cast->spellId,id,strlen(id));
  cast->type=0;cast->target.isPlayer=0;cast->pressed=0;cast->instant=1;cast->hasProjectile=0;cast->success=1;cast->shouldSend=1;
  sfCastStartConfigSent=0; /* other hand may have sent a different config meanwhile */
  ((void(*)(void*,const void*,unsigned char))(host+0x25fdf0))(world,actor,0);
  ok=1;if(cast->shouldSend){ok=sf_send_cast_packet(lp);if(ok)cast->shouldSend=0;}if(!cast->shouldSend)cast->instant=0;
 }
 ((void(*)(void*,const NativeString*))(host+0x36ef10))(spells,&old);
 ((void(*)(NativeString*))(host+0x3d670))(&old);
 memcpy(sfSelectedSpell,oldSf,sizeof(oldSf));cb_spell_busy=0;return ok;
}
BTW_MODULE_API int BTWCombatSpell_Start(const void *actor,const char *id){return cb_spell_action(actor,id,0);}
BTW_MODULE_API int BTWCombatSpell_Release(const void *actor,const char *id){return cb_spell_action(actor,id,1);}
BTW_MODULE_API float BTWCombatSpell_Speed(void){int pct=sfCastSpeed;if(!sf_magic_class_local()||!sfServerReady||!sfEnabled||pct<100||pct>300)pct=100;return pct*.01f;}
#endif
