#include "player_sync.hpp"

#include "inventory_sync.hpp"

#include <apps/openmw/mwbase/environment.hpp>
#include <apps/openmw/mwbase/mechanicsmanager.hpp>
#include <apps/openmw/mwbase/windowmanager.hpp>
#include <apps/openmw/mwbase/world.hpp>
#include <apps/openmw/mwmechanics/creaturestats.hpp>
#include <apps/openmw/mwmechanics/movement.hpp>
#include <apps/openmw/mwworld/cell.hpp>
#include <apps/openmw/mwworld/cellstore.hpp>
#include <apps/openmw/mwworld/class.hpp>
#include <apps/openmw/mwworld/inventorystore.hpp>
#include <apps/openmw/mwworld/player.hpp>
#include <components/debug/debuglog.hpp>
#include <components/esm3/loadcell.hpp>
#include <components/esm3/loadland.hpp>

#include <algorithm>
#include <cmath>

namespace BTW::Online
{
    namespace
    {
        MWBase::World& world() { return *MWBase::Environment::get().getWorld(); }

        PlayerPose samplePose(const MWWorld::Ptr& actor)
        {
            const auto& position = actor.getRefData().getPosition();
            const auto& movement = actor.getClass().getMovementSettings(actor);
            PlayerPose pose;
            std::copy_n(position.pos, 3, pose.position.begin());
            std::copy_n(position.rot, 3, pose.rotation.begin());
            std::copy_n(movement.mPosition, 3, pose.movement.begin());
            std::copy_n(movement.mRotation, 3, pose.turn.begin());
            return pose;
        }

        ESM::RefId cellId(const PlayerCell& cell)
        {
            return (cell.flags & ESM::Cell::Interior) ? ESM::RefId::stringRefId(cell.name)
                                                     : ESM::RefId::esm3ExteriorCell(cell.x, cell.y);
        }
    }

    PlayerSync::PlayerSync(Session& session) : mSession(session), mRemotePlayers(session) {}

    void PlayerSync::loadedCharacter() { mHasCharacter = true; }

    void PlayerSync::sendCellStates()
    {
        const auto& activeCells = world().getActiveCells();
        if (activeCells.size() == mLoadedCells.size()
            && std::ranges::all_of(activeCells,
                [this](const auto* cell) { return mLoadedCells.contains(cell->getCell()->getId()); }))
            return;

        std::map<ESM::RefId, PlayerCell> next;
        for (const auto* active : activeCells)
        {
            const auto& cell = *active->getCell();
            if (cell.isEsm4())
                continue;
            const auto& source = cell.getEsm3();
            PlayerCell state;
            state.name = source.mName;
            state.flags = source.mData.mFlags;
            state.x = source.getGridX();
            state.y = source.getGridY();
            next.emplace(cell.getId(), std::move(state));
        }

        std::vector<CellStateChange> changes;
        for (const auto& [id, cell] : mLoadedCells)
            if (!next.contains(id))
                changes.push_back({ cell, false });
        for (const auto& [id, cell] : next)
            if (!mLoadedCells.contains(id))
                changes.push_back({ cell, true });
        if (!changes.empty() && mSession.sendCellStates(changes))
            mLoadedCells = std::move(next);
    }

    void PlayerSync::sendState(bool forcePosition, bool forceCell)
    {
        const auto actor = world().getPlayerPtr();
        if (actor.isEmpty() || !actor.isInCell())
            return;
        // TES3MP routes player updates to shared loaded cells. Send the
        // subscriptions first so the movement and cell change reach peers.
        if (mHasCharacter)
            sendCellStates();
        if (actor.getCell()->getCell()->isEsm4())
            return;
        const auto& source = actor.getCell()->getCell()->getEsm3();
        PlayerCell cell;
        cell.name = source.mName;
        cell.region = source.mRegion.getRefIdString();
        cell.flags = source.mData.mFlags;
        cell.x = source.getGridX();
        cell.y = source.getGridY();
        cell.regionChanged = !mLastCell || cell.region != mLastCell->region;

        const auto pose = samplePose(actor);
        const bool movedToOtherCell = !mLastCell || cellId(*mLastCell) != cellId(cell);
        const bool changedCell = forceCell || (mHasCharacter && movedToOtherCell);
        if (mLastCell && movedToOtherCell)
            mLocalPlayback.stop(actor);
        cell.previousPosition = mLastPose ? mLastPose->position : pose.position;
        if (forcePosition || changedCell || !mLastPose || *mLastPose != pose)
            if (mSession.sendPosition(pose))
                mLastPose = pose;
        // Server-side cell rules read the last reported position when the
        // cell-change callback runs. Both packets use the player channel.
        if (changedCell && mSession.sendCell(cell))
            mLastCell = std::move(cell);
    }

    void PlayerSync::receive(const PlayerPose& pose)
    {
        if (pose.request)
        {
            sendState(true, false);
            return;
        }
        if (mIgnorePosition)
            return;
        const auto actor = world().getPlayerPtr();
        if (actor.isEmpty() || !actor.isInCell())
            return;
        const auto moved = world().moveObject(actor, { pose.position[0], pose.position[1], pose.position[2] });
        world().rotateObject(moved, { pose.rotation[0], pose.rotation[1], pose.rotation[2] });
        mLastPose = samplePose(moved);
    }

    void PlayerSync::receive(const PlayerCell& cell)
    {
        if (cell.request)
        {
            sendState(true, true);
            return;
        }
        auto& windows = *MWBase::Environment::get().getWindowManager();
        windows.finishDragDrop();
        mLocalPlayback.stop(world().getPlayerPtr());
        windows.removeGuiMode(MWGui::GM_Container);
        windows.removeGuiMode(MWGui::GM_Inventory);
        world().getPlayer().setTeleported(true);

        ESM::Position destination;
        try
        {
            if (!(cell.flags & ESM::Cell::Interior))
            {
                destination.pos[0] = (static_cast<float>(cell.x) + 0.5f) * ESM::Land::REAL_SIZE;
                destination.pos[1] = (static_cast<float>(cell.y) + 0.5f) * ESM::Land::REAL_SIZE;
                world().changeToCell(cellId(cell), destination, true);
                world().fixPosition();
            }
            else if (const auto exterior = world().findExteriorPosition(cell.name, destination); !exterior.empty())
            {
                world().changeToCell(exterior, destination, true);
                world().fixPosition();
            }
            else
            {
                world().findInteriorPosition(cell.name, destination);
                world().changeToInteriorCell(cell.name, destination, true);
            }
            mIgnorePosition = false;
            sendState(true, false);
        }
        catch (const std::exception& exception)
        {
            mIgnorePosition = true;
            Log(Debug::Warning) << "TES3MP cell change ignored: " << exception.what();
        }
    }

    void PlayerSync::sendStats(bool force)
    {
        const auto actor = world().getPlayerPtr();
        if (actor.isEmpty())
            return;
        const auto& creature = actor.getClass().getCreatureStats(actor);
        constexpr std::array<float, 3> thresholds{ 2, 4, 4 };
        PlayerStats update;
        for (int index = 0; index != 3; ++index)
        {
            const auto& stat = creature.getDynamic(index);
            const auto& old = mLastStats.values[index];
            const float current = stat.getCurrent();
            if (force || !old || stat.getBase() != old->base || stat.getModified() != old->modified
                || (current != old->current
                    && (current == 0 || old->current == 0 || std::abs(current - old->current) >= thresholds[index])))
                update.values[index] = PlayerStats::Stat{ stat.getBase(), stat.getModified(), current };
        }
        if (mSession.sendStats(update))
            for (std::size_t index = 0; index != update.values.size(); ++index)
                if (update.values[index])
                    mLastStats.values[index] = update.values[index];
    }

    void PlayerSync::receive(const PlayerStats& stats)
    {
        if (stats.request)
        {
            sendStats(true);
            return;
        }
        const auto actor = world().getPlayerPtr();
        if (actor.isEmpty())
            return;
        auto& creature = actor.getClass().getCreatureStats(actor);
        for (int index = 0; index != 3; ++index)
        {
            const auto& value = stats.values[index];
            if (!value)
                continue;
            auto stat = creature.getDynamic(index);
            stat.setBase(value->base);
            stat.setModifier(value->modified - value->base);
            stat.setCurrent(value->current);
            creature.setDynamic(index, stat);
            mLastStats.values[index] = PlayerStats::Stat{ stat.getBase(), stat.getModified(), stat.getCurrent() };
        }
    }

    void PlayerSync::receive(const RemotePlayer& player) { mRemotePlayers.receive(player); }

    void PlayerSync::clearRemote()
    {
        mLocalPlayback.stop(world().getPlayerPtr());
        mRemotePlayers.clear();
    }

    void PlayerSync::sendEquipment(bool force)
    {
        const auto actor = world().getPlayerPtr();
        if (actor.isEmpty() || !actor.getClass().hasInventoryStore(actor))
            return;
        const auto& store = actor.getClass().getInventoryStore(actor);
        PlayerEquipment update;
        for (int slot = 0; slot < MWWorld::InventoryStore::Slots; ++slot)
        {
            const auto item = store.getSlot(slot);
            EquippedItem value;
            if (item != store.end())
            {
                const auto& ref = item->getCellRef();
                if (const auto* id = ref.getRefId().getIf<ESM::StringRefId>())
                    value = { id->getValue(), ref.getCount(), ref.getCharge(), ref.getEnchantmentCharge() };
            }
            if (force || !mLastEquipment.slots[slot] || *mLastEquipment.slots[slot] != value)
                update.slots[slot] = std::move(value);
        }
        if (mSession.sendEquipment(update))
            for (std::size_t i = 0; i < update.slots.size(); ++i)
                if (update.slots[i])
                    mLastEquipment.slots[i] = std::move(update.slots[i]);
    }

    void PlayerSync::receive(const PlayerEquipment& equipment)
    {
        if (equipment.request)
            sendEquipment(true);
        else
            applyEquipment(world().getPlayerPtr(), equipment, false);
    }

    void PlayerSync::sendAnimation(bool force)
    {
        const auto actor = world().getPlayerPtr();
        if (actor.isEmpty() || !actor.isInCell())
            return;
        const auto& creature = actor.getClass().getCreatureStats(actor);
        using Stats = MWMechanics::CreatureStats;
        PlayerAnimation state;
        for (const auto flag : { Stats::Flag_Run, Stats::Flag_Sneak, Stats::Flag_ForceJump, Stats::Flag_ForceMoveJump })
            if (creature.getMovementFlag(flag))
                state.movementFlags |= flag;
        state.drawState = static_cast<std::uint8_t>(creature.getDrawState());
        state.flying = world().isFlying(actor);
        state.jumping = !state.flying && !world().isOnGround(actor);
        state.noCollision = !world().isActorCollisionEnabled(actor);
        if ((force || !mLastAnimation || *mLastAnimation != state) && mSession.sendAnimation(state))
            mLastAnimation = state;
    }

    void PlayerSync::receive(const PlayerAnimation& animation)
    {
        if (animation.request)
            sendAnimation(true);
    }

    void PlayerSync::receive(const AnimationPlay& animation)
    {
        mLocalPlayback.play(world().getPlayerPtr(), animation, mSession);
    }

    bool PlayerSync::isRemoteAvatar(const MWWorld::Ptr& actor) const { return mRemotePlayers.isAvatar(actor); }

    bool PlayerSync::isLocalPair(const MWWorld::Ptr& actor, std::string_view group) const
    {
        return mLocalPlayback.isPairGroup(group) && actor == world().getPlayerPtr();
    }

    void PlayerSync::frame()
    {
        mLocalPlayback.update(world().getPlayerPtr(), mSession);
        if (!mHasCharacter)
            return;
        const auto now = std::chrono::steady_clock::now();
        if (now < mNextUpdate)
            return;
        mNextUpdate = now + std::chrono::milliseconds(50);
        sendState(false, false);
        sendStats(false);
        sendEquipment(false);
        sendAnimation(false);
        mRemotePlayers.frame();
    }

    void PlayerSync::present() { mRemotePlayers.present(); }
}
