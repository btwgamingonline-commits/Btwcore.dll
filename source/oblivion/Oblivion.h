#include "../integration/module_api.h"
#ifndef BTW_OBLIVION_H
#define BTW_OBLIVION_H
/* Compatible loader protocol; feature build is reported separately. */
#define OBLIVION_VERSION 0x00010000u
#define OBLIVION_BUILD 0x00010207u
#define OBLIVION_CAP_MODULE 0x1u
#define OBLIVION_CAP_HW_DIGEST 0x2u
#define OBLIVION_CAP_CNG_SHA256 0x4u
#define OBLIVION_CAP_INVENTORY_GUARD 0x8u
#define OBLIVION_CAP_DROP_CONFIRM 0x10u
#define OBLIVION_CAPS 0x1fu
#define OBLIVION_STATUS_PREPARED 1u
#define OBLIVION_STATUS_ACTIVE 2u
#define OBLIVION_STATUS_REFUSED 4u
#define OBLIVION_STATUS_EMBEDDED_PROOF 8u
#define OBLIVION_STATUS_DISABLED 16u
/* Initialize prepares off-frame without host code writes. Activate and
 * Shutdown are main-thread calls. Shutdown returns 0 if unloading is unsafe. */
#ifdef BTW_OBLIVION_IMPLEMENTATION
#define OBLIVION_API BTW_MODULE_API
#else
#define OBLIVION_API
#endif
OBLIVION_API unsigned Oblivion_GetVersion(void);
OBLIVION_API unsigned Oblivion_GetBuild(void);
OBLIVION_API unsigned Oblivion_GetCapabilities(void);
OBLIVION_API unsigned Oblivion_GetStatus(void);
OBLIVION_API unsigned Oblivion_GetDropStatus(void);
OBLIVION_API int Oblivion_Initialize(void);
OBLIVION_API int Oblivion_Activate(void);
OBLIVION_API void Oblivion_Tick(void);
OBLIVION_API int Oblivion_Shutdown(void);
#endif
