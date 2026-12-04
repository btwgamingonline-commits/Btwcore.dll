#include "btwparrypolicy227.hpp"
#include <cassert>
#include <iostream>
using MWMechanics::Btw227::Permission;
int main()
{
    Permission p;
    // Local fixture of the existing received-server state, not a login or
    // network test. The real engine still checks its admitted connection.
    p.session=p.spellSession=3;p.challenge=p.spellChallenge=4;
    p.consume=p.grant=p.nativeGrant=p.movementGrant=5;p.protocol=9;
    assert(p.movementEnabled(true));
    assert(!p.corpseEnabled(true));
    p.received("btw_sf_corpseepoch230",5);
    assert(p.corpseEnabled(true)&&!p.corpseEnabled(false));
    p.received("btw_sf_moveepoch227",0);
    assert(!p.movementEnabled(true)&&p.corpseEnabled(true));
    p.received("btw_sf_corpseepoch230",0);
    assert(!p.corpseEnabled(true));
    p.received("btw_sf_corpseepoch230",5);
    p.received("btw_ob_session",6);
    assert(!p.corpseEnabled(true));
    p.reset();assert(!p.corpseEnabled(true)&&!p.movementEnabled(true));
    std::cout<<"PASS independent corpse opt-in and session revocation\n";
}
