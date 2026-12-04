/* Source-level integration with TES3MP 0.8.1. GPL-3.0-only. */
#ifndef BTW_ENGINE_COMBAT227_HPP
#define BTW_ENGINE_COMBAT227_HPP
#include <string>

namespace MWWorld { class Ptr; }
namespace MWMechanics::Btw227
{
    void resetPermission();
    void serverGlobal(const std::string& name,int value);
    bool permitted();
    // Same equipment and server grant as physical parry; no shield override.
    bool weaponParryAvailable(const MWWorld::Ptr& actor);
    // Called by the original input/AI/controller paths, never a new NPC loop.
    bool guardInput(const MWWorld::Ptr& actor,bool pressed,bool controlsAllowed=true);
    bool guardArmed(const MWWorld::Ptr& actor);
    bool canGuardTarget(const MWWorld::Ptr& actor,const MWWorld::Ptr& target);
    void tickActor(const MWWorld::Ptr& actor,float dt,bool controllerReady);
    bool parryContact(const MWWorld::Ptr& attacker,const MWWorld::Ptr& defender,
        const MWWorld::Ptr& incoming,float damage);
    void nativeBlockConfirmed(const MWWorld::Ptr& attacker,const MWWorld::Ptr& defender,float damage);
    bool counterReady(const MWWorld::Ptr& actor,const MWWorld::Ptr& target);
    void counterStarted(const MWWorld::Ptr& actor,const MWWorld::Ptr& target);
    // Presentation of an already resolved attack. Never charges fatigue,
    // authorizes a counter or computes a second hit on an observer.
    bool presentConfirmedWeaponBlock(const MWWorld::Ptr& defender,bool block,bool success,float damage);
    bool takeParryVisual(const MWWorld::Ptr& actor);
    bool movementPermitted();
    bool corpsePermitted();
    bool sprintGesture(const MWWorld::Ptr& actor,float forward,float dt,bool controlsAllowed);
    bool sprintInput(const MWWorld::Ptr& actor,bool pressed,bool controlsAllowed);
    float sprintSpeed(const MWWorld::Ptr& actor,float ordinarySpeed,float dt,bool eligible,float encumbrance);
    bool replicaLanding(const MWWorld::Ptr& actor);
    bool landingImpact(const MWWorld::Ptr& actor,float appliedDamage);
}
#endif
