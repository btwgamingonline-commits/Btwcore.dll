#ifndef BTW_ARROW_SKILLS87_H
#define BTW_ARROW_SKILLS87_H
#include "arrow_policy87.h"
/* Server-only per-character globals reuse the authenticated combat epoch.
   No UI-open requirement, no client selected spell or supplied damage. */
int BTWSkills_ArrowProfile87(const void*ptr,int*out){
 if(out)memset(out,0,3*sizeof(int));
 if(!out||!ptr||!host||!enabled||GetCurrentThreadId()!=uiThread||!sf_critical_profile_abi68()||!readable(ptr,sizeof(SfPtr)))return 0;
 const SfPtr*a=ptr;SfPtr local={0};void*player=0;
 if(sf_world_player_ptr(&local)&&local.mRef==a->mRef){void*m=CRIT68_NATIVE(void*(*)(void),0x46e760u)();if(m)player=CRIT68_NATIVE(void*(*)(void*),0x2ad480u)(m);}
 else if(CRIT68_NATIVE(unsigned char(*)(const SfPtr*),0x3df000u)(a))player=CRIT68_NATIVE(void*(*)(const SfPtr*),0x3deb30u)(a);
 char suffix[64],key[96];int epoch=0,version=0,packed=0;
 if(!player||!sf_critical_name_key68(player,suffix)||!global("btw_ce68",&epoch)||epoch<=0)return 0;
 _snprintf(key,sizeof(key),"btw_cv68_%s",suffix);if(!global(key,&version)||version!=epoch)return 0;
 _snprintf(key,sizeof(key),"btw_ca87_%s",suffix);if(!global(key,&packed)||packed<0||(packed&~4095))return 0;
 for(unsigned i=0;i<3;i++){out[i]=(packed>>(i*4))&15;if(out[i]>10){memset(out,0,3*sizeof(int));return 0;}}
 return out[0]||out[1]||out[2];
}
static void sf_inflictWeapon205(const void*casterV,const void*targetV,const float*position,const float*values,int poisonSeconds,const char*name){
 const SfPtr*caster=casterV,*target=targetV;if(!host||!caster||!target||!target->mRef||!values)return;
 SfEnam items[3];unsigned n=0;static const short ids[3]={14,27,15};
 for(unsigned i=0;i<3;i++)if(values[i]>0.f&&values[i]<1.e30f){items[n++]=(SfEnam){ids[i],-1,-1,2,0,i==1?poisonSeconds:0,1,1};}
 if(!n)return;SfEffectList effects={items,items+n,items+n};
 unsigned char obj[0x90] __attribute__((aligned(16)));memset(obj,0,sizeof(obj));
 ((void(*)(void*,const SfPtr*,const SfPtr*,unsigned char,unsigned char))(host+SF_CASTSPELL_CTOR_RVA))(obj,caster,target,0,0);
 obj[0x30u]=poisonSeconds>0; /* CastSpell::mStack follows the two Ptrs. */
 sf_assign_native((NativeString*)(obj+0x38),"btw_arrow87");sf_assign_native((NativeString*)(obj+0x58),name);
 if(position&&readable(position,12))memcpy(obj+0x78,position,12);
 ((void(*)(void*,const SfPtr*,const SfPtr*,const void*,int,unsigned char,unsigned char))(host+SF_CASTSPELL_INFLICT_RVA))(obj,target,caster,&effects,2,0,1);
 ((void(*)(void*))(host+SF_NATIVE_STRING_DTOR_RVA))(obj+0x58);((void(*)(void*))(host+SF_NATIVE_STRING_DTOR_RVA))(obj+0x38);
}
void BTWSkills_ArrowInflict87(const void*caster,const void*target,const float*position,const float*values){
 sf_inflictWeapon205(caster,target,position,values,0,"Стихийный снаряд");
}
void BTWSkills_WeaponInflict205(const void*caster,const void*target,const float*position,const float*values,int poisonSeconds){
 sf_inflictWeapon205(caster,target,position,values,poisonSeconds,poisonSeconds?"Ядовитая кромка":"Пламенная хватка");
}
#endif
