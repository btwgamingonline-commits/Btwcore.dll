/* RC50 private function directory. Function addresses retain their original
 * signatures at each caller. This TU only stores opaque addresses, never calls
 * through these declarations. No submodule symbol enters the PE export table. */
#include "../skills/win_min.h"
extern void BTWCombatSpell_GetBindings(void);
extern void BTWCombatSpell_GetSelected(void);
extern void BTWCombatSpell_Prepare(void);
extern void BTWCombatSpell_Ready(void);
extern void BTWCombatSpell_Release(void);
extern void BTWCombatSpell_Speed(void);
extern void BTWCombatSpell_Start(void);
extern void BTWCombat_ActorAlive(void);
extern void BTWCombat_AfterRun(void);
extern void BTWCombat_BeforeRun(void);
extern void BTWCombat_ForgeReach(void);
extern void BTWCombat_GetActionHand(void);
extern void BTWCombat_GetActionMode(void);
extern void BTWCombat_GetBuild(void);
extern void BTWCombat_GetCarrierMatrixPolicy(void);
extern void BTWCombat_GetHandCapabilities(void);
extern void BTWCombat_GetLastAnimationGroup(void);
extern void BTWCombat_GetLastAnimationStart(void);
extern void BTWCombat_GetStatusFlags(void);
extern void BTWCombat_GetVersion(void);
extern void BTWCombat_Initialize(void);
extern void BTWCombat_IsDwrId(void);
extern void BTWCombat_IsInstalled(void);
extern void BTWCombat_IsOffhandActive(void);
extern void BTWCombat_Shutdown(void);
extern void BTWCombat_ThrowPoseDirect(void);
extern void BTWCombat_Tick(void);
extern void BTWCore_GetModuleStatus(void);
extern void BTWCore_GetVersion(void);
extern void BTWCore_IsReady(void);
extern void BTWForge_GetStatus(void);
extern void BTWIntegration_GetStatus(void);
extern void BTWNameGuard_Activate(void);
extern void BTWNameGuard_GetABI(void);
extern void BTWNameGuard_GetStatus(void);
extern void BTWNameGuard_GetVersion(void);
extern void BTWNameGuard_Initialize(void);
extern void BTWNameGuard_Shutdown(void);
extern void BTWNameGuard_Tick(void);
extern void BTWNetSync_BlendPose(void);
extern void BTWNetSync_ClearLocalConsumption(void);
extern void BTWNetSync_FilterAnimation(void);
extern void BTWNetSync_FilterDirection(void);
extern void BTWNetSync_GetBridgeABI(void);
extern void BTWNetSync_GetBuild(void);
extern void BTWNetSync_GetPoseBridgeABI(void);
extern void BTWNetSync_GetPoseStats(void);
extern void BTWNetSync_GetRemoteEquipRevision(void);
extern void BTWNetSync_GetRemoteEquipSlot(void);
extern void BTWNetSync_GetStats(void);
extern void BTWNetSync_GetStatusFlags(void);
extern void BTWNetSync_GetVersion(void);
extern void BTWNetSync_Initialize(void);
extern void BTWNetSync_IsInstalled(void);
extern void BTWNetSync_IsPoseInstalled(void);
extern void BTWNetSync_NotifyConsumption(void);
extern void BTWNetSync_ReceiveAnimationVisual(void);
extern void BTWNetSync_Reset(void);
extern void BTWNetSync_ResetAnimationVisual(void);
extern void BTWNetSync_SelectBlendRule(void);
extern void BTWNetSync_SetEnabled(void);
extern void BTWNetSync_SetRemoteWeaponPose(void);
extern void BTWNetSync_Shutdown(void);
extern void BTWNetSync_Tick(void);
extern void BTWPartyHUD_Tick(void);
extern void BTWShop_Load(void);
extern void BTWSkills_CastBeforeRun(void);
extern void BTWSkills_CastPoseDirect(void);
extern void BTWSkills_ConsumptionBeforeRun(void);
extern void BTWSkills_GetArcherThrownScale(void);
extern void BTWSkills_GetCurrentClassId(void);
extern void BTWSkills_GetForgeProfile(void);
extern void BTWSkills_GetNodeLevel(void);
extern void BTWSkills_GetSessionChallenge(void);
extern void BTWSkills_GetSessionMarker(void);
extern void BTWSkills_GetThrownSpellforgeProfile(void);
extern void BTWSkills_GetTwoHandWeaponUnlock(void);
extern void BTWSkills_IsLocalConsumptionActor(void);
extern void BTWSkills_Load(int eventCode,void* request);
extern void BTWSkills_NotifyCastVisual(void);
extern void BTWSkills_SendAnimationVisual(void);
extern void BTWSkills_SendServerCommand(void);
extern void BTWSummonHUD_Tick(void);
extern void BTWWeather_Activate(void);
extern void BTWWeather_GetABI(void);
extern void BTWWeather_GetBuild(void);
extern void BTWWeather_GetFeatures(void);
extern void BTWWeather_GetProfile(void);
extern void BTWWeather_GetStatus(void);
extern void BTWWeather_GetVersion(void);
extern void BTWWeather_Initialize(void);
extern void BTWWeather_RequestNative(void);
extern void BTWWeather_Shutdown(void);
extern void BetterCombat_ApplyKick(void);
extern void BetterCombat_AutoLoad(void);
extern void BetterCombat_GetBloodVfxCount(void);
extern void BetterCombat_GetBuild(void);
extern void BetterCombat_GetDeathActive(void);
extern void BetterCombat_GetDeathCauseCount(void);
extern void BetterCombat_GetDeathCount(void);
extern void BetterCombat_GetDeathDropped(void);
extern void BetterCombat_GetDeathPlayerSkipped(void);
extern void BetterCombat_GetDeathRendered(void);
extern void BetterCombat_GetDustReformCount(void);
extern void BetterCombat_GetDustRenderLive(void);
extern void BetterCombat_GetDustRenderPeak(void);
extern void BetterCombat_GetFlashCount(void);
extern void BetterCombat_GetImpactCount(void);
extern void BetterCombat_GetPlayerDeathCount(void);
extern void BetterCombat_GetShakeCount(void);
extern void BetterCombat_GetSlowmoCount(void);
extern void BetterCombat_GetSlowmoScaleX1000(void);
extern void BetterCombat_GetStatusFlags(void);
extern void BetterCombat_GetVersion(void);
extern void BetterCombat_Initialize(void);
extern void BetterCombat_RenderGeneric(void);
extern void BetterCombat_RenderImpactMaterial(void);
extern void BetterCombat_RenderMetalImpact(void);
extern void BetterCombat_RenderParry(void);
extern void BetterCombat_RenderShieldBlock(void);
extern void BetterCombat_Shutdown(void);
extern void BetterCombat_TriggerShake(void);
extern void BetterCombat_TriggerSlowmoBig(void);
extern void BetterCombat_TriggerSlowmoSmall(void);
extern void Oblivion_Activate(void);
extern void Oblivion_GetBuild(void);
extern void Oblivion_GetCapabilities(void);
extern void Oblivion_GetDropStatus(void);
extern void Oblivion_GetStatus(void);
extern void Oblivion_GetVersion(void);
extern void Oblivion_Initialize(void);
extern void Oblivion_Shutdown(void);
extern void Oblivion_Tick(void);
typedef struct { const char *name; FARPROC address; } PrivateEntry;
static const PrivateEntry entries[] = {
 {"BTWCombatSpell_GetBindings", (FARPROC)BTWCombatSpell_GetBindings},
 {"BTWCombatSpell_GetSelected", (FARPROC)BTWCombatSpell_GetSelected},
 {"BTWCombatSpell_Prepare", (FARPROC)BTWCombatSpell_Prepare},
 {"BTWCombatSpell_Ready", (FARPROC)BTWCombatSpell_Ready},
 {"BTWCombatSpell_Release", (FARPROC)BTWCombatSpell_Release},
 {"BTWCombatSpell_Speed", (FARPROC)BTWCombatSpell_Speed},
 {"BTWCombatSpell_Start", (FARPROC)BTWCombatSpell_Start},
 {"BTWCombat_ActorAlive", (FARPROC)BTWCombat_ActorAlive},
 {"BTWCombat_AfterRun", (FARPROC)BTWCombat_AfterRun},
 {"BTWCombat_BeforeRun", (FARPROC)BTWCombat_BeforeRun},
 {"BTWCombat_ForgeReach", (FARPROC)BTWCombat_ForgeReach},
 {"BTWCombat_GetActionHand", (FARPROC)BTWCombat_GetActionHand},
 {"BTWCombat_GetActionMode", (FARPROC)BTWCombat_GetActionMode},
 {"BTWCombat_GetBuild", (FARPROC)BTWCombat_GetBuild},
 {"BTWCombat_GetCarrierMatrixPolicy", (FARPROC)BTWCombat_GetCarrierMatrixPolicy},
 {"BTWCombat_GetHandCapabilities", (FARPROC)BTWCombat_GetHandCapabilities},
 {"BTWCombat_GetLastAnimationGroup", (FARPROC)BTWCombat_GetLastAnimationGroup},
 {"BTWCombat_GetLastAnimationStart", (FARPROC)BTWCombat_GetLastAnimationStart},
 {"BTWCombat_GetStatusFlags", (FARPROC)BTWCombat_GetStatusFlags},
 {"BTWCombat_GetVersion", (FARPROC)BTWCombat_GetVersion},
 {"BTWCombat_Initialize", (FARPROC)BTWCombat_Initialize},
 {"BTWCombat_IsDwrId", (FARPROC)BTWCombat_IsDwrId},
 {"BTWCombat_IsInstalled", (FARPROC)BTWCombat_IsInstalled},
 {"BTWCombat_IsOffhandActive", (FARPROC)BTWCombat_IsOffhandActive},
 {"BTWCombat_Shutdown", (FARPROC)BTWCombat_Shutdown},
 {"BTWCombat_ThrowPoseDirect", (FARPROC)BTWCombat_ThrowPoseDirect},
 {"BTWCombat_Tick", (FARPROC)BTWCombat_Tick},
 {"BTWCore_GetModuleStatus", (FARPROC)BTWCore_GetModuleStatus},
 {"BTWCore_GetVersion", (FARPROC)BTWCore_GetVersion},
 {"BTWCore_IsReady", (FARPROC)BTWCore_IsReady},
 {"BTWForge_GetStatus", (FARPROC)BTWForge_GetStatus},
 {"BTWIntegration_GetStatus", (FARPROC)BTWIntegration_GetStatus},
 {"BTWNameGuard_Activate", (FARPROC)BTWNameGuard_Activate},
 {"BTWNameGuard_GetABI", (FARPROC)BTWNameGuard_GetABI},
 {"BTWNameGuard_GetStatus", (FARPROC)BTWNameGuard_GetStatus},
 {"BTWNameGuard_GetVersion", (FARPROC)BTWNameGuard_GetVersion},
 {"BTWNameGuard_Initialize", (FARPROC)BTWNameGuard_Initialize},
 {"BTWNameGuard_Shutdown", (FARPROC)BTWNameGuard_Shutdown},
 {"BTWNameGuard_Tick", (FARPROC)BTWNameGuard_Tick},
 {"BTWNetSync_BlendPose", (FARPROC)BTWNetSync_BlendPose},
 {"BTWNetSync_ClearLocalConsumption", (FARPROC)BTWNetSync_ClearLocalConsumption},
 {"BTWNetSync_FilterAnimation", (FARPROC)BTWNetSync_FilterAnimation},
 {"BTWNetSync_FilterDirection", (FARPROC)BTWNetSync_FilterDirection},
 {"BTWNetSync_GetBridgeABI", (FARPROC)BTWNetSync_GetBridgeABI},
 {"BTWNetSync_GetBuild", (FARPROC)BTWNetSync_GetBuild},
 {"BTWNetSync_GetPoseBridgeABI", (FARPROC)BTWNetSync_GetPoseBridgeABI},
 {"BTWNetSync_GetPoseStats", (FARPROC)BTWNetSync_GetPoseStats},
 {"BTWNetSync_GetRemoteEquipRevision", (FARPROC)BTWNetSync_GetRemoteEquipRevision},
 {"BTWNetSync_GetRemoteEquipSlot", (FARPROC)BTWNetSync_GetRemoteEquipSlot},
 {"BTWNetSync_GetStats", (FARPROC)BTWNetSync_GetStats},
 {"BTWNetSync_GetStatusFlags", (FARPROC)BTWNetSync_GetStatusFlags},
 {"BTWNetSync_GetVersion", (FARPROC)BTWNetSync_GetVersion},
 {"BTWNetSync_Initialize", (FARPROC)BTWNetSync_Initialize},
 {"BTWNetSync_IsInstalled", (FARPROC)BTWNetSync_IsInstalled},
 {"BTWNetSync_IsPoseInstalled", (FARPROC)BTWNetSync_IsPoseInstalled},
 {"BTWNetSync_NotifyConsumption", (FARPROC)BTWNetSync_NotifyConsumption},
 {"BTWNetSync_ReceiveAnimationVisual", (FARPROC)BTWNetSync_ReceiveAnimationVisual},
 {"BTWNetSync_Reset", (FARPROC)BTWNetSync_Reset},
 {"BTWNetSync_ResetAnimationVisual", (FARPROC)BTWNetSync_ResetAnimationVisual},
 {"BTWNetSync_SelectBlendRule", (FARPROC)BTWNetSync_SelectBlendRule},
 {"BTWNetSync_SetEnabled", (FARPROC)BTWNetSync_SetEnabled},
 {"BTWNetSync_SetRemoteWeaponPose", (FARPROC)BTWNetSync_SetRemoteWeaponPose},
 {"BTWNetSync_Shutdown", (FARPROC)BTWNetSync_Shutdown},
 {"BTWNetSync_Tick", (FARPROC)BTWNetSync_Tick},
 {"BTWPartyHUD_Tick", (FARPROC)BTWPartyHUD_Tick},
 {"BTWShop_Load", (FARPROC)BTWShop_Load},
 {"BTWSkills_CastBeforeRun", (FARPROC)BTWSkills_CastBeforeRun},
 {"BTWSkills_CastPoseDirect", (FARPROC)BTWSkills_CastPoseDirect},
 {"BTWSkills_ConsumptionBeforeRun", (FARPROC)BTWSkills_ConsumptionBeforeRun},
 {"BTWSkills_GetArcherThrownScale", (FARPROC)BTWSkills_GetArcherThrownScale},
 {"BTWSkills_GetCurrentClassId", (FARPROC)BTWSkills_GetCurrentClassId},
 {"BTWSkills_GetForgeProfile", (FARPROC)BTWSkills_GetForgeProfile},
 {"BTWSkills_GetNodeLevel", (FARPROC)BTWSkills_GetNodeLevel},
 {"BTWSkills_GetSessionChallenge", (FARPROC)BTWSkills_GetSessionChallenge},
 {"BTWSkills_GetSessionMarker", (FARPROC)BTWSkills_GetSessionMarker},
 {"BTWSkills_GetThrownSpellforgeProfile", (FARPROC)BTWSkills_GetThrownSpellforgeProfile},
 {"BTWSkills_GetTwoHandWeaponUnlock", (FARPROC)BTWSkills_GetTwoHandWeaponUnlock},
 {"BTWSkills_IsLocalConsumptionActor", (FARPROC)BTWSkills_IsLocalConsumptionActor},
 {"BTWSkills_Load", (FARPROC)BTWSkills_Load},
 {"BTWSkills_NotifyCastVisual", (FARPROC)BTWSkills_NotifyCastVisual},
 {"BTWSkills_SendAnimationVisual", (FARPROC)BTWSkills_SendAnimationVisual},
 {"BTWSkills_SendServerCommand", (FARPROC)BTWSkills_SendServerCommand},
 {"BTWSummonHUD_Tick", (FARPROC)BTWSummonHUD_Tick},
 {"BTWWeather_Activate", (FARPROC)BTWWeather_Activate},
 {"BTWWeather_GetABI", (FARPROC)BTWWeather_GetABI},
 {"BTWWeather_GetBuild", (FARPROC)BTWWeather_GetBuild},
 {"BTWWeather_GetFeatures", (FARPROC)BTWWeather_GetFeatures},
 {"BTWWeather_GetProfile", (FARPROC)BTWWeather_GetProfile},
 {"BTWWeather_GetStatus", (FARPROC)BTWWeather_GetStatus},
 {"BTWWeather_GetVersion", (FARPROC)BTWWeather_GetVersion},
 {"BTWWeather_Initialize", (FARPROC)BTWWeather_Initialize},
 {"BTWWeather_RequestNative", (FARPROC)BTWWeather_RequestNative},
 {"BTWWeather_Shutdown", (FARPROC)BTWWeather_Shutdown},
 {"BetterCombat_ApplyKick", (FARPROC)BetterCombat_ApplyKick},
 {"BetterCombat_AutoLoad", (FARPROC)BetterCombat_AutoLoad},
 {"BetterCombat_GetBloodVfxCount", (FARPROC)BetterCombat_GetBloodVfxCount},
 {"BetterCombat_GetBuild", (FARPROC)BetterCombat_GetBuild},
 {"BetterCombat_GetDeathActive", (FARPROC)BetterCombat_GetDeathActive},
 {"BetterCombat_GetDeathCauseCount", (FARPROC)BetterCombat_GetDeathCauseCount},
 {"BetterCombat_GetDeathCount", (FARPROC)BetterCombat_GetDeathCount},
 {"BetterCombat_GetDeathDropped", (FARPROC)BetterCombat_GetDeathDropped},
 {"BetterCombat_GetDeathPlayerSkipped", (FARPROC)BetterCombat_GetDeathPlayerSkipped},
 {"BetterCombat_GetDeathRendered", (FARPROC)BetterCombat_GetDeathRendered},
 {"BetterCombat_GetDustReformCount", (FARPROC)BetterCombat_GetDustReformCount},
 {"BetterCombat_GetDustRenderLive", (FARPROC)BetterCombat_GetDustRenderLive},
 {"BetterCombat_GetDustRenderPeak", (FARPROC)BetterCombat_GetDustRenderPeak},
 {"BetterCombat_GetFlashCount", (FARPROC)BetterCombat_GetFlashCount},
 {"BetterCombat_GetImpactCount", (FARPROC)BetterCombat_GetImpactCount},
 {"BetterCombat_GetPlayerDeathCount", (FARPROC)BetterCombat_GetPlayerDeathCount},
 {"BetterCombat_GetShakeCount", (FARPROC)BetterCombat_GetShakeCount},
 {"BetterCombat_GetSlowmoCount", (FARPROC)BetterCombat_GetSlowmoCount},
 {"BetterCombat_GetSlowmoScaleX1000", (FARPROC)BetterCombat_GetSlowmoScaleX1000},
 {"BetterCombat_GetStatusFlags", (FARPROC)BetterCombat_GetStatusFlags},
 {"BetterCombat_GetVersion", (FARPROC)BetterCombat_GetVersion},
 {"BetterCombat_Initialize", (FARPROC)BetterCombat_Initialize},
 {"BetterCombat_RenderGeneric", (FARPROC)BetterCombat_RenderGeneric},
 {"BetterCombat_RenderImpactMaterial", (FARPROC)BetterCombat_RenderImpactMaterial},
 {"BetterCombat_RenderMetalImpact", (FARPROC)BetterCombat_RenderMetalImpact},
 {"BetterCombat_RenderParry", (FARPROC)BetterCombat_RenderParry},
 {"BetterCombat_RenderShieldBlock", (FARPROC)BetterCombat_RenderShieldBlock},
 {"BetterCombat_Shutdown", (FARPROC)BetterCombat_Shutdown},
 {"BetterCombat_TriggerShake", (FARPROC)BetterCombat_TriggerShake},
 {"BetterCombat_TriggerSlowmoBig", (FARPROC)BetterCombat_TriggerSlowmoBig},
 {"BetterCombat_TriggerSlowmoSmall", (FARPROC)BetterCombat_TriggerSlowmoSmall},
 {"Oblivion_Activate", (FARPROC)Oblivion_Activate},
 {"Oblivion_GetBuild", (FARPROC)Oblivion_GetBuild},
 {"Oblivion_GetCapabilities", (FARPROC)Oblivion_GetCapabilities},
 {"Oblivion_GetDropStatus", (FARPROC)Oblivion_GetDropStatus},
 {"Oblivion_GetStatus", (FARPROC)Oblivion_GetStatus},
 {"Oblivion_GetVersion", (FARPROC)Oblivion_GetVersion},
 {"Oblivion_Initialize", (FARPROC)Oblivion_Initialize},
 {"Oblivion_Shutdown", (FARPROC)Oblivion_Shutdown},
 {"Oblivion_Tick", (FARPROC)Oblivion_Tick},
};
typedef struct { char magic[16]; unsigned count, stride; const PrivateEntry *entries; } PrivateDirectory;
static const PrivateDirectory directory = { "BTWPRIVATEAPI50", sizeof(entries)/sizeof(entries[0]), sizeof(PrivateEntry), entries };
FARPROC BTWCore_ResolveProc(HMODULE target, const char *name) {
 /* Windows ordinal lookups are valid only for external libraries. */
 if(target && target == GetModuleHandleW(L"BTWCore.dll")) {
  if((uintptr_t)name <= 0xffffu) return 0;
  volatile const PrivateDirectory *info = &directory;
  const PrivateEntry *rows=info->entries;
  unsigned low=0,high=info->count;
  while(low<high) {
   unsigned mid=low+(high-low)/2;
   int order=strcmp(name,rows[mid].name);
   if(!order)return rows[mid].address;
   if(order<0)high=mid;else low=mid+1;
  }
  return 0;
 }
 return GetProcAddress(target,name);
}
/* C++ WinAPI declarations used dllimport: satisfy their private IAT locally. */
FARPROC (*const __imp_BTWCore_ResolveProc)(HMODULE,const char*) = BTWCore_ResolveProc;
