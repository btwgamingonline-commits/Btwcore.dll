#include "animation_playback.hpp"

#include <apps/openmw/mwbase/environment.hpp>
#include <apps/openmw/mwbase/mechanicsmanager.hpp>
#include <apps/openmw/mwbase/world.hpp>
#include <apps/openmw/mwmechanics/character.hpp>
#include <apps/openmw/mwmechanics/creaturestats.hpp>
#include <apps/openmw/mwrender/animation.hpp>
#include <apps/openmw/mwworld/class.hpp>

namespace BTW::Online
{
    void AnimationPlayback::play(const MWWorld::Ptr& actor, const AnimationPlay& command, const Session& session)
    {
        if (actor.isEmpty() || !actor.isInCell())
            return;
        const auto& env = MWBase::Environment::get();
        if (!command.pair)
        {
            env.getMechanicsManager()->playAnimationGroup(
                actor, command.group, command.mode, command.count, command.persist);
            return;
        }

        update(actor, session);
        const auto& pair = *command.pair;
        if (!mGroup.empty() || !session.permitsPair(pair.generation) || !actor.getClass().isNpc())
            return;
        const auto& stats = actor.getClass().getCreatureStats(actor);
        if (stats.isDead() && (!pair.finisherVictim || stats.isDeathAnimationFinished()))
            return;

        auto* animation = env.getWorld()->getAnimation(actor);
        if (!animation)
            return;
        std::string group = command.group;
        if (!animation->hasAnimation(group) && pair.clinchReaction)
            group = "hit1";
        if (!animation->hasAnimation(group) || animation->isPlaying(group))
            return;

        mGroup = std::move(group);
        mGeneration = pair.generation;
        const auto duration = std::chrono::duration<float>(pair.duration);
        mDeadline = std::chrono::steady_clock::now()
            + std::chrono::duration_cast<std::chrono::steady_clock::duration>(duration);
        const auto priority = pair.finisherVictim ? MWMechanics::Priority_Death : MWMechanics::Priority_Knockdown;
        animation->play(mGroup, priority, MWRender::BlendMask_All, true, 1.f, "start", "stop", 0.f, 0);
        if (!animation->isPlaying(mGroup))
            mGroup.clear();
    }

    void AnimationPlayback::update(const MWWorld::Ptr& actor, const Session& session)
    {
        if (!mGroup.empty() && (!session.permitsPair(mGeneration) || std::chrono::steady_clock::now() >= mDeadline))
            stop(actor);
    }

    void AnimationPlayback::stop(const MWWorld::Ptr& actor)
    {
        if (mGroup.empty())
            return;
        if (!actor.isEmpty())
            if (auto* animation = MWBase::Environment::get().getWorld()->getAnimation(actor))
                animation->disable(mGroup);
        mGroup.clear();
    }
}
