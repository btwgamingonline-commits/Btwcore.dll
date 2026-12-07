#include "inventory_sync.hpp"
#include "legacy_session.hpp"

#include <auction/sync_gate226.h>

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
#include <limits>
#include <map>
#include <memory>
#include <tuple>
#include <vector>

namespace BTW::Online
{
    namespace
    {
        BA226Gate auctionGate{};
        using ItemKey = std::tuple<ESM::RefId, int, float, ESM::RefId>;

        struct AuctionTarget
        {
            const InventoryUpdate::Item* item;
            int total = 0;
            int free = 0;
            std::unique_ptr<MWWorld::ManualRef> addition;
            std::vector<std::pair<MWWorld::Ptr, int>> stacks;
        };

        bool applyAuctionTargets(const AuctionInventoryUpdate& update, bool& enteredMutation)
        {
            if (update.targets.empty())
                return true;

            const auto& environment = MWBase::Environment::get();
            auto& world = *environment.getWorld();
            const auto actor = world.getPlayerPtr();
            auto* window = environment.getWindowManager()->getInventoryWindow();
            if (actor.isEmpty() || !actor.isInCell() || !actor.getClass().hasInventoryStore(actor) || !window
                || window->isDraggingItem())
                return false;

            auto& store = actor.getClass().getInventoryStore(actor);
            std::map<ItemKey, AuctionTarget> targets;
            for (const auto& item : update.targets)
            {
                const ItemKey key{ ESM::RefId::stringRefId(item.id), item.charge, item.enchantmentCharge,
                    ESM::RefId::stringRefId(item.soul) };
                if (!targets.try_emplace(key, AuctionTarget{ &item }).second)
                    return false;
            }

            const auto collect = [&](bool planRemovals) {
                for (auto& [key, target] : targets)
                    target.total = 0;
                for (const auto& stack : store)
                {
                    const auto& ref = stack.getCellRef();
                    if (!std::isfinite(ref.getEnchantmentCharge()))
                        continue;
                    const auto found = targets.find(
                        ItemKey{ ref.getRefId(), ref.getCharge(), ref.getEnchantmentCharge(), ref.getSoul() });
                    if (found == targets.end())
                        continue;
                    auto& target = found->second;
                    const int count = ref.getCount();
                    if (count < 0 || count > std::numeric_limits<int>::max() - target.total)
                        return false;
                    target.total += count;
                    if (planRemovals && count != 0 && !store.isEquipped(stack))
                    {
                        target.free += count;
                        target.stacks.emplace_back(stack, count);
                    }
                }
                return true;
            };
            if (!collect(true))
                return false;

            for (auto& [key, target] : targets)
            {
                const auto& item = *target.item;
                if (target.total - item.count > target.free)
                    return false;
                if (const int count = item.count - target.total; count > 0)
                {
                    auto ref = std::make_unique<MWWorld::ManualRef>(world.getStore(), std::get<0>(key), count);
                    const auto& ptr = ref->getPtr();
                    if (environment.getMechanicsManager()->isBoundItem(ptr))
                        return false;
                    ptr.getCellRef().setCharge(item.charge);
                    ptr.getCellRef().setEnchantmentCharge(item.enchantmentCharge);
                    ptr.getCellRef().setSoul(std::get<3>(key));
                    target.addition = std::move(ref);
                }
            }

            for (const auto& [key, target] : targets)
            {
                int debit = target.total - target.item->count;
                for (const auto& [stack, count] : target.stacks)
                {
                    if (debit <= 0)
                        break;
                    const int take = std::min(debit, count);
                    enteredMutation = true;
                    if (store.remove(stack, take, false) != take)
                        return false;
                    debit -= take;
                }
                if (target.addition)
                {
                    enteredMutation = true;
                    const auto& item = target.addition->getPtr();
                    store.add(item, item.getCellRef().getCount(), false);
                }
            }
            if (!collect(false) || !std::ranges::all_of(targets, [](const auto& row) {
                    const auto& target = row.second;
                    return target.total == target.item->count;
                }))
                return false;
            if (enteredMutation)
                window->updateItemView();
            return true;
        }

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

    void resetAuctionInventory() { ba226Reset(&auctionGate); }

    void applyAuctionInventory(Session& session, const AuctionInventoryUpdate& update)
    {
        auto decision = ba226Begin(&auctionGate, static_cast<std::uint32_t>(update.token));
        if (decision == BA226_APPLY)
        {
            bool enteredMutation = false;
            bool verified = false;
            try
            {
                verified = applyAuctionTargets(update, enteredMutation);
            }
            catch (const std::exception& exception)
            {
                Log(Debug::Warning) << "TES3MP auction inventory reconciliation failed: " << exception.what();
            }
            decision = ba226Finish(&auctionGate, verified, enteredMutation);
        }
        if (decision == BA226_ACK || decision == BA226_FAIL)
            session.acknowledgeAuction(update.token, decision == BA226_ACK);
    }

    void applyEquipment(const MWWorld::Ptr& actor, const PlayerEquipment& equipment, bool remote)
    {
        static_assert(PlayerEquipment::slotCount == MWWorld::InventoryStore::Slots);
        if (actor.isEmpty() || !actor.getClass().hasInventoryStore(actor))
            return;
        auto& store = actor.getClass().getInventoryStore(actor);
        const auto& world = *MWBase::Environment::get().getWorld();

        for (int slot = 0; slot < MWWorld::InventoryStore::Slots; ++slot)
        {
            const auto& entry = equipment.slots[slot];
            if (!entry)
                continue;
            const auto current = store.getSlot(slot);
            const auto old = current == store.end() ? MWWorld::Ptr() : *current;
            const auto id = ESM::RefId::stringRefId(entry->id);
            if (id.empty() || entry->count == 0)
            {
                if (old.isEmpty())
                    continue;
                if (remote)
                    store.remove(old, old.getCellRef().getCount(), false);
                else
                    store.unequipSlot(slot);
                continue;
            }

            const auto matches = [&entry, &id](const auto& ptr) {
                const auto& ref = ptr.getCellRef();
                return ref.getRefId() == id && ref.getCharge() == entry->charge
                    && ref.getEnchantmentCharge() == entry->enchantmentCharge;
            };
            if (!old.isEmpty() && matches(old))
                continue;

            try
            {
                if (remote)
                {
                    MWWorld::ManualRef source(world.getStore(), id, 1);
                    const auto& item = source.getPtr();
                    const auto slots = item.getClass().getEquipmentSlots(item).first;
                    if (std::ranges::find(slots, slot) == slots.end())
                        continue;
                    item.getCellRef().setCharge(entry->charge);
                    item.getCellRef().setEnchantmentCharge(entry->enchantmentCharge);
                    store.equip(slot, store.add(item, 1, false));
                    if (!old.isEmpty())
                        store.remove(old, old.getCellRef().getCount(), false);
                }
                else
                {
                    // Inventory packets own the actual number of local items.
                    // An equipment delta only selects an existing stack.
                    const auto item = std::find_if(store.begin(), store.end(), [&](const MWWorld::Ptr& ptr) {
                        return matches(ptr) && !store.isEquipped(ptr);
                    });
                    if (item != store.end())
                        store.equip(slot, item);
                }
            }
            catch (const std::exception& error)
            {
                Log(Debug::Warning) << "TES3MP equipment update skipped: " << error.what();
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
