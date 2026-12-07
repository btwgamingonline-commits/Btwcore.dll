#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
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

    struct Character
    {
        std::string name;
        std::string model;
        std::string race;
        std::string hair;
        std::string head;
        std::string birthsign;
        std::uint8_t flags = 0;
        bool resetStats = false;

        friend bool operator==(const Character&, const Character&) = default;
    };

    struct Spellbook
    {
        enum class Change { Set, Add, Remove };
        Change change = Change::Set;
        std::vector<std::string> ids;
    };

    struct InventoryUpdate
    {
        enum class Change { Set, Add, Remove };

        struct Item
        {
            std::string id;
            std::string soul;
            int count = 0;
            int charge = -1;
            float enchantmentCharge = -1;
        };

        Change change = Change::Set;
        std::vector<Item> items;
    };

    struct AuctionInventoryUpdate
    {
        int token;
        std::vector<InventoryUpdate::Item> targets;
    };

    struct SpellDefinition
    {
        struct Effect
        {
            std::int16_t id = 0;
            std::int8_t attribute = -1;
            std::int8_t skill = -1;
            int range = 0;
            int area = 0;
            int duration = 0;
            int maximum = 0;
            int minimum = 0;
        };

        std::string id;
        std::string baseId;
        std::string name;
        int type = 0;
        int cost = 0;
        int flags = 0;
        std::vector<Effect> effects;
        bool overrideName = true;
        bool overrideType = true;
        bool overrideCost = true;
        bool overrideFlags = true;
        bool overrideEffects = true;
    };

    struct PlayerPose
    {
        std::array<float, 3> position{};
        std::array<float, 3> rotation{};
        std::array<float, 3> movement{};
        std::array<float, 3> turn{};
        bool request = false;

        friend bool operator==(const PlayerPose&, const PlayerPose&) = default;
    };

    struct PlayerCell
    {
        std::string name;
        std::string region;
        std::array<float, 3> previousPosition{};
        int flags = 0;
        int x = 0;
        int y = 0;
        bool regionChanged = false;
        bool request = false;
    };

    struct PlayerStats
    {
        struct Stat
        {
            float base = 0;
            float modified = 0;
            float current = 0;
        };

        std::array<std::optional<Stat>, 3> values;
        bool request = false;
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

    struct RemotePlayer
    {
        struct Left {};

        std::uint64_t guid;
        std::variant<Character, PlayerPose, PlayerCell, PlayerStats, Left> update;
    };

    using ServerEvent = std::variant<ChatMessage, Dialog, Character, Spellbook, SpellDefinition, PlayerPose, PlayerCell,
        InventoryUpdate, PlayerStats, RemotePlayer, AuctionInventoryUpdate>;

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
        void worldLoaded(Character character);

        bool sendChat(std::string_view text);
        bool acknowledgeAuction(int token, bool applied);
        bool answer(const Dialog& dialog, std::string_view value);
        bool selectSpell(std::string_view id);
        bool sendPosition(const PlayerPose& pose);
        bool sendCell(const PlayerCell& cell);
        bool sendStats(const PlayerStats& stats);
        bool global(std::string_view name, int& value) const;

    private:
        struct Impl;
        std::unique_ptr<Impl> mImpl;
    };
}
