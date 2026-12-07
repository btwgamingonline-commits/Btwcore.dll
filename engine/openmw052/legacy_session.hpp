#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace BTW::Online
{
    struct PluginChecksum
    {
        std::string name;
        std::uint32_t crc;
    };

    struct ConnectionSettings
    {
        std::string host;
        std::uint16_t port = 0;
        std::string serverRevision;
        std::string password;
        std::string characterName;
        std::vector<PluginChecksum> plugins;
    };

    struct ChatMessage
    {
        std::string text;
    };

    struct Dialog
    {
        enum class Type
        {
            MessageBox = 0,
            CustomMessageBox,
            Input,
            Password,
            List
        };

        int id = 0;
        Type type = Type::MessageBox;
        std::string label;
        std::string data;
        std::string buttons;
        std::string note;
    };

    using ServerEvent = std::variant<ChatMessage, Dialog>;

    class Session
    {
    public:
        enum class State
        {
            Connecting,
            CheckingContent,
            Handshaking,
            LoadingWorld,
            Connected,
            Failed
        };

        explicit Session(ConnectionSettings settings);
        ~Session();

        Session(const Session&) = delete;
        Session& operator=(const Session&) = delete;

        State state() const;
        const std::string& error() const;
        std::vector<ServerEvent> poll();
        void worldLoaded();

        bool sendChat(std::string_view text);
        bool answer(const Dialog& dialog, std::string_view value);
        bool global(std::string_view name, int& value) const;

    private:
        struct Impl;
        std::unique_ptr<Impl> mImpl;
    };
}
