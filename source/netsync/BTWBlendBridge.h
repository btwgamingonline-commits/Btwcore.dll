#include "../integration/module_api.h"
#ifndef BTW_BLEND_BRIDGE_H
#define BTW_BLEND_BRIDGE_H
/* Plain C ABI. No OSG/MWSE pointers, STL, allocations, or engine-owned node references.
   A zeroed state with size=sizeof(state) belongs to ONE bone/pose channel owner.
   Calls for that state must be serialized. Destroy it with the owning skeleton. */
#define BTW_BLEND_ABI 0x00010000u
#define BTW_BLEND_POSITION 1u
#define BTW_BLEND_ROTATION 2u
#define BTW_BLEND_SCALE 4u
#define BTW_BLEND_RESET 1u
typedef struct {float position[3],rotation[4],scale;} BTWBlendPose; /* quat x,y,z,w */
typedef struct {float duration;unsigned easing;} BTWBlendRule;
typedef struct {
 unsigned size,initialized,transition,active;
 double startTime,lastTime;
 BTWBlendPose from;
 BTWBlendRule rule;
} BTWBlendState;
typedef int (*BTWBlendPoseFn)(BTWBlendState*,const BTWBlendPose* displayed,
 const BTWBlendPose* target,double now,unsigned transition,unsigned channels,
 unsigned flags,const BTWBlendRule*,BTWBlendPose* output);
typedef int (*BTWBlendSelectRuleFn)(const char* from,const char* to,BTWBlendRule*);
#if defined(_WIN32) && defined(BTW_BLEND_BUILD)
#define BTW_BLEND_EXPORT BTW_MODULE_API
#else
#define BTW_BLEND_EXPORT
#endif
#ifdef __cplusplus
extern "C" {
#endif
BTW_BLEND_EXPORT unsigned BTWNetSync_GetPoseBridgeABI(void);
BTW_BLEND_EXPORT int BTWNetSync_SelectBlendRule(const char*,const char*,BTWBlendRule*);
BTW_BLEND_EXPORT int BTWNetSync_BlendPose(BTWBlendState*,const BTWBlendPose*,const BTWBlendPose*,double,unsigned,unsigned,unsigned,const BTWBlendRule*,BTWBlendPose*);
#ifdef __cplusplus
}
#endif
#endif
