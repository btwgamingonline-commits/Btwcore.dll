#ifndef BTW_NECRO_EQUIPMENT_NATIVE81_H
#define BTW_NECRO_EQUIPMENT_NATIVE81_H
int BTWSkills_SummonDual81(const void*);
#ifndef NECRO81_NATIVE
#define NECRO81_NATIVE(T,R) ((T)(gHost+(R)))
#endif
static int necro_weapon_hash81(const NativeString*id,unsigned a,unsigned b){
 const unsigned char*t=(const unsigned char*)ns_data(id);if(!t||!id->size||id->size>192u)return 0;
 uint64_t x=1,y=7;for(size_t i=0;i<id->size;i++){unsigned c=t[i];if(c>='A'&&c<='Z')c+=32;x=(x*131u+c)%8388606u;y=(y*137u+c)%8388606u;}
 return x+1u==a&&y+1u==b;
}
static int necro_is_copy81(const PtrABI*p){
 const NativeString*id=0;return eligible_offhand_ptr(p)&&weapon_info(p,0,&id)&&ns_data(id)&&strstr(ns_data(id),"_btw_necro_left81")!=0;
}
static int necro_copy_hash81(const PtrABI*p,unsigned*a,unsigned*b){
 const NativeString*id=0;if(!necro_is_copy81(p)||!weapon_info(p,0,&id))return 0;
 const char*t=strstr(ns_data(id),"_btw_necro_left81_");if(!t)return 0;t+=sizeof("_btw_necro_left81_")-1u;
 unsigned value[2]={0,0};for(unsigned k=0;k<2;k++){
  unsigned count=0;while(*t>='0'&&*t<='9'){
   if(++count>7)return 0;value[k]=value[k]*10u+(unsigned)(*t++-'0');if(value[k]>8388607u)return 0;
  }
  if(!count||!value[k]||(k?*t!=0:*t!='_'))return 0;if(!k)t++;
 }
 *a=value[0];*b=value[1];return 1;
}
static int necro_restore_equipment81(const PtrABI*a){
 unsigned h1=0,h2=0;if(!gInventoryEquipOriginal||!BTWSkills_SummonDual81(a))return 0;
 void*inv=actor_inventory(a);if(!inv)return 0;
 PtrABI right={0},left={0};const NativeString*id=0;
 int goodLeft=slot_ptr(inv,SLOT_LEFT,&left)&&necro_copy_hash81(&left,&h1,&h2);
 int goodRight=slot_ptr(inv,SLOT_RIGHT,&right)&&eligible_offhand_ptr(&right)&&weapon_info(&right,0,&id)&&h1&&necro_weapon_hash81(id,h1,h2);
 if(goodRight&&goodLeft&&right.mRef!=left.mRef)return 1;
 /* SET/authority changes can clear slots, and stock autoEquip may select the
    copy first. Only existing, server-supplied items are equipped here. No add,
    count write, search through the world or retained iterator is involved. */
 unsigned char it[0x100],end[0x100],r[0x100],l[0x100];memset(it,0,sizeof(it));memset(end,0,sizeof(end));
 NECRO81_NATIVE(void*(*)(void*,void*,int),0x28eac0u)(inv,it,0xffff);
 NECRO81_NATIVE(void*(*)(void*,void*),RVA_INV_END)(inv,end);
 int foundRight=0,foundLeft=0;
 /* First locate the server-created copy and its embedded base-record hashes.
    Their names add no per-UID globals or unbounded client global-map entries. */
 for(unsigned n=0;n<512u&&NECRO81_NATIVE(unsigned char(*)(const void*,const void*),RVA_ITER_NE)(it,end);n++){
  PtrABI item={0};NECRO81_NATIVE(void*(*)(const void*,PtrABI*),RVA_ITER_DEREF)(it,&item);
  if(necro_copy_hash81(&item,&h1,&h2)){memcpy(l,it,sizeof(l));foundLeft=1;break;}
  NECRO81_NATIVE(void*(*)(void*),0x28bdc0u)(it);
 }
 if(!foundLeft)return 0;
 NECRO81_NATIVE(void*(*)(void*,void*,int),0x28eac0u)(inv,it,0xffff);
 for(unsigned n=0;n<512u&&NECRO81_NATIVE(unsigned char(*)(const void*,const void*),RVA_ITER_NE)(it,end);n++){
  PtrABI item={0};NECRO81_NATIVE(void*(*)(const void*,PtrABI*),RVA_ITER_DEREF)(it,&item);
  if(eligible_offhand_ptr(&item)&&weapon_info(&item,0,&id)&&necro_weapon_hash81(id,h1,h2)){memcpy(r,it,sizeof(r));foundRight=1;break;}
  NECRO81_NATIVE(void*(*)(void*),0x28bdc0u)(it);
 }
 if(!foundRight||!foundLeft)return 0;
 void*previous=necroEquipInventory81;necroEquipInventory81=inv;
 if(!goodRight)gInventoryEquipOriginal(inv,SLOT_RIGHT,r,a);
 if(!goodLeft)gInventoryEquipOriginal(inv,SLOT_LEFT,l,a);
 necroEquipInventory81=previous;
 return 1;
}
#endif
