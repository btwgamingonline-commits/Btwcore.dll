/* Mandatory gameplay adapters are independent of optional visual resources.
 * An already-installed callback is reused. Unknown hooks are never replaced. */
static unsigned bcGameplayReady68,bcGameplayAttempted68;
int BetterCombat_GameplayReady68(void){return bcGameplayReady68!=0;}
typedef struct{unsigned rva,size;const unsigned char*sig;void*hook,*storage,*trampoline;unsigned installed;}BcGameplaySite68;
int BetterCombat_EnsureGameplay68(void){
 if(bcGameplayReady68)return 1;if(bcGameplayAttempted68)return 0;bcGameplayAttempted68=1;
 if(!gHost)gHost=(unsigned char*)GetModuleHandleW(0);if(!gHost)return 0;
 static const unsigned char frame[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x18,0x56,0x57,0x41,0x55,0x41,0x56,0x41,0x57};
 BcGameplaySite68 sites[]={
  {BDFX_RVA_EFFECT_TICK,sizeof(bdEffectTickSig),bdEffectTickSig,(void*)bd_hook_effect_tick,&bdEffectTickOriginal,0,0},
  {BDFX_RVA_CC_RESURRECT,sizeof(bdResurrectSig),bdResurrectSig,(void*)bd_hook_resurrect,&bdResurrectOriginal,0,0},
  {RVA_ENGINE_FRAME,sizeof(frame),frame,(void*)hook_engine_frame,&gEngineFrameOriginal,0,0}};
 for(unsigned i=0;i<3;i++){
  BcGameplaySite68*s=sites+i;unsigned char*p=gHost+s->rva;void*old=0;
  if(!readable(p,s->size))return 0;memcpy(&old,s->storage,sizeof(old));
  if(!memcmp(p,"\xff\x25\x00\x00\x00\x00",6)){
   void*hook=0;memcpy(&hook,p+6,sizeof(hook));if(hook!=s->hook||!old)return 0;s->installed=1;s->trampoline=old;
  }else if(memcmp(p,s->sig,s->size))return 0;
 }
 /* Allocate first; no callback can observe an uninitialized original. At most
    three process-resident trampolines are retained even on a failed attempt. */
 for(unsigned i=0;i<3;i++)if(!sites[i].installed){
  sites[i].trampoline=make_trampoline(gHost+sites[i].rva,sites[i].size);if(!sites[i].trampoline)return 0;
 }
 for(unsigned i=0;i<3;i++)if(!sites[i].installed)memcpy(sites[i].storage,&sites[i].trampoline,sizeof(void*));
 unsigned done=0;
 for(;done<3;done++)if(!sites[done].installed&&!patch_abs_jump(gHost+sites[done].rva,sites[done].size,sites[done].hook))goto fail;
 bcGameplayReady68=1;return 1;
fail:
 while(done){--done;if(!sites[done].installed)patch_bytes(gHost+sites[done].rva,sites[done].sig,sites[done].size);}
 return 0;
}
