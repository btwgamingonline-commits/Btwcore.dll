#include "game.hpp"
#include "auction_menu.hpp"
#include "core_module.hpp"
#include "inventory_sync.hpp"
#include "legacy_session.hpp"
#include "player_sync.hpp"
#include "skills_menu.hpp"

#include <apps/openmw/mwbase/environment.hpp>
#include <apps/openmw/mwbase/mechanicsmanager.hpp>
#include <apps/openmw/mwbase/statemanager.hpp>
#include <apps/openmw/mwbase/windowmanager.hpp>
#include <apps/openmw/mwbase/world.hpp>
#include <apps/openmw/mwgui/inventorywindow.hpp>
#include <apps/openmw/mwgui/textinput.hpp>
#include <apps/openmw/mwmechanics/creaturestats.hpp>
#include <apps/openmw/mwmechanics/spells.hpp>
#include <apps/openmw/mwworld/class.hpp>
#include <apps/openmw/mwworld/esmstore.hpp>
#include <apps/openmw/mwworld/inventorystore.hpp>
#include <apps/openmw/mwworld/player.hpp>
#include <components/debug/debuglog.hpp>
#include <components/esm/attr.hpp>
#include <components/esm3/loadmgef.hpp>
#include <components/esm3/loadnpc.hpp>
#include <components/esm3/loadrace.hpp>
#include <components/esm3/loadskil.hpp>
#include <components/esm3/loadspel.hpp>
#include <components/files/collections.hpp>
#include <components/files/configurationmanager.hpp>
#include <components/files/openfile.hpp>
#include <components/settings/parser.hpp>

#include <MyGUI_EditBox.h>
#include <MyGUI_Button.h>
#include <MyGUI_Gui.h>
#include <MyGUI_ListBox.h>
#include <MyGUI_RenderManager.h>
#include <MyGUI_TextBox.h>

#include <boost/crc.hpp>

#include <algorithm>
#include <array>
#include <charconv>
#include <deque>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace BTW::Online::Game
{
    namespace
    {
        struct Config
        {
            ConnectionSettings settings;
            std::filesystem::path protocolVersion;
            std::filesystem::path gameDirectory;
            std::filesystem::path configDirectory;
        };

        std::optional<Config> config;
        std::optional<std::string> pendingName;
        std::unique_ptr<Session> session;
        std::unique_ptr<PlayerSync> playerSync;
        std::deque<Dialog> dialogs;
        std::optional<Dialog> currentDialog;
        bool failureReported = false;
        bool auctionReady = false;
        std::set<ESM::RefId> pendingSpells;

        MWBase::WindowManager& windowManager()
        {
            return *MWBase::Environment::get().getWindowManager();
        }

        class TextDialog final : public MWGui::TextInputDialog
        {
        public:
            TextDialog(std::string_view title, bool password)
            {
                MyGUI::EditBox* editor = nullptr;
                getWidget(editor, "TextEdit");
                editor->setEditPassword(password);
                setTextLabel(title);
                eventDone += MyGUI::newDelegate(this, &TextDialog::submit);
            }

            bool pending() const { return !mSubmitted; }
            const std::string& value() const { return mValue; }

            void onOpen() override
            {
                windowManager().pushGuiMode(MWGui::GM_BtwDialog);
                MWGui::TextInputDialog::onOpen();
            }

            void onClose() override
            {
                MWGui::TextInputDialog::onClose();
                windowManager().removeGuiMode(MWGui::GM_BtwDialog);
            }

            bool exit() override
            {
                if (mChat)
                {
                    mSubmitted = true;
                    setVisible(false);
                    return true;
                }
                return false;
            }

            void acceptChat() { mChat = true; }

        private:
            void submit(MWGui::WindowBase*)
            {
                mValue = getTextInput();
                setTextInput("");
                setVisible(false);
                mSubmitted = true;
            }

            std::string mValue;
            bool mSubmitted = false;
            bool mChat = false;
        };

        std::unique_ptr<TextDialog> textDialog;

        class ListDialog final : public MWGui::WindowModal
        {
        public:
            ListDialog(const Dialog& dialog) : WindowModal("tes3mp_dialog_list.layout")
            {
                center();
                getWidget(mList, "ListBox");
                MyGUI::EditBox* caption = nullptr;
                getWidget(caption, "Message");
                caption->setCaptionWithReplacing(dialog.label);
                MyGUI::Button* confirm = nullptr;
                getWidget(confirm, "OkButton");
                confirm->eventMouseButtonClick += MyGUI::newDelegate(this, &ListDialog::select);
                // Preserve the server's zero-based row indices, including blank rows.
                std::size_t start = 0;
                while (start <= dialog.data.size())
                {
                    const auto end = dialog.data.find('\n', start);
                    mList->addItem(dialog.data.substr(start, end - start));
                    if (end == std::string::npos)
                        break;
                    start = end + 1;
                }
            }

            std::optional<std::size_t> selection() const { return mSelected; }
            bool exit() override { return false; }

            void onOpen() override
            {
                windowManager().pushGuiMode(MWGui::GM_BtwDialog);
                WindowModal::onOpen();
            }

            void onClose() override
            {
                WindowModal::onClose();
                windowManager().removeGuiMode(MWGui::GM_BtwDialog);
            }

        private:
            void select(MyGUI::Widget*)
            {
                const auto index = mList->getIndexSelected();
                if (index != MyGUI::ITEM_NONE)
                {
                    mSelected = index;
                    setVisible(false);
                }
            }

            MyGUI::ListBox* mList = nullptr;
            std::optional<std::size_t> mSelected;
        };

        std::unique_ptr<ListDialog> listDialog;
        MyGUI::TextBox* clockWidget = nullptr;

        void connect(std::string name)
        {
            auto& environment = MWBase::Environment::get();
            auto& world = *environment.getWorld();
            // Use the ordinary character base record, as the TES3MP client
            // does after its name dialog and before notifying OnPlayerConnect.
            environment.getMechanicsManager()->setPlayerName(name);
            const auto& player = *world.getPlayerPtr().get<ESM::NPC>()->mBase;
            Character character{ name, player.mModel.getOriginal(), player.mRace.getRefIdString(),
                player.mHair.getRefIdString(), player.mHead.getRefIdString(),
                world.getPlayer().getBirthSign().getRefIdString(), player.mFlags };
            auto& settings = config->settings;
            settings.characterName = std::move(name);
            session = std::make_unique<Session>(std::move(settings));
            playerSync = std::make_unique<PlayerSync>(*session);
            Core::connect(*session);
            SkillMenu::initialize(*session, config->configDirectory);
            AuctionMenu::initialize(*session);
            session->worldLoaded(std::move(character));
        }

        void showNameDialog(std::string_view label)
        {
            textDialog = std::make_unique<TextDialog>(label, false);
            textDialog->setVisible(true);
        }

        void prepareName()
        {
            if (textDialog && !textDialog->pending())
            {
                pendingName = textDialog->value();
                textDialog.reset();
            }
            if (!pendingName)
                return;
            if (pendingName->empty() || pendingName->size() > 256)
            {
                pendingName.reset();
                showNameDialog("Проверьте длину имени персонажа");
                return;
            }
            const auto checked = Core::checkName(*pendingName);
            if (checked == Core::NameCheck::Pending)
                return;
            auto name = std::exchange(pendingName, std::nullopt);
            if (checked == Core::NameCheck::Invalid)
                showNameDialog("Недопустимое имя персонажа. Введите другое имя");
            else if (checked == Core::NameCheck::Conflict)
                showNameDialog("Это имя уже используется. Введите другое имя");
            else
                connect(std::move(*name));
        }

        void updateCharacter(const Character& character)
        {
            auto& environment = MWBase::Environment::get();
            auto& world = *environment.getWorld();
            auto& mechanics = *environment.getMechanicsManager();
            const auto race = ESM::RefId::stringRefId(character.race);
            if (!world.getStore().get<ESM::Race>().search(race))
                return;
            const auto head = ESM::RefId::stringRefId(character.head);
            const auto hair = ESM::RefId::stringRefId(character.hair);
            world.getPlayer().setBirthSign(ESM::RefId::stringRefId(character.birthsign));
            const bool male = !(character.flags & ESM::NPC::Female);
            if (character.resetStats)
                mechanics.setPlayerRace(race, male, head, hair);
            else
            {
                auto player = *world.getPlayerPtr().get<ESM::NPC>()->mBase;
                player.mName = character.name;
                player.mModel = character.model;
                player.mRace = race;
                player.mHead = head;
                player.mHair = hair;
                player.setIsMale(male);
                world.getStore().insert(player);
                mechanics.playerLoaded();
                world.reattachPlayerCamera();
            }
            windowManager().getInventoryWindow()->rebuildAvatar();
            playerSync->loadedCharacter();
        }

        void updateSpellbook(const Spellbook& update)
        {
            auto& world = *MWBase::Environment::get().getWorld();
            const auto actor = world.getPlayerPtr();
            auto& book = actor.getClass().getCreatureStats(actor).getSpells();
            if (update.change == Spellbook::Change::Set)
            {
                pendingSpells.clear();
                std::vector<ESM::RefId> regular;
                for (const auto* spell : book)
                    if (spell->mData.mType == ESM::Spell::ST_Spell)
                        regular.push_back(spell->mId);
                for (const auto& id : regular)
                    book.remove(id);
            }
            for (const auto& name : update.ids)
            {
                const auto id = ESM::RefId::stringRefId(name);
                if (update.change == Spellbook::Change::Remove)
                {
                    pendingSpells.erase(id);
                    if (const auto* spell = world.getStore().get<ESM::Spell>().search(id))
                        book.remove(spell);
                }
                else if (const auto* spell = world.getStore().get<ESM::Spell>().search(id))
                    book.add(spell);
                else
                    pendingSpells.insert(id);
            }
            windowManager().updateSpellWindow();
        }

        void updateSpellDefinition(const SpellDefinition& update)
        {
            auto& world = *MWBase::Environment::get().getWorld();
            ESM::Spell record{};
            if (!update.baseId.empty())
            {
                const auto* base = world.getStore().get<ESM::Spell>().search(ESM::RefId::stringRefId(update.baseId));
                if (!base)
                    return;
                record = *base;
            }
            record.mId = ESM::RefId::stringRefId(update.id);
            if (update.overrideName)
                record.mName = update.name;
            if (update.overrideType)
                record.mData.mType = update.type;
            if (update.overrideCost)
                record.mData.mCost = update.cost;
            if (update.overrideFlags)
                record.mData.mFlags = update.flags;
            if (update.overrideEffects)
            {
                std::vector<ESM::ENAMstruct> effects;
                effects.reserve(update.effects.size());
                for (const auto& effect : update.effects)
                {
                    if (effect.id < 0 || effect.id >= ESM::MagicEffect::Length || effect.attribute < -1
                        || effect.attribute >= ESM::Attribute::Length || effect.skill < -1
                        || effect.skill >= ESM::Skill::Length || effect.range < ESM::RT_Self
                        || effect.range > ESM::RT_Target)
                        return;
                    effects.push_back({ ESM::MagicEffect::indexToRefId(effect.id),
                        effect.skill < 0 ? ESM::RefId{} : ESM::Skill::indexToRefId(effect.skill),
                        effect.attribute < 0 ? ESM::RefId{} : ESM::Attribute::indexToRefId(effect.attribute),
                        effect.range, effect.area, effect.duration, effect.minimum, effect.maximum });
                }
                record.mEffects.populate(effects);
            }
            const auto actor = world.getPlayerPtr();
            auto& book = actor.getClass().getCreatureStats(actor).getSpells();
            const auto* previous = world.getStore().get<ESM::Spell>().search(record.mId);
            const bool known = previous && book.hasSpell(previous);
            const auto selected = book.getSelectedSpell();
            if (known)
                book.remove(previous);
            const auto* stored = world.getStore().overrideRecord(record);
            if (pendingSpells.erase(record.mId) != 0 || known)
            {
                book.add(stored);
                if (selected == record.mId)
                    book.setSelectedSpell(selected);
                windowManager().updateSpellWindow();
            }
        }

        void drawClock()
        {
            const auto& clock = Core::clock();
            if (!clock.visible && !clockWidget)
                return;
            if (!clockWidget)
                clockWidget = MyGUI::Gui::getInstance().createWidget<MyGUI::TextBox>(
                    "NormalText", 0, 0, 160, 25, MyGUI::Align::Default, "HUD");
            clockWidget->setVisible(clock.visible);
            if (clock.visible)
            {
                const auto size = MyGUI::RenderManager::getInstance().getViewSize();
                clockWidget->setPosition(std::max(0, clock.x + 8),
                    std::max(0, size.height - 70 - clock.gap + clock.y));
                clockWidget->setFontHeight(std::clamp(clock.font > 0 ? clock.font : 16, 10, 40));
                clockWidget->setCaption(clock.text);
            }
        }

        std::uint32_t pluginChecksum(const std::filesystem::path& path)
        {
            auto input = Files::openContentFileStream(path);
            boost::crc_32_type checksum;
            std::array<char, 8192> block;
            while (*input)
            {
                input->read(block.data(), block.size());
                checksum.process_bytes(block.data(), static_cast<std::size_t>(input->gcount()));
            }
            return checksum.checksum();
        }

        std::string revision(const std::filesystem::path& path)
        {
            auto stream = Files::openContentFileStream(path);
            std::string version;
            std::string result;
            if (!std::getline(*stream, version) || !std::getline(*stream, result))
                throw std::runtime_error("TES3MP server profile is missing the engine revision");
            if (!result.empty() && result.back() == '\r')
                result.pop_back();
            return result;
        }

        void readConnectionFile(const std::filesystem::path& path, std::string& endpoint, std::string& password)
        {
            if (!std::filesystem::is_regular_file(path))
                return;
            Settings::CategorySettingValueMap values;
            Settings::SettingsFileParser parser;
            parser.loadSettingsFile(path, values);
            const auto host = values.find({ "General", "destinationAddress" });
            const auto port = values.find({ "General", "port" });
            if (host != values.end() && port != values.end() && !host->second.empty() && !port->second.empty())
            {
                auto address = host->second + ':' + port->second;
                if (endpoint != address)
                    password.clear();
                endpoint = std::move(address);
            }
            if (const auto found = values.find({ "General", "password" }); found != values.end())
                password = found->second;
        }

        std::vector<std::string> split(const std::string& text, char delimiter)
        {
            std::vector<std::string> items;
            std::istringstream input(text);
            std::string row;
            while (std::getline(input, row, delimiter))
                items.push_back(row);
            return items;
        }

        void showDialog()
        {
            if (currentDialog || textDialog || listDialog || dialogs.empty() || AuctionMenu::visible())
                return;
            Dialog dialog = std::move(dialogs.front());
            dialogs.pop_front();
            if (dialog.type == Dialog::Type::MessageBox)
            {
                windowManager().messageBox(dialog.label);
                return;
            }
            if (dialog.type == Dialog::Type::Input || dialog.type == Dialog::Type::Password)
            {
                const auto label = dialog.note.empty() ? dialog.label : dialog.label + "\n" + dialog.note;
                textDialog = std::make_unique<TextDialog>(label, dialog.type == Dialog::Type::Password);
                textDialog->setVisible(true);
            }
            else if (dialog.type == Dialog::Type::List)
            {
                listDialog = std::make_unique<ListDialog>(dialog);
                listDialog->setVisible(true);
            }
            else
                windowManager().interactiveMessageBox(dialog.label, split(dialog.buttons, ';'), false);
            currentDialog = std::move(dialog);
        }

        void submit()
        {
            if (textDialog)
            {
                if (textDialog->pending())
                    return;
                if (currentDialog)
                    session->answer(*currentDialog, textDialog->value());
                else if (!textDialog->value().empty())
                    session->sendChat(textDialog->value());
                textDialog.reset();
                currentDialog.reset();
            }
            else if (listDialog)
            {
                if (const auto index = listDialog->selection())
                {
                    session->answer(*currentDialog, std::to_string(*index));
                    listDialog.reset();
                    currentDialog.reset();
                }
            }
            else if (currentDialog)
            {
                const int button = windowManager().readPressedButton();
                if (button >= 0)
                {
                    session->answer(*currentDialog, std::to_string(button));
                    currentDialog.reset();
                }
            }
        }
    }

    void configure(std::string endpoint, std::string password, std::string name,
        std::filesystem::path protocolVersion, const Files::ConfigurationManager& paths)
    {
        auto gameDirectory = paths.getLocalPath();
        auto configDirectory = paths.isPortable() ? paths.getUserConfigPath() : gameDirectory;
        if (endpoint.empty())
        {
            std::string configuredPassword;
            if (paths.isPortable())
            {
                readConnectionFile(configDirectory / "tes3mp-client-default.cfg", endpoint, configuredPassword);
                readConnectionFile(configDirectory / "tes3mp-client.cfg", endpoint, configuredPassword);
            }
            else
            {
                readConnectionFile(paths.getGlobalPath() / "tes3mp-client-default.cfg", endpoint, configuredPassword);
                readConnectionFile(gameDirectory / "tes3mp-client-default.cfg", endpoint, configuredPassword);
                readConnectionFile(paths.getUserConfigPath() / "tes3mp-client.cfg", endpoint, configuredPassword);
                readConnectionFile(gameDirectory / "tes3mp-client.cfg", endpoint, configuredPassword);
                readConnectionFile(gameDirectory / "config" / "tes3mp-client.cfg", endpoint, configuredPassword);
            }
            if (password.empty())
                password = std::move(configuredPassword);
        }
        if (endpoint.empty())
            return;
        const auto delimiter = endpoint.find_last_of(':');
        if (delimiter == std::string::npos || delimiter == 0)
            throw std::invalid_argument("Use --connect=HOST:PORT for a TES3MP connection");
        const auto portText = std::string_view(endpoint).substr(delimiter + 1);
        std::uint16_t port = 0;
        const auto [end, error] = std::from_chars(portText.data(), portText.data() + portText.size(), port);
        if (error != std::errc{} || end != portText.data() + portText.size() || port == 0)
            throw std::invalid_argument("Invalid TES3MP server port");
        endpoint.resize(delimiter);
        config = Config{ { std::move(endpoint), port, {}, std::move(password), std::move(name), {} },
            std::move(protocolVersion), std::move(gameDirectory), std::move(configDirectory) };
    }

    bool enabled() { return config.has_value(); }

    void start(const Files::Collections& files, const std::filesystem::path& resources,
        const std::vector<std::string>& content)
    {
        auto& settings = config->settings;
        auto version = config->protocolVersion;
        if (version.empty())
        {
            version = config->configDirectory / "tes3mp-protocol.version";
            if (!std::filesystem::is_regular_file(version))
            {
                version = resources / "version";
                if (!std::filesystem::is_regular_file(version))
                    version = config->configDirectory / "tes3mp-protocol-default.version";
            }
        }
        settings.serverRevision = revision(version);
        for (const auto& name : content)
        {
            // Built-in 0.52 engine scripts are not part of the 0.8.1 server's
            // plugin list. The configured game files retain their exact order.
            if (name == "builtin.omwscripts")
                continue;
            settings.plugins.push_back({ name, pluginChecksum(files.getPath(name)) });
        }
    }

    void worldLoaded()
    {
        Core::initialize(config->gameDirectory, config->configDirectory);
        if (!config->settings.characterName.empty())
            pendingName = config->settings.characterName;
        else
            showNameDialog("Имя персонажа");
    }

    void frame()
    {
        if (!session)
        {
            prepareName();
            return;
        }
        if (MWBase::Environment::get().getStateManager()->getState() == MWBase::StateManager::State_NoGame)
        {
            shutdown();
            return;
        }
        for (auto& event : session->poll())
        {
            if (const auto* chat = std::get_if<ChatMessage>(&event))
            {
                const bool ready = chat->text == "@BA2|0|0|V|2\n" || chat->text == "@BA2|0|0|V|2";
                if (ready)
                    auctionReady = true;
                if (!AuctionMenu::receive(chat->text) && !ready)
                    windowManager().messageBox(chat->text);
            }
            else if (auto* dialog = std::get_if<Dialog>(&event))
                dialogs.push_back(std::move(*dialog));
            else if (const auto* character = std::get_if<Character>(&event))
                updateCharacter(*character);
            else if (const auto* spellbook = std::get_if<Spellbook>(&event))
                updateSpellbook(*spellbook);
            else if (const auto* spell = std::get_if<SpellDefinition>(&event))
                updateSpellDefinition(*spell);
            else if (const auto* position = std::get_if<PlayerPose>(&event))
                playerSync->receive(*position);
            else if (const auto* cell = std::get_if<PlayerCell>(&event))
                playerSync->receive(*cell);
            else if (const auto* inventory = std::get_if<InventoryUpdate>(&event))
                applyInventory(*inventory);
            else if (const auto* auction = std::get_if<AuctionInventoryUpdate>(&event))
                applyAuctionInventory(*session, *auction);
            else if (const auto* stats = std::get_if<PlayerStats>(&event))
                playerSync->receive(*stats);
            else if (const auto* equipment = std::get_if<PlayerEquipment>(&event))
                playerSync->receive(*equipment);
            else if (const auto* animation = std::get_if<PlayerAnimation>(&event))
                playerSync->receive(*animation);
            else if (const auto* play = std::get_if<AnimationPlay>(&event))
                playerSync->receive(*play);
            else if (const auto* remote = std::get_if<RemotePlayer>(&event))
                playerSync->receive(*remote);
        }
        SkillMenu::frame();
        if (session->state() == Session::State::Failed)
        {
            if (!failureReported)
            {
                if (textDialog)
                    textDialog->setVisible(false);
                if (listDialog)
                    listDialog->setVisible(false);
                textDialog.reset();
                listDialog.reset();
                currentDialog.reset();
                dialogs.clear();
                playerSync->clearRemote();
                windowManager().messageBox(session->error());
                failureReported = true;
            }
            return;
        }
        Core::frame();
        playerSync->frame();
        drawClock();
        submit();
        AuctionMenu::update();
        showDialog();
    }

    void present()
    {
        if (playerSync && session && session->state() == Session::State::Connected && Core::remoteMovementEnabled())
            playerSync->present();
    }

    bool isRemoteAvatar(const MWWorld::Ptr& actor)
    {
        return playerSync && playerSync->isRemoteAvatar(actor);
    }

    bool isLocalPair(const MWWorld::Ptr& actor, std::string_view group)
    {
        return playerSync && playerSync->isLocalPair(actor, group);
    }

    void sendAttackAnimation(std::string_view attackType, const MWWorld::Ptr& weapon, bool ranged, bool pressed)
    {
        if (!session || session->state() != Session::State::Connected)
            return;
        Attack attack;
        attack.animation = attackType;
        attack.pressed = pressed;
        attack.ranged = ranged;
        if (ranged && !weapon.isEmpty())
        {
            attack.weapon = legacyRecordId(weapon.getCellRef().getRefId());
            const auto player = MWBase::Environment::get().getWorld()->getPlayerPtr();
            const auto& inventory = player.getClass().getInventoryStore(player);
            const auto ammo = inventory.getSlot(MWWorld::InventoryStore::Slot_Ammunition);
            if (ammo != inventory.end())
                attack.ammo = legacyRecordId(ammo->getCellRef().getRefId());
        }
        session->sendAttack(attack);
    }

    void sendSpellAnimation(const ESM::RefId& spell, bool pressed)
    {
        if (!session || session->state() != Session::State::Connected || spell.empty())
            return;
        Cast cast;
        cast.id = legacyRecordId(spell);
        cast.pressed = pressed;
        session->sendCast(cast);
    }

    void sendClinchAnimation()
    {
        if (session)
            session->sendNativePair(false);
    }

    void sendFinisherAnimation()
    {
        if (session)
            session->sendNativePair(true);
    }

    bool chatPressed()
    {
        if (!session || session->state() != Session::State::Connected || currentDialog || textDialog
            || windowManager().isGuiMode())
            return false;
        textDialog = std::make_unique<TextDialog>("Чат", false);
        textDialog->acceptChat();
        textDialog->setVisible(true);
        return true;
    }

    bool skillsPressed(bool forge)
    {
        return SkillMenu::toggle(forge ? SkillMenu::Page::Forge : SkillMenu::Page::Skills);
    }

    bool boostyPressed()
    {
        if (!session || session->state() != Session::State::Connected || currentDialog || textDialog
            || windowManager().isGuiMode())
            return false;
        // The existing server UI also awards Gift items through the same
        // inventory fence used by the native auction.
        if (!auctionReady && !session->sendChat("/btwauctionready 3"))
            return false;
        return session->sendChat("/btwboosty");
    }

    bool auctionPressed()
    {
        return session && session->state() == Session::State::Connected && !currentDialog && !textDialog
            && AuctionMenu::toggle();
    }

    void shutdown()
    {
        if (textDialog)
            textDialog->setVisible(false);
        if (listDialog)
            listDialog->setVisible(false);
        textDialog.reset();
        listDialog.reset();
        currentDialog.reset();
        dialogs.clear();
        if (clockWidget)
            MyGUI::Gui::getInstance().destroyWidget(std::exchange(clockWidget, nullptr));
        AuctionMenu::shutdown();
        SkillMenu::shutdown();
        Core::detach();
        resetAuctionInventory();
        auctionReady = false;
        if (playerSync)
            playerSync->clearRemote();
        playerSync.reset();
        session.reset();
        pendingSpells.clear();
        pendingName.reset();
        failureReported = false;
    }
}
