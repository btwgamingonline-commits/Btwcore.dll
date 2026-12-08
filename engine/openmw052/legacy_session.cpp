#include "legacy_session.hpp"

#include <apps/openmw/mwmechanics/btwparrypolicy227.hpp>
#include <components/openmw-mp/Base/BaseSystem.hpp>
#include <components/openmw-mp/Base/BaseWorldstate.hpp>
#include <components/openmw-mp/NetworkMessages.hpp>
#include <components/openmw-mp/Packets/PacketPreInit.hpp>
#include <components/openmw-mp/Packets/Player/PacketChatMessage.hpp>
#include <components/openmw-mp/Packets/Player/PacketGUIBoxes.hpp>
#include <components/openmw-mp/Packets/Player/PacketLoaded.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerAnimFlags.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerAnimPlay.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerBaseInfo.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerCellChange.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerCellState.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerEquipment.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerMiscellaneous.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerPosition.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerStatsDynamic.hpp>
#include <components/openmw-mp/Packets/System/PacketSystemHandshake.hpp>
#include <components/openmw-mp/Version.hpp>
#include <extern/PicoSHA2/picosha2.h>

#include <MessageIdentifiers.h>
#include <RakPeerInterface.h>
#include <RakString.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace BTW::Online
{
    namespace
    {
        using Clock = std::chrono::steady_clock;
        constexpr auto handshakeTimeout = std::chrono::seconds(30);

        void destroyPeer(RakNet::RakPeerInterface* peer)
        {
            peer->Shutdown(100);
            RakNet::RakPeerInterface::DestroyInstance(peer);
        }

        bool bounded(std::string_view text, std::size_t limit)
        {
            return text.size() <= limit && text.find('\0') == std::string_view::npos;
        }

        bool hexadecimalRevision(std::string_view revision)
        {
            return (revision.size() == 40 || revision.size() == 10)
                && std::all_of(revision.begin(), revision.end(),
                    [](unsigned char ch) { return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'); });
        }

        bool readString(RakNet::BitStream& stream, std::string& target, bool compressed = false)
        {
            RakNet::RakString value;
            if (!(compressed ? value.DeserializeCompressed(&stream) : stream.Read(value)))
                return false;
            target.assign(value.C_String(), value.GetLength());
            return true;
        }

        bool readCombatId(RakNet::BitStream& stream, std::string& id)
        {
            return readString(stream, id, true) && bounded(id, 0xfffe);
        }

        bool readTarget(RakNet::BitStream& stream, Target& target)
        {
            if (!stream.Read(target.isPlayer))
                return false;
            if (!target.isPlayer)
                return readCombatId(stream, target.refId) && stream.Read(target.refNum) && stream.Read(target.mpNum);
            RakNet::RakNetGUID guid;
            if (!stream.Read(guid))
                return false;
            target.guid = guid.g;
            return true;
        }

        bool readFinite(RakNet::BitStream& stream, float& value)
        {
            return stream.Read(value) && std::isfinite(value);
        }

        bool readProjectile(RakNet::BitStream& stream, Projectile& projectile)
        {
            const auto read = [&stream](float& value) { return readFinite(stream, value); };
            return std::ranges::all_of(projectile.origin, read) && std::ranges::all_of(projectile.orientation, read);
        }

        bool readCastPosition(RakNet::BitStream& stream, Position& result)
        {
            // The Cast codec writes ESM::Position as a single record.
            ESM::Position position{};
            if (!stream.Read(position))
                return false;
            std::ranges::copy(position.pos, result.point.begin());
            std::ranges::copy(position.rot, result.rotation.begin());
            const auto finite = [](float value) { return std::isfinite(value); };
            return std::ranges::all_of(result.point, finite) && std::ranges::all_of(result.rotation, finite);
        }

        std::string normalizedKey(std::string_view name)
        {
            std::string result(name);
            for (char& ch : result)
                if (ch >= 'A' && ch <= 'Z')
                    ch += 'a' - 'A';
            return result;
        }
    }

    struct Session::Impl
    {
        explicit Impl(ConnectionSettings value)
            : settings(std::move(value))
            , peer(RakNet::RakPeerInterface::GetInstance(), destroyPeer)
        {
            if (settings.host.empty() || !bounded(settings.host, 253) || settings.port == 0
                || !hexadecimalRevision(settings.serverRevision) || !bounded(settings.password, 256)
                || !bounded(settings.characterName, 256) || settings.plugins.empty() || settings.plugins.size() > 1000)
                throw std::invalid_argument("Invalid BTW TES3MP connection settings or content list");
            for (const auto& plugin : settings.plugins)
            {
                if (plugin.name.empty() || !bounded(plugin.name, 256))
                    throw std::invalid_argument("Invalid TES3MP plugin name");
                checksums.emplace_back(plugin.name, mwmp::PacketPreInit::HashList{ plugin.crc });
            }

            // The profile is read from the paired server version file. The
            // executable and its resources keep the OpenMW 0.52 version.
            const std::string profile = std::string(TES3MP_VERSION) + std::to_string(TES3MP_PROTO_VERSION)
                + settings.serverRevision;
            RakNet::SocketDescriptor socket;
            if (peer->Startup(1, &socket, 1) != RakNet::CRABNET_STARTED
                || peer->Connect(settings.host.c_str(), settings.port, profile.data(), static_cast<int>(profile.size()),
                    nullptr, 0, 3, 500, 0) != RakNet::CONNECTION_ATTEMPT_STARTED)
                fail("Could not start the TES3MP connection");
        }

        void setState(State value)
        {
            state = value;
            deadline = Clock::now() + handshakeTimeout;
        }

        void fail(std::string reason)
        {
            error = std::move(reason);
            state = State::Failed;
            globals.clear();
            combatPermission.reset();
            if (server != RakNet::UNASSIGNED_SYSTEM_ADDRESS)
                peer->CloseConnection(server, true);
        }

        template <class Packet> bool send(Packet& packet)
        {
            RakNet::BitStream output;
            packet.SetSendStream(&output);
            return packet.Send(server) != 0;
        }

        bool sendCombat(const Frame& frame)
        {
            RakNet::BitStream output;
            output.WriteBits(frame.bytes.data(), frame.bitCount, false);
            return peer->Send(&output, HIGH_PRIORITY, RELIABLE_ORDERED, CHANNEL_PLAYER, server, false) != 0;
        }

        bool sendChat(std::string_view text, OrderingChannel channel = CHANNEL_SYSTEM)
        {
            if (state != State::Connected || text.empty() || !bounded(text, 64 * 1024))
                return false;
            mwmp::BasePlayer player(peer->GetMyGUID());
            player.chatMessage = text;
            mwmp::PacketChatMessage packet(peer.get());
            packet.setPlayer(&player);
            if (channel == CHANNEL_SYSTEM)
                return send(packet);
            RakNet::BitStream stream;
            packet.Packet(&stream, true);
            return peer->Send(&stream, HIGH_PRIORITY, RELIABLE_ORDERED, static_cast<char>(channel), server, false)
                != 0;
        }

        bool sendCharacter(OrderingChannel channel)
        {
            mwmp::BasePlayer player(peer->GetMyGUID());
            player.npc.mName = character->name;
            player.npc.mModel = character->model;
            player.npc.mRace = character->race;
            player.npc.mHair = character->hair;
            player.npc.mHead = character->head;
            player.npc.mFlags = character->flags;
            player.birthsign = character->birthsign;
            player.resetStats = character->resetStats;
            mwmp::PacketPlayerBaseInfo packet(peer.get());
            packet.setPlayer(&player);
            RakNet::BitStream stream;
            packet.Packet(&stream, true);
            return peer->Send(&stream, HIGH_PRIORITY, RELIABLE_ORDERED, static_cast<char>(channel), server, false) != 0;
        }

        void sendLoaded()
        {
            if (!character || state != State::LoadingWorld)
                return;
            mwmp::BasePlayer player(peer->GetMyGUID());
            mwmp::PacketLoaded packet(peer.get());
            packet.setPlayer(&player);
            // OnPlayerConnect reads npc.mName. Keep the two packets in the
            // handshake's ordered channel so the server always has the name first.
            if (sendCharacter(CHANNEL_SYSTEM) && send(packet))
                setState(State::Connected);
            else
                fail("Could not send TES3MP world load confirmation");
        }

        void checkContent()
        {
            mwmp::PacketPreInit packet(peer.get());
            packet.setGUID(RakNet::RakNetGUID{});
            packet.setChecksums(&checksums);
            if (send(packet))
                setState(State::CheckingContent);
            else
                fail("Could not send TES3MP content checksums");
        }

        void handshake()
        {
            mwmp::BaseSystem info(peer->GetMyGUID());
            info.playerName = settings.characterName;
            info.serverPassword = settings.password.empty() ? TES3MP_DEFAULT_PASSW : std::move(settings.password);
            mwmp::PacketSystemHandshake packet(peer.get());
            packet.setSystem(&info);
            if (!send(packet))
            {
                fail("Could not send TES3MP handshake");
                return;
            }
            setState(State::LoadingWorld);
            sendLoaded();
        }

        void readGlobals(RakNet::BitStream& stream)
        {
            std::uint32_t count = 0;
            if (!stream.Read(count) || count > 8192)
                return;
            std::vector<std::pair<std::string, int>> updates;
            for (std::uint32_t i = 0; i != count; ++i)
            {
                std::string name;
                unsigned char type = 0;
                if (!readString(stream, name, true) || name.empty() || !bounded(name, 256) || !stream.Read(type))
                    return;
                if (type == mwmp::VARIABLE_TYPE::FLOAT)
                {
                    float value = 0;
                    if (!stream.Read(value))
                        return;
                }
                else
                {
                    int value = 0;
                    if ((type != mwmp::VARIABLE_TYPE::SHORT && type != mwmp::VARIABLE_TYPE::LONG)
                        || !stream.Read(value))
                        return;
                    updates.emplace_back(normalizedKey(name), value);
                }
            }
            for (auto& [name, value] : updates)
            {
                combatPermission.received(name, value);
                globals.insert_or_assign(std::move(name), value);
            }
        }

        void readDialog(RakNet::BitStream& stream, std::vector<ServerEvent>& events)
        {
            Dialog dialog;
            int type = 0;
            if (!stream.Read(dialog.id) || !stream.Read(type) || type < 0 || type > 4
                || !readString(stream, dialog.label) || !readString(stream, dialog.data, true))
                return;
            dialog.type = static_cast<Dialog::Type>(type);
            if (dialog.type == Dialog::Type::CustomMessageBox && !readString(stream, dialog.buttons))
                return;
            if ((dialog.type == Dialog::Type::Input || dialog.type == Dialog::Type::Password)
                && !readString(stream, dialog.note))
                return;
            events.emplace_back(std::move(dialog));
        }

        void readCharacter(RakNet::BitStream& stream, RakNet::RakNetGUID subject, std::vector<ServerEvent>& events)
        {
            const bool local = subject == peer->GetMyGUID();
            if (stream.GetNumberOfUnreadBits() == 0)
            {
                if (local)
                    sendCharacter(CHANNEL_PLAYER);
                return;
            }
            Character update;
            if (!readString(stream, update.name, true) || !readString(stream, update.model, true)
                || !readString(stream, update.race, true) || !readString(stream, update.hair, true)
                || !readString(stream, update.head, true) || !stream.Read(update.flags)
                || !readString(stream, update.birthsign, true) || !stream.Read(update.resetStats))
                return;
            if (local)
            {
                *character = update;
                events.emplace_back(std::move(update));
            }
            else if (subject != RakNet::UNASSIGNED_CRABNET_GUID)
            {
                remotePlayers.insert(subject.g);
                events.emplace_back(RemotePlayer{ subject.g, std::move(update) });
            }
        }

        template <class Event>
        void addPlayerEvent(Event event, RakNet::RakNetGUID subject, std::vector<ServerEvent>& events)
        {
            if (subject == peer->GetMyGUID())
                events.emplace_back(std::move(event));
            else if (remotePlayers.contains(subject.g))
            {
                if constexpr (requires { event.request; })
                    if (event.request)
                        return;
                events.emplace_back(RemotePlayer{ subject.g, std::move(event) });
            }
        }

        void readSpellbook(RakNet::BitStream& stream, std::vector<ServerEvent>& events)
        {
            int change = 0;
            std::uint32_t count = 0;
            if (!stream.Read(change) || change < mwmp::SpellbookChanges::SET || change > mwmp::SpellbookChanges::REMOVE
                || !stream.Read(count) || count > 32768 || count > stream.GetNumberOfUnreadBits())
                return;
            Spellbook update;
            update.change = static_cast<Spellbook::Change>(change);
            update.ids.reserve(count);
            for (std::uint32_t index = 0; index != count; ++index)
            {
                std::string id;
                if (!readString(stream, id, true) || id.empty() || !bounded(id, 256))
                    return;
                update.ids.push_back(std::move(id));
            }
            events.emplace_back(std::move(update));
        }

        void readInventory(RakNet::BitStream& stream, std::vector<ServerEvent>& events)
        {
            int change = 0;
            std::uint32_t count = 0;
            if (!stream.Read(change) || change < mwmp::InventoryChanges::SET || change > mwmp::InventoryChanges::REMOVE
                || !stream.Read(count) || count > 32768 || count > stream.GetNumberOfUnreadBits() / 96)
                return;
            InventoryUpdate update;
            update.change = static_cast<InventoryUpdate::Change>(change);
            update.items.reserve(count);
            int auctionToken = 0;
            for (std::uint32_t index = 0; index != count; ++index)
            {
                InventoryUpdate::Item item;
                if (!readString(stream, item.id, true) || !stream.Read(item.count) || !stream.Read(item.charge)
                    || !stream.Read(item.enchantmentCharge) || !readString(stream, item.soul, true))
                    return;
                const auto id = item.id.starts_with("__") ? normalizedKey(item.id) : std::string();
                if (id == "__btwauction_sync_v2")
                    return;
                if (id == "__btwauction_sync_v3")
                {
                    if (update.change != InventoryUpdate::Change::Set || auctionToken != 0 || count > 129
                        || item.count != 0 || item.charge <= 0 || item.enchantmentCharge != -1 || !item.soul.empty())
                        return;
                    auctionToken = item.charge;
                }
                else
                    update.items.push_back(std::move(item));
            }
            if (auctionToken != 0)
            {
                const auto invalid = [](const auto& item) {
                    return item.count < 0 || item.id.empty() || !bounded(item.id, 160) || !bounded(item.soul, 160)
                        || !std::isfinite(item.enchantmentCharge);
                };
                if (!std::ranges::any_of(update.items, invalid))
                    events.emplace_back(AuctionInventoryUpdate{ auctionToken, std::move(update.items) });
                return;
            }
            std::erase_if(update.items, [](const auto& item) {
                return item.count <= 0 || item.id.empty() || !std::isfinite(item.enchantmentCharge);
            });
            events.emplace_back(std::move(update));
        }

        void readSpellDefinitions(RakNet::BitStream& stream, std::vector<ServerEvent>& events)
        {
            unsigned short type = 0;
            std::uint32_t count = 0;
            if (!stream.Read(type) || type != mwmp::RECORD_TYPE::SPELL || !stream.Read(count) || count > 3000)
                return;
            std::vector<SpellDefinition> records;
            records.reserve(count);
            for (std::uint32_t index = 0; index != count; ++index)
            {
                SpellDefinition record;
                std::uint32_t effectCount = 0;
                if (!readString(stream, record.baseId, true) || !readString(stream, record.id, true)
                    || record.id.empty() || !readString(stream, record.name, true)
                    || !stream.Read(record.type) || !stream.Read(record.cost) || !stream.Read(record.flags)
                    || !stream.Read(effectCount) || effectCount > 100)
                    return;
                record.effects.resize(effectCount);
                for (auto& effect : record.effects)
                    if (!stream.Read(effect.id) || !stream.Read(effect.attribute) || !stream.Read(effect.skill)
                        || !stream.Read(effect.range) || !stream.Read(effect.area) || !stream.Read(effect.duration)
                        || !stream.Read(effect.maximum) || !stream.Read(effect.minimum))
                        return;
                if (!record.baseId.empty()
                    && (!stream.Read(record.overrideName) || !stream.Read(record.overrideType)
                        || !stream.Read(record.overrideCost) || !stream.Read(record.overrideFlags)
                        || !stream.Read(record.overrideEffects)))
                    return;
                records.push_back(std::move(record));
            }
            for (auto& record : records)
                events.emplace_back(std::move(record));
        }

        void readPosition(RakNet::BitStream& stream, RakNet::RakNetGUID subject, std::vector<ServerEvent>& events)
        {
            PlayerPose pose;
            pose.request = stream.GetNumberOfUnreadBits() == 0;
            if (!pose.request)
            {
                ESM::Position position{};
                ESM::Position direction{};
                if (!stream.ReadCompressed(position) || !stream.ReadCompressed(direction))
                    return;
                for (std::size_t axis = 0; axis < pose.position.size(); ++axis)
                {
                    if (!std::isfinite(position.pos[axis]) || !std::isfinite(position.rot[axis])
                        || !std::isfinite(direction.pos[axis]) || !std::isfinite(direction.rot[axis]))
                        return;
                    pose.position[axis] = position.pos[axis];
                    pose.rotation[axis] = position.rot[axis];
                    pose.movement[axis] = direction.pos[axis];
                    pose.turn[axis] = direction.rot[axis];
                }
            }
            addPlayerEvent(pose, subject, events);
        }

        void readCell(RakNet::BitStream& stream, RakNet::RakNetGUID subject, std::vector<ServerEvent>& events)
        {
            PlayerCell cell;
            cell.request = stream.GetNumberOfUnreadBits() == 0;
            if (!cell.request)
            {
                ESM::Cell::DATAstruct data{};
                ESM::Position previous{};
                if (!stream.ReadCompressed(data) || !readString(stream, cell.name, true)
                    || !stream.ReadCompressed(previous.pos) || !stream.Read(cell.regionChanged)
                    || (cell.regionChanged && !readString(stream, cell.region, true)))
                    return;
                if (!std::all_of(std::begin(previous.pos), std::end(previous.pos), [](float value) {
                        return std::isfinite(value);
                    }))
                    return;
                cell.flags = data.mFlags;
                cell.x = data.mX;
                cell.y = data.mY;
                std::copy(std::begin(previous.pos), std::end(previous.pos), cell.previousPosition.begin());
            }
            addPlayerEvent(std::move(cell), subject, events);
        }

        void readStats(RakNet::BitStream& stream, RakNet::RakNetGUID subject, std::vector<ServerEvent>& events)
        {
            PlayerStats stats;
            stats.request = stream.GetNumberOfUnreadBits() == 0;
            if (!stats.request)
            {
                bool full = false;
                std::uint32_t count = 3;
                if (!stream.Read(full) || (!full && (!stream.Read(count) || count > 3)))
                    return;
                ESM::StatState<float> fullValues[3]{};
                if (full && !stream.Read(fullValues))
                    return;
                for (std::uint8_t row = 0; row != count; ++row)
                {
                    auto index = row;
                    auto stat = fullValues[row];
                    if ((!full && (!stream.Read(index) || !stream.Read(stat)))
                        || index >= stats.values.size() || stats.values[index]
                        || !std::isfinite(stat.mBase) || !std::isfinite(stat.mMod)
                        || !std::isfinite(stat.mCurrent) || !std::isfinite(stat.mMod - stat.mBase))
                        return;
                    stats.values[index] = PlayerStats::Stat{ stat.mBase, stat.mMod, stat.mCurrent };
                }
            }
            addPlayerEvent(std::move(stats), subject, events);
        }

        void readEquipment(RakNet::BitStream& stream, RakNet::RakNetGUID subject, std::vector<ServerEvent>& events)
        {
            PlayerEquipment equipment;
            equipment.request = stream.GetNumberOfUnreadBits() == 0;
            if (!equipment.request)
            {
                bool full = false;
                std::uint32_t count = PlayerEquipment::slotCount;
                if (!stream.Read(full) || (!full && (!stream.Read(count) || count > PlayerEquipment::slotCount)))
                    return;
                for (std::uint32_t i = 0; i < count; ++i)
                {
                    std::uint32_t slot = i;
                    EquippedItem item;
                    if ((!full && !stream.Read(slot)) || slot >= PlayerEquipment::slotCount
                        || equipment.slots[slot] || !readString(stream, item.id, true) || !bounded(item.id, 256)
                        || !stream.Read(item.count) || item.count < 0 || !stream.Read(item.charge)
                        || !stream.Read(item.enchantmentCharge) || !std::isfinite(item.enchantmentCharge))
                        return;
                    equipment.slots[slot] = std::move(item);
                }
            }
            addPlayerEvent(std::move(equipment), subject, events);
        }

        void readAnimation(RakNet::BitStream& stream, RakNet::RakNetGUID subject, std::vector<ServerEvent>& events)
        {
            PlayerAnimation state;
            state.request = stream.GetNumberOfUnreadBits() == 0;
            if (!state.request && (!stream.Read(state.movementFlags) || !stream.Read(state.drawState)
                    || state.drawState > 2 || !stream.Read(state.jumping) || !stream.Read(state.flying)
                    || !stream.Read(state.noCollision)))
                return;
            addPlayerEvent(state, subject, events);
        }

        void readAnimationPlay(RakNet::BitStream& stream, RakNet::RakNetGUID subject, std::vector<ServerEvent>& events)
        {
            AnimationPlay animation;
            int count = 0;
            if (!readString(stream, animation.group) || animation.group.empty()
                || !bounded(animation.group, 0xffff) || !stream.Read(animation.mode) || !stream.Read(count)
                || !stream.Read(animation.persist))
                return;
            // TES3MP's playGroup treats a nonpositive count as one play.
            animation.count = std::max(count, 1);
            using namespace MWMechanics::Btw227;
            if (const auto role = pairRole(animation.group); role != PairRole::None)
            {
                const bool permitted = isClinch(role) ? combatPermission.clinchEnabled(true)
                                                      : combatPermission.finishEnabled(true);
                if (!permitted || animation.mode != 1 || count != 1 || animation.persist)
                    return;
                animation.pair = AnimationPlay::NativePair{ combatPermission.generation, pairDuration(role),
                    role == PairRole::ClinchReact, role == PairRole::FinishVictim };
            }
            addPlayerEvent(std::move(animation), subject, events);
        }

        void readAttack(RakNet::BitStream& stream, RakNet::RakNetGUID subject, std::vector<ServerEvent>& events)
        {
            Attack attack;
            char type = 0;
            if (!remotePlayers.contains(subject.g) || !readTarget(stream, attack.target) || !stream.Read(type)
                || (type != mwmp::Attack::MELEE && type != mwmp::Attack::RANGED) || !stream.Read(attack.pressed)
                || !stream.Read(attack.success) || !stream.Read(attack.isHit))
                return;
            attack.ranged = type == mwmp::Attack::RANGED;
            if (attack.ranged)
            {
                if (!readFinite(stream, attack.strength) || !readCombatId(stream, attack.weapon)
                    || !readCombatId(stream, attack.ammo) || !readProjectile(stream, attack.projectile))
                    return;
            }
            else if (!readCombatId(stream, attack.animation))
                return;

            if (attack.isHit && (!readFinite(stream, attack.damage) || !stream.Read(attack.block)
                    || !stream.Read(attack.knockdown) || !stream.Read(attack.weaponEnchantment)
                    || (attack.ranged && !stream.Read(attack.ammoEnchantment))
                    || !std::ranges::all_of(attack.hit.point, [&stream](float& value) { return readFinite(stream, value); })))
                return;
            if (stream.GetNumberOfUnreadBits() <= 7)
                events.emplace_back(RemotePlayer{ subject.g, std::move(attack) });
        }

        void readCast(RakNet::BitStream& stream, RakNet::RakNetGUID subject, std::vector<ServerEvent>& events)
        {
            Cast cast;
            char type = 0;
            if (!remotePlayers.contains(subject.g) || !readTarget(stream, cast.target) || !stream.Read(type)
                || (type != mwmp::Cast::REGULAR && type != mwmp::Cast::ITEM))
                return;
            cast.item = type == mwmp::Cast::ITEM;
            if (!cast.item && (!stream.Read(cast.pressed) || !stream.Read(cast.success) || !stream.Read(cast.instant)))
                return;
            if (!readCombatId(stream, cast.id) || !stream.Read(cast.hasProjectile)
                || (cast.hasProjectile && (!readProjectile(stream, cast.projectile)
                    || !readCastPosition(stream, cast.position) || !readCastPosition(stream, cast.direction))))
                return;
            if (stream.GetNumberOfUnreadBits() <= 7)
                events.emplace_back(RemotePlayer{ subject.g, std::move(cast) });
        }

        void receive(RakNet::Packet& packet, std::vector<ServerEvent>& events)
        {
            if (packet.length == 0)
                return;
            if (state == State::Connecting)
            {
                switch (packet.data[0])
                {
                    case ID_CONNECTION_REQUEST_ACCEPTED:
                        server = packet.systemAddress;
                        checkContent();
                        return;
                    case ID_INVALID_PASSWORD:
                    case ID_INCOMPATIBLE_PROTOCOL_VERSION:
                        fail("The server rejected the TES3MP protocol version");
                        return;
                    case ID_CONNECTION_BANNED:
                        fail("The TES3MP server refused this connection");
                        return;
                    case ID_CONNECTION_ATTEMPT_FAILED:
                        fail("The TES3MP server did not accept the connection");
                        return;
                    default:
                        return;
                }
            }

            if (state == State::Failed || packet.systemAddress != server)
                return;
            if (packet.data[0] == ID_DISCONNECTION_NOTIFICATION || packet.data[0] == ID_CONNECTION_LOST)
            {
                fail("Disconnected from the TES3MP server");
                return;
            }

            RakNet::BitStream stream(packet.data, packet.length, false);
            unsigned char id = 0;
            RakNet::RakNetGUID subject;
            if (!stream.Read(id) || !stream.Read(subject))
                return;

            if (id == ID_GAME_PREINIT && state == State::CheckingContent)
            {
                std::uint32_t count = 0;
                if (!stream.Read(count) || count != 0 || stream.GetNumberOfUnreadBits() != 0)
                    fail("The TES3MP server rejected the order or checksums of the content files");
                else
                    setState(State::Handshaking);
                return;
            }

            if (id == ID_SYSTEM_HANDSHAKE && state == State::Handshaking
                && subject == peer->GetMyGUID() && stream.GetNumberOfUnreadBits() == 0)
            {
                handshake();
                return;
            }

            if (state != State::Connected)
                return;

            switch (id)
            {
                case ID_CHAT_MESSAGE:
                {
                    ChatMessage message;
                    if (readString(stream, message.text))
                        events.emplace_back(std::move(message));
                    break;
                }
                case ID_GUI_MESSAGEBOX:
                    if (subject == peer->GetMyGUID())
                        readDialog(stream, events);
                    break;
                case ID_PLAYER_BASEINFO:
                    readCharacter(stream, subject, events);
                    break;
                case ID_USER_DISCONNECTED:
                    if (remotePlayers.erase(subject.g))
                        events.emplace_back(RemotePlayer{ subject.g, RemotePlayer::Left{} });
                    break;
                case ID_PLAYER_SPELLBOOK:
                    if (subject == peer->GetMyGUID())
                        readSpellbook(stream, events);
                    break;
                case ID_PLAYER_INVENTORY:
                    if (subject == peer->GetMyGUID())
                        readInventory(stream, events);
                    break;
                case ID_RECORD_DYNAMIC:
                    readSpellDefinitions(stream, events);
                    break;
                case ID_PLAYER_POSITION:
                    readPosition(stream, subject, events);
                    break;
                case ID_PLAYER_CELL_CHANGE:
                    readCell(stream, subject, events);
                    break;
                case ID_PLAYER_STATS_DYNAMIC:
                    readStats(stream, subject, events);
                    break;
                case ID_PLAYER_EQUIPMENT:
                    readEquipment(stream, subject, events);
                    break;
                case ID_PLAYER_ANIM_FLAGS:
                    readAnimation(stream, subject, events);
                    break;
                case ID_PLAYER_ANIM_PLAY:
                    readAnimationPlay(stream, subject, events);
                    break;
                case ID_PLAYER_ATTACK:
                    readAttack(stream, subject, events);
                    break;
                case ID_PLAYER_CAST:
                    readCast(stream, subject, events);
                    break;
                case ID_CLIENT_SCRIPT_GLOBAL:
                    readGlobals(stream);
                    break;
            }
        }

        ConnectionSettings settings;
        std::unique_ptr<RakNet::RakPeerInterface, decltype(&destroyPeer)> peer;
        RakNet::SystemAddress server = RakNet::UNASSIGNED_SYSTEM_ADDRESS;
        mwmp::PacketPreInit::PluginContainer checksums;
        std::map<std::string, int, std::less<>> globals;
        MWMechanics::Btw227::Permission combatPermission;
        std::set<std::uint64_t> remotePlayers;
        State state = State::Connecting;
        std::string error;
        Clock::time_point deadline = Clock::now() + handshakeTimeout;
        std::optional<Character> character;
    };

    Session::Session(ConnectionSettings settings)
        : mImpl(std::make_unique<Impl>(std::move(settings)))
    {
    }

    Session::~Session() = default;

    Session::State Session::state() const { return mImpl->state; }
    const std::string& Session::error() const { return mImpl->error; }

    std::vector<ServerEvent> Session::poll()
    {
        std::vector<ServerEvent> events;
        for (int i = 0; i != 512 && state() != State::Failed; ++i)
        {
            auto* incoming = mImpl->peer->Receive();
            if (!incoming)
                break;
            const auto reclaim = [this](RakNet::Packet* packet) { mImpl->peer->DeallocatePacket(packet); };
            const std::unique_ptr<RakNet::Packet, decltype(reclaim)> packet(incoming, reclaim);
            mImpl->receive(*packet, events);
        }
        if (state() != State::Connected && state() != State::Failed && state() != State::LoadingWorld
            && Clock::now() >= mImpl->deadline)
            mImpl->fail("TES3MP connection negotiation timed out");
        return events;
    }

    void Session::worldLoaded(Character character)
    {
        if (character.name.empty() || !bounded(character.name, 256))
            throw std::invalid_argument("Invalid TES3MP character name");
        mImpl->character = std::move(character);
        mImpl->sendLoaded();
    }

    bool Session::sendChat(std::string_view text)
    {
        return mImpl->sendChat(text);
    }

    bool Session::acknowledgeAuction(int token, bool applied)
    {
        if (token <= 0)
            return false;
        const std::string prefix = "/btwauctionack " + std::to_string(token) + ' ';
        if (!applied)
            return mImpl->sendChat(prefix + 'f', CHANNEL_PLAYER);
        const bool player = mImpl->sendChat(prefix + 'p', CHANNEL_PLAYER);
        const bool object = mImpl->sendChat(prefix + 'o', CHANNEL_OBJECT);
        const bool world = mImpl->sendChat(prefix + 'w', CHANNEL_WORLDSTATE);
        const bool system = mImpl->sendChat(prefix + 's');
        return player && object && world && system;
    }

    bool Session::answer(const Dialog& dialog, std::string_view value)
    {
        if (state() != State::Connected || !bounded(value, 64 * 1024))
            return false;
        mwmp::BasePlayer player(mImpl->peer->GetMyGUID());
        auto& reply = player.guiMessageBox;
        reply.id = dialog.id;
        reply.type = static_cast<int>(dialog.type);
        reply.data = value;
        if (dialog.type == Dialog::Type::Password)
        {
            // Match the existing TES3MP PasswordDialog account format.
            const auto first = picosha2::hash256_hex_string(reply.data);
            reply.data = picosha2::hash256_hex_string(
                first + picosha2::hash256_hex_string(picosha2::hash256_hex_string(first)));
        }
        mwmp::PacketGUIBoxes packet(mImpl->peer.get());
        packet.setPlayer(&player);
        return mImpl->send(packet);
    }

    bool Session::global(std::string_view name, int& value) const
    {
        const auto result = mImpl->globals.find(normalizedKey(name));
        if (result == mImpl->globals.end())
            return false;
        value = result->second;
        return true;
    }

    bool Session::selectSpell(std::string_view id)
    {
        if (state() != State::Connected || !bounded(id, 256))
            return false;
        mwmp::BasePlayer player(mImpl->peer->GetMyGUID());
        player.miscellaneousChangeType = mwmp::MISCELLANEOUS_CHANGE_TYPE::SELECTED_SPELL;
        player.selectedSpellId = id;
        mwmp::PacketPlayerMiscellaneous packet(mImpl->peer.get());
        packet.setPlayer(&player);
        return mImpl->send(packet);
    }

    bool Session::sendPosition(const PlayerPose& pose)
    {
        if (state() != State::Connected)
            return false;
        mwmp::BasePlayer player(mImpl->peer->GetMyGUID());
        std::copy(pose.position.begin(), pose.position.end(), player.position.pos);
        std::copy(pose.rotation.begin(), pose.rotation.end(), player.position.rot);
        std::copy(pose.movement.begin(), pose.movement.end(), player.direction.pos);
        std::copy(pose.turn.begin(), pose.turn.end(), player.direction.rot);
        mwmp::PacketPlayerPosition packet(mImpl->peer.get());
        packet.setPlayer(&player);
        return mImpl->send(packet);
    }

    bool Session::sendCell(const PlayerCell& cell)
    {
        if (state() != State::Connected)
            return false;
        mwmp::BasePlayer player(mImpl->peer->GetMyGUID());
        player.cell.mData.mFlags = cell.flags;
        player.cell.mData.mX = cell.x;
        player.cell.mData.mY = cell.y;
        player.cell.mName = cell.name;
        player.cell.mRegion = cell.region;
        player.isChangingRegion = cell.regionChanged;
        std::copy(cell.previousPosition.begin(), cell.previousPosition.end(), player.previousCellPosition.pos);
        mwmp::PacketPlayerCellChange packet(mImpl->peer.get());
        packet.setPlayer(&player);
        return mImpl->send(packet);
    }

    bool Session::sendCellStates(std::span<const CellStateChange> changes)
    {
        if (state() != State::Connected || changes.empty())
            return false;
        mwmp::BasePlayer player(mImpl->peer->GetMyGUID());
        player.cellStateChanges.reserve(changes.size());
        for (const auto& change : changes)
        {
            const auto& cell = change.cell;
            // CrabNet's compressed strings reserve one byte for the terminator.
            if (!bounded(cell.name, 0xfffe))
                return false;
            mwmp::CellState value{};
            value.type = change.loaded ? mwmp::CellState::LOAD : mwmp::CellState::UNLOAD;
            value.cell.mData.mFlags = cell.flags;
            value.cell.mData.mX = cell.x;
            value.cell.mData.mY = cell.y;
            value.cell.mName = cell.name;
            player.cellStateChanges.push_back(std::move(value));
        }
        mwmp::PacketPlayerCellState packet(mImpl->peer.get());
        packet.setPlayer(&player);
        return mImpl->send(packet);
    }

    bool Session::sendStats(const PlayerStats& stats)
    {
        if (state() != State::Connected)
            return false;
        mwmp::BasePlayer player(mImpl->peer->GetMyGUID());
        player.exchangeFullInfo = false;
        for (std::uint8_t index = 0; index != stats.values.size(); ++index)
        {
            const auto& value = stats.values[index];
            if (!value)
                continue;
            player.statsDynamicIndexChanges.push_back(index);
            auto& stat = player.creatureStats.mDynamic[index];
            stat.mBase = value->base;
            stat.mMod = value->modified;
            stat.mCurrent = value->current;
        }
        if (player.statsDynamicIndexChanges.empty())
            return false;
        mwmp::PacketPlayerStatsDynamic packet(mImpl->peer.get());
        packet.setPlayer(&player);
        return mImpl->send(packet);
    }

    bool Session::sendEquipment(const PlayerEquipment& equipment)
    {
        if (state() != State::Connected)
            return false;
        mwmp::BasePlayer player(mImpl->peer->GetMyGUID());
        static_assert(std::extent_v<decltype(player.equipmentItems)> == PlayerEquipment::slotCount);
        player.exchangeFullInfo = false;
        for (std::size_t slot = 0; slot < equipment.slots.size(); ++slot)
        {
            const auto& item = equipment.slots[slot];
            if (!item)
                continue;
            player.equipmentIndexChanges.push_back(static_cast<int>(slot));
            player.equipmentItems[slot] = { item->id, item->count, item->charge, item->enchantmentCharge, {} };
        }
        if (player.equipmentIndexChanges.empty())
            return false;
        mwmp::PacketPlayerEquipment packet(mImpl->peer.get());
        packet.setPlayer(&player);
        return mImpl->send(packet);
    }

    bool Session::sendAnimation(const PlayerAnimation& animation)
    {
        if (state() != State::Connected)
            return false;
        mwmp::BasePlayer player(mImpl->peer->GetMyGUID());
        player.movementFlags = animation.movementFlags;
        player.drawState = static_cast<char>(animation.drawState);
        player.isJumping = animation.jumping;
        player.isFlying = animation.flying;
        player.hasTcl = animation.noCollision;
        mwmp::PacketPlayerAnimFlags packet(mImpl->peer.get());
        packet.setPlayer(&player);
        return mImpl->send(packet);
    }

    bool Session::sendAttack(const Attack& attack)
    {
        if (state() != State::Connected || !bounded(attack.target.refId, 0xfffe)
            || !bounded(attack.animation, 0xfffe) || !bounded(attack.weapon, 0xfffe) || !bounded(attack.ammo, 0xfffe))
            return false;
        return mImpl->sendCombat(encodeAttack(mImpl->peer->GetMyGUID().g, attack));
    }

    bool Session::sendCast(const Cast& cast)
    {
        if (state() != State::Connected || !bounded(cast.target.refId, 0xfffe) || !bounded(cast.id, 0xfffe))
            return false;
        return mImpl->sendCombat(encodeCast(mImpl->peer->GetMyGUID().g, cast));
    }

    bool Session::permitsPair(std::uint32_t generation) const
    {
        const auto& permission = mImpl->combatPermission;
        return state() == State::Connected && permission.generation == generation && permission.enabled(true);
    }

    bool Session::sendNativePair(bool finisher)
    {
        if (state() != State::Connected)
            return false;
        const auto& permission = mImpl->combatPermission;
        if (finisher ? !permission.finishEnabled(true) : !permission.clinchEnabled(true))
            return false;
        using namespace MWMechanics::Btw227;
        mwmp::BasePlayer player(mImpl->peer->GetMyGUID());
        player.animation = { pairGroup(finisher ? PairRole::FinishStrike : PairRole::ClinchHold), 1, 1, false };
        mwmp::PacketPlayerAnimPlay packet(mImpl->peer.get());
        packet.setPlayer(&player);
        return mImpl->send(packet);
    }
}
