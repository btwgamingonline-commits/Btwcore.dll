#ifndef BTW_ARROW_DAMAGE87_H
#define BTW_ARROW_DAMAGE87_H
#include "arrow_policy87.h"
int BTWSkills_ArrowProfile87(const void*,int*);
void BTWSkills_ArrowInflict87(const void*,const void*,const float*,const float*);
void BTWSkills_WeaponInflict205(const void*,const void*,const float*,const float*,int);
typedef void(*ArrowNativeHit87)(const PtrABI*,const PtrABI*,const PtrABI*,const PtrABI*,const float*,float);
typedef void(*ArrowAdjust87)(float*,const PtrABI*,const PtrABI*);
static ArrowNativeHit87 arrowNativeHit87;static ArrowAdjust87 arrowNativeAdjust87;
typedef struct{PtrABI attacker,victim,projectile;int levels[3];float raw;unsigned valid,consumed;}ArrowScope87;
#define ARROW_DEPTH87 8u
static ArrowScope87 arrowScopes87[ARROW_DEPTH87];static unsigned arrowDepth87,arrowMagicDepth87;
static float arrowMagicValues87[3];
static void weapon_elements205(const PtrABI*a,const PtrABI*v,const float*pos,float fire,int poison){
 float previous[3];memcpy(previous,arrowMagicValues87,sizeof(previous));
 float values[3]={fire,50.f*poison*combat_attribute_damage215(a),0.f};
 memcpy(arrowMagicValues87,values,sizeof(values));++arrowMagicDepth87;
 BTWSkills_WeaponInflict205(a,v,pos,values,poison*3);
 --arrowMagicDepth87;memcpy(arrowMagicValues87,previous,sizeof(previous));
}
#ifndef ARROW_SMITH_ACTIVE102
#define ARROW_SMITH_ACTIVE102() 0
#endif
int BTWCombat_ArrowMagicActive87(void){return (arrowMagicDepth87||ARROW_SMITH_ACTIVE102())&&GetCurrentThreadId()==gGameplayThread;}
static float arrow_magic_multiplier87(short effect,const PtrABI*t,const PtrABI*c,float native){
 (void)t;(void)c;if(!arrowMagicDepth87||GetCurrentThreadId()!=gGameplayThread)return native;
 int i=effect==14?0:effect==27?1:effect==15?2:-1;
 return i<0?native:native*arrowMagicValues87[i];
}
static int arrow_handle_hit87(CriticalOnHit68,void*,const PtrABI*,float,unsigned char,const PtrABI*,const PtrABI*,const float*,unsigned char);
static void arrow_projectile_hit87(const PtrABI*a,const PtrABI*v,const PtrABI*w,const PtrABI*p,const float*pos,float strength){
 if(!arrowNativeHit87)return;
 if(GetCurrentThreadId()!=gGameplayThread){arrowNativeHit87(a,v,w,p,pos,strength);return;}
 unsigned depth=++arrowDepth87;
 if(depth<=ARROW_DEPTH87){ArrowScope87*s=arrowScopes87+depth-1;memset(s,0,sizeof(*s));
  if(readable(a,sizeof(*a))&&readable(v,sizeof(*v))&&readable(p,sizeof(*p))&&local_attack(a)&&BTWSkills_ArrowProfile87(a,s->levels)){
   s->attacker=*a;s->victim=*v;s->projectile=*p;s->valid=a->mRef&&v->mRef&&p->mRef;
  }
 }
 arrowNativeHit87(a,v,w,p,pos,strength);
 if(depth<=ARROW_DEPTH87)memset(arrowScopes87+depth-1,0,sizeof(ArrowScope87));--arrowDepth87;
}
static void arrow_adjust87(float*damage,const PtrABI*w,const PtrABI*a){
 arrowNativeAdjust87(damage,w,a);
 if(GetCurrentThreadId()==gGameplayThread&&arrowDepth87&&arrowDepth87<=ARROW_DEPTH87&&damage&&*damage>0.f&&*damage<1.e30f){
  ArrowScope87*s=arrowScopes87+arrowDepth87-1;
  if(s->valid&&critical_same68(a,&s->attacker))s->raw=*damage; /* after combined weapon+ammo+Strength, before normal resistance */
 }
}
static int arrow_damage_install87(void){
 static const unsigned char pro[]={0x48,0x8b,0xc4,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
 static const unsigned char call[]={0xe8,0xab,0xac,0xff,0xff};
 if(!readable(gHost+0x39d950u,sizeof(pro))||memcmp(gHost+0x39d950u,pro,sizeof(pro))||!readable(gHost+0x39dc40u,5)||memcmp(gHost+0x39dc40u,call,5))return 0;
 void*tr=make_trampoline(gHost+0x39d950u,sizeof(pro));unsigned char*relay=alloc_relay_near(gHost+0x39dc40u,(void*)arrow_adjust87);if(!tr||!relay)return 0;
 intptr_t delta=(intptr_t)relay-(intptr_t)(gHost+0x39dc45u);if(delta<(-2147483647LL-1LL)||delta>2147483647LL)return 0;
 arrowNativeHit87=(ArrowNativeHit87)tr;arrowNativeAdjust87=(ArrowAdjust87)(gHost+0x3988f0u);
 unsigned char after[5]={0xe8};int32_t rel=(int32_t)delta;memcpy(after+1,&rel,4);
 if(!patch_bytes(gHost+0x39dc40u,after,5))return 0;
 if(!patch_abs_jump(gHost+0x39d950u,sizeof(pro),(void*)arrow_projectile_hit87)){patch_bytes(gHost+0x39dc40u,call,5);return 0;}
 return 1;
}
#endif
