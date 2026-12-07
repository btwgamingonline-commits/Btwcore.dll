#include "player_sync.hpp"

#include <apps/openmw/mwbase/environment.hpp>
#include <apps/openmw/mwbase/windowmanager.hpp>
#include <apps/openmw/mwbase/world.hpp>
#include <apps/openmw/mwmechanics/movement.hpp>
#include <apps/openmw/mwworld/cell.hpp>
#include <apps/openmw/mwworld/cellstore.hpp>
#include <apps/openmw/mwworld/class.hpp>
#include <apps/openmw/mwworld/player.hpp>
#include <components/debug/debuglog.hpp>
#include <components/esm3/loadcell.hpp>
#include <components/esm3/loadland.hpp>

#include <algorithm>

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

    PlayerSync::PlayerSync(Session& session) : mSession(session) {}

    void PlayerSync::loadedCharacter() { mHasCharacter = true; }

    void PlayerSync::sendState(bool forcePosition, bool forceCell)
    {
        const auto actor = world().getPlayerPtr();
        if (actor.isEmpty() || !actor.isInCell() || actor.getCell()->getCell()->isEsm4())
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
        const bool changedCell = forceCell || (mHasCharacter && (!mLastCell || cellId(*mLastCell) != cellId(cell)));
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

    void PlayerSync::frame()
    {
        if (!mHasCharacter)
            return;
        const auto now = std::chrono::steady_clock::now();
        if (now < mNextUpdate)
            return;
        mNextUpdate = now + std::chrono::milliseconds(50);
        sendState(false, false);
    }
}
