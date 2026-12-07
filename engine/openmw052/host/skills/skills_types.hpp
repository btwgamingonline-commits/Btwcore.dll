#pragma once
#include <string>
namespace BTW { namespace Skills {
struct Profile { bool ready=false,enabled=false,handEnabled=false; int projectiles=1,maxProjectiles=1,spread=0,speed=100,castSpeed=100,homing=0,ricochet=0,split=0,chain=0,dropTop=0; std::string primary,secondary,right,left; };
struct CombatLevels { int chance=0,power=0,attackSpeed=0; bool dual=false; bool summonCritical=false; int summonBlood=0,spirit=0,offense=0; unsigned mageRanks=0; };
}}
