#include "../integration/module_api.h"
#ifndef BTW_NAME_GUARD_H
#define BTW_NAME_GUARD_H
#ifdef BTW_NAMEGUARD_BUILD
#define NG_API BTW_MODULE_API
#else
#define NG_API
#endif
/* Windows x64 C ABI v1. All calls except GetABI/GetVersion on ONE engine GUI
 * thread, outside DllMain. Initialize after MyGUIEngine.dll has loaded;
 * Activate before entering Name GUI, Tick before every GUI/render frame.
 * Shutdown returning 0 means KEEP DLL LOADED (hook conflict/worker in flight).
 * The module never changes passwords or overrides server authentication. */
#ifdef __cplusplus
extern "C" {
#endif
NG_API unsigned __cdecl BTWNameGuard_GetABI(void);
NG_API unsigned __cdecl BTWNameGuard_GetVersion(void);
NG_API int __cdecl BTWNameGuard_Initialize(void);
NG_API int __cdecl BTWNameGuard_Activate(void);
NG_API void __cdecl BTWNameGuard_Tick(void);
NG_API unsigned __cdecl BTWNameGuard_GetStatus(void); /* 1 prepared, 2 active, 4 conflict */
NG_API int __cdecl BTWNameGuard_Shutdown(void);
#ifdef __cplusplus
}
#endif
#endif
