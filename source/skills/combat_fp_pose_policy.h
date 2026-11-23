#ifndef BTW_COMBAT_FP_POSE_POLICY_H
#define BTW_COMBAT_FP_POSE_POLICY_H
/* Internal Core bridge, deliberately not a DLL export. The pose observer
   supplies a live Animation; all controller fields were copied by live native
   hooks. No cached controller, actor or scene node is dereferenced here. */
unsigned BTWCombat_FirstPersonPosePolicy(void *anim){
 if(!gInstalled||!gEnableOffhand||!gAnimGetInfoOriginal||!gCombatFPHooksReady||
    !gCombatFP.alive||!gCombatFP.drawn||!combat_fp_identity(anim)||
    gCombatFP.upper<3||gCombatFP.upper>8)return 0;
 PtrABI actor;memcpy(&actor,(char*)anim+0xe0u,sizeof(actor));
 CombatLeftRenderState *s=combat_left_render_slot(anim,&actor,0);
 if(!s||!s->alive||!s->drawn||s->view!=1u||s->left!=gCombatFP.left)return 0;
 unsigned mode=gCombatFP.profile;
 if(mode==1u||mode==2u){if(s->kind!=COMBAT_LEFT_MELEE)return 0;}
 else if(mode==3u){if(s->kind!=COMBAT_LEFT_THROWN)return 0;}
 else if(gCombatFP.soloThrown&&s->kind==COMBAT_LEFT_EMPTY&&!gCombatFP.left&&gCombatFP.right)mode=4u;
 else if(gCombatFP.mixedThrown54&&s->kind==COMBAT_LEFT_THROWN&&gCombatFP.left)mode=5u;
 else if(gCombatFP.fpShield55&&s->kind==COMBAT_LEFT_ARMOR&&gCombatFP.left)mode=6u;
 else if(!gCombatFP.left&&!gCombatFP.right&&s->kind==COMBAT_LEFT_EMPTY)mode=7u;
 else return 0;
 /* Native successful shield block is hit-state 0x36. Only its left visual
    transition may opt in; every real recoil/knockdown/death stays native. */
 if(gCombatFP.hit!=0&&(mode!=6u||gCombatFP.hit!=0x36))return 0;
 /* Deliberately do not require visible: the native release/attach keys hide
    the thrown item while its arm remains part of the active action. */
 static const char *const groups[]={"cbdualattack","cbleftattack","cbrightattack","cbthrowleft","cbthrowvis","throwweapon","cbmeleel","cbmeleer","cbthrowl","cbthrowr"};
 static const unsigned masks[]={12u,4u,8u,4u,4u,8u,4u,8u,4u,8u};
 unsigned policy=1u;
 for(unsigned i=0;i<sizeof(groups)/sizeof(groups[0]);i++){
  if(i==5u&&gCombatFP.upper<4)continue; /* native paused shoot state may remain at idle */
  NativeString group;ns_borrow_c(&group,groups[i]);
  if(gAnimGetInfoOriginal(anim,&group,0,0))policy|=masks[i];
 }
 /* Native hand-to-hand and single-right actions do not use our CB names.
    Preserve their entire attack sample, including start/contact/follow-through.
    A shield or mixed left item remains independent of the native right arm. */
 if(gCombatFP.upper>=4&&mode>=4u)policy|=mode==7u?12u:8u;
 unsigned shield=0;
 if(mode==6u){
  static const char *const groups[]={"cbshieldraise55","shieldraise","shield"};
  for(unsigned i=0;i<sizeof(groups)/sizeof(groups[0]);i++){
   NativeString group;ns_borrow_c(&group,groups[i]);
   if(gAnimGetInfoOriginal(anim,&group,0,0))shield|=i==2u?2u:1u;
  }
  if(gCombatFP.hit==0x36)policy|=16u; /* explicit left-only eligibility */
 }
 return policy|(((unsigned)gCombatFP.movement&127u)<<8)|(((unsigned)gCombatFP.jump&3u)<<15)|
  (((unsigned)gCombatFP.idle&31u)<<17)|(mode<<22)|(shield<<25);
}
#endif
