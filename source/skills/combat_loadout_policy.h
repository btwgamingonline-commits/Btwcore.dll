#ifndef BTW_COMBAT_LOADOUT_POLICY_H
#define BTW_COMBAT_LOADOUT_POLICY_H
/* RC74 slot policy, shared by equip validation and native shield removal. */
enum { BTW_ITEM_EMPTY, BTW_ITEM_OTHER, BTW_ITEM_ONEHAND, BTW_ITEM_TWOHAND,
       BTW_ITEM_LAUNCHER, BTW_ITEM_THROWN, BTW_ITEM_SHIELD, BTW_ITEM_LIGHT };
/* TES3 ESM::Weapon::Type (WPDT.mType). Ranged and ammo retain native slots. */
static int btw_weapon_kind(short type){
 switch(type){
  case 0:case 1:case 3:case 7:return BTW_ITEM_ONEHAND;
  case 2:case 4:case 5:case 6:case 8:return BTW_ITEM_TWOHAND;
  case 9:case 10:return BTW_ITEM_LAUNCHER;
  case 11:return BTW_ITEM_THROWN;
  default:return BTW_ITEM_OTHER;
 }
}
static int btw_loadout_weapon(int kind){
 return kind>=BTW_ITEM_ONEHAND&&kind<=BTW_ITEM_THROWN;
}
static int btw_loadout_melee(int kind){
 return kind==BTW_ITEM_ONEHAND||kind==BTW_ITEM_TWOHAND;
}
/* The right-hand item may wield alone. The second slot is governed by the
   actual pair, including the case where the heavy item is in the right hand. */
static int btw_pair_weapon_allowed(int mode,int thrown,int right,int left){
 if(left==BTW_ITEM_THROWN)return thrown&&right!=BTW_ITEM_LAUNCHER&&right!=BTW_ITEM_OTHER&&right!=BTW_ITEM_SHIELD&&
    (right!=BTW_ITEM_TWOHAND||mode==2);
 if(!btw_loadout_melee(left))return left!=BTW_ITEM_LAUNCHER;
 if(mode==2)return right==BTW_ITEM_EMPTY||btw_loadout_melee(right)||right==BTW_ITEM_THROWN;
 return mode==1&&left==BTW_ITEM_ONEHAND&&
    (right==BTW_ITEM_ONEHAND||right==BTW_ITEM_EMPTY||(right==BTW_ITEM_THROWN&&thrown));
}
static int btw_shield_conflict74(int right,int draw){
 return right==BTW_ITEM_LAUNCHER||right==BTW_ITEM_THROWN||right==BTW_ITEM_TWOHAND||
        (right==BTW_ITEM_EMPTY&&draw==1); /* native Weapon draw + no WEAP = fists */
}
static int btw_heavy_shield_id216(const char *id){
 if(!id)return 0;
 const char *prefix="hard_";
 for(;*prefix;prefix++,id++){
  unsigned c=(unsigned char)*id;
  if(c>='A'&&c<='Z')c+='a'-'A';
  if(c!=(unsigned char)*prefix)return 0;
 }
 return 1;
}
static int btw_loadout_allowed(int right,int left){
 if((btw_loadout_weapon(right)&&left==BTW_ITEM_LIGHT)||
    (btw_loadout_weapon(left)&&right==BTW_ITEM_LIGHT))return 0;
 if((right==BTW_ITEM_THROWN&&left==BTW_ITEM_SHIELD)||
    (left==BTW_ITEM_THROWN&&right==BTW_ITEM_SHIELD))return 0;
 if(right==BTW_ITEM_LAUNCHER&&(btw_loadout_weapon(left)||left==BTW_ITEM_SHIELD||left==BTW_ITEM_LIGHT))return 0;
 if(left==BTW_ITEM_LAUNCHER&&(btw_loadout_weapon(right)||right==BTW_ITEM_SHIELD||right==BTW_ITEM_LIGHT))return 0;
 if((right==BTW_ITEM_TWOHAND&&left==BTW_ITEM_SHIELD)||
    (left==BTW_ITEM_TWOHAND&&right==BTW_ITEM_SHIELD))return 0;
 return 1; /* In particular: ordinary 1H + shield and paired 2H remain valid. */
}
#endif
