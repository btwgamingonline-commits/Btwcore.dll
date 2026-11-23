#ifndef OBLIVION_TIME_API_H
#define OBLIVION_TIME_API_H
/* Win64 C ABI. Initialize/Tick/Shutdown on the game's GUI thread, not DllMain.
   There are no game/input hooks and no worker threads in this submodule. */
#define OT_API
OT_API unsigned OblivionTime_GetVersion(void);
OT_API int OblivionTime_Initialize(void);
typedef int (*OblivionTimeClockView)(const char*,int,int,int,int,int);
int OblivionTime_AttachNative(int(*)(const char*,int*),int(*)(void),unsigned(*)(void),int(*)(const char*),OblivionTimeClockView);
OT_API void OblivionTime_Tick(void);
OT_API int OblivionTime_Shutdown(void);
OT_API unsigned OblivionTime_GetStatus(void);
#endif
