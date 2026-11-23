#ifndef BTW_REANIMATE_COMBAT73_H
#define BTW_REANIMATE_COMBAT73_H
/* Direct internal calls; no public PE export, detour or Windows import. */
void BTWSkills_ReanimateAnimation73(void*,void*,unsigned,unsigned,int);
static const char *const r73DeathGroups[]={"death1","death2","death3","death4","death5","swimdeath","swimdeathknockdown","swimdeathknockout","deathknockdown","deathknockout"};
int BTWCombat_ReanimateBegin73(void*anim,int death){
 if(!gInstalled||!gAnimPlayOriginal||!gAnimGetInfoOriginal||!combat_throw_live_npc(anim))return 0;
 int first=death>=38&&death<=47?death-38:0;
 /* TES3MP character.hpp: Priority_Persistent (scripted) = 13. */
 int priority[4]={13,13,13,13};NativeString start,stop,group;
 ns_borrow_c(&start,"start");ns_borrow_c(&stop,"stop");
 for(int attempt=0;attempt<10;attempt++){
  int index=(first+attempt)%10;ns_borrow_c(&group,r73DeathGroups[index]);
  gAnimPlayOriginal(anim,&group,priority,15,0,-2.f,&start,&stop,.99f,0,0);
  if(gAnimGetInfoOriginal(anim,&group,0,0))return index+1;
 }
 return 0;
}
int BTWCombat_ReanimateAdvance73(void*anim,int group,int cancel){
 if(group<1||group>10||!gAnimGetInfoOriginal)return 0;
 NativeString name;ns_borrow_c(&name,r73DeathGroups[group-1]);float progress=1.f,speed=0.f;
 int present=gAnimGetInfoOriginal(anim,&name,&progress,&speed);
 int done=present&&speed<0.f&&progress<=.001f;
 if(cancel||done)((AnimDisableFn)(gHost+0x4d3f0u))(anim,&name);
 return done;
}
void BTWCombat_ReanimateAura73(void*anim,int enable){
 static const unsigned char add[]={0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55};
 static const unsigned char rem[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89,0x7c,0x24,0x20};
 if(!gInstalled||memcmp(gHost+0x49bf0,add,sizeof(add))||memcmp(gHost+0x50290,rem,sizeof(rem)))return;
 ((void(*)(void*,int))(gHost+0x50290))(anim,0x425473);
 if(enable){NativeString model,empty;ns_borrow_c(&model,"meshes\\btw\\reanimate73\\raise_aura.nif");ns_borrow_c(&empty,"");
  /* Finite effect, renewed every2s; never enters native looping-spell sync. */
  ((void(*)(void*,const NativeString*,int,unsigned char,const NativeString*,const NativeString*))(gHost+0x49bf0))(anim,&model,0x425473,0,&empty,&empty);
 }
}
static void combat_reanimate_after73(void*anim){
 if(!gInstalled||!combat_throw_live_npc(anim)||!readable(anim,0x100))return;
 PtrABI a;memcpy(&a,(char*)anim+0xe0,sizeof(a));if(!a.mRef||!readable(a.mRef,0x24))return;
 BTWSkills_ReanimateAnimation73(anim,*(void**)((char*)anim+0x48),*(unsigned*)((char*)a.mRef+0x18),*(unsigned*)((char*)a.mRef+0x20),BTWCombat_ActorAlive(&a));
}
#endif
