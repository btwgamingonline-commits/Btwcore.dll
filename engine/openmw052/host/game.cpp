#include "game.hpp"
#include "core_module.hpp"
#include "legacy_session.hpp"

#include <apps/openmw/mwbase/environment.hpp>
#include <apps/openmw/mwbase/windowmanager.hpp>
#include <apps/openmw/mwgui/textinput.hpp>
#include <components/debug/debuglog.hpp>
#include <components/files/collections.hpp>
#include <components/files/openfile.hpp>

#include <MyGUI_EditBox.h>
#include <MyGUI_Gui.h>
#include <MyGUI_RenderManager.h>
#include <MyGUI_TextBox.h>

#include <boost/crc.hpp>

#include <algorithm>
#include <array>
#include <charconv>
#include <deque>
#include <optional>
#include <sstream>
#include <stdexcept>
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
        };

        std::optional<Config> config;
        std::unique_ptr<Session> session;
        std::deque<Dialog> dialogs;
        std::optional<Dialog> currentDialog;
        bool failureReported = false;
        int previousSkillsRevision = -1;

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
        MyGUI::TextBox* clockWidget = nullptr;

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
            if (currentDialog || textDialog || dialogs.empty())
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
            else
            {
                const auto options = dialog.type == Dialog::Type::List ? split(dialog.data, '\n')
                                                                     : split(dialog.buttons, ';');
                windowManager().interactiveMessageBox(dialog.label, options, false);
            }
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
        std::filesystem::path protocolVersion, std::filesystem::path gameDirectory)
    {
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
            std::move(protocolVersion), std::move(gameDirectory) };
    }

    bool enabled() { return config.has_value(); }

    void start(const Files::Collections& files, const std::filesystem::path& resources,
        const std::vector<std::string>& content)
    {
        auto settings = std::move(config->settings);
        const auto version = config->protocolVersion.empty() ? resources / "version" : config->protocolVersion;
        settings.serverRevision = revision(version);
        for (const auto& name : content)
        {
            // Built-in 0.52 engine scripts are not part of the 0.8.1 server's
            // plugin list. The configured game files retain their exact order.
            if (name == "builtin.omwscripts")
                continue;
            settings.plugins.push_back({ name, pluginChecksum(files.getPath(name)) });
        }
        session = std::make_unique<Session>(std::move(settings));
        Core::attach(config->gameDirectory, *session);
    }

    void worldLoaded() { session->worldLoaded(); }

    void frame()
    {
        if (!session)
            return;
        for (auto& event : session->poll())
        {
            if (const auto* chat = std::get_if<ChatMessage>(&event))
                windowManager().messageBox(chat->text);
            else
                dialogs.push_back(std::move(std::get<Dialog>(event)));
        }
        if (session->state() == Session::State::Failed)
        {
            if (!failureReported)
            {
                if (textDialog)
                    textDialog->setVisible(false);
                textDialog.reset();
                currentDialog.reset();
                dialogs.clear();
                windowManager().messageBox(session->error());
                failureReported = true;
            }
            return;
        }
        Core::frame();
        drawClock();
        int revision = -1;
        if (Core::skillsAvailable() && session->global("btw_sk_revision", revision)
            && previousSkillsRevision < 0 && Core::syncSkills(1))
            previousSkillsRevision = revision;
        submit();
        showDialog();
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

    void shutdown()
    {
        if (textDialog)
            textDialog->setVisible(false);
        textDialog.reset();
        currentDialog.reset();
        dialogs.clear();
        if (clockWidget)
            MyGUI::Gui::getInstance().destroyWidget(std::exchange(clockWidget, nullptr));
        Core::detach();
        session.reset();
        failureReported = false;
        previousSkillsRevision = -1;
    }
}
