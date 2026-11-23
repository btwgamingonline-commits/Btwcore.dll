#ifndef BTW_WEATHER_HOST_081_H
#define BTW_WEATHER_HOST_081_H
#include "../integration/host_fingerprint.h"
/* Verified against the shipped BTWmp-Skills-Native.exe, NOT arbitrary OpenMW.
 * tools/verify_host.py checks PE unwind boundaries, imports and allocations.
 * Official TES3MP/tes3mp branch 0.8.1: apps/openmw/mwrender/sky.{cpp,hpp}.
 */
#define WEATHER_SET_WEATHER_RVA 0x61720u
#define WEATHER_STOLEN 14u
#define WEATHER_CAMERA_CALLBACK_RVA53 0x86eb0u
#define WEATHER_CAMERA_CALLBACK_STOLEN53 15u
#define WEATHER_NATIVE_CALLER53 0x30ad5eu
#define WEATHER_RESULT_OWNER53 0x158u
#define WEATHER_NEXT_CLOUD_OFFSET53 0x58u
#define WEATHER_NODE_MASK_OFFSET53 0xc4u
static const unsigned char weather_camera_callback_prologue53[WEATHER_CAMERA_CALLBACK_STOLEN53]={
    0x48,0x8b,0xc4,0x48,0x89,0x58,0x20,0x55,0x56,0x57,0x48,0x8d,0x6c,0x24,0x80
};
#define WEATHER_OPERATOR_NEW_RVA 0x736914u
#define WEATHER_CLOUD_NODE_OFFSET 0x38u
#define WEATHER_CREATED_OFFSET 0xc8u
#define WEATHER_SKY_MIN_SIZE 0x1fcu
#define WEATHER_PROGRAM_SIZE 0x118u
#define WEATHER_SHADER_SIZE 0x110u
#define WEATHER_UNIFORM_SIZE 0xb8u
/* Exact shipped EXE's PositionAttitudeTransform vftable. Slot 41 is the
 * non-const virtual asGroup; verify_host.py follows its FF25 thunk to the
 * named OSG IAT import. This avoids guessing by possibly ICF-folded functions. */
#define WEATHER_CLOUD_VTABLE_RVA 0x7910a0u
#define WEATHER_AS_GROUP_SLOT 41u
#define WEATHER_AS_GROUP_THUNK_RVA 0x47915du
#define WEATHER_AS_GROUP_IAT_RVA 0x78a108u
#define WEATHER_RESULT_BLEND_OFFSET 0x40u
#define WEATHER_RESULT_FOG_OFFSET 0x44u
#define WEATHER_RESULT_MIN_SIZE 0x54u
static const unsigned char weather_host_sha256[32] = BTW_HOST_SHA256_BYTES;
static const unsigned char weather_set_weather_prologue[WEATHER_STOLEN] = {
    0x48,0x8b,0xc4,0x48,0x89,0x58,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55
};
static const unsigned char weather_new_prologue[9] = {
    0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9
};
#endif
