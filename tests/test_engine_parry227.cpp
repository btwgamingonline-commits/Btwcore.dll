#include "btwparrypolicy227.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>

using namespace MWMechanics::Btw227;

static void snapshot(Permission& p,unsigned session=11,unsigned challenge=21,unsigned epoch=31)
{
    p.received("btw_ob_session",session);
    p.received("btw_ob_challenge",challenge);
    p.received("btw_sf_protocol",9);
    p.received("btw_sf_oblivion",session);
    p.received("btw_sf_oblivionchallenge",challenge);
    p.received("btw_sf_brutalepoch225",epoch);
    p.received("btw_sf_nativeepoch227",epoch);
    p.received("btw_sf_consumeepoch",epoch);
}

static void auth()
{
    Permission p;
    assert(!p.enabled(true));
    snapshot(p);assert(p.enabled(true)&&!p.enabled(false)&&!p.movementEnabled(true));
    p.received("btw_sf_moveepoch227",31);assert(p.movementEnabled(true));
    const auto generation=p.generation;
    snapshot(p);p.received("quest_progress",55);assert(generation==p.generation);
    p.received("BTW_SF_NATIVEEPOCH227",0);assert(!p.enabled(true));
    p.received("btw_sf_nativeepoch227",31);assert(p.enabled(true));
    p.received("btw_ob_challenge",22);assert(!p.enabled(true));
    p.received("btw_sf_oblivionchallenge",22);assert(!p.enabled(true));
    snapshot(p,11,22,32);assert(p.enabled(true));
    p.received("btw_sf_protocol",8);assert(!p.enabled(true));
    snapshot(p,11,22,32);assert(p.enabled(true));
    p.received("btw_sf_brutalepoch225",0);assert(!p.enabled(true));
    snapshot(p,11,22,32);p.reset();assert(!p.enabled(true));
    std::cout<<"PASS server grant, native opt-in, revocation and session change\n";
}

static Contact contact()
{
    Contact c;
    c.permission=c.attackerLocal=c.defenderLocal=c.physicalMelee=c.eligible=c.sameCell=true;
    c.weapon=103;c.facing=1.f;c.fatigue=c.maximum=100.f;c.damage=20.f;
    return c;
}

static void guard()
{
    ActorState s;s.bind(1,11,21);
    const auto c=contact();
    assert(!resolve(s,c).blocked);
    s.input(true,true,c.weapon);assert(s.armed);
    s.advance(.1f,true,c.weapon);
    const auto r=resolve(s,c);assert(r.blocked&&std::abs(r.cost-4.9f)<1e-4f&&s.visual);
    assert(!resolve(s,c).blocked);
    s.input(true,true,c.weapon);assert(!s.armed);
    s.input(false,true,c.weapon);s.input(true,true,c.weapon);
    s.advance(.46f,true,c.weapon);assert(!resolve(s,c).blocked);
    s.input(false,true,c.weapon);s.input(true,true,c.weapon);
    s.bind(1,11,22);assert(!s.armed&&s.held);
    s.input(true,true,c.weapon);assert(!s.armed);
    s.input(false,true,c.weapon);s.input(true,true,c.weapon);
    s.bind(1,12,22);assert(!s.armed&&s.held);
    s.input(false,true,c.weapon);s.input(true,true,c.weapon);
    s.advance(.01f,true,c.weapon+1);assert(!s.armed);
    s.input(false,true,c.weapon);s.input(true,false,c.weapon);
    s.input(true,true,c.weapon);assert(!s.armed);
    s.cancel(true);s.bind(2,12,22);s.input(true,true,c.weapon);assert(!s.armed);
    std::cout<<"PASS one timed physical guard per press; cell, actor, weapon, menu and epoch reset\n";
}

static void invalidContacts()
{
    auto valid=contact();ActorState s;s.bind(1,11,21);s.input(true,true,valid.weapon);
    const auto reject=[&](Contact c){assert(!resolve(s,c).blocked&&s.armed);};
    Contact c=valid;c.permission=false;reject(c);
    c=valid;c.attackerLocal=false;reject(c);
    c=valid;c.defenderLocal=false;reject(c);
    c=valid;c.physicalMelee=false;reject(c);
    c=valid;c.eligible=false;reject(c);
    c=valid;c.sameCell=false;reject(c);
    c=valid;c.weapon++;reject(c);
    c=valid;c.facing=.49f;reject(c);
    c=valid;c.facing=std::numeric_limits<float>::quiet_NaN();reject(c);
    c=valid;c.fatigue=1.f;reject(c);
    c=valid;c.damage=0.f;reject(c);
    c=valid;c.damage=std::numeric_limits<float>::infinity();reject(c);
    c=valid;c.damage=100.f;const auto out=resolve(s,c);assert(out.blocked&&out.cost==8.f);
    std::cout<<"PASS authority, physical melee, facing, valid resource and capped-cost checks\n";
}

static void counter()
{
    ActorState s;s.bind(1,11,21);
    s.scheduleCounter(51);assert(s.counterReady(51)&&!s.counterReady(52));
    s.scheduleCounter(52);assert(!s.counterReady(52));
    assert(s.consumeCounter(51)&&!s.consumeCounter(51));
    s.scheduleCounter(52);s.advance(.86f,false,0);assert(!s.counterReady(52));
    s.scheduleCounter(52);s.bind(2,11,21);assert(!s.counterReady(52));
    std::cout<<"PASS single target, single native counter opportunity and timeout\n";
}

static void movement()
{
    SprintState s;
    assert(sprint(s,true,.2f,100.f,100.f,.5f).speedMultiplier==1.f);
    s.input(true,true);
    auto r=sprint(s,true,.2f,100.f,100.f,.5f);
    assert(std::abs(r.speedMultiplier-1.3f)<1e-5f&&std::abs(r.fatigueCost-1.f)<1e-5f);
    assert(sprint(s,false,.2f,100.f,100.f,.5f).fatigueCost==0.f);
    assert(sprint(s,true,.4f,100.f,100.f,.5f).speedMultiplier==1.f);
    assert(sprint(s,true,.2f,12.f,100.f,.5f).speedMultiplier==1.f&&s.exhausted);
    assert(sprint(s,true,.2f,100.f,100.f,.5f).speedMultiplier==1.f);
    s.input(false,true);s.input(true,true);assert(!s.exhausted);
    assert(sprint(s,true,.2f,100.f,100.f,.5f).speedMultiplier>1.f);
    const auto light=landing(true,5.f,100.f,60.f,100.f);assert(!light.knockdown&&light.fatigueCost==0.f);
    const auto heavy=landing(true,25.f,100.f,60.f,100.f);assert(heavy.knockdown&&std::abs(heavy.fatigueCost-8.75f)<.001f);
    auto tired=landing(true,12.f,100.f,20.f,100.f);assert(tired.knockdown);
    auto replica=landing(false,25.f,100.f,60.f,100.f);assert(!replica.knockdown&&replica.fatigueCost==0.f);
    std::cout<<"PASS sprint budget, exhaustion latch, severe landing and replica resource ownership\n";
}

int main(){auth();guard();invalidContacts();counter();movement();}
