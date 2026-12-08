#include "remote_players.hpp"

#include "core_module.hpp"
#include "inventory_sync.hpp"

#include <apps/openmw/mwbase/environment.hpp>
#include <apps/openmw/mwbase/mechanicsmanager.hpp>
#include <apps/openmw/mwbase/world.hpp>
#include <apps/openmw/mwmechanics/creaturestats.hpp>
#include <apps/openmw/mwmechanics/movement.hpp>
#include <apps/openmw/mwmechanics/character.hpp>
#include <apps/openmw/mwmechanics/weapontype.hpp>
#include <apps/openmw/mwrender/animation.hpp>
#include <apps/openmw/mwworld/cell.hpp>
#include <apps/openmw/mwworld/cellstore.hpp>
#include <apps/openmw/mwworld/class.hpp>
#include <apps/openmw/mwworld/esmstore.hpp>
#include <apps/openmw/mwworld/inventorystore.hpp>
#include <apps/openmw/mwworld/manualref.hpp>
#include <apps/openmw/mwworld/worldmodel.hpp>
#include <components/esm3/loadbody.hpp>
#include <components/esm3/loadcell.hpp>
#include <components/esm3/loadland.hpp>
#include <components/esm3/loadnpc.hpp>
#include <components/esm3/loadrace.hpp>
#include <components/esm3/loadspel.hpp>
#include <components/esm3/loadweap.hpp>
#include <components/sceneutil/positionattitudetransform.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace BTW::Online
{
    namespace
    {
        MWBase::World& world() { return *MWBase::Environment::get().getWorld(); }

        MWWorld::Ptr avatar(const std::optional<ESM::RefNum>& reference, ESM::RefId record)
        {
            if (!reference)
                return {};
            auto ptr = MWBase::Environment::get().getWorldModel()->getPtr(*reference);
            if (!ptr.isEmpty() && ptr.getCellRef().getRefId() == record)
                return ptr;
            return {};
        }

        void presentAttack(const MWWorld::Ptr& actor, const Attack& attack)
        {
            auto* animation = world().getAnimation(actor);
            if (!animation || attack.isHit)
                return;
            const auto& weapons = world().getStore().get<ESM::Weapon>();
            const ESM::Weapon* weapon = nullptr;
            if (attack.ranged && !attack.weapon.empty())
                weapon = weapons.search(ESM::RefId::stringRefId(attack.weapon));
            if (!weapon)
            {
                const auto& inventory = actor.getClass().getInventoryStore(actor);
                const auto held = inventory.getSlot(MWWorld::InventoryStore::Slot_CarriedRight);
                if (held != inventory.end() && held->getType() == ESM::Weapon::sRecordId)
                    weapon = held->get<ESM::Weapon>()->mBase;
            }
            const auto type = weapon ? weapon->mData.mType : ESM::WeaponType::HandToHand;
            const std::string group(MWMechanics::getWeaponType(type)->mLongGroup);
            const std::string_view direction = attack.ranged ? "shoot"
                : attack.animation == "thrust" ? "thrust" : attack.animation == "chop" ? "chop" : "slash";
            if (!animation->hasAnimation(group))
                return;
            const std::string start = std::string(direction) + (attack.pressed ? " start" : " min attack");
            const std::string end
                = std::string(direction) + (attack.pressed ? " max attack" : attack.ranged ? " follow stop" : " hit");
            if (animation->getTextKeyTime(group + ": " + start) < 0.f
                || animation->getTextKeyTime(group + ": " + end) < 0.f)
                return;
            animation->disable(group);
            animation->play(group, MWMechanics::Priority_Weapon, MWRender::BlendMask_All, true, 1.f, start, end, 0.f, 0);
        }

        void presentCast(const MWWorld::Ptr& actor, const Cast& cast)
        {
            if (cast.id.empty() || cast.item || (!cast.pressed && !cast.success))
                return;
            auto* animation = world().getAnimation(actor);
            const auto* spell = world().getStore().get<ESM::Spell>().search(ESM::RefId::stringRefId(cast.id));
            if (!animation || !animation->hasAnimation("spellcast") || (!cast.pressed && animation->isPlaying("spellcast")))
                return;
            const int range = spell && !spell->mEffects.mList.empty() ? spell->mEffects.mList.front().mData.mRange : 2;
            constexpr std::array<std::string_view, 3> groups{ "self", "touch", "target" };
            if (range < 0 || static_cast<std::size_t>(range) >= groups.size())
                return;
            const std::string group(groups[range]);
            animation->disable("spellcast");
            animation->play("spellcast", MWMechanics::Priority_Weapon, MWRender::BlendMask_All, true, 1.f,
                group + " start", group + " stop", 0.f, 0);
        }

    }

    void RemotePlayers::removeAvatar(Player& player)
    {
        const auto actor = avatar(player.reference, player.record);
        player.playback.stop(actor);
        if (!actor.isEmpty())
            world().deleteObject(actor);
        player.reference.reset();
        player.renderPose.reset();
        player.motion.invalidate();
        player.renderNode = nullptr;
    }

    void RemotePlayers::receive(const RemotePlayer& event)
    {
        if (const auto* profile = std::get_if<Character>(&event.update))
        {
            auto& player = mPlayers[event.guid];
            if (player.profile != *profile)
            {
                player.profile = *profile;
                player.profileChanged = true;
            }
            return;
        }
        const auto found = mPlayers.find(event.guid);
        if (found == mPlayers.end())
            return;
        auto& player = found->second;
        if (const auto* pose = std::get_if<PlayerPose>(&event.update))
            player.pose = *pose;
        else if (const auto* cell = std::get_if<PlayerCell>(&event.update))
            player.cell = *cell;
        else if (const auto* stats = std::get_if<PlayerStats>(&event.update))
        {
            for (std::size_t i = 0; i < stats->values.size(); ++i)
                if (stats->values[i])
                    player.stats.values[i] = stats->values[i];
            player.statsChanged = true;
        }
        else if (const auto* equipment = std::get_if<PlayerEquipment>(&event.update))
        {
            for (std::size_t i = 0; i < equipment->slots.size(); ++i)
                if (equipment->slots[i])
                    player.equipment.slots[i] = equipment->slots[i];
            player.equipmentChanged = true;
        }
        else if (const auto* animation = std::get_if<PlayerAnimation>(&event.update))
            player.animation = *animation;
        else if (const auto* play = std::get_if<AnimationPlay>(&event.update))
            player.pendingAnimations.push_back(*play);
        else if (const auto* attack = std::get_if<Attack>(&event.update))
            player.pendingAnimations.push_back(*attack);
        else if (const auto* cast = std::get_if<Cast>(&event.update))
            player.pendingAnimations.push_back(*cast);
        else
        {
            removeAvatar(player);
            mPlayers.erase(found);
        }
    }

    bool RemotePlayers::isAvatar(const MWWorld::Ptr& actor) const
    {
        if (actor.isEmpty() || !actor.getCellRef().getRefId().is<ESM::GeneratedRefId>())
            return false;
        const auto& ref = actor.getCellRef();
        return std::ranges::any_of(mPlayers, [&ref](const auto& entry) {
            const auto& player = entry.second;
            return player.reference && *player.reference == ref.getRefNum() && player.record == ref.getRefId();
        });
    }

    void RemotePlayers::frame()
    {
        if (mPlayers.empty())
            return;

        auto& gameWorld = world();
        const auto& activeCells = gameWorld.getActiveCells();
        for (auto& [guid, player] : mPlayers)
        {
            auto animations = std::exchange(player.pendingAnimations, {});
            auto actor = avatar(player.reference, player.record);
            player.playback.update(actor, mSession);
            if (!player.pose || !player.cell)
                continue;

            const auto& cell = *player.cell;
            const bool interior = (cell.flags & ESM::Cell::Interior) != 0;
            const auto cellId = interior ? ESM::RefId::stringRefId(cell.name)
                                         : ESM::RefId::esm3ExteriorCell(cell.x, cell.y);
            const auto destination = std::ranges::find_if(activeCells, [&](const auto* active) {
                return active->getCell()->getId() == cellId;
            });
            if (destination == activeCells.end())
            {
                removeAvatar(player);
                continue;
            }

            const auto& pose = *player.pose;
            // TES3MP reports the position and cell in separate packets.
            // Wait for matching exterior coordinates before placing the avatar.
            if (!interior && (std::floor(static_cast<double>(pose.position[0]) / ESM::Land::REAL_SIZE) != cell.x
                || std::floor(static_cast<double>(pose.position[1]) / ESM::Land::REAL_SIZE) != cell.y))
                continue;

            ESM::Position position{};
            std::ranges::copy(pose.position, position.pos);
            std::ranges::copy(pose.rotation, position.rot);
            if (actor.isEmpty() || player.profileChanged)
            {
                if (!actor.isEmpty())
                    removeAvatar(player);
                auto& store = gameWorld.getStore();
                ESM::NPC record = *gameWorld.getPlayerPtr().get<ESM::NPC>()->mBase;
                const auto& profile = player.profile;
                record.mName = profile.name;
                record.mModel = profile.model;
                const auto race = ESM::RefId::stringRefId(profile.race);
                if (store.get<ESM::Race>().search(race))
                    record.mRace = race;
                const auto head = ESM::RefId::stringRefId(profile.head);
                if (store.get<ESM::BodyPart>().search(head))
                    record.mHead = head;
                const auto hair = ESM::RefId::stringRefId(profile.hair);
                if (store.get<ESM::BodyPart>().search(hair))
                    record.mHair = hair;
                record.mFlags &= ~(ESM::NPC::Female | ESM::NPC::Essential | ESM::NPC::Respawn);
                record.mFlags |= profile.flags & ESM::NPC::Female;
                record.mAiData.blank();
                record.mAiPackage.mList.clear();
                record.mInventory.mList.clear();
                record.mSpells.mList.clear();
                record.mTransport.mList.clear();
                record.mScript = {};
                record.mFaction = {};
                record.mNpdt.mGold = 0;
                record.mId = player.record;
                player.record = (record.mId.empty() ? store.insert(record) : store.overrideRecord(record))->mId;
                const MWWorld::ManualRef reference(store, player.record);
                actor = gameWorld.placeObject(reference.getPtr(), *destination, position);
                player.reference = actor.getCellRef().getRefNum();
                gameWorld.setActorCollisionMode(actor, false, false);
                player.profileChanged = false;
                player.statsChanged = true;
                player.equipmentChanged = true;
            }
            else
            {
                const auto old = actor.getRefData().getPosition();
                const bool changingCell = actor.getCell() != *destination;
                if (changingCell)
                {
                    player.motion.invalidate();
                    player.playback.stop(actor);
                }
                if (changingCell || old.asVec3() != position.asVec3())
                    actor = gameWorld.moveObject(actor, *destination, position.asVec3());
                if (!std::ranges::equal(old.rot, position.rot))
                    gameWorld.rotateObject(actor, { position.rot[0], position.rot[1], position.rot[2] });
            }

            auto& movement = actor.getClass().getMovementSettings(actor);
            std::ranges::copy(pose.movement, movement.mPosition);
            std::ranges::copy(pose.turn, movement.mRotation);
            if (player.equipmentChanged)
            {
                applyEquipment(actor, player.equipment, true);
                player.equipmentChanged = false;
            }
            if (auto* animation = gameWorld.getAnimation(actor))
                animation->setNetworkPoseBlending(Core::remoteMovementEnabled());
            auto& creature = actor.getClass().getCreatureStats(actor);
            if (const auto& animation = player.animation)
            {
                using Stats = MWMechanics::CreatureStats;
                creature.setDrawState(static_cast<MWMechanics::DrawState>(animation->drawState));
                for (const auto flag : { Stats::Flag_Run, Stats::Flag_Sneak, Stats::Flag_ForceJump, Stats::Flag_ForceMoveJump })
                    creature.setMovementFlag(flag, (animation->movementFlags & flag) != 0);
            }
            if (player.statsChanged)
            {
                for (std::size_t i = 0; i < player.stats.values.size(); ++i)
                {
                    const auto& value = player.stats.values[i];
                    if (!value)
                        continue;
                    auto stat = creature.getDynamic(static_cast<int>(i));
                    stat.setBase(value->base);
                    stat.setModifier(value->modified - value->base);
                    stat.setCurrent(value->current);
                    creature.setDynamic(static_cast<int>(i), stat);
                }
                if (const auto& health = player.stats.values[0]; health && health->current > 0 && creature.isDead())
                    MWBase::Environment::get().getMechanicsManager()->resurrect(actor);
                player.statsChanged = false;
            }

            for (const auto& action : animations)
            {
                if (const auto* play = std::get_if<AnimationPlay>(&action))
                    player.playback.play(actor, *play, mSession);
                else if (const auto* attack = std::get_if<Attack>(&action))
                    presentAttack(actor, *attack);
                else if (const auto* cast = std::get_if<Cast>(&action))
                    presentCast(actor, *cast);
            }
            player.renderPose = NetSync::Snapshot{ pose.position, pose.rotation, pose.movement, pose.turn };
        }
    }

    void RemotePlayers::present()
    {
        // Packet arrival and presentation share the wall clock even when
        // a Brutal effect changes the local simulation time scale.
        const auto clock = std::chrono::steady_clock::now();
        const auto now = static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(clock.time_since_epoch()).count());
        const float frameTime = std::chrono::duration<float>(clock - mPreviousFrame).count();
        mPreviousFrame = clock;
        for (auto& [guid, player] : mPlayers)
        {
            if (!player.renderPose)
                continue;
            const auto actor = avatar(player.reference, player.record);
            auto* node = actor.isEmpty() ? nullptr : actor.getRefData().getBaseNode();
            if (!node)
            {
                player.motion.invalidate();
                player.renderNode = nullptr;
                continue;
            }

            const auto& native = actor.getRefData().getPosition();
            auto position = native.asVec3();
            // Scene::updateObjectRotation uses only yaw for an actor's scene node.
            osg::Quat rotation(native.rot[2], osg::Vec3(0, 0, -1));
            const bool reset = node != player.renderNode;
            player.renderNode = node;
            if (player.motion.frame(*player.renderPose, frameTime, now, reset)
                && player.motion.acceptsNativePosition({ position.x(), position.y(), position.z() }))
            {
                const auto& shown = player.motion.position();
                position.set(shown[0], shown[1], shown[2]);
                const auto orientation = player.motion.rotation({ rotation.x(), rotation.y(), rotation.z(), rotation.w() });
                rotation.set(orientation[0], orientation[1], orientation[2], orientation[3]);
            }

            if (node->getPosition() != position)
                node->setPosition(position);
            if (node->getAttitude() != rotation)
                node->setAttitude(rotation);
        }
    }

    void RemotePlayers::clear()
    {
        for (auto& [guid, player] : mPlayers)
            removeAvatar(player);
        mPlayers.clear();
        mPreviousFrame = {};
    }
}
