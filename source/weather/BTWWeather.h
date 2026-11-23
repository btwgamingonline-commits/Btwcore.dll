#include "../integration/module_api.h"
#ifndef BTW_WEATHER_H
#define BTW_WEATHER_H
#define BTW_WEATHER_ABI 0x00010000u
#define BTW_WEATHER_VERSION 0x00010000u
/* Loader protocol stays 1.0 for the existing BTWCore binary. */
#define BTW_WEATHER_BUILD 0x00010308u
#define BTW_WEATHER_FEATURE_NO_FOG_PARTICLES94 32u
#define BTW_WEATHER_FEATURE_CLOUDS 1u
#define BTW_WEATHER_FEATURE_BIRDS 2u /* Retired in BTW 129; ABI bit reserved. */
#define BTW_WEATHER_FEATURE_NO_BLOOD 4u
#define BTW_WEATHER_FEATURE_NO_SPAWN_FLASHES 8u
#define BTW_WEATHER_FEATURE_NO_SPELL_GLOW 16u
#define BTW_WEATHER_STATUS_READY 1u
#define BTW_WEATHER_STATUS_HOOKED 2u
#define BTW_WEATHER_STATUS_ATTACHED 4u
#define BTW_WEATHER_STATUS_DISABLED 8u
#define BTW_WEATHER_STATUS_REFUSED 16u
#define BTW_WEATHER_STATUS_CONFLICT 32u
#define BTW_WEATHER_STATUS_NATIVE_REQUESTED 64u
/* Profile: -1=stock, 0=12 ray steps/1 light step, 1=20/2, 2=32/3.
 * Internal module calls use the Windows x64 C ABI. Activate/RequestNative/Shutdown
 * must run on the engine's main/update thread. No API sends packets. */
#ifdef BTW_WEATHER_IMPLEMENTATION
#define BTW_WEATHER_API BTW_MODULE_API
#else
#define BTW_WEATHER_API
#endif
BTW_WEATHER_API unsigned BTWWeather_GetABI(void);
BTW_WEATHER_API unsigned BTWWeather_GetVersion(void);
BTW_WEATHER_API unsigned BTWWeather_GetBuild(void);
BTW_WEATHER_API unsigned BTWWeather_GetFeatures(void);
BTW_WEATHER_API unsigned BTWWeather_GetStatus(void);
BTW_WEATHER_API int BTWWeather_GetProfile(void);
BTW_WEATHER_API int BTWWeather_Initialize(void);
BTW_WEATHER_API int BTWWeather_Activate(void);
BTW_WEATHER_API void BTWWeather_RequestNative(void);
BTW_WEATHER_API void BTWWeather_Shutdown(void);
#endif
