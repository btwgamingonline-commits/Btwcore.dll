#ifndef BTW_AUDIO119_H
#define BTW_AUDIO119_H
/* Internal Core calls, not DLL exports. All calls on the GUI owner thread.
 * 0smith,1/2trap placement,3/4/5critical variants,6purchase,7sale,
 * 8/9/10trap activation,11dodge,12learn,13boss. Embedded PCM. */
void BTWAudio119_Initialize(void);
void BTWAudio119_Play(int clip);
void BTWAudio119_Critical(void);
void BTWAudio119_MagicCritical124(void);
void BTWAudio119_Deny124(void);
void BTWAudio119_Trap(void);
void BTWAudio119_TrapAt132(unsigned gain);
void BTWAudio119_TrapTriggerAt132(unsigned kind,unsigned gain);
void BTWAudio119_Frame(void);
void BTWAudio119_Stop(int clip);
int BTWAudio119_Shutdown(void);
#endif
