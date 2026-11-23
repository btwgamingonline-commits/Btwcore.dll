#ifndef BTW_BOSS_API83_H
#define BTW_BOSS_API83_H
/* Directly linked Core functions, not Windows exports or private API entries. */
int BTWBoss_Level83(const void*actor);
int BTWBoss_SmithLevel178(const void*actor);
void BTWSkills_SmithBossHit116(const void*actor,const void*target,const float*contact);
void*BTWBoss_Node83(void*anim,const void*name);
int BTWBoss_Hand83(const void*actor);
void BTWBoss_Observe83(const void*actor);
void BTWBoss_Frame83(void);
void BTWBoss_Shutdown83(void);
void*BTWBoss_SelectSpell83(const void*actor,void*spells,void*out);
void BTWBoss_ReceiveCast83(const void*actor,const char*spell);
void BetterCombat_Boss83(unsigned level);
/* RC84 resource policy; direct Core linkage, no PE exports. */
void BTWBoss_ResourcesReady84(int);
int BTWBoss_Resources84(const void*);
int BTWBoss_StartSpell84(const void*);
int BTWSkills_NPCGuardLevel85(const void*);
#endif
