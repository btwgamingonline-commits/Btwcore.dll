/* Source-level integration with TES3MP 0.8.1. GPL-3.0-only.
 * The existing owner calculates contact; other clients display its result.
 * No new packet family, memory hooks, periodic actor enumeration or invented
 * attack. Cross-authority guard arbitration is deliberately not guessed. */
#include "btwcombat227.hpp"
#include "btwparrypolicy227.hpp"
#include "../../../../../source/brutalcombat/BTWBrutal44.h"
#include "creaturestats.hpp"
#include "actorutil.hpp"
#include "combat.hpp"
#include "aisequence.hpp"
#include "../mwbase/environment.hpp"
#include "../mwbase/mechanicsmanager.hpp"
#include "../mwbase/world.hpp"
#include "../mwrender/animation.hpp"
#include "../mwworld/class.hpp"
#include "../mwworld/inventorystore.hpp"
#include "../mwmp/Main.hpp"
#include "../mwmp/LocalPlayer.hpp"
#include "../mwmp/Networking.hpp"
#include "../mwmp/MechanicsHelper.hpp"
#include <components/esm/loadarmo.hpp>
#include <components/esm/loadskil.hpp>
#include <components/esm/loadweap.hpp>
#include <components/sceneutil/positionattitudetransform.hpp>
#include <osg/Vec2>
#include <chrono>

namespace MWMechanics::Btw227
{
    namespace
    {
        Permission permission;
        struct PlayerSlide
        {
            BtwSlide44 policy{};
            unsigned generation=0;
            std::uintptr_t actor=0,cell=0;
            osg::Vec2f position;
            float elapsed=0.f,speed=0.f,runningSpeed=0.f;
            bool sampled=false;
        };
        PlayerSlide playerSlide;
        struct PlayerAdrenaline
        {
            BtwAdrenaline44 meter{};
            unsigned generation=0;
            std::uintptr_t actor=0,cell=0;
        };
        PlayerAdrenaline adrenaline;
        thread_local FinisherContact* finishContact=nullptr;
        bool validActor(const MWWorld::Ptr& actor)
        {
            return !actor.isEmpty()&&actor.getClass().isActor()&&
                actor.getRefData().getCount()>0&&actor.getRefData().isEnabled()&&actor.isInCell();
        }
        bool local(const MWWorld::Ptr& actor)
        {
            return validActor(actor)&&MechanicsHelper::getLocalAttack(actor)!=nullptr;
        }
        bool melee(const MWWorld::Ptr& item)
        {
            if(item.isEmpty()||item.getTypeName()!=typeid(ESM::Weapon).name())return false;
            const auto type=item.get<ESM::Weapon>()->mBase->mData.mType;
            return type>=ESM::Weapon::ShortBladeOneHand&&type<=ESM::Weapon::AxeTwoHand;
        }
        MWWorld::Ptr equippedMelee(const MWWorld::Ptr& actor)
        {
            if(!validActor(actor)||!actor.getClass().hasInventoryStore(actor))return {};
            auto& inv=actor.getClass().getInventoryStore(actor);
            auto right=inv.getSlot(MWWorld::InventoryStore::Slot_CarriedRight);
            if(right==inv.end())return {};
            MWWorld::Ptr item=*right;
            return melee(item)&&item.getClass().getItemHealth(item)>0?item:MWWorld::Ptr{};
        }
        MWWorld::Ptr parryWeapon(const MWWorld::Ptr& actor)
        {
            auto item=equippedMelee(actor);
            if(item.isEmpty())return {};
            auto& inv=actor.getClass().getInventoryStore(actor);
            auto left=inv.getSlot(MWWorld::InventoryStore::Slot_CarriedLeft);
            if(left!=inv.end()&&left->getTypeName()==typeid(ESM::Armor).name())return {};
            return item;
        }
        bool eligible(const MWWorld::Ptr& actor,const MWWorld::Ptr& weapon)
        {
            if(weapon.isEmpty())return false;
            const auto& s=actor.getClass().getCreatureStats(actor);
            return !s.isDead()&&!s.isParalyzed()&&!s.getKnockedDown()&&!s.getHitRecovery()&&!s.getBlock()&&
                !pairLocked(actor)&&
                s.getDrawState()==DrawState_Weapon&&
                !MWBase::Environment::get().getMechanicsManager()->isAttackingOrSpell(actor)&&
                s.getFatigue().getCurrent()>0.f;
        }
        std::uintptr_t weaponKey(const MWWorld::Ptr& item)
        {
            return item.isEmpty()?0:reinterpret_cast<std::uintptr_t>(item.mRef);
        }
        std::uintptr_t cellKey(const MWWorld::Ptr& actor)
        {
            return reinterpret_cast<std::uintptr_t>(actor.getCell());
        }
        ActorState& state(const MWWorld::Ptr& actor)
        {
            return actor.getClass().getCreatureStats(actor).btwCombat227();
        }
        void bind(ActorState& s,const MWWorld::Ptr& actor)
        {
            s.bind(permission.generation,reinterpret_cast<std::uintptr_t>(actor.mRef),cellKey(actor));
        }
        bool attached(const ActorState& s,const MWWorld::Ptr& actor)
        {
            return s.generation==permission.generation&&s.actor==reinterpret_cast<std::uintptr_t>(actor.mRef)&&s.cell==cellKey(actor);
        }
        bool sameSpace(const MWWorld::Ptr& a,const MWWorld::Ptr& b)
        {
            return validActor(a)&&validActor(b)&&a.getCell()==b.getCell();
        }
        std::uint64_t combatTime()
        {
            using namespace std::chrono;
            return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
        }
        bool bindAdrenaline(const MWWorld::Ptr& player)
        {
            if(!permission.brutalEnabled(true)||!permitted()||!local(player)||
                player.getClass().getCreatureStats(player).isDead())
            {
                adrenaline={};
                return false;
            }
            const auto actor=reinterpret_cast<std::uintptr_t>(player.mRef);
            const auto cell=cellKey(player);
            if(adrenaline.generation!=permission.generation||adrenaline.actor!=actor||adrenaline.cell!=cell)
                adrenaline={{},permission.generation,actor,cell};
            return true;
        }
        float facing(const MWWorld::Ptr& attacker,const MWWorld::Ptr& defender)
        {
            auto node=defender.getRefData().getBaseNode();
            if(!node)return -1.f;
            osg::Vec3f delta=attacker.getRefData().getPosition().asVec3()-
                defender.getRefData().getPosition().asVec3();
            osg::Vec3f direction=node->getAttitude()*osg::Vec3f(0,1,0);
            delta.z()=direction.z()=0.f;
            if(delta.length2()<1.e-6f||direction.length2()<1.e-6f)return -1.f;
            delta.normalize();direction.normalize();
            return delta*direction;
        }
        int actorId(const MWWorld::Ptr& actor)
        {
            return actor.getClass().getCreatureStats(actor).getActorId();
        }
        bool grounded(const MWWorld::Ptr& actor)
        {
            auto* world=MWBase::Environment::get().getWorld();
            return world&&world->isOnGround(actor)&&!world->isSwimming(actor)&&!world->isFlying(actor);
        }
        bool canPair(const MWWorld::Ptr& a,const MWWorld::Ptr& b,bool finisher)
        {
            if(!sameSpace(a,b)||a==b||!local(a)||!local(b)||!a.getClass().isNpc()||!b.getClass().isNpc())return false;
            const auto& first=a.getClass().getCreatureStats(a);
            const auto& second=b.getClass().getCreatureStats(b);
            if(first.isDead()||second.isDead()||first.isParalyzed()||second.isParalyzed()||
                first.getKnockedDown()||(!finisher&&second.getKnockedDown())||!grounded(a)||!grounded(b))return false;
            auto* world=MWBase::Environment::get().getWorld();
            auto* firstAnim=world->getAnimation(a);auto* secondAnim=world->getAnimation(b);
            return firstAnim&&secondAnim&&firstAnim->canBtwPair()&&secondAnim->canBtwPair();
        }
        void tryClinch(const MWWorld::Ptr& attacker,const MWWorld::Ptr& defender)
        {
            if(!pairPermitted(PairRole::ClinchHold)||!canPair(attacker,defender,false))return;
            const auto delta=attacker.getRefData().getPosition().asVec3()-defender.getRefData().getPosition().asVec3();
            if(!closeContact(delta.x()*delta.x()+delta.y()*delta.y(),delta.z(),
                facing(defender,attacker),facing(attacker,defender)))return;
            auto& a=state(defender);auto& b=state(attacker);bind(a,defender);bind(b,attacker);
            auto& stats=defender.getClass().getCreatureStats(defender);
            auto fatigue=stats.getFatigue();
            const bool extended=permission.brutalEnabled(true);
            const float cost=extended?clinchEntryCost(a.clinchCooldown,b.clinchCooldown,
                fatigue.getCurrent(),fatigue.getModified()):0.f;
            if(extended&&cost<=0.f)return;
            if(beginPair(a.pair,b.pair,PairRole::ClinchHold,PairRole::ClinchReact))
            {
                a.input(false,false,0);b.input(false,false,0);
                if(extended)
                {
                    fatigue.setCurrent(fatigue.getCurrent()-cost);
                    stats.setFatigue(fatigue);
                    a.clinchCooldown=6.f;
                    b.clinchCooldown=15.f;
                }
            }
        }
        bool livePair(const MWWorld::Ptr& actor,const ActorState& s)
        {
            if(!s.pair.active()||!attached(s,actor)||!pairPermitted(s.pair.role)||!local(actor))return false;
            const auto& stats=actor.getClass().getCreatureStats(actor);
            if(s.pair.role==PairRole::FinishVictim)return stats.isDead()&&!stats.isDeathAnimationFinished();
            return !stats.isDead()&&!stats.isParalyzed()&&!stats.getKnockedDown()&&grounded(actor);
        }
    }

    void resetPermission(){permission.reset();playerSlide={};adrenaline={};}
    void serverGlobal(const std::string& name,int value){permission.received(name,value);}
    bool permitted()
    {
        // The stock network connection and its authenticated login must be
        // operational. The original BTW server still decides admission.
        if(!permission.enabled(true)||!mwmp::Main::isInitialized())return false;
        const auto& mp=mwmp::Main::get();
        auto* player=mp.getLocalPlayer();
        auto* network=mp.getNetworking();
        return network&&network->isConnected()&&player&&player->isLoggedIn();
    }
    bool weaponParryAvailable(const MWWorld::Ptr& actor)
    {
        return permitted()&&local(actor)&&!parryWeapon(actor).isEmpty()&&
            !actor.getClass().getCreatureStats(actor).isDead();
    }
    bool guardInput(const MWWorld::Ptr& actor,bool pressed,bool controlsAllowed)
    {
        if(!validActor(actor))return false;
        auto& s=state(actor);
        if(!pressed&&!s.held&&!s.armed)return false;
        if(!permitted()||!local(actor)){s.cancel(pressed);return false;}
        bind(s,actor);
        if(!pressed||!controlsAllowed){s.guardCancel=false;s.input(pressed,false,0);return false;}
        auto weapon=parryWeapon(actor);
        const bool pressedNow=!s.held;
        s.input(pressed,eligible(actor,weapon),weaponKey(weapon));
        if(pressedNow&&!s.armed&&!weapon.isEmpty()&&actor==getPlayer()&&permission.brutalEnabled(true))
            s.guardCancel=true;
        return s.armed;
    }
    bool takeGuardCancel(const MWWorld::Ptr& actor)
    {
        if(!brutalPermitted()||!local(actor)||actor!=getPlayer())return false;
        auto& current=state(actor);
        if(!current.held||!attached(current,actor))return false;
        const bool requested=current.guardCancel;
        current.guardCancel=false;
        return requested;
    }
    void guardAfterWindupCancel(const MWWorld::Ptr& actor)
    {
        auto& current=state(actor);
        auto weapon=parryWeapon(actor);
        current.held=false;
        current.input(true,eligible(actor,weapon),weaponKey(weapon));
    }
    bool guardArmed(const MWWorld::Ptr& actor)
    {
        if(!permitted()||!validActor(actor))return false;
        const auto& s=state(actor);
        return s.armed&&attached(s,actor);
    }
    bool canGuardTarget(const MWWorld::Ptr& actor,const MWWorld::Ptr& target)
    {
        return permitted()&&sameSpace(actor,target)&&actor!=target&&local(actor)&&local(target)&&
            actor.getClass().isNpc()&&!parryWeapon(actor).isEmpty()&&
            !equippedMelee(target).isEmpty();
    }
    void tickActor(const MWWorld::Ptr& actor,float dt,bool controllerReady)
    {
        if(!validActor(actor))return;
        auto& s=state(actor);
        if(adrenaline.meter.exchanged&&actor==getPlayer()&&bindAdrenaline(actor))
        {
            const auto now=combatTime();
            const auto recent=now-adrenaline.meter.exchangeAt;
            const bool action=s.armed||MWBase::Environment::get().getMechanicsManager()->isAttackingOrSpell(actor);
            btw_adrenaline_step44(&adrenaline.meter,now,recent<=5000u||(action&&recent<=20000u),action);
        }
        if(!s.needsTick())return;
        if(!permitted()){s.cancel(s.held);return;}
        bind(s,actor);
        if(s.pair.active())
        {
            if(!livePair(actor,s))s.pair.clear();
            else s.pair.advance(dt);
        }
        if(!local(actor)){
            // Replicas may have a pending presentation from a confirmed
            // block; preserve only that cosmetic edge until consumed.
            s.input(s.held,false,0);s.counterWindow=0.f;s.counterTarget=-1;
            return;
        }
        auto& stats=actor.getClass().getCreatureStats(actor);
        if(stats.isDead()){
            const auto pair=s.pair;s.clear();bind(s,actor);
            if(pair.role==PairRole::FinishVictim)s.pair=pair;
            return;
        }
        if(actor!=getPlayer()&&!stats.getAiSequence().isInCombat()){
            s.input(false,false,0);s.counterTarget=-1;s.counterWindow=0;
        }
        if(s.held||s.armed){
            auto weapon=parryWeapon(actor);
            s.advance(dt,controllerReady&&eligible(actor,weapon),weaponKey(weapon));
        }else s.advance(dt,false,0);
    }
    bool parryContact(const MWWorld::Ptr& attacker,const MWWorld::Ptr& defender,
        const MWWorld::Ptr& incoming,float damage)
    {
        if(!permitted()||!sameSpace(attacker,defender)||attacker==defender||
            !melee(incoming)||!local(attacker)||!local(defender))return false;
        auto weapon=parryWeapon(defender);
        auto& s=state(defender);bind(s,defender);
        auto& stats=defender.getClass().getCreatureStats(defender);
        auto fatigue=stats.getFatigue();
        Contact hit;
        hit.permission=hit.attackerLocal=hit.defenderLocal=hit.physicalMelee=hit.sameCell=true;
        hit.eligible=eligible(defender,weapon);hit.weapon=weaponKey(weapon);
        hit.facing=facing(attacker,defender);hit.fatigue=fatigue.getCurrent();
        hit.maximum=fatigue.getModified();hit.damage=damage;
        const auto result=resolve(s,hit);
        if(!result.blocked)return false;
        fatigue.setCurrent(fatigue.getCurrent()-result.cost);
        stats.setFatigue(fatigue);
        // Actual weapon condition, not a fabricated shield or animation.
        reduceWeaponCondition(damage,true,weapon,defender);
        stats.setBlock(true);
        MechanicsHelper::getLocalAttack(attacker)->block=true;
        if(defender!=getPlayer()&&defender.getClass().isNpc())
            s.scheduleCounter(actorId(attacker));
        tryClinch(attacker,defender);
        return true;
    }
    void nativeBlockConfirmed(const MWWorld::Ptr& attacker,const MWWorld::Ptr& defender,float damage)
    {
        if(!permitted()||!(damage>0.f)||!sameSpace(attacker,defender)||attacker==defender||
            !local(attacker)||!local(defender)||defender==getPlayer()||
            !defender.getClass().isNpc())return;
        auto& s=state(defender);bind(s,defender);
        s.scheduleCounter(actorId(attacker));
    }
    bool counterReady(const MWWorld::Ptr& actor,const MWWorld::Ptr& target)
    {
        if(!permitted()||!validActor(actor))return false;
        const auto& s=state(actor);
        if(s.counterWindow<=0.f||!attached(s,actor))return false;
        if(!sameSpace(actor,target)||!local(actor)||!local(target)||
            actor==getPlayer()||!actor.getClass().isNpc())return false;
        const auto& stats=actor.getClass().getCreatureStats(actor);
        return !pairLocked(actor)&&!stats.isDead()&&!stats.isParalyzed()&&!stats.getKnockedDown()&&!stats.getHitRecovery()&&
            stats.getDrawState()==DrawState_Weapon&&stats.getAiSequence().isInCombat(target)&&
            !target.getClass().getCreatureStats(target).isDead()&&
            !equippedMelee(actor).isEmpty()&&s.counterReady(actorId(target));
    }
    void counterStarted(const MWWorld::Ptr& actor,const MWWorld::Ptr& target)
    {
        if(counterReady(actor,target)){
            state(actor).consumeCounter(actorId(target));
            state(actor).input(false,false,0);
        }
    }
    bool presentConfirmedWeaponBlock(const MWWorld::Ptr& defender,bool block,bool success,float damage)
    {
        if(!permitted()||!validActor(defender)||!block||!success||damage!=0.f||
            parryWeapon(defender).isEmpty())return false;
        auto& s=state(defender);bind(s,defender);s.visual=true;
        defender.getClass().getCreatureStats(defender).setBlock(true);
        return true;
    }
    bool takeParryVisual(const MWWorld::Ptr& actor)
    {
        if(!validActor(actor))return false;
        auto& s=state(actor);
        const bool visual=permitted()&&s.visual&&attached(s,actor);
        s.visual=false;return visual;
    }

    bool movementPermitted(){return permitted()&&permission.movementEnabled(true);}
    bool brutalPermitted(){return permitted()&&permission.brutalEnabled(true);}
    const char* directionalStrike(const MWWorld::Ptr& actor,float side,float forward)
    {
        if(!brutalPermitted()||!local(actor)||actor!=getPlayer())return nullptr;
        const int direction=btw_brutal_direction44(side,forward);
        return direction==1?"slash":direction==2?"thrust":nullptr;
    }
    bool corpsePermitted(){return permitted()&&permission.corpseEnabled(true);}
    bool livingPermitted(){return permitted()&&permission.livingEnabled(true);}
    unsigned presentationGeneration(){return permission.generation;}
    bool pairPermitted(PairRole role)
    {
        return (isClinch(role)||isFinish(role))&&permitted()&&
            (isClinch(role)?permission.clinchEnabled(true):permission.finishEnabled(true));
    }
    bool pairLocked(const MWWorld::Ptr& actor)
    {
        if(!permission.clinchEnabled(true)&&!permission.finishEnabled(true))return false;
        if(!validActor(actor))return false;
        const auto& s=state(actor);
        return s.pair.locks()&&livePair(actor,s);
    }
    PairRole takePairVisual(const MWWorld::Ptr& actor)
    {
        if(!permission.clinchEnabled(true)&&!permission.finishEnabled(true))return PairRole::None;
        if(!validActor(actor))return PairRole::None;
        auto& s=state(actor);
        return livePair(actor,s)?s.pair.takeVisual():PairRole::None;
    }
    PairRole takePairNetwork(const MWWorld::Ptr& actor)
    {
        if(!permission.clinchEnabled(true)&&!permission.finishEnabled(true))return PairRole::None;
        if(!validActor(actor))return PairRole::None;
        auto& s=state(actor);
        return livePair(actor,s)?s.pair.takeNetwork():PairRole::None;
    }
    FinisherContact::FinisherContact(const MWWorld::Ptr& attacker,const MWWorld::Ptr& target,
        const MWWorld::Ptr& weapon,bool healthDamage,float damage,float strength)
        :mPrevious(finishContact)
    {
        if(healthDamage&&damage>0.f&&melee(weapon)&&sameSpace(attacker,target)&&attacker!=target&&
            target!=getPlayer()&&local(attacker)&&local(target)&&target.getClass().isNpc())
        {
            const auto& victim=target.getClass().getCreatureStats(target);
            if(!victim.isDead()&&victim.getAiSequence().isInCombat(attacker))
            {
                mActor=reinterpret_cast<std::uintptr_t>(attacker.mRef);
                mTarget=reinterpret_cast<std::uintptr_t>(target.mRef);mWeapon=weaponKey(weapon);
                mEligible=victim.getKnockedDown()&&pairPermitted(PairRole::FinishStrike)&&
                    canPair(attacker,target,true)&&!target.getClass().isEssential(target);
                mCanAdrenaline=attacker==getPlayer()&&bindAdrenaline(attacker);
                mStrength=strength;
            }
        }
        finishContact=this;
    }
    FinisherContact::~FinisherContact(){finishContact=mPrevious;}
    float finishResolvedDamage(const MWWorld::Ptr& attacker,const MWWorld::Ptr& target,
        const MWWorld::Ptr& weapon,float damage)
    {
        auto* contact=finishContact;
        if(!contact||(!contact->mEligible&&!contact->mCanAdrenaline)||contact->mConsumed||
            contact->mActor!=reinterpret_cast<std::uintptr_t>(attacker.mRef)||
            contact->mTarget!=reinterpret_cast<std::uintptr_t>(target.mRef)||contact->mWeapon!=weaponKey(weapon))return damage;
        contact->mConsumed=true;
        const auto health=target.getClass().getCreatureStats(target).getHealth();
        if(contact->mEligible&&pairPermitted(PairRole::FinishStrike)&&canPair(attacker,target,true)&&
            target.getClass().getCreatureStats(target).getKnockedDown())
        {
            const auto fatigue=attacker.getClass().getCreatureStats(attacker).getFatigue();
            auto& a=state(attacker);auto& b=state(target);bind(a,attacker);bind(b,target);
            const auto result=finishDamage(damage,health.getCurrent(),health.getModified(),fatigue.getCurrent(),fatigue.getModified());
            if(result.executed&&beginPair(a.pair,b.pair,PairRole::FinishStrike,PairRole::FinishVictim))
                return result.damage;
        }
        if(contact->mCanAdrenaline&&contact->mStrength>=.80f&&adrenaline.meter.points>=100.f&&
            !target.getClass().isEssential(target))
        {
            const auto boosted=btw_adrenaline_damage_bonus44(damage,health.getCurrent(),health.getModified());
            contact->mPowered=boosted>damage;
            return boosted;
        }
        return damage;
    }
    void recordHealthLoss(const MWWorld::Ptr& attacker,const MWWorld::Ptr& target,const MWWorld::Ptr& weapon,
        float loss,float maximum)
    {
        if(!(loss>0.f&&loss<1.e7f)||!permission.brutalEnabled(true)||!sameSpace(attacker,target)||attacker==target)return;
        const auto player=getPlayer();
        if(target==player)
        {
            playerSlide.policy.active=0;
            if(bindAdrenaline(player))btw_adrenaline_damage44(&adrenaline.meter,combatTime(),loss,maximum);
            return;
        }
        auto* contact=finishContact;
        if(!contact||!contact->mCanAdrenaline||!contact->mConsumed||contact->mCommitted||
            contact->mActor!=reinterpret_cast<std::uintptr_t>(attacker.mRef)||
            contact->mTarget!=reinterpret_cast<std::uintptr_t>(target.mRef)||contact->mWeapon!=weaponKey(weapon)||
            !bindAdrenaline(player))return;
        contact->mCommitted=true;
        playerSlide.policy.active=0;
        const auto now=combatTime();
        if(contact->mPowered)
        {
            adrenaline.meter.points=0.f;
            adrenaline.meter.exchangeAt=adrenaline.meter.updateAt=now;
            return;
        }
        const auto& health=player.getClass().getCreatureStats(player).getHealth();
        btw_adrenaline_hit44(&adrenaline.meter,now,loss,maximum,health.getCurrent(),health.getModified(),contact->mStrength);
    }
    bool sprintGesture(const MWWorld::Ptr& actor,float forward,float dt,bool controlsAllowed)
    {
        if(!validActor(actor)||actor!=getPlayer())return false;
        auto& s=state(actor);bind(s,actor);
        const auto& stats=actor.getClass().getCreatureStats(actor);
        return s.forwardGesture.step(forward,dt,controlsAllowed&&movementPermitted()&&local(actor)&&
            !stats.isDead()&&!stats.isParalyzed()&&!stats.getKnockedDown()&&!stats.getHitRecovery());
    }
    bool sprintInput(const MWWorld::Ptr& actor,bool pressed,bool controlsAllowed)
    {
        if(!validActor(actor)||actor!=getPlayer())return false;
        auto& s=state(actor);
        if(!movementPermitted()){
            s.sprintState.input(pressed,false);
            if(pressed)s.sprintState.exhausted=true;
            return false;
        }
        bind(s,actor);
        const auto& stats=actor.getClass().getCreatureStats(actor);
        if(pressed&&!controlsAllowed)s.sprintState.exhausted=true;
        const bool eligible=controlsAllowed&&!stats.isDead()&&!stats.isParalyzed()&&!stats.getKnockedDown()&&
            !stats.getHitRecovery()&&!stats.getBlock()&&!stats.getStance(CreatureStats::Stance_Sneak)&&
            !s.armed&&!MWBase::Environment::get().getMechanicsManager()->isAttackingOrSpell(actor);
        s.sprintState.input(pressed,eligible);
        return s.sprintState.requested&&!s.sprintState.exhausted&&
            stats.getFatigue().getCurrent()>stats.getFatigue().getModified()*.12f;
    }
    float sprintSpeed(const MWWorld::Ptr& actor,float ordinarySpeed,float dt,bool eligible,float encumbrance)
    {
        if(!eligible||!movementPermitted()||!validActor(actor)||actor!=getPlayer()||!local(actor)||
            !(ordinarySpeed>0.f&&ordinarySpeed<1.e6f))return ordinarySpeed;
        auto& s=state(actor);bind(s,actor);
        if(s.armed)return ordinarySpeed;
        auto& stats=actor.getClass().getCreatureStats(actor);auto fatigue=stats.getFatigue();
        const auto result=sprint(s.sprintState,true,dt,fatigue.getCurrent(),fatigue.getModified(),encumbrance);
        if(result.fatigueCost>0.f){fatigue.setCurrent(fatigue.getCurrent()-result.fatigueCost);stats.setFatigue(fatigue);}
        return ordinarySpeed*result.speedMultiplier;
    }
    float slideSpeed(const MWWorld::Ptr& actor,float ordinarySpeed,float dt,bool eligible,bool sprinting,
        bool sneaking,float forward,float side)
    {
        if(!eligible||!permission.brutalEnabled(true)||!movementPermitted()||!local(actor)||actor!=getPlayer()||
            !(dt>0.f&&dt<=.25f&&forward>=.85f&&forward<=1.01f&&std::abs(side)<=.30f))
        {
            playerSlide={};
            playerSlide.policy.sneak=sneaking;
            return 0.f;
        }
        auto& move=playerSlide;
        const auto key=reinterpret_cast<std::uintptr_t>(actor.mRef);
        const auto cell=cellKey(actor);
        if(move.generation!=permission.generation||move.actor!=key||move.cell!=cell)
        {
            move={};
            move.generation=permission.generation;
            move.actor=key;
            move.cell=cell;
            move.policy.sneak=sneaking;
        }
        if(sprinting)move.runningSpeed=ordinarySpeed;
        const auto pos=actor.getRefData().getPosition().asVec3();
        const osg::Vec2f now(pos.x(),pos.y());
        if(!move.sampled)
        {
            move.position=now;
            move.sampled=true;
        }
        else if((move.elapsed+=dt)>=.06f)
        {
            const auto displacement=now-move.position;
            if(!(displacement.length2()<300.f*300.f))
            {
                move={};
                move.policy.sneak=sneaking;
                return 0.f;
            }
            move.speed=displacement.length()/move.elapsed;
            move.position=now;
            move.elapsed=0.f;
        }
        auto& stats=actor.getClass().getCreatureStats(actor);
        auto fatigue=stats.getFatigue();
        const auto result=btw_slide_step44(&move.policy,dt,1,sprinting,sneaking,move.speed,
            move.runningSpeed,fatigue.getCurrent(),fatigue.getModified());
        if(result.cost>0.f)
        {
            fatigue.setCurrent(fatigue.getCurrent()-result.cost);
            stats.setFatigue(fatigue);
        }
        return result.speed;
    }
    bool sliding(const MWWorld::Ptr& actor)
    {
        return playerSlide.policy.active&&playerSlide.actor==reinterpret_cast<std::uintptr_t>(actor.mRef)&&
            playerSlide.generation==permission.generation&&validActor(actor)&&playerSlide.cell==cellKey(actor)&&
            permission.brutalEnabled(true)&&movementPermitted()&&local(actor);
    }
    void jumpFatigue(const MWWorld::Ptr& actor)
    {
        if(!brutalPermitted()||!movementPermitted()||!local(actor)||actor!=getPlayer())return;
        const auto& cls=actor.getClass();
        auto& stats=cls.getCreatureStats(actor);
        auto fatigue=stats.getFatigue();
        const auto cost=btw_jump_fatigue_cost44(fatigue.getCurrent(),fatigue.getModified(),
            std::clamp(cls.getSkill(actor,ESM::Skill::Acrobatics),0.f,100.f),
            cls.getNormalizedEncumbrance(actor));
        if(cost>0.f)
        {
            fatigue.setCurrent(fatigue.getCurrent()-cost);
            stats.setFatigue(fatigue);
        }
    }
    bool replicaLanding(const MWWorld::Ptr& actor)
    {
        // The authoritative owner sends the normal dynamic stats. Replicas
        // must not take fall health/fatigue a second time between those updates.
        return movementPermitted()&&validActor(actor)&&!local(actor)&&MechanicsHelper::getDedicatedAttack(actor)!=nullptr;
    }
    bool landingImpact(const MWWorld::Ptr& actor,float appliedDamage)
    {
        if(!movementPermitted()||!local(actor))return false;
        auto& stats=actor.getClass().getCreatureStats(actor);
        if(stats.isDead())return false;
        auto fatigue=stats.getFatigue();
        const auto result=landing(true,appliedDamage,stats.getHealth().getModified(),fatigue.getCurrent(),fatigue.getModified());
        if(result.fatigueCost>0.f){fatigue.setCurrent(fatigue.getCurrent()-result.fatigueCost);stats.setFatigue(fatigue);}
        return result.knockdown;
    }
}
