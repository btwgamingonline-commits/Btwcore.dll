#ifndef BTW_SMITH_COMBAT102_H
#define BTW_SMITH_COMBAT102_H
#include "damage_math134.h"
/* Secondary damage executes only on the victim/cell authority. No player HP
 * arithmetic, temporary debuffs or outbound duplicate PlayerAttack. */
typedef struct{PtrABI attacker,target;float fire;unsigned active,cancelFire;}SmithScope102;
static SmithScope102 smithScope102;static unsigned smithReady102;
static int smith_active102(void){return smithScope102.active&&GetCurrentThreadId()==gGameplayThread;}
static void smith_receipt102(float damage,unsigned success){(void)damage;if(smith_active102()&&!success)smithScope102.cancelFire=1;}
static float smith_magic102(short effect,const PtrABI*t,const PtrABI*c,float native){
 if(!smith_active102()||effect!=14||!readable(t,sizeof(*t))||!readable(c,sizeof(*c))||
    !forge_same49(t,&smithScope102.target)||!forge_same49(c,&smithScope102.attacker))return native;
 float factor=native;if(!(factor>=0.f&&factor<1.e30f))return 0.f;
 if(factor<1.f)factor+=(1.f-factor)*.25f;
 return factor*smithScope102.fire;
}
static float smith_armor102(void*cl,const PtrABI*a){
 if(!readable(cl,8)||!readable(*(void**)cl,0x190))return 0.f;
 float armor=((float(*)(void*,const PtrABI*))(*(void***)cl)[0x188/8])(cl,a);
 if(smith_active102()&&forge_same49(a,&smithScope102.target)&&armor>0.f&&armor<1.e30f)armor*=.75f;
 return armor;
}
static int smith_install102(void){
 if(smithReady102)return 1;
 static const unsigned sites[]={0x33f094u,0x334709u};static const unsigned char expected[]={0xff,0x90,0x88,0x01,0,0};
 unsigned char original[2][6],after[2][6];unsigned char*relays[2]={0};
 static const unsigned char normal[]={0x40,0x53,0x56,0x57,0x48,0x81,0xec,0x90,0,0,0};
 if(memcmp(gHost+0x39e6a0,normal,sizeof(normal)))return 0;
 for(unsigned i=0;i<2;i++){
  if(memcmp(gHost+sites[i],expected,6))return 0;memcpy(original[i],gHost+sites[i],6);
  relays[i]=alloc_relay_near(gHost+sites[i],smith_armor102);if(!relays[i])return 0;
  intptr_t delta=(intptr_t)relays[i]-(intptr_t)(gHost+sites[i]+5);if(delta<(-2147483647LL-1LL)||delta>2147483647LL)return 0;
  after[i][0]=0xe8;int32_t d=(int32_t)delta;memcpy(after[i]+1,&d,4);after[i][5]=0x90;
 }
 for(unsigned i=0;i<2;i++)if(!patch_bytes(gHost+sites[i],after[i],6)){
  for(unsigned j=i+1;j>0;j--)patch_bytes(gHost+sites[j-1],original[j-1],6);return 0;
 }
 smithReady102=1;return 1;
}
extern int BTWPartyRules_Allied102(const void*,const void*);
extern void BTWSkills_SmithInflict102(const void*,const void*,const float*);
#ifndef SMITH_NORMAL_NATIVE102
#define SMITH_NORMAL_NATIVE102(t,a,w,d) ((void(*)(const PtrABI*,const PtrABI*,const PtrABI*,float*))(gHost+0x39e6a0))(t,a,w,d)
#endif
static float smith_normal102(const PtrABI*target,const PtrABI*weapon,float raw){
 if(!(raw>0.f&&raw<1.e30f)||!weapon->mRef)return 0.f;
 PtrABI empty={0};float damage=raw;
 SMITH_NORMAL_NATIVE102(target,&empty,weapon,&damage);
 if(!(damage>=0.f&&damage<1.e30f))return 0.f;
 if(damage<raw)damage+=(raw-damage)*.25f;return damage;
}
int BTWCombat_SmithDamage102(const void*casterV,const void*targetV,float right,float left,unsigned level,unsigned crit,const float*position){
 const PtrABI*caster=casterV,*target=targetV;
 if(smithScope102.active||!smithReady102||!gInstalled||!gGameplayThread||GetCurrentThreadId()!=gGameplayThread||!readable(caster,sizeof(*caster))||!readable(target,sizeof(*target))||forge_same49(caster,target)||level<1||level>10||!(crit==100||(crit>=200&&crit<=450&&crit%25==0))||!(right>0.f&&right<=83886.07f)||!(left>=0.f&&left<=83886.07f)||!readable(position,12)||!shield_actor68(caster,0)||!shield_actor68(target,0)||!local_attack(target))return 0;
 if(!BTWCombat_ActorAlive(target)||BTWPartyRules_Allied102(target,caster))return 1;
 PtrABI r={0},l={0};short type=0;void*inventory=actor_inventory(caster);
 if(!slot_ptr(inventory,SLOT_RIGHT,&r)||!weapon_info(&r,&type,0)||type<0||type>8)return 0;
 if(left>0.f&&(!slot_ptr(inventory,SLOT_LEFT,&l)||!weapon_info(&l,&type,0)||type<0||type>8))return 0;
 float mult=(float)crit*.01f*(1.f+.01f*BTWSkills_Spirit205(caster,0))*combat_attribute_damage215(caster);
 unsigned offense=BTWSkills_Offense205(caster);
 float physical,fire;sf_smith_slam205(right+left,(int)level,(int)(offense&15u),(int)((offense>>4)&15u),&physical,&fire);
 float share=physical/(right+left)*mult;
 physical=smith_normal102(target,&r,right*share)+(left>0.f?smith_normal102(target,&l,left*share):0.f);
 SmithScope102 before=smithScope102;smithScope102=(SmithScope102){*caster,*target,fire*mult,1,0};
 /* Isolate all five owning strings from any pending primary attack. onHit may
  * assign target IDs; those temporary strings are destroyed before restoring
  * the untouched byte snapshot. LocalActor/Player stats remain native. */
 unsigned char saved[ATTACK_SIZE];unsigned char*attack=local_attack(caster);
 static const unsigned strings[]={0x08u,0x30u,0x68u,0x88u,0xa8u};
 if(attack){memcpy(saved,attack,sizeof(saved));memset(attack,0,ATTACK_SIZE);for(unsigned i=0;i<5;i++)ns_make_sso((NativeString*)(attack+strings[i]),"");attack[ATTACK_HIT]=attack[0x105]=1;}
 void*cl=*(void**)((char*)target->mRef+8);CriticalOnHit68 original=*(void**)cl==gHost+0x7bd2c0u?criticalNpcOriginal68:criticalCreatureOriginal68;PtrABI empty={0};
 critical_on_hit68(original,cl,target,physical,1,&empty,caster,position,1);
 if(attack){for(unsigned i=0;i<5;i++)ns_destroy((NativeString*)(attack+strings[i]));memcpy(attack,saved,sizeof(saved));}
 if(!smithScope102.cancelFire&&BTWCombat_ActorAlive(target))BTWSkills_SmithInflict102(caster,target,position);
 smithScope102=before;return 1;
}
void BTWCombat_SmithCritical102(const void*caster){
 PtrABI weapon={0};if(readable(caster,sizeof(weapon))&&slot_ptr(actor_inventory(caster),SLOT_RIGHT,&weapon))skill_impact101(caster,0,&weapon,1);
}
void BTWAudio119_Play(int);
void BTWCombat_SmithVisual102(const void*actorV,unsigned level,const float*pos,int network){
 const PtrABI*actor=actorV;if(!gInstalled||!gGameplayThread||GetCurrentThreadId()!=gGameplayThread||level<1||level>10||!readable(pos,12))return;
 for(unsigned i=0;i<3;i++)if(!(pos[i]>=-8000000.f&&pos[i]<=8000000.f))return;
 typedef struct{const void*ref,*cell;float p[3];ULONGLONG at;}SmithVisual115;
 static SmithVisual115 recent115[32];static unsigned next115;
 ULONGLONG now=GetTickCount64();
 if(actor&&readable(actor,sizeof(*actor)))for(unsigned i=0;i<32;i++){
  SmithVisual115*r=recent115+i;float dx=r->p[0]-pos[0],dy=r->p[1]-pos[1],dz=r->p[2]-pos[2];
  if(r->at&&now-r->at<1650&&r->ref==actor->mRef&&r->cell==actor->mCell&&dx*dx+dy*dy+dz*dz<=256.f)return;
 }
 static ULONGLONG active[32];unsigned slot=32;for(unsigned i=0;i<32;i++)if(!active[i]||now-active[i]>=1650){slot=i;break;}if(slot==32)return;
 void*world=0;void*env=*(void**)(gHost+0x98a010u);if(readable(env,8))world=*(void**)env;if(!readable(world,0xb68) )return;
 static const unsigned char sig[]={0x0f,0xb6,0x44,0x24,0x30,0x48,0x8b,0x89,0x60,0x0b,0,0};if(memcmp(gHost+0x2728c0,sig,sizeof(sig)))return;
 void*render=*(void**)((char*)world+0xb60);void*manager=readable(render,0xe8)?*(void**)((char*)render+0xe0):0;void*resources=readable(manager,0x20)?*(void**)((char*)manager+0x18):0;void*scene=readable(resources,8)?*(void**)resources:0;if(!scene)return;
 void*parent=forge_material_resolve55()?FX_AS_GROUP55(*(void**)((char*)manager+0x10)):0;
 unsigned before=parent?fxChildren55(parent):~0u;NativeString name,empty;ns_borrow_c(&name,"meshes\\btw\\smith102\\slam.nif");ns_make_sso(&empty,"");
 TR96_SPAWN(world,&name,&empty,pos,(264.f+44.f*(float)(level-1))/100.f);active[slot]=now;BTWAudio119_Play(0);
 if(actor&&readable(actor,sizeof(*actor))){SmithVisual115*r=recent115+next115++%32;*r=(SmithVisual115){actor->mRef,actor->mCell,{pos[0],pos[1],pos[2]},now};}
 void*effect=trNewEffect129(parent,before);if(effect)TR96_MATERIAL(scene,effect);
 /* Server Smith(pid,level,pos,token) is the sole observer publisher.
  * Sending an extra CB5 here duplicated the same accepted impact. */
 (void)network;(void)actor;
}
#endif
/* Observer playback is cosmetic: never call SmithDamage or onHit here. */
void BTWCombat_EntityVisual107(const void*actorV,unsigned kind,unsigned hand,unsigned level,const float*position){
 const PtrABI*actor=actorV;if(!gInstalled||!gGameplayThread||GetCurrentThreadId()!=gGameplayThread||!readable(actor,sizeof(*actor))||!BTWCombat_ActorAlive(actor)||hand<1||hand>2)return;
 if(kind==9){BTWCombat_SmithVisual102(actor,level,position,0);return;}
 static const char*keys[]={"","fxc","fxs","fxt","fxi","fxb","fxm","fxg","fxend"};if(kind<1||kind>8)return;
 CombatTag tag;memset(&tag,0,sizeof(tag));tag.hand=(int)hand;memcpy(tag.kind,keys[kind],strlen(keys[kind])+1);combat_forge_receive(actor,&tag);
 if(kind==4)BTWSkills_CritSound101();else if(kind==6)BTWSkills_MagicCritSound107();
}
