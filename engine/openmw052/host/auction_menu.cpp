#include "auction_menu.hpp"
#include "legacy_session.hpp"

#include <auction/client/BTWAuction.h>

#include <apps/openmw/mwbase/environment.hpp>
#include <apps/openmw/mwbase/windowmanager.hpp>
#include <apps/openmw/mwbase/world.hpp>
#include <apps/openmw/mwgui/windowbase.hpp>
#include <apps/openmw/mwworld/class.hpp>
#include <apps/openmw/mwworld/manualref.hpp>
#include <components/debug/debuglog.hpp>
#include <components/misc/resourcehelpers.hpp>
#include <components/resource/resourcesystem.hpp>
#include <components/vfs/manager.hpp>

#include <MyGUI_Button.h>
#include <MyGUI_EditBox.h>
#include <MyGUI_ImageBox.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cstring>
#include <memory>
#include <optional>
#include <utility>

namespace BTW::Online::AuctionMenu
{
    namespace
    {
        constexpr char LayoutFile[] = "btw052_auction.layout";
        Session* session = nullptr;
        bool initialized = false;

        MWBase::WindowManager& windowManager() { return *MWBase::Environment::get().getWindowManager(); }

        const VFS::Manager& resources() { return *MWBase::Environment::get().getResourceSystem()->getVFS(); }

        template <std::size_t N>
        void copyText(char (&buffer)[N], std::string_view text)
        {
            const auto size = std::min(N - 1, text.size());
            std::copy_n(text.begin(), size, buffer);
            buffer[size] = '\0';
        }

        int resolveItem(void*, BAItem* item)
        {
            try
            {
                const auto& store = MWBase::Environment::get().getWorld()->getStore();
                const MWWorld::ManualRef ref(store, ESM::RefId::stringRefId(item->refId));
                const auto ptr = ref.getPtr();
                const auto& record = ptr.getClass();
                copyText(item->name, record.getName(ptr));
                const auto icon = Misc::ResourceHelpers::correctIconPath(record.getInventoryIcon(ptr), resources());
                if (resources().exists(icon))
                    copyText(item->icon, icon.value());
                else
                    copyText(item->icon, "icons/default.dds");
                return 1;
            }
            catch (const std::exception&)
            {
                return 0;
            }
        }

        struct Command
        {
            unsigned action;
            unsigned value = 0;
        };

        class AuctionWindow final : public MWGui::WindowModal
        {
            static constexpr unsigned Currency = 100;
            static constexpr unsigned Sale = 101;
            static constexpr unsigned Duration = 102;

            struct Slot
            {
                MyGUI::Button* button = nullptr;
                MyGUI::TextBox* name = nullptr;
                MyGUI::TextBox* label = nullptr;
                MyGUI::ImageBox* icon = nullptr;
                std::string displayedIcon;
            };

        public:
            AuctionWindow() : WindowModal(LayoutFile)
            {
                bind("BAClose80", { BA_CLOSE });
                bind("BARefresh80", { BA_REFRESH });
                bind("BAMarketPrev80", { BA_MARKET_PREV });
                bind("BAMarketNext80", { BA_MARKET_NEXT });
                bind("BAInventoryPrev80", { BA_INVENTORY_PREV });
                bind("BAInventoryNext80", { BA_INVENTORY_NEXT });
                getWidget(mPrepare, "BAPrepare80");
                bind("BAPrepare80", { BA_PREPARE });
                bind("BAConfirm80", { BA_CONFIRM });
                bind("BACancel80", { BA_CANCEL });
                bind("BAFixed80", { Sale, 0 });
                bind("BATimed80", { Sale, 1 });
                getWidget(mDuration, "BADuration80");
                bind("BADuration80", { Duration });
                getWidget(mAmount, "BAAmount80");
                getWidget(mPrice, "BAPrice80");
                getWidget(mStatus, "BAStatus80");
                getWidget(mDetails, "BADetails80");
                getWidget(mBalances, "BABalances80");
                getWidget(mMarketPage, "BAMarketPage80");
                getWidget(mInventoryPage, "BAInventoryPage80");
                getWidget(mQuote, "BAQuote80");
                getWidget(mQuoteText, "BAQuoteText80");
                for (unsigned i = 0; i < 5; ++i)
                {
                    bind("BACategory90_" + std::to_string(i), { BA_CATEGORY, i });
                    bind("BACurrency80_" + std::to_string(i), { Currency, i + 1 });
                    getWidget(mCurrencyAmounts[i], "BACoinAmount135_" + std::to_string(i));
                }
                for (unsigned i = 0; i < mSlots.size(); ++i)
                {
                    auto& slot = mSlots[i];
                    const auto suffix = std::to_string(i);
                    const auto action = static_cast<unsigned>(i < BA_CELLS ? BA_SELECT_MARKET : BA_SELECT_INVENTORY);
                    bind("BASlot80_" + suffix, { action, i % BA_CELLS });
                    getWidget(slot.button, "BASlot80_" + suffix);
                    getWidget(slot.name, "BAName80_" + suffix);
                    getWidget(slot.label, "BALabel80_" + suffix);
                    getWidget(slot.icon, "BAIcon80_" + suffix);
                }
                center();
            }

            bool exit() override { return BTWAuction_Action(BA_CLOSE, 0) != 0; }

            void onOpen() override
            {
                windowManager().pushGuiMode(MWGui::GM_BtwDialog);
                WindowModal::onOpen();
            }

            void onClose() override
            {
                WindowModal::onClose();
                windowManager().removeGuiMode(MWGui::GM_BtwDialog);
                mSelection = {};
                mDrawn = false;
            }

            void render(const BAFrame& frame)
            {
                if (mDrawn && std::memcmp(&mLastFrame, &frame, sizeof(frame)) == 0)
                    return;
                mLastFrame = frame;
                mDrawn = true;
                const auto selection = std::pair{ frame.selectionSource, frame.selectionIndex };
                if (selection != mSelection)
                {
                    mSelection = selection;
                    mCurrency = frame.currency != 0 ? frame.currency : 1;
                    mAmount->setOnlyText(std::to_string(frame.amount));
                    mPrice->setOnlyText(std::to_string(frame.price));
                }

                for (unsigned i = 0; i < BA_CELLS; ++i)
                {
                    renderSlot(mSlots[i], i < frame.marketCount ? &frame.market[i] : nullptr, true, frame);
                    renderSlot(mSlots[BA_CELLS + i],
                        i < frame.inventoryCount ? &frame.inventory[i] : nullptr, false, frame);
                }
                caption(mStatus, frame.status);
                caption(mMarketPage, std::to_string(frame.marketPage + 1));
                caption(mInventoryPage, std::to_string(frame.inventoryPage + 1));
                caption(mDuration, std::to_string(frame.durationSeconds / 60) + " мин");
                const BAItem* selected = selectedItem(frame);
                caption(mDetails, selected ? selected->name : "Выберите предмет");
                const bool canPrepare = selected && frame.ready && !frame.pending && !frame.syncSeconds
                    && !frame.quoteToken && !selected->blocked && !selected->busy
                    && !(frame.selectionSource == 1 && selected->mine && selected->hasBid);
                mPrepare->setEnabled(canPrepare);
                if (selected && frame.selectionSource == 1)
                    caption(mPrepare, selected->mine ? "Снять лот" : selected->mode ? "Сделать ставку" : "Купить");
                else
                    caption(mPrepare, frame.saleMode ? "Выставить на торги" : "Выставить лот");
                std::string balances = "Баланс";
                for (unsigned i = 0; i < 5; ++i)
                {
                    balances += "  " + std::to_string(i + 1) + ": " + std::to_string(frame.balances[i]);
                    const auto offer = frame.offer116[i];
                    caption(mCurrencyAmounts[i], std::to_string(i + 1) + " · " + std::to_string(offer));
                }
                caption(mBalances, balances);
                mQuote->setVisible(frame.quoteToken != 0);
                if (frame.quoteToken)
                {
                    std::string text = std::string(frame.quoteRef) + " × " + std::to_string(frame.quoteCount);
                    for (unsigned i = 0; i < 5; ++i)
                        if (frame.quote116[i])
                            text += "   " + std::to_string(frame.quote116[i]) + " (" + std::to_string(i + 1) + ')';
                    if (frame.quoteKind == 4)
                        text += "\nК списанию " + std::to_string(frame.quoteDebit);
                    caption(mQuoteText, text + "   " + std::to_string(frame.quoteSeconds) + " с");
                }
            }

        private:
            static void caption(MyGUI::TextBox* widget, std::string_view text)
            {
                if (widget->getCaption().asUTF8() != text)
                    widget->setCaption(std::string(text));
            }

            static const BAItem* selectedItem(const BAFrame& frame)
            {
                if (frame.selectionSource == 1 && frame.selectionIndex < frame.marketCount)
                    return &frame.market[frame.selectionIndex];
                if (frame.selectionSource == 2 && frame.selectionIndex < frame.inventoryCount)
                    return &frame.inventory[frame.selectionIndex];
                return nullptr;
            }

            static void renderSlot(Slot& slot, const BAItem* item, bool market, const BAFrame& frame)
            {
                slot.button->setEnabled(item && frame.ready && !frame.pending && !frame.quoteToken && !item->blocked);
                caption(slot.name, item ? item->name : "");
                caption(slot.label, !item ? "" : market ? std::to_string(item->price) : std::to_string(item->count));
                const std::string_view icon = item ? item->icon : "";
                if (slot.displayedIcon != icon)
                {
                    slot.displayedIcon = icon;
                    const auto path = VFS::Path::Normalized(icon);
                    slot.icon->setVisible(!icon.empty() && resources().exists(path));
                    if (slot.icon->getVisible())
                        slot.icon->setImageTexture(slot.displayedIcon);
                }
            }

            void bind(std::string_view name, Command command)
            {
                MyGUI::Button* button = nullptr;
                getWidget(button, name);
                button->setUserData(command);
                button->eventMouseButtonClick += MyGUI::newDelegate(this, &AuctionWindow::click);
            }

            static std::optional<unsigned> number(const MyGUI::EditBox* editor)
            {
                const auto text = editor->getOnlyText().asUTF8();
                unsigned value = 0;
                const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
                if (error == std::errc{} && end == text.data() + text.size())
                    return value;
                return {};
            }

            bool saveOffer(const BAFrame& frame)
            {
                const auto price = number(mPrice);
                if (frame.selectionSource == 2)
                {
                    const auto amount = number(mAmount);
                    return amount && price && BTWAuction_SetCurrency116(*amount, *price, mCurrency);
                }
                const auto* item = selectedItem(frame);
                return item && (!item->mode || item->mine || (price && BTWAuction_SetOffer(1, *price, item->currency)));
            }

            void click(MyGUI::Widget* widget)
            {
                const auto command = *widget->getUserData<Command>();
                const auto& frame = *BTWAuction_GetFrame();
                if (command.action == Currency)
                {
                    if (frame.selectionSource == 2 && saveOffer(frame))
                    {
                        mCurrency = command.value;
                        mPrice->setOnlyText(std::to_string(frame.offer116[mCurrency - 1]));
                    }
                    return;
                }
                if (command.action == Sale || command.action == Duration)
                {
                    constexpr std::array durations{ 900u, 3600u, 21600u, 86400u };
                    const auto current = std::ranges::find(durations, frame.durationSeconds);
                    const auto next = durations[(static_cast<std::size_t>(current - durations.begin()) + 1)
                        % durations.size()];
                    BTWAuction_SetSale(command.action == Sale ? command.value : frame.saleMode,
                        command.action == Duration ? next : frame.durationSeconds);
                    return;
                }
                if (command.action != BA_PREPARE || saveOffer(frame))
                    BTWAuction_Action(command.action, command.value);
            }

            std::array<Slot, 2 * BA_CELLS> mSlots;
            std::array<MyGUI::TextBox*, 5> mCurrencyAmounts{};
            std::pair<unsigned, unsigned> mSelection;
            BAFrame mLastFrame{};
            bool mDrawn = false;
            unsigned mCurrency = 1;
            MyGUI::EditBox* mAmount = nullptr;
            MyGUI::EditBox* mPrice = nullptr;
            MyGUI::TextBox* mStatus = nullptr;
            MyGUI::TextBox* mDetails = nullptr;
            MyGUI::TextBox* mBalances = nullptr;
            MyGUI::TextBox* mDuration = nullptr;
            MyGUI::TextBox* mMarketPage = nullptr;
            MyGUI::TextBox* mInventoryPage = nullptr;
            MyGUI::TextBox* mQuoteText = nullptr;
            MyGUI::Button* mPrepare = nullptr;
            MyGUI::Widget* mQuote = nullptr;
        };

        std::unique_ptr<AuctionWindow> window;

        void modal(void*, int show)
        {
            if (!show)
            {
                if (window)
                    window->setVisible(false);
                return;
            }
            try
            {
                if (!window)
                    window = std::make_unique<AuctionWindow>();
                window->setVisible(true);
            }
            catch (const std::exception& error)
            {
                Log(Debug::Error) << "Cannot open the BTW auction: " << error.what();
                windowManager().messageBox("Не удалось открыть интерфейс аукциона");
                BTWAuction_Action(BA_CLOSE, 0);
            }
        }
    }

    void initialize(Session& connection)
    {
        if (!resources().exists(VFS::Path::Normalized(std::string("mygui/") + LayoutFile)))
            return;
        session = &connection;
        BAHost host{};
        host.size = sizeof(host);
        host.abi = BA_ABI;
        host.milliseconds = [](void*) -> std::uint64_t {
            return std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count();
        };
        host.loggedIn = [](void*) -> int { return session && session->state() == Session::State::Connected; };
        host.send = [](void*, const char* text) -> int { return session && session->sendChat(text); };
        host.render = [](void*, const BAFrame* frame) {
            if (window && window->isVisible())
                window->render(*frame);
        };
        host.modal = modal;
        host.resolve = resolveItem;
        host.shutdown = [](void*) { window.reset(); };
        initialized = BTWAuction_Initialize(&host) != 0;
    }

    bool visible() { return window && window->isVisible(); }

    bool toggle()
    {
        if (visible())
            return BTWAuction_Action(BA_CLOSE, 0) != 0;
        if (!initialized || windowManager().isGuiMode())
            return false;
        return BTWAuction_Action(BA_OPEN, 0) != 0;
    }

    bool receive(std::string_view message)
    {
        return initialized && BTWAuction_ServerMessage(message.data(), message.size()) != 0;
    }

    void update()
    {
        if (initialized && (visible() || !windowManager().isGuiMode()))
        {
            if (session->state() != Session::State::Connected && visible())
                BTWAuction_Action(BA_CLOSE, 0);
            else
                BTWAuction_Tick();
        }
    }

    void shutdown()
    {
        if (initialized)
            BTWAuction_Shutdown();
        initialized = false;
        session = nullptr;
    }
}
