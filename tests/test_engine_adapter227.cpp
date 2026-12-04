#include "engine227_fixture.hpp"
#include "btwcombat227.hpp"
#include <cassert>
#include <iostream>
using namespace MWMechanics;
using namespace MWMechanics::Btw227;

static void publish()
{
    serverGlobal("btw_ob_session",11);serverGlobal("btw_ob_challenge",21);
    serverGlobal("btw_sf_protocol",9);serverGlobal("btw_sf_oblivion",11);
    serverGlobal("btw_sf_oblivionchallenge",21);serverGlobal("btw_sf_brutalepoch225",31);
    serverGlobal("btw_sf_nativeepoch227",31);serverGlobal("btw_sf_consumeepoch",31);
}

int main()
{
    MWWorld::CellStore cell,otherCell;
    MWWorld::Ref attacker,defender,attackerWeapon,defenderWeapon,shield;
    attacker.stats.id=1;defender.stats.id=2;
    attackerWeapon.klass.kind=defenderWeapon.klass.kind=MWWorld::Weapon;shield.klass.kind=MWWorld::Armor;
    MWWorld::Ptr a(&attacker,&cell),d(&defender,&cell),w(&attackerWeapon),dw(&defenderWeapon);
    SceneUtil::PositionAttitudeTransform node;
    defender.data.base=&node;attacker.data.position.pos={0,5,0};
    defender.inv.slots[MWWorld::InventoryStore::Slot_CarriedRight]=dw;
    attacker.inv.slots[MWWorld::InventoryStore::Slot_CarriedRight]=w;
    player=a;defender.stats.ai.target=a;
    assert(!permitted());assert(!guardInput(d,true));
    publish();assert(permitted());guardInput(d,false);
    assert(guardInput(d,true));assert(guardArmed(d));
    tickActor(d,.1f,true);assert(parryContact(a,d,w,20.f));
    assert(defender.stats.fatigue.current<96.f&&defenderWeapon.condition==80&&wearCalls==1);
    assert(attacker.attack.block&&defender.stats.block&&takeParryVisual(d)&&!takeParryVisual(d));
    assert(!parryContact(a,d,w,20.f)&&wearCalls==1);
    assert(counterReady(d,a));counterStarted(d,a);assert(!counterReady(d,a));
    std::cout<<"PASS production adapter: physical block, durability, fatigue, stock Attack result and one NPC counter\n";

    defender.stats.block=false;guardInput(d,false);assert(guardInput(d,true));
    attacker.local=false;assert(!parryContact(a,d,w,20.f)&&wearCalls==1);
    assert(!canGuardTarget(d,a)&&!counterReady(d,a));
    defender.local=false;const auto fatigue=defender.stats.fatigue.current;
    assert(presentConfirmedWeaponBlock(d,true,true,0.f));tickActor(d,.02f,true);
    assert(takeParryVisual(d)&&wearCalls==1&&defender.stats.fatigue.current==fatigue);
    assert(!counterReady(d,a)&&!presentConfirmedWeaponBlock(d,true,true,6.f));
    std::cout<<"PASS production adapter: remote confirmed result is presentation only, no duplicate cost or counter\n";

    defender.local=attacker.local=true;defender.stats.block=false;guardInput(d,false);
    defender.inv.slots[MWWorld::InventoryStore::Slot_CarriedLeft]=MWWorld::Ptr(&shield);
    assert(!guardInput(d,true)&&!parryContact(a,d,w,12.f));
    nativeBlockConfirmed(a,d,12.f);assert(counterReady(d,a));counterStarted(d,a);
    defender.inv.slots[MWWorld::InventoryStore::Slot_CarriedLeft]={};
    guardInput(d,false);assert(guardInput(d,true));
    attackerWeapon.weapon.mData.mType=ESM::Weapon::MarksmanBow;assert(!parryContact(a,d,w,12.f));
    attackerWeapon.weapon.mData.mType=0;attacker.data.position.pos={0,-5,0};assert(!parryContact(a,d,w,12.f));
    attacker.data.position.pos={0,5,0};MWWorld::Ptr crossed(&attacker,&otherCell);assert(!parryContact(crossed,d,w,12.f));
    serverGlobal("btw_sf_nativeepoch227",0);assert(!permitted()&&!parryContact(a,d,w,12.f));
    assert(wearCalls==1);
    publish();mwmp::Main::get().network.connected=false;assert(!guardInput(d,true));
    assert(!permitted());mwmp::Main::get().network.connected=true;
    resetPermission();assert(!permitted());
    std::cout<<"PASS production adapter: native shield precedence, ranged/rear/cell rejection and disconnect/revocation\n";

    publish();assert(permitted()&&!movementPermitted());
    assert(!sprintInput(a,true,true));serverGlobal("btw_sf_moveepoch227",31);assert(movementPermitted());
    sprintInput(a,false,true);assert(sprintInput(a,true,true));
    const float before=attacker.stats.fatigue.current;
    assert(std::abs(sprintSpeed(a,100.f,.2f,true,.5f)-130.f)<.001f);
    assert(std::abs(attacker.stats.fatigue.current-(before-1.f))<.001f);
    assert(sprintSpeed(a,100.f,.2f,false,.5f)==100.f);
    assert(!sprintInput(d,true,true));
    const float beforeImpact=defender.stats.fatigue.current;
    assert(landingImpact(d,25.f));assert(defender.stats.fatigue.current==beforeImpact-8.75f);
    defender.local=false;assert(replicaLanding(d));
    const float replicaFatigue=defender.stats.fatigue.current;
    assert(!landingImpact(d,25.f)&&defender.stats.fatigue.current==replicaFatigue);
    serverGlobal("btw_sf_moveepoch227",0);assert(!movementPermitted()&&permitted());
    assert(sprintSpeed(a,100.f,.2f,true,.5f)==100.f&&!replicaLanding(d));
    std::cout<<"PASS production adapter: independent movement grant, actual sprint fatigue and owner-only impact\n";
}
