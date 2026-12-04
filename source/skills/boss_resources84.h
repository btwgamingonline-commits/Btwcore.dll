#ifndef BTW_BOSS_RESOURCES84_H
#define BTW_BOSS_RESOURCES84_H
/* RC83 combat profiles remain unchanged. Resource exemptions use the actual
 * actor ID, never a player's class, a template item flag or a forged count. */
static int bossResourcesReady84;
void BTWBoss_ResourcesReady84(int ready){bossResourcesReady84=ready!=0;}
int BTWBoss_Resources84(const void*actor){
 return bossResourcesReady84&&uiThread&&uiThread==GetCurrentThreadId()&&BTWBoss_Level83(actor)>0;
}
int BTWBoss_StartSpell84(const void*actor){
 if(!BTWBoss_Resources84(actor))return -1;
 const SfPtr*a=actor;if(!BOSS83_NATIVE(void*(*)(const SfPtr*),0x40fb20u)(a))return -1;void*spells=boss_spells83(a);if(!spells)return -1;
 NativeString selected;memset(&selected,0,sizeof(selected));
 BOSS83_NATIVE(void*(*)(void*,void*),0x1e4860u)(spells,&selected);
 const char*id=sf_native_string_data(&selected);int result=-1;
 if(id&&selected.size){
  void*record=boss_record83(id);result=0;
  if(record&&readable(record,0x68)&&BOSS83_NATIVE(unsigned char(*)(void*,const NativeString*),0x36d1c0u)(spells,&selected)){
   /* Keep native spell existence/knowledge and the once-per-day power rule.
      Only the mana check/deduction is exempted; normal cast execution still
      owns fatigue, events, targets, effects and native ActorCast authority. */
   result=*(int*)record==2?(BOSS83_NATIVE(unsigned char(*)(void*,const void*),0x36cf90u)(spells,record)!=0):1;
  }
 }
 BOSS83_NATIVE(void(*)(NativeString*),0x3d670u)(&selected);return result;
}
#endif
