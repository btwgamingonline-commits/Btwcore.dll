#ifndef BTW_STEALTH_CLIENT_RUNTIME_H
#define BTW_STEALTH_CLIENT_RUNTIME_H
/* Included after combat_spell_bridge.h; only the exact, hashed 0.8.1 EXE. */
static BtwStealthEdge sfStealthEdge;
static int sfStealthNativeReady;
static void *sfStealthCell;
static ULONGLONG sfStealthPollAt;
static void (*sfBreakInvisibilityOriginal)(void*,const SfPtr*);
static int sf_stealth_crouched(const SfPtr *actor){
 if(!sfStealthNativeReady||currentClass!=8||levels[7][13]<=0||
    !BTWSkills_IsLocalConsumptionActor(actor)||!BTWCombat_ActorAlive(actor))return 0;
 void *stats=cb_spell_stats(actor);
 if(!readable(stats,0x1b4))return 0;
 /* CreatureStats::getStance(Stance_Sneak=1) checks both Sneak=8 and ForceSneak=2. */
 return ((unsigned char(*)(void*,int))(host+0x367d10u))(stats,1)!=0;
}
static void sf_stealth_flush(void){
 ULONGLONG now=GetTickCount64();
 if(btw_stealth_due(&sfStealthEdge,now)){
  unsigned sequence=sf_stealth_next_sequence();char command[96];
  _snprintf(command,sizeof(command),"/btwstealth %d %u",sfStealthEdge.desired,sequence);
  btw_stealth_sent(&sfStealthEdge,sequence,now,send_command(command));
 }
 sfStealthState=sfStealthEdge.desired;
 sf_stealth_fx(sfStealthState&&!sfStealthEdge.blocked);
}
static void sf_stealth_transition(int on,const char *reason){
 (void)reason;btw_stealth_observe(&sfStealthEdge,on,0);sf_stealth_flush();
}
static void sf_stealth_acknowledge(int state,unsigned sequence){
 btw_stealth_ack(&sfStealthEdge,state,sequence);
 sf_stealth_fx(sfStealthEdge.desired&&!sfStealthEdge.blocked);
}
static void sf_disable_stealth(void){
 if(sfStealthEdge.desired||sfStealthServerState==1)sf_stealth_transition(0,"leave");
 memset(&sfStealthEdge,0,sizeof(sfStealthEdge));sfStealthCell=0;sfStealthPollAt=0;
 sfStealthState=0;sf_stealth_fx(0);
 sfStealthServerState=-1;sfStealthServerRevision=-1;sfStealthServerKnown=0;
}
static void sf_stealth_poll_client(void){
 ULONGLONG now=GetTickCount64();if(now-sfStealthPollAt<40)return;sfStealthPollAt=now;
 SfPtr actor={0};int have=sf_world_player_ptr(&actor);
 int crouched=have&&sfServerReady&&sf_stealth_crouched(&actor);
 int changedCell=have&&sfStealthCell&&sfStealthCell!=actor.mCell;
 sfStealthCell=have?actor.mCell:0;
 btw_stealth_observe(&sfStealthEdge,crouched,changedCell);
 sf_stealth_flush();
}
static void sf_break_invisibility_hook(void *world,const SfPtr *actor){
 /* This skill explicitly lasts until standing. Preserve only its eligible
    local crouch; NPCs, remote actors and ordinary invisibility remain native. */
 if(sfStealthState&&!sfStealthEdge.blocked&&sf_stealth_crouched(actor))return;
 if(sfBreakInvisibilityOriginal)sfBreakInvisibilityOriginal(world,actor);
}
static int sf_install_stealth_client(void){
 static const unsigned char stance[]={0x85,0xd2,0x74,0x13,0x83,0xfa,0x01};
 static const unsigned char pro[]={0x40,0x53,0x48,0x83,0xec,0x40,0x48,0x8b,0x0a,0x48,0x8b,0xda,0x48,0x85,0xc9};
 unsigned char *target=host+0x25f6e0u;
 if(!readable(host+0x367d10u,sizeof(stance))||memcmp(host+0x367d10u,stance,sizeof(stance))||
    !readable(target,sizeof(pro))||memcmp(target,pro,sizeof(pro)))return 0;
 void *tr=sf_make_trampoline(target,sizeof(pro));if(!tr)return 0;
 memcpy(&sfBreakInvisibilityOriginal,&tr,sizeof(tr));
 sfStealthNativeReady=sf_patch_jump(target,sizeof(pro),(void*)sf_break_invisibility_hook);
 return sfStealthNativeReady;
}
#endif
