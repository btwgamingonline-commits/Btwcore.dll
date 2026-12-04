#ifndef BTW_QUEST_LOADER_H
#define BTW_QUEST_LOADER_H
#ifdef __cplusplus
extern "C" {
#endif
/* Call on engine GUI thread after MyGUI init, before entering the game world.
 * If Start returns 0, abort the guarded connection/startup and report failure. */
int BTWQuestBridge_Start(void);
void BTWQuestBridge_Frame(void);
int BTWQuestBridge_OpenAdventures(unsigned activeOnly);
/* Call at engine shutdown, outside DllMain. A 0 return keeps DLL loaded. */
int BTWQuestBridge_Stop(unsigned flags);
#ifdef __cplusplus
}
#endif
#endif
