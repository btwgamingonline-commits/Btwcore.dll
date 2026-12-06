/* Source-level integration with TES3MP 0.8.1. GPL-3.0-only. */
#ifndef BTW_ENGINE_COMBAT227_HPP
#define BTW_ENGINE_COMBAT227_HPP
#include <string>
#include <cstdint>
#include "btwstate231.hpp"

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
    inline constexpr const char* guardCancelAnimation="btw_guard_cancel44";
    bool takeGuardCancel(const MWWorld::Ptr& actor);
    void guardAfterWindupCancel(const MWWorld::Ptr& actor);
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
    bool brutalPermitted();
    const char* directionalStrike(const MWWorld::Ptr& actor,float side,float forward);
    bool corpsePermitted();
    bool livingPermitted();
    unsigned presentationGeneration();
    bool pairPermitted(PairRole role);
    bool pairLocked(const MWWorld::Ptr& actor);
    PairRole takePairVisual(const MWWorld::Ptr& actor);
    PairRole takePairNetwork(const MWWorld::Ptr& actor);
    // Scope of the existing, successful NPC melee hit. Nested callbacks cannot
    // consume the outer hit or manufacture a second hit.
    class FinisherContact
    {
        FinisherContact* mPrevious=nullptr;
        std::uintptr_t mActor=0,mTarget=0,mWeapon=0;
        bool mEligible=false,mConsumed=false,mCanAdrenaline=false,mPowered=false,mCommitted=false;
        float mStrength=0.f;
        friend float finishResolvedDamage(const MWWorld::Ptr&,const MWWorld::Ptr&,const MWWorld::Ptr&,float);
        friend void recordHealthLoss(const MWWorld::Ptr&,const MWWorld::Ptr&,const MWWorld::Ptr&,float,float);
    public:
        FinisherContact(const MWWorld::Ptr&,const MWWorld::Ptr&,const MWWorld::Ptr&,bool,float,float);
        ~FinisherContact();
        FinisherContact(const FinisherContact&)=delete;
        FinisherContact& operator=(const FinisherContact&)=delete;
    };
    float finishResolvedDamage(const MWWorld::Ptr& attacker,const MWWorld::Ptr& target,
        const MWWorld::Ptr& weapon,float damage);
    void recordHealthLoss(const MWWorld::Ptr& attacker,const MWWorld::Ptr& target,const MWWorld::Ptr& weapon,
        float loss,float maximum);
    bool sprintGesture(const MWWorld::Ptr& actor,float forward,float dt,bool controlsAllowed);
    bool sprintInput(const MWWorld::Ptr& actor,bool pressed,bool controlsAllowed);
    float sprintSpeed(const MWWorld::Ptr& actor,float ordinarySpeed,float dt,bool eligible,float encumbrance);
    float slideSpeed(const MWWorld::Ptr& actor,float ordinarySpeed,float dt,bool eligible,bool sprinting,
        bool sneaking,float forward,float side);
    bool sliding(const MWWorld::Ptr& actor);
    void jumpFatigue(const MWWorld::Ptr& actor);
    bool replicaLanding(const MWWorld::Ptr& actor);
    bool landingImpact(const MWWorld::Ptr& actor,float appliedDamage);
}
#endif
