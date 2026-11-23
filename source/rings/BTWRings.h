#ifndef BTW_RINGS_API_H
#define BTW_RINGS_API_H
#if defined(BTWRINGS_EMBEDDED)
#define RINGS_API
#elif defined(BTWRINGS_BUILD)
#define RINGS_API __declspec(dllexport)
#else
#define RINGS_API
#endif
#ifdef __cplusplus
extern "C" {
#endif
/* Private embedded Win64 C API. No Windows exports in BTWCore.
   All mutating calls run on the engine thread, outside DllMain.
   Initialize AFTER BTWCore's animation/Spellforge hooks are installed.
   Keep the DLL loaded for the process lifetime after successful Initialize. */
RINGS_API unsigned BTWRings_GetVersion(void); /* 0x00000102 = 0.1.2 embedded */
RINGS_API int BTWRings_Initialize(void);      /* installs the real native renderer adapter */
RINGS_API int BTWRings_SetEnabled(int enabled); /* 1/0 or -1 wrong thread */
RINGS_API int BTWRings_ReloadConfig(void);  /* INI reload + live refresh */
RINGS_API unsigned BTWRings_GetStatus(void); /* bit0 initialized, bit1 enabled, bit2 first-person, bit3 third-person */
RINGS_API unsigned long long BTWRings_GetChanges(void); /* successful native add calls */
#ifdef __cplusplus
}
#endif
#endif
