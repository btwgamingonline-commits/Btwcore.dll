#include "legacy_session.hpp"

#include <components/openmw-mp/Base/BaseSystem.hpp>
#include <components/openmw-mp/Packets/PacketPreInit.hpp>
#include <components/openmw-mp/Packets/Player/PacketChatMessage.hpp>
#include <components/openmw-mp/Packets/Player/PacketDisconnect.hpp>
#include <components/openmw-mp/Packets/Player/PacketGUIBoxes.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerAnimFlags.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerAnimPlay.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerAttack.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerBaseInfo.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerCast.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerCellChange.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerCellState.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerEquipment.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerInventory.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerMiscellaneous.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerPosition.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerStatsDynamic.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerSpellbook.hpp>
#include <components/openmw-mp/Packets/System/PacketSystemHandshake.hpp>
#include <components/openmw-mp/Packets/Worldstate/PacketClientScriptGlobal.hpp>
#include <components/openmw-mp/TimedLog.hpp>

#include <MessageIdentifiers.h>
#include <RakPeerInterface.h>

#include <algorithm>
#include <chrono>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <thread>

using namespace std::chrono_literals;

namespace
{
    void check(bool result, const char* message)
    {
        if (!result)
            throw std::runtime_error(message);
    }

    void destroy(RakNet::RakPeerInterface* peer)
    {
        peer->Shutdown(100);
        RakNet::RakPeerInterface::DestroyInstance(peer);
    }

    template <class Packet> void send(Packet& packet, const RakNet::SystemAddress& address)
    {
        RakNet::BitStream stream;
        packet.SetSendStream(&stream);
        check(packet.Send(address) != 0, "Test server could not send a packet");
    }

    void sendSpellDefinition(RakNet::RakPeerInterface& server, const RakNet::Packet& target)
    {
        // The SPELL record uses the RELIABLE_ORDERED worldstate channel,
        // independently of the spellbook sent on the player channel.
        RakNet::BitStream stream;
        stream.Write(static_cast<unsigned char>(ID_RECORD_DYNAMIC));
        stream.Write(target.guid);
        stream.Write(static_cast<unsigned short>(mwmp::RECORD_TYPE::SPELL));
        stream.Write(std::uint32_t{ 1 });
        for (const char* value : { "example_base", "btw_fixture_spell", "Fixture Spell" })
            RakNet::RakString::SerializeCompressed(value, &stream);
        stream.Write(0); // Type
        stream.Write(0); // Cost
        stream.Write(0); // Flags
        stream.Write(std::uint32_t{ 1 });
        stream.Write(std::int16_t{ 75 });
        stream.Write(std::int8_t{ -1 }); // Attribute
        stream.Write(std::int8_t{ -1 }); // Skill
        for (const int value : { 0, 0, 2, 20, 15 }) // Range, area, duration, max and min
            stream.Write(value);
        for (const bool value : { true, false, false, false, true })
            stream.Write(value);
        check(server.Send(&stream, HIGH_PRIORITY, RELIABLE_ORDERED, CHANNEL_WORLDSTATE, target.systemAddress, false)
                != 0, "Could not send dynamic spell on the worldstate channel");
    }

    void runSession(std::uint32_t expectedChecksum)
    {
        constexpr std::string_view revision = "17ce8e9f7e03a5f8cbd94f21a947f800627a015d";
        const std::string profile = "1.0.010" + std::string(revision);
        std::unique_ptr<RakNet::RakPeerInterface, decltype(&destroy)> server(
            RakNet::RakPeerInterface::GetInstance(), destroy);
        RakNet::SocketDescriptor socket(0, "127.0.0.1");
        server->SetIncomingPassword(profile.data(), static_cast<int>(profile.size()));
        check(server->Startup(1, &socket, 1) == RakNet::CRABNET_STARTED, "Could not start the test TES3MP peer");
        server->SetMaximumIncomingConnections(1);

        BTW::Online::Session client({ "127.0.0.1", server->GetInternalID().GetPort(), std::string(revision),
            "fixture-password", "Fixture", { { "Morrowind.esm", 0x7d8f6112 }, { "BTW.esp", 0xa39e4a77 } } });
        const auto deadline = std::chrono::steady_clock::now() + 8s;
        bool handshake = false;
        bool loaded = false;
        bool profileReceived = false;
        bool profileRequested = false;
        bool profileUpdated = false;
        bool replied = false;
        bool commandReceived = false;
        bool chatReceived = false;
        bool spellbookReceived = false;
        bool spellSelected = false;
        bool spellDefinitionReceived = false;
        bool positionChanged = false;
        bool cellChanged = false;
        bool cellStatesReceived = false;
        bool inventoryChanged = false;
        bool statsChanged = false;
        const RakNet::RakNetGUID otherGuid(0x12345678);
        RakNet::SystemAddress clientAddress;
        bool otherJoined = false;
        bool otherMoved = false;
        bool otherCell = false;
        bool otherStats = false;
        bool otherEquipped = false;
        bool otherAnimated = false;
        bool playedRemoteAnimation = false;
        bool remoteAttack = false;
        bool remoteCast = false;
        bool localAttack = false;
        bool localCast = false;
        bool sentPairCues = false;
        bool receivedClinch = false;
        bool receivedFinisher = false;
        bool localEquipped = false;
        bool localAnimated = false;
        bool playedLocalAnimation = false;
        bool otherLeft = false;
        bool disconnectSent = false;
        bool latePacketSent = false;
        bool latePacketBarrier = false;
        bool auctionReceived = false;
        bool auctionBarrier = false;
        std::string auctionAcks;
        const bool compatible = expectedChecksum == 0x7d8f6112;
        client.worldLoaded({ "Fixture", "", "Dark Elf", "b_n_dark elf_m_hair_01", "b_n_dark elf_m_head_01",
            "The Mage", 0 });

        while (std::chrono::steady_clock::now() < deadline)
        {
            for (const auto& event : client.poll())
            {
                if (const auto* dialog = std::get_if<BTW::Online::Dialog>(&event))
                {
                    check(loaded && dialog->id == 730
                            && dialog->type == BTW::Online::Dialog::Type::Password && dialog->note == "Account",
                        "Legacy server dialog did not reach the 0.52 controller");
                    check(client.answer(*dialog, "fixture-response"), "Could not answer the login dialog");
                    check(client.sendChat("/btwskills sync 1 0 0"), "Could not send the existing skill command");
                    check(!client.sendNativePair(false), "A client without a grant sent a native pair cue");
                    BTW::Online::Attack attack;
                    attack.animation = "slash";
                    attack.pressed = true;
                    check(client.sendAttack(attack), "Could not send the TES3MP attack");
                    BTW::Online::Cast cast;
                    cast.id = "btw_fixture_spell";
                    cast.pressed = true;
                    check(client.sendCast(cast), "Could not send the TES3MP cast");
                }
                else if (const auto* chat = std::get_if<BTW::Online::ChatMessage>(&event))
                {
                    chatReceived |= chat->text == "Fixture chat";
                    latePacketBarrier |= chat->text == "Remote disconnect barrier";
                    auctionBarrier |= chat->text == "Auction inventory barrier";
                }
                else if (const auto* character = std::get_if<BTW::Online::Character>(&event))
                    profileUpdated = character->name == "Fixture" && character->race == "Breton"
                        && character->birthsign == "The Lady" && character->flags == 1;
                else if (const auto* book = std::get_if<BTW::Online::Spellbook>(&event))
                {
                    spellbookReceived = book->change == BTW::Online::Spellbook::Change::Add
                        && book->ids == std::vector<std::string>{ "btw_fixture_spell" };
                    check(spellbookReceived && client.selectSpell(book->ids.front()),
                        "Could not reply to the original spellbook packet");
                }
                else if (const auto* spell = std::get_if<BTW::Online::SpellDefinition>(&event))
                    spellDefinitionReceived = spell->id == "btw_fixture_spell" && spell->name == "Fixture Spell"
                        && spell->baseId == "example_base" && spell->overrideName && spell->overrideEffects
                        && !spell->overrideType && spell->effects.size() == 1 && spell->effects[0].skill == -1
                        && spell->effects[0].minimum == 15 && spell->effects[0].maximum == 20;
                else if (const auto* position = std::get_if<BTW::Online::PlayerPose>(&event))
                {
                    if (position->request)
                        check(client.sendPosition({ { 128, -550, 20 }, { 0, 0, 1 }, { 1, 0, 0 } }),
                            "Could not answer the position request");
                    else
                        positionChanged = position->position[2] == 80 && position->rotation[2] == 2;
                }
                else if (const auto* cell = std::get_if<BTW::Online::PlayerCell>(&event))
                {
                    if (cell->request)
                    {
                        BTW::Online::PlayerCell loadedCell;
                        loadedCell.name = "Fixture Room";
                        loadedCell.flags = 1;
                        BTW::Online::PlayerCell unloadedCell;
                        unloadedCell.x = -4;
                        unloadedCell.y = 2;
                        const std::array changedCells{
                            BTW::Online::CellStateChange{ unloadedCell, false },
                            BTW::Online::CellStateChange{ loadedCell, true }
                        };
                        check(client.sendCellStates(changedCells), "Could not report loaded and unloaded cells");
                        check(client.sendCell({ "Fixture Room", "Fixture Region", { 128, -550, 20 }, 1, 0, 0, true }),
                            "Could not answer the cell request");
                    }
                    else
                        cellChanged = cell->flags == 0 && cell->x == 2 && cell->y == -3
                            && cell->region == "Exterior Region" && cell->previousPosition[1] == -550;
                }
                else if (const auto* inventory = std::get_if<BTW::Online::InventoryUpdate>(&event))
                {
                    check(inventory->change == BTW::Online::InventoryUpdate::Change::Add && inventory->items.size() == 2,
                        "Wrong inventory change from the original TES3MP packet");
                    const auto& grant = inventory->items.front();
                    const auto& ownLot = inventory->items.back();
                    inventoryChanged = grant.id == "gold_001" && grant.count == 150 && ownLot.id == "fixture_sword"
                        && ownLot.count == 1 && ownLot.charge == 23 && ownLot.enchantmentCharge == 7.5f;
                }
                else if (const auto* auction = std::get_if<BTW::Online::AuctionInventoryUpdate>(&event))
                {
                    check(!auctionReceived && auction->token == 42 && auction->targets.size() == 2,
                        "The auction envelope was decoded as a normal inventory packet");
                    check(auction->targets[0].id == "fixture_sword" && auction->targets[0].count == 1
                            && auction->targets[1].id == "other_lot" && auction->targets[1].count == 0,
                        "Auction targets lost their absolute counts");
                    check(client.acknowledgeAuction(auction->token, true), "Could not confirm auction reconciliation");
                    auctionReceived = true;
                }
                else if (const auto* stats = std::get_if<BTW::Online::PlayerStats>(&event))
                {
                    if (stats->request)
                    {
                        BTW::Online::PlayerStats health;
                        health.values[0] = BTW::Online::PlayerStats::Stat{ 100, 105, 93 };
                        check(client.sendStats(health), "Could not reply to the local player stats request");
                    }
                    else
                        statsChanged = stats->values[0] && stats->values[0]->current == 90 && stats->values[1]
                            && stats->values[1]->base == 60 && stats->values[2] && stats->values[2]->current == 40;
                }
                else if (const auto* equipment = std::get_if<BTW::Online::PlayerEquipment>(&event))
                {
                    check(equipment->request, "Remote equipment was routed to the local player");
                    BTW::Online::PlayerEquipment selected;
                    selected.slots[16] = BTW::Online::EquippedItem{ "fixture_sword", 1, 23, 7.5f };
                    check(client.sendEquipment(selected), "Could not send local equipment");
                }
                else if (const auto* animation = std::get_if<BTW::Online::PlayerAnimation>(&event))
                {
                    check(animation->request, "Remote animation was routed to the local player");
                    check(client.sendAnimation({ 4, 1, false, false, false }), "Could not send local animation");
                }
                else if (const auto* play = std::get_if<BTW::Online::AnimationPlay>(&event))
                {
                    check(!playedLocalAnimation && play->group == "idle3" && play->mode == 2 && play->count == 3
                            && play->persist, "Wrong local scripted animation");
                    playedLocalAnimation = true;
                }
                else if (const auto* remote = std::get_if<BTW::Online::RemotePlayer>(&event))
                {
                    check(remote->guid == otherGuid.g && !otherLeft, "Unexpected or stale remote player update");
                    if (const auto* profile = std::get_if<BTW::Online::Character>(&remote->update))
                        otherJoined = profile->name == "Second Player" && profile->race == "Nord";
                    else if (const auto* pose = std::get_if<BTW::Online::PlayerPose>(&remote->update))
                        otherMoved = pose->position[0] == 256 && !pose->request;
                    else if (const auto* cell = std::get_if<BTW::Online::PlayerCell>(&remote->update))
                        otherCell = cell->name == "Remote Room" && !cell->request;
                    else if (const auto* stats = std::get_if<BTW::Online::PlayerStats>(&remote->update))
                        otherStats = stats->values[0] && stats->values[0]->current == 29 && !stats->request;
                    else if (const auto* equipment = std::get_if<BTW::Online::PlayerEquipment>(&remote->update))
                        otherEquipped = equipment->slots[17] && equipment->slots[17]->id == "fixture_shield"
                            && equipment->slots[17]->count == 1 && !equipment->request;
                    else if (const auto* animation = std::get_if<BTW::Online::PlayerAnimation>(&remote->update))
                        otherAnimated = animation->movementFlags == 8 && animation->drawState == 2
                            && animation->jumping && !animation->request;
                    else if (const auto* play = std::get_if<BTW::Online::AnimationPlay>(&remote->update))
                    {
                        if (play->pair)
                        {
                            check(sentPairCues && client.permitsPair(play->pair->generation),
                                "A native pair arrived without an active server grant");
                            if (play->group == "btw_clinch_react231")
                            {
                                check(!receivedClinch && play->pair->clinchReaction && play->pair->duration == 0.45f,
                                    "Wrong clinch cue");
                                receivedClinch = true;
                            }
                            else
                            {
                                check(!receivedFinisher && play->group == "btw_finish_victim231"
                                        && play->pair->finisherVictim && play->pair->duration == 0.65f,
                                    "Wrong finisher cue");
                                receivedFinisher = true;
                            }
                        }
                        else
                        {
                            check(!playedRemoteAnimation && play->group == "salute" && play->mode == 1
                                    && play->count == 1 && !play->persist, "Wrong remote scripted animation");
                            playedRemoteAnimation = true;
                            check(client.sendChat("/btw_fixture_grant"), "Could not request the fixture grant");
                        }
                    }
                    else if (const auto* attack = std::get_if<BTW::Online::Attack>(&remote->update))
                        remoteAttack = attack->ranged && attack->weapon == "fixture_bow" && attack->ammo == "fixture_arrow"
                            && attack->success && attack->isHit && attack->damage == 17.f
                            && attack->projectile.origin[1] == 8.f && attack->hit.point[2] == 75.f;
                    else if (const auto* cast = std::get_if<BTW::Online::Cast>(&remote->update))
                        remoteCast = cast->id == "fixture_bolt" && cast->success && cast->hasProjectile
                            && cast->position.point[0] == 44.f && cast->direction.rotation[2] == 0.75f
                            && cast->target.refId == "fixture_npc";
                    else
                        otherLeft = true;
                }
            }
            if (client.state() == BTW::Online::Session::State::Failed)
            {
                check(!compatible && !handshake && !loaded
                        && client.error().find("checksums") != std::string::npos,
                    "Unexpected fixture disconnect");
                return;
            }

            while (auto* incoming = server->Receive())
            {
                const auto dispose = [&server](RakNet::Packet* packet) { server->DeallocatePacket(packet); };
                const std::unique_ptr<RakNet::Packet, decltype(dispose)> packet(incoming, dispose);
                RakNet::BitStream stream(packet->data, packet->length, false);
                unsigned char id = 0;
                RakNet::RakNetGUID subject;
                if (!stream.Read(id) || id < ID_USER_PACKET_ENUM || !stream.Read(subject))
                    continue;

                if (id == ID_GAME_PREINIT)
                {
                    mwmp::PacketPreInit::PluginContainer entries;
                    mwmp::PacketPreInit preInit(server.get());
                    preInit.setChecksums(&entries);
                    preInit.Packet(&stream, false);
                    check(preInit.isPacketValid() && entries.size() == 2, "Legacy reader rejected the plugin list");
                    check(entries[0].first == "Morrowind.esm" && entries[0].second.size() == 1
                            && entries[1].first == "BTW.esp" && entries[1].second == mwmp::PacketPreInit::HashList{ 0xa39e4a77 },
                        "The client changed plugin order or CRC");
                    const bool allow = entries[0].second.front() == expectedChecksum;
                    if (allow)
                        entries.clear();
                    else
                        entries[0].second.front() = expectedChecksum;
                    send(preInit, packet->systemAddress);

                    if (allow)
                    {
                        RakNet::BitStream requestStream;
                        mwmp::PacketSystemHandshake request(server.get());
                        request.SetSendStream(&requestStream);
                        check(request.RequestData(packet->guid) != 0, "Could not ask for TES3MP credentials");
                    }
                }
                else if (id == ID_SYSTEM_HANDSHAKE)
                {
                    mwmp::BaseSystem info(subject);
                    mwmp::PacketSystemHandshake request(server.get());
                    request.setSystem(&info);
                    request.Packet(&stream, false);
                    check(request.isPacketValid() && info.playerName == "Fixture"
                            && info.serverPassword == "fixture-password",
                        "Legacy reader did not receive the character name and configured server password");
                    handshake = true;
                }
                else if (id == ID_PLAYER_BASEINFO)
                {
                    mwmp::BasePlayer player(subject);
                    mwmp::PacketPlayerBaseInfo info(server.get());
                    info.setPlayer(&player);
                    info.Packet(&stream, false);
                    check(handshake && info.isPacketValid() && player.npc.mName == "Fixture"
                        && player.npc.mRace == "Dark Elf", "The server did not receive the character profile");
                    if (profileReceived)
                    {
                        profileRequested = true;
                        player.npc.mRace = "Breton";
                        player.npc.mFlags = 1;
                        player.birthsign = "The Lady";
                        send(info, packet->systemAddress);

                        player.spellbookChanges.action = mwmp::SpellbookChanges::ADD;
                        player.spellbookChanges.spells.emplace_back().mId = "btw_fixture_spell";
                        mwmp::PacketPlayerSpellbook book(server.get());
                        book.setPlayer(&player);
                        send(book, packet->systemAddress);

                        sendSpellDefinition(*server, *packet);

                        player.inventoryChanges.action = mwmp::InventoryChanges::ADD;
                        player.inventoryChanges.items.push_back({ "gold_001", 150, -1, -1, "" });
                        player.inventoryChanges.items.push_back({ "fixture_sword", 1, 23, 7.5f, "" });
                        mwmp::PacketPlayerInventory inventory(server.get());
                        inventory.setPlayer(&player);
                        send(inventory, packet->systemAddress);
                        player.inventoryChanges.action = mwmp::InventoryChanges::SET;
                        player.inventoryChanges.items = { { "fixture_sword", 1, 23, 7.5f, "" },
                            { "other_lot", 0, -1, -1, "" }, { "__btwauction_sync_v3", 0, 42, -1, "" } };
                        send(inventory, packet->systemAddress);

                        // Neither an old envelope nor a malformed v3 marker may
                        // reach the generic full-inventory SET handler.
                        player.inventoryChanges.items.back().refId = "__btwauction_sync_v2";
                        send(inventory, packet->systemAddress);
                        player.inventoryChanges.items.back().refId = "__btwauction_sync_v3";
                        player.inventoryChanges.items.back().count = 1;
                        send(inventory, packet->systemAddress);
                        mwmp::PacketChatMessage barrier(server.get());
                        player.chatMessage = "Auction inventory barrier";
                        barrier.setPlayer(&player);
                        RakNet::BitStream barrierStream;
                        barrier.Packet(&barrierStream, true);
                        check(server->Send(&barrierStream, HIGH_PRIORITY, RELIABLE_ORDERED, CHANNEL_PLAYER,
                                  packet->systemAddress, false) != 0,
                            "Could not send auction inventory barrier");
                    }
                    profileReceived = true;
                }
                else if (id == ID_LOADED)
                {
                    check(handshake && profileReceived && !loaded, "The client loaded before the server had its name");
                    loaded = true;
                    clientAddress = packet->systemAddress;
                    RakNet::BitStream requestStream;
                    mwmp::PacketPlayerBaseInfo profile(server.get());
                    profile.SetSendStream(&requestStream);
                    check(profile.RequestData(packet->guid) != 0, "Could not request the client character record");
                    mwmp::PacketPlayerPosition position(server.get());
                    position.SetSendStream(&requestStream);
                    check(position.RequestData(packet->guid) != 0, "Could not request the client position");
                    mwmp::PacketPlayerCellChange cell(server.get());
                    cell.SetSendStream(&requestStream);
                    check(cell.RequestData(packet->guid) != 0, "Could not request the client cell");
                    mwmp::PacketPlayerStatsDynamic stats(server.get());
                    stats.SetSendStream(&requestStream);
                    check(stats.RequestData(packet->guid) != 0, "Could not request the local player stats");
                    mwmp::PacketPlayerEquipment equipment(server.get());
                    equipment.SetSendStream(&requestStream);
                    check(equipment.RequestData(packet->guid) != 0, "Could not request local player equipment");
                    mwmp::PacketPlayerAnimFlags animation(server.get());
                    animation.SetSendStream(&requestStream);
                    check(animation.RequestData(packet->guid) != 0, "Could not request local animation");
                    mwmp::BasePlayer player(subject);
                    player.guiMessageBox = { 730, mwmp::BasePlayer::GUIMessageBox::PasswordDialog,
                        "Enter password", "Account", "", "" };
                    mwmp::PacketGUIBoxes dialog(server.get());
                    dialog.setPlayer(&player);
                    send(dialog, packet->systemAddress);

                    mwmp::PacketPlayerAnimPlay play(server.get());
                    player.animation = { "idle3", 2, 3, true };
                    play.setPlayer(&player);
                    send(play, clientAddress);

                    mwmp::BasePlayer other(otherGuid);
                    other.npc.mName = "Second Player";
                    other.npc.mRace = "Nord";
                    profile.setPlayer(&other);
                    send(profile, clientAddress);

                    other.position.pos[0] = 256;
                    position.setPlayer(&other);
                    send(position, clientAddress);

                    other.cell.mName = "Remote Room";
                    other.cell.mData.mFlags = 1;
                    cell.setPlayer(&other);
                    send(cell, clientAddress);

                    other.exchangeFullInfo = false;
                    other.statsDynamicIndexChanges.push_back(0);
                    other.creatureStats.mDynamic[0].mCurrent = 29;
                    stats.setPlayer(&other);
                    send(stats, clientAddress);
                    other.equipmentIndexChanges.push_back(17);
                    other.equipmentItems[17] = { "fixture_shield", 1, 70, -1, "" };
                    equipment.setPlayer(&other);
                    send(equipment, clientAddress);
                    other.movementFlags = 8;
                    other.drawState = 2;
                    other.isJumping = true;
                    animation.setPlayer(&other);
                    send(animation, clientAddress);

                    other.animation = { "btw_clinch_hold231", 1, 1, false };
                    play.setPlayer(&other);
                    send(play, clientAddress);
                    other.animation = { "salute", 1, 0, false };
                    send(play, clientAddress);

                    other.attack.target.isPlayer = false;
                    other.attack.target.refNum = 8;
                    other.attack.target.mpNum = 0;
                    other.attack.type = mwmp::Attack::RANGED;
                    other.attack.rangedWeaponId = "fixture_bow";
                    other.attack.rangedAmmoId = "fixture_arrow";
                    other.attack.projectileOrigin = { { 1.f, 8.f, 3.f }, { 0.f, 0.f, 0.f, 1.f } };
                    other.attack.damage = 17.f;
                    other.attack.hitPosition.pos[0] = other.attack.hitPosition.pos[1] = 0.f;
                    other.attack.hitPosition.pos[2] = 75.f;
                    other.attack.success = other.attack.isHit = true;
                    mwmp::PacketPlayerAttack attack(server.get());
                    attack.setPlayer(&other);
                    send(attack, clientAddress);

                    other.cast.target.isPlayer = false;
                    other.cast.target.refId = "fixture_npc";
                    other.cast.target.refNum = 11;
                    other.cast.target.mpNum = 0;
                    other.cast.type = mwmp::Cast::REGULAR;
                    other.cast.pressed = other.cast.instant = false;
                    other.cast.success = other.cast.hasProjectile = true;
                    other.cast.spellId = "fixture_bolt";
                    other.cast.projectileOrigin = other.attack.projectileOrigin;
                    other.position = {};
                    other.direction = {};
                    other.position.pos[0] = 44.f;
                    other.direction.rot[2] = 0.75f;
                    mwmp::PacketPlayerCast cast(server.get());
                    cast.setPlayer(&other);
                    send(cast, clientAddress);

                    mwmp::BaseWorldstate state;
                    state.guid = subject;
                    state.clientGlobals.push_back({ "BTW_SK_PROTOCOL", 0, mwmp::VARIABLE_TYPE::LONG, 6, 0, "" });
                    mwmp::PacketClientScriptGlobal globals(server.get());
                    globals.setWorldstate(&state);
                    send(globals, packet->systemAddress);

                    player.chatMessage = "Fixture chat";
                    mwmp::PacketChatMessage chat(server.get());
                    chat.setPlayer(&player);
                    send(chat, packet->systemAddress);
                }
                else if (id == ID_GUI_MESSAGEBOX)
                {
                    mwmp::BasePlayer player(subject);
                    mwmp::PacketGUIBoxes reply(server.get());
                    reply.setPlayer(&player);
                    reply.Packet(&stream, false);
                    replied = player.guiMessageBox.id == 730 && player.guiMessageBox.data
                        == "d05fa52641f7a0bd105a29c02c8437f6c1cf9c157abf9430b02249e670ca0a46";
                }
                else if (id == ID_CHAT_MESSAGE)
                {
                    mwmp::BasePlayer player(subject);
                    mwmp::PacketChatMessage command(server.get());
                    command.setPlayer(&player);
                    command.Packet(&stream, false);
                    commandReceived |= player.chatMessage == "/btwskills sync 1 0 0";
                    if (player.chatMessage.starts_with("/btwauctionack 42 "))
                        auctionAcks += player.chatMessage.back();
                    if (player.chatMessage == "/btw_fixture_grant")
                    {
                        const std::pair<const char*, int> permissions[] = {
                            { "btw_ob_session", 101 }, { "btw_ob_challenge", 202 },
                            { "btw_sf_oblivion", 101 }, { "btw_sf_oblivionchallenge", 202 },
                            { "btw_sf_consumeepoch", 303 }, { "btw_sf_brutalepoch225", 303 },
                            { "btw_sf_nativeepoch227", 303 }, { "btw_sf_clinchepoch231", 303 },
                            { "btw_sf_finishepoch231", 303 }, { "btw_sf_protocol", 9 }
                        };
                        mwmp::BaseWorldstate state;
                        state.guid = subject;
                        for (const auto& [name, value] : permissions)
                            state.clientGlobals.push_back({ name, 0, mwmp::VARIABLE_TYPE::LONG, value, 0, "" });
                        mwmp::PacketClientScriptGlobal grants(server.get());
                        grants.setWorldstate(&state);
                        send(grants, packet->systemAddress);
                    }
                }
                else if (id == ID_PLAYER_ATTACK)
                {
                    mwmp::BasePlayer player(subject);
                    mwmp::PacketPlayerAttack attack(server.get());
                    attack.setPlayer(&player);
                    attack.Packet(&stream, false);
                    localAttack = player.attack.type == mwmp::Attack::MELEE
                        && player.attack.pressed && player.attack.attackAnimation == "slash";
                }
                else if (id == ID_PLAYER_CAST)
                {
                    mwmp::BasePlayer player(subject);
                    mwmp::PacketPlayerCast cast(server.get());
                    cast.setPlayer(&player);
                    cast.Packet(&stream, false);
                    localCast = player.cast.type == mwmp::Cast::REGULAR
                        && player.cast.pressed && player.cast.spellId == "btw_fixture_spell";
                }
                else if (id == ID_PLAYER_ANIM_PLAY)
                {
                    mwmp::BasePlayer player(subject);
                    mwmp::PacketPlayerAnimPlay play(server.get());
                    play.setPlayer(&player);
                    play.Packet(&stream, false);
                    check(player.animation.mode == 1 && player.animation.count == 1 && !player.animation.persist,
                        "Unexpected pair cue flags");
                    mwmp::BasePlayer other(otherGuid);
                    if (player.animation.groupname == "btw_clinch_hold231")
                        other.animation = { "btw_clinch_react231", 1, 1, false };
                    else
                    {
                        check(player.animation.groupname == "btw_finish_strike231", "Unknown outgoing pair cue");
                        other.animation = { "btw_finish_victim231", 1, 1, false };
                    }
                    play.setPlayer(&other);
                    send(play, clientAddress);
                }
                else if (id == ID_PLAYER_MISCELLANEOUS)
                {
                    mwmp::BasePlayer player(subject);
                    mwmp::PacketPlayerMiscellaneous selection(server.get());
                    selection.setPlayer(&player);
                    selection.Packet(&stream, false);
                    spellSelected = player.miscellaneousChangeType == mwmp::MISCELLANEOUS_CHANGE_TYPE::SELECTED_SPELL
                        && player.selectedSpellId == "btw_fixture_spell";
                }
                else if (id == ID_PLAYER_POSITION)
                {
                    mwmp::BasePlayer player(subject);
                    mwmp::PacketPlayerPosition position(server.get());
                    position.setPlayer(&player);
                    position.Packet(&stream, false);
                    check(player.position.pos[1] == -550 && player.position.rot[2] == 1 && player.direction.pos[0] == 1,
                        "Position or movement mismatched the original TES3MP reader");
                    player.position.pos[2] = 80;
                    player.position.rot[2] = 2;
                    send(position, packet->systemAddress);
                }
                else if (id == ID_PLAYER_CELL_CHANGE)
                {
                    check(cellStatesReceived, "The cell change arrived before the cell subscriptions");
                    mwmp::BasePlayer player(subject);
                    mwmp::PacketPlayerCellChange cell(server.get());
                    cell.setPlayer(&player);
                    cell.Packet(&stream, false);
                    check(player.cell.mName == "Fixture Room" && player.cell.mRegion == "Fixture Region"
                            && player.cell.mData.mFlags == 1 && player.previousCellPosition.pos[1] == -550,
                        "Cell mismatched the original TES3MP reader");
                    player.cell.mName.clear();
                    player.cell.mRegion = "Exterior Region";
                    player.cell.mData.mFlags = 0;
                    player.cell.mData.mX = 2;
                    player.cell.mData.mY = -3;
                    send(cell, packet->systemAddress);
                }
                else if (id == ID_PLAYER_CELL_STATE)
                {
                    check(!cellStatesReceived, "The cell subscriptions were sent twice");
                    mwmp::BasePlayer player(subject);
                    mwmp::PacketPlayerCellState state(server.get());
                    state.setPlayer(&player);
                    state.Packet(&stream, false);
                    const auto& cells = player.cellStateChanges;
                    cellStatesReceived = cells.size() == 2 && cells[0].type == mwmp::CellState::UNLOAD
                        && cells[0].cell.mData.mFlags == 0 && cells[0].cell.mData.mX == -4
                        && cells[0].cell.mData.mY == 2 && cells[1].type == mwmp::CellState::LOAD
                        && cells[1].cell.mData.mFlags == 1 && cells[1].cell.mName == "Fixture Room";
                }
                else if (id == ID_PLAYER_STATS_DYNAMIC)
                {
                    mwmp::BasePlayer player(subject);
                    mwmp::PacketPlayerStatsDynamic stats(server.get());
                    stats.setPlayer(&player);
                    stats.Packet(&stream, false);
                    check(!player.exchangeFullInfo && player.statsDynamicIndexChanges == std::vector<std::uint8_t>{ 0 }
                            && player.creatureStats.mDynamic[0].mCurrent == 93,
                        "Health delta mismatched the original TES3MP reader");
                    player.exchangeFullInfo = true;
                    player.creatureStats.mDynamic[0].mCurrent = 90;
                    player.creatureStats.mDynamic[1].mBase = 60;
                    player.creatureStats.mDynamic[2].mCurrent = 40;
                    send(stats, packet->systemAddress);
                }
                else if (id == ID_PLAYER_EQUIPMENT)
                {
                    mwmp::BasePlayer player(subject);
                    mwmp::PacketPlayerEquipment equipment(server.get());
                    equipment.setPlayer(&player);
                    equipment.Packet(&stream, false);
                    localEquipped = player.equipmentIndexChanges == std::vector<int>{ 16 }
                        && player.equipmentItems[16].refId == "fixture_sword"
                        && player.equipmentItems[16].enchantmentCharge == 7.5f;
                }
                else if (id == ID_PLAYER_ANIM_FLAGS)
                {
                    mwmp::BasePlayer player(subject);
                    mwmp::PacketPlayerAnimFlags animation(server.get());
                    animation.setPlayer(&player);
                    animation.Packet(&stream, false);
                    localAnimated = player.movementFlags == 4 && player.drawState == 1 && !player.isJumping;
                }
            }

            int nativeProtocol = 0;
            if (!sentPairCues && client.global("btw_sf_protocol", nativeProtocol) && nativeProtocol == 9)
            {
                check(client.sendNativePair(false) && client.sendNativePair(true), "Valid pair grants were rejected");
                sentPairCues = true;
            }
            if (otherJoined && otherMoved && otherCell && otherStats && otherEquipped && otherAnimated
                && playedRemoteAnimation && remoteAttack && remoteCast && receivedClinch && receivedFinisher && !disconnectSent)
            {
                mwmp::BasePlayer other(otherGuid);
                mwmp::PacketDisconnect packet(server.get());
                packet.setPlayer(&other);
                send(packet, clientAddress);
                disconnectSent = true;
            }
            if (otherLeft && !latePacketSent)
            {
                mwmp::BasePlayer other(otherGuid);
                mwmp::PacketPlayerPosition position(server.get());
                position.setPlayer(&other);
                send(position, clientAddress);
                other.animation = { "idle3", 1, 1, false };
                mwmp::PacketPlayerAnimPlay play(server.get());
                play.setPlayer(&other);
                send(play, clientAddress);
                other.chatMessage = "Remote disconnect barrier";
                // Put the barrier on the same channel as the position packet.
                mwmp::PacketChatMessage chat(server.get());
                chat.setPlayer(&other);
                RakNet::BitStream stream;
                chat.Packet(&stream, true);
                check(server->Send(&stream, HIGH_PRIORITY, RELIABLE_ORDERED, CHANNEL_PLAYER, clientAddress, false)
                        != 0, "Could not send remote disconnect barrier");
                latePacketSent = true;
            }

            int protocol = -1;
            if (replied && commandReceived && chatReceived && profileRequested && profileUpdated && spellSelected
                && spellDefinitionReceived && positionChanged && cellChanged && inventoryChanged && statsChanged
                && otherLeft && latePacketBarrier && auctionReceived && auctionBarrier && auctionAcks.size() == 4
                && localEquipped && localAnimated && cellStatesReceived && playedLocalAnimation && playedRemoteAnimation
                && localAttack && localCast
                && client.global("btw_sk_protocol", protocol))
            {
                check(compatible && protocol == 6, "Legacy script global was not received");
                std::ranges::sort(auctionAcks);
                check(auctionAcks == "opsw", "Auction reconciliation did not acknowledge all four channels");
                return;
            }
            std::this_thread::sleep_for(2ms);
        }
        throw std::runtime_error("TES3MP connection fixture timed out");
    }
}

int main()
try
{
    TimedLog::Create(TimedLog::LOG_ERROR);
    runSession(0x7d8f6112);
    runSession(0xffffffff);
    TimedLog::Delete();
        std::cout << "Legacy TES3MP peer checked plugin CRCs, received the character before OnPlayerConnect, "
                     "and exchanged login, spellbook, movement, inventory, and BTW skill packets.\n";
    return 0;
}
catch (const std::exception& error)
{
    TimedLog::Delete();
    std::cerr << error.what() << '\n';
    return 1;
}
