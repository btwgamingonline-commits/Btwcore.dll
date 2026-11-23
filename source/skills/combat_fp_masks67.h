#ifndef BTW_COMBAT_FP_MASKS67_H
#define BTW_COMBAT_FP_MASKS67_H
/* Exact local FP context is checked by the caller. Native torso/lower-body
 * remain with locomotion; an arm action must not replace the camera's parent
 * chain. These are TES3MP081 bone-selection masks, not crossfade weights. */
static int combat_fp_action_mask67(const char *group,int mask,unsigned mode,unsigned gaitScope){
 if(!group)return mask;
 /* Native successful shield recoil is played outside updateWeaponState and
  * outside refresh gait scopes. Keep its state/keys/hit reaction timing. */
 if(mode==6u&&(!strcmp(group,"shield")||!strcmp(group,"shieldraise")||!strcmp(group,"cbshieldraise55")))return 4;
 if(!strcmp(group,"throwweapon"))return 8;
 if(!mode)return mask;
 if(!strcmp(group,"handtohand"))return mode==7u?12:8;
 static const char *const right[]={"weapononehand","shortbladeonehand","bluntonehand","weapontwohand","blunttwohand","weapontwowide"};
 for(unsigned i=0;i<sizeof(right)/sizeof(right[0]);i++)if(!strcmp(group,right[i]))return 8;
 if(mode==5u&&!strcmp(group,"spellcast"))return 8;
 /* refreshMovement/Jump/Idle run after updateWeaponState. Their own live
  * wrapper scope is authoritative even when is_local_animation is false. */
 if((mode==5u||mode==6u)&&gaitScope)return mask&~4;
 return mask;
}
#endif
