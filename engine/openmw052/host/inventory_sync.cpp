#include "inventory_sync.hpp"
#include "legacy_session.hpp"

#include <apps/openmw/mwbase/environment.hpp>
#include <apps/openmw/mwbase/mechanicsmanager.hpp>
#include <apps/openmw/mwbase/windowmanager.hpp>
#include <apps/openmw/mwbase/world.hpp>
#include <apps/openmw/mwgui/inventorywindow.hpp>
#include <apps/openmw/mwworld/class.hpp>
#include <apps/openmw/mwworld/inventorystore.hpp>
#include <apps/openmw/mwworld/manualref.hpp>
#include <components/debug/debuglog.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

namespace BTW::Online
{
    namespace
    {
        void removeItem(MWWorld::InventoryStore& store, const InventoryUpdate::Item& item)
        {
            const auto id = ESM::RefId::stringRefId(item.id);
            const auto soul = ESM::RefId::stringRefId(item.soul);
            const bool unspecified = item.charge == -1 && item.enchantmentCharge == -1 && soul.empty();
            int remaining = item.count;
            // Match the native client's selection of free stacks first. A
            // whole-ID removal can fall back to other variants when metadata
            // is absent. A specific server debit may only use its variant.
            for (int exact = 1; exact >= (unspecified ? 0 : 1) && remaining > 0; --exact)
                for (const bool equipped : { false, true })
                    for (auto it = store.begin(); it != store.end() && remaining > 0;)
                    {
                        const auto stack = *it++;
                        const auto& ref = stack.getCellRef();
                        if (ref.getRefId() != id || store.isEquipped(stack) != equipped)
                            continue;
                        if (exact && (ref.getCharge() != item.charge || ref.getSoul() != soul
                                || std::abs(ref.getEnchantmentCharge() - item.enchantmentCharge) > 0.0001f))
                            continue;
                        remaining -= store.remove(stack, std::min(ref.getCount(), remaining), false);
                    }
        }
    }

    void applyInventory(const InventoryUpdate& update)
    {
        auto& environment = MWBase::Environment::get();
        auto& world = *environment.getWorld();
        const auto actor = world.getPlayerPtr();
        if (actor.isEmpty() || !actor.getClass().hasInventoryStore(actor))
            return;
        auto& store = actor.getClass().getInventoryStore(actor);
        auto& windows = *environment.getWindowManager();
        if (update.change == InventoryUpdate::Change::Remove)
        {
            windows.finishDragDrop();
            for (const auto& item : update.items)
                removeItem(store, item);
        }
        else
        {
            std::vector<std::unique_ptr<MWWorld::ManualRef>> refs;
            refs.reserve(update.items.size());
            try
            {
                for (const auto& item : update.items)
                {
                    auto ref = std::make_unique<MWWorld::ManualRef>(
                        world.getStore(), ESM::RefId::stringRefId(item.id), item.count);
                    const auto& ptr = ref->getPtr();
                    if (environment.getMechanicsManager()->isBoundItem(ptr))
                        continue;
                    if (item.charge != -1)
                        ptr.getCellRef().setCharge(item.charge);
                    if (item.enchantmentCharge != -1)
                        ptr.getCellRef().setEnchantmentCharge(item.enchantmentCharge);
                    if (!item.soul.empty())
                        ptr.getCellRef().setSoul(ESM::RefId::stringRefId(item.soul));
                    refs.push_back(std::move(ref));
                }
            }
            catch (const std::exception& exception)
            {
                Log(Debug::Warning) << "TES3MP inventory update could not be applied: " << exception.what();
                return;
            }
            windows.finishDragDrop();
            if (update.change == InventoryUpdate::Change::Set)
                store.clear();
            for (const auto& ref : refs)
                store.add(ref->getPtr(), ref->getPtr().getCellRef().getCount(), false);
        }
        windows.getInventoryWindow()->updateItemView();
    }
}
