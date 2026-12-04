#ifndef BTW_NPC_GUARD_LEVEL85_H
#define BTW_NPC_GUARD_LEVEL85_H
/* Real NPC knowledge; never the observing player's open Skills menu/class. */
int BTWSkills_NPCGuardLevel85(const void*ptr){
 if(!host||!uiThread||uiThread!=GetCurrentThreadId())return 0;
 int boss=BTWBoss_Level83(ptr);if(boss)return boss;
 const SfPtr*a=ptr;unsigned r,m;if(!boss_uid83(a,&r,&m))return 0;
 SfPtr player={0};if((sf_world_player_ptr(&player)&&a->mRef==player.mRef)||BOSS83_NATIVE(unsigned char(*)(const SfPtr*),0x3df000u)(a))return 0;
 void*spells=boss_spells83(a);if(!readable(spells,0x20)||!*(size_t*)((char*)spells+0x18))return 0;
 static const char*roman[]={"I","II","III","IV","V","VI","VII","VIII","IX","X"};
 for(int level=10;level>0;level--)for(unsigned c=0;c<2;c++){
  char text[48];_snprintf(text,sizeof(text),"btw_skill_%u_23_%s",c?5u:1u,roman[level-1]);NativeString id=borrowed(text);
  if(BOSS83_NATIVE(unsigned char(*)(void*,const NativeString*),0x36d1c0u)(spells,&id))return level;
 }
 return 0;
}
#endif
