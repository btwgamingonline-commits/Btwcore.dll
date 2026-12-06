/* Test the actual bounded policy used by the engine controllers. */
#include "btwparrypolicy227.hpp"
#include <cassert>
#include <iostream>
#include <limits>

using namespace MWMechanics::Btw227;
int main()
{
    Permission p;
    p.received("btw_ob_session",101);
    p.received("btw_ob_challenge",202);
    p.received("btw_sf_oblivion",101);
    p.received("btw_sf_oblivionchallenge",202);
    p.received("btw_sf_protocol",9);
    p.received("btw_sf_consumeepoch",303);
    p.received("btw_sf_brutalepoch225",303);
    p.received("btw_sf_nativeepoch227",303);
    assert(p.enabled(true)&&!p.livingEnabled(true)&&!p.clinchEnabled(true)&&!p.finishEnabled(true));
    p.received("btw_sf_livingepoch231",303);
    assert(p.livingEnabled(true)&&!p.clinchEnabled(true)&&!p.finishEnabled(true)&&!p.corpseEnabled(true)&&!p.movementEnabled(true));
    p.received("btw_sf_clinchepoch231",303);
    assert(p.clinchEnabled(true)&&!p.finishEnabled(true));
    p.received("btw_sf_finishepoch231",303);
    assert(p.finishEnabled(true)&&!p.finishEnabled(false));
    assert(!p.brutalEnabled(true));
    p.received("btw_sf_brutal44epoch",304);assert(!p.brutalEnabled(true));
    p.received("btw_sf_brutal44epoch",303);assert(p.brutalEnabled(true)&&!p.brutalEnabled(false));
    p.received("btw_sf_brutal44epoch",0);assert(!p.brutalEnabled(true)&&p.finishEnabled(true));
    p.received("btw_sf_brutal44epoch",303);
    p.received("btw_ob_challenge",203);
    assert(!p.enabled(true)&&!p.livingEnabled(true)&&!p.clinchEnabled(true)&&!p.finishEnabled(true));
    assert(!p.brutalEnabled(true));
    p.reset();assert(!p.enabled(true));
    for(auto role:{PairRole::ClinchHold,PairRole::ClinchReact,PairRole::FinishStrike,PairRole::FinishVictim})
        assert(pairRole(pairGroup(role))==role);
    assert(pairRole("knockdown")==PairRole::None&&pairRole("btw_finish_strike231x")==PairRole::None);
    PairLease a,b,c;
    assert(beginPair(a,b,PairRole::ClinchHold,PairRole::ClinchReact));
    assert(a.locks()&&b.locks()&&!beginPair(a,c,PairRole::ClinchHold,PairRole::ClinchReact));
    assert(!c.active()&&a.takeVisual()==PairRole::ClinchHold&&a.takeVisual()==PairRole::None);
    assert(a.takeNetwork()==PairRole::ClinchHold&&a.takeNetwork()==PairRole::None);
    a.advance(.2f);a.advance(.2f);a.advance(.1f);assert(!a.active());
    b.advance(std::numeric_limits<float>::quiet_NaN());assert(!b.active());
    assert(!beginPair(a,a,PairRole::ClinchHold,PairRole::ClinchReact));
    assert(beginPair(a,b,PairRole::FinishStrike,PairRole::FinishVictim)&&a.locks()&&!b.locks());
    assert(b.takeNetwork()==PairRole::FinishVictim&&b.takeNetwork()==PairRole::None);
    a.advance(.3f);assert(!a.active()); // bound lost frames
    ActorState owner;
    owner.bind(11,21,31);owner.pair.begin(PairRole::ClinchHold);
    owner.bind(11,21,32);assert(!owner.pair.active());
    owner.pair.begin(PairRole::ClinchHold);owner.bind(12,21,32);assert(!owner.pair.active());
    owner.input(true,false,0);owner.guardCancel=true;
    owner.input(false,false,0);assert(!owner.guardCancel);
    assert(clinchEntryCost(0,0,50,100)>11.99f&&clinchEntryCost(0,0,50,100)<=12.f);
    assert(!clinchEntryCost(1.f,0,100,100)&&!clinchEntryCost(0,1.f,100,100)&&!clinchEntryCost(0,0,14.9f,100));
    owner.clinchCooldown=.1f;assert(owner.needsTick());
    owner.advance(.15f,false,0);assert(owner.clinchCooldown==0.f);
    assert(closeContact(64.f*64.f,20.f,.8f,.8f));
    assert(!closeContact(97.f*97.f,20.f,.8f,.8f)&&!closeContact(64.f*64.f,49.f,.8f,.8f));
    assert(!closeContact(64.f*64.f,20.f,.1f,.8f));
    auto result=finishDamage(8,10,100,50,100);
    assert(result.executed&&result.damage==10);
    result=finishDamage(15,10,100,50,100);assert(result.executed&&result.damage==15);
    assert(!finishDamage(5,10,100,50,100).executed);
    assert(!finishDamage(20,20,100,50,100).executed);
    assert(!finishDamage(8,10,100,10,100).executed);
    assert(!finishDamage(0,10,100,50,100).executed);
    assert(!finishDamage(8,10,std::numeric_limits<float>::infinity(),50,100).executed);
    LivingPoseLease pose;pose.begin(false);
    for(int i=0;i<4;++i)assert(pose.step(.2f,true,true,true,true));
    assert(!pose.step(.1f,true,true,true,true));
    pose.begin(false);assert(!pose.step(.02f,true,true,true,false));
    pose.begin(true);assert(pose.step(.02f,true,true,true,false));
    assert(!pose.step(.02f,true,false,true,false));
    pose.begin(true);assert(!pose.step(.02f,false,true,true,false));
    std::cout<<"PASS BTW231 independent grants, pair lease/one-shot cues, bounded final damage, live fall lifetime, session/cell cleanup\n";
}
