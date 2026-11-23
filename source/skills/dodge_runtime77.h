#ifndef BTW_DODGE_RUNTIME77_H
#define BTW_DODGE_RUNTIME77_H
/* Defence is decided ONLY by the local victim, including received physical
 * attacks. The learned common level comes from the authenticated skill sync.
 * No health-clamp, invulnerability flag, or persistent native spell is used. */
int BTWSkills_DodgeLevel77(const void*);
int BTWSkills_IsLocalConsumptionActor(const void*);
void BTWSkills_DodgeSound77(void);
static ULONGLONG dodgeUntil77,dodgeSoundAt77;
static unsigned dodgeReady77;
static unsigned dodge_chance77(int level){return level<1||level>10?0u:300u+(unsigned)((level-1)*3700+4)/9u;}
static int dodge_local77(const PtrABI*v){
 if(gInstalled&&gHost&&gGameplayThread==GetCurrentThreadId()&&BTWBoss_Level83(v)&&local_attack(v)&&shield_actor68(v,1))return 1;
 return gInstalled&&gHost&&gGameplayThread&&GetCurrentThreadId()==gGameplayThread&&
  readable(v,sizeof(*v))&&v->mRef&&live_ref_is_player(v->mRef)&&
  BTWSkills_IsLocalConsumptionActor(v)&&shield_actor68(v,1);
}
static int dodge_roll77(const PtrABI*v){
 if(!dodgeReady77||!dodge_local77(v))return 0;
 int boss=BTWBoss_Level83(v);unsigned threshold=dodge_chance77(boss?boss:BTWSkills_DodgeLevel77(v)),roll;
 if(!threshold||!critical_random68(&roll)||roll>=threshold)return 0;
 if(boss)return 1;
 ULONGLONG now=GetTickCount64();if(now>=dodgeUntil77)dodgeUntil77=now+650;
 if(!dodgeSoundAt77||now-dodgeSoundAt77>=120){BTWSkills_DodgeSound77();dodgeSoundAt77=now;}
 return 1;
}
int BTWCombat_DodgeHit77(const void*victim,float damage){
 return damage>0.f&&damage<1.e30f&&dodge_roll77((const PtrABI*)victim);
}
/* One roll per damaging inflict, shared by elemental/absorb/drain entries.
 * Damage-over-time of a dodged spell is never installed. A failed roll is
 * not repeated at frame rate; healing and utility entries remain native. */
#define DODGE_DEPTH77 8u
typedef struct{PtrABI target;unsigned valid,rolled,avoided;}DodgeMagic77;
static DodgeMagic77 dodgeMagic77[DODGE_DEPTH77];
static unsigned dodgeDepth77;
unsigned BTWCombat_DodgeMagicEnter77(const void*victim){
 if(!gGameplayThread||GetCurrentThreadId()!=gGameplayThread)return 0;
 unsigned token=++dodgeDepth77;if(token>DODGE_DEPTH77)return token;
 DodgeMagic77*s=dodgeMagic77+token-1;memset(s,0,sizeof(*s));
 if(dodge_local77(victim)){s->target=*(const PtrABI*)victim;s->valid=1;}
 return token;
}
void BTWCombat_DodgeMagicLeave77(unsigned token){
 if(!token||GetCurrentThreadId()!=gGameplayThread)return;
 if(token==dodgeDepth77){if(token<=DODGE_DEPTH77)memset(dodgeMagic77+token-1,0,sizeof(DodgeMagic77));--dodgeDepth77;}
 else{dodgeDepth77=0;memset(dodgeMagic77,0,sizeof(dodgeMagic77));}
}
float BTWCombat_DodgeMagnitude77(const void*victim,const void*effect,float magnitude){
 if(!gGameplayThread||GetCurrentThreadId()!=gGameplayThread||!dodgeDepth77||dodgeDepth77>DODGE_DEPTH77||
    !(magnitude>0.f&&magnitude<1.e30f)||!readable(effect,24)||!readable(victim,sizeof(PtrABI)))return magnitude;
 short id=*(const short*)effect;
 if(!critical_health_effect68(id))return magnitude;
 DodgeMagic77*s=dodgeMagic77+dodgeDepth77-1;
 if(!s->valid||!critical_same68(victim,&s->target))return magnitude;
 if(!s->rolled){s->avoided=dodge_roll77(victim);s->rolled=1;}
 return s->avoided?0.f:magnitude;
}
/* Same native TransparencyUpdater as Invisibility. Restrict it to a live
 * local Animation and preserve the alpha requested by native invisibility /
 * chameleon. No cached skeleton is ever dereferenced to undo the effect. */
typedef void(*DodgeAlpha77)(void*,float);
static DodgeAlpha77 dodgeAlphaOriginal77;
static void*dodgeAnim77,*dodgeRoot77;
static float dodgeNativeAlpha77=1.f;
static unsigned dodgeApplied77;
static int dodge_anim77(void*anim){
 if(!gInstalled||!combat_throw_live_npc(anim)||!readable(anim,0xf8))return 0;
 PtrABI a;memcpy(&a,(char*)anim+0xe0,sizeof(a));return live_ref_is_player(a.mRef)&&dodge_local77(&a);
}
static float dodge_alpha77(float native){
 ULONGLONG now=GetTickCount64();if(!dodgeUntil77||now>=dodgeUntil77)return native;
 float age=(float)(650-(dodgeUntil77-now)),amount;
 if(age<100.f)amount=age/100.f;else if(age<350.f)amount=1.f;else amount=(650.f-age)/300.f;
 amount=amount*amount*(3.f-2.f*amount);float alpha=1.f-.75f*amount;
 return native<alpha?native:alpha;
}
static void dodge_set_alpha77(void*anim,float alpha){
 if(dodge_anim77(anim)){
  void*root=*(void**)((char*)anim+0x48);
  if(dodgeAnim77!=anim||dodgeRoot77!=root){dodgeAnim77=anim;dodgeRoot77=root;dodgeApplied77=0;}
  dodgeNativeAlpha77=alpha;float shown=dodge_alpha77(alpha);dodgeApplied77=shown!=alpha;
  dodgeAlphaOriginal77(anim,shown);
 }else dodgeAlphaOriginal77(anim,alpha);
}
static void dodge_after_run77(void*anim){
 if(!dodgeReady77||!dodge_anim77(anim))return;
 void*root=*(void**)((char*)anim+0x48);
 if(anim!=dodgeAnim77||root!=dodgeRoot77){dodgeAnim77=anim;dodgeRoot77=root;dodgeApplied77=0;dodgeNativeAlpha77=*(float*)((char*)anim+0x168);}
 if(!(dodgeNativeAlpha77>=0.f&&dodgeNativeAlpha77<=1.f))return;
 float shown=dodge_alpha77(dodgeNativeAlpha77);
 if(dodgeApplied77||shown!=dodgeNativeAlpha77)dodgeAlphaOriginal77(anim,shown);
 dodgeApplied77=shown!=dodgeNativeAlpha77;
}
static int dodge_install77(void){
 if(dodgeReady77)return 1;
 /* Full relocated instructions, no relative operands; exact RC76 host. */
 static const unsigned char pro[]={0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x48,0x83,0xec,0x30,0x0f,0x29,0x74,0x24,0x20};
 if(!readable(gHost+0x52b70,sizeof(pro))||memcmp(gHost+0x52b70,pro,sizeof(pro)))return 0;
 void*tr=make_trampoline(gHost+0x52b70,sizeof(pro));if(!tr)return 0;
 memcpy(&dodgeAlphaOriginal77,&tr,sizeof(tr));
 if(!patch_abs_jump(gHost+0x52b70,sizeof(pro),(void*)dodge_set_alpha77))return 0;
 dodgeReady77=1;return 1;
}
void BTWCombat_DodgeReset77(void){
 /* Next live native alpha update restores a surviving local skeleton. */
 dodgeUntil77=dodgeSoundAt77=0;dodgeDepth77=0;memset(dodgeMagic77,0,sizeof(dodgeMagic77));
 dodgeAnim77=dodgeRoot77=0;dodgeApplied77=0;dodgeNativeAlpha77=1.f;
}
#endif
