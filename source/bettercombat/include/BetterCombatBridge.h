#ifndef BTW_BETTERCOMBAT_BRIDGE_H
#define BTW_BETTERCOMBAT_BRIDGE_H
#ifdef __cplusplus
extern "C" {
#endif
/* material: 0 unknown, 1 metal, 2 wood/dirt, 3 stone, 4 water, 5 flesh, 6 parry, 7 shield */
__declspec(dllimport) int BetterCombat_RenderImpactMaterial(unsigned material,float x,float y,float z);
__declspec(dllimport) int BetterCombat_TriggerShake(unsigned strengthX1000,unsigned durationX1000);
__declspec(dllimport) unsigned BetterCombat_GetStatusFlags(void);
#ifdef __cplusplus
}
#endif
#endif
