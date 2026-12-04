// Local transport fixture. Link the five unmodified TES3MP 0.8.1 packet
// source files named in docs/BTW_190_Network_Audit_RU.md and libRakNetLibStatic.
// Measures successful outbound UDP sendto calls to this program's own server.
#include <RakPeerInterface.h>
#include <MessageIdentifiers.h>
#include <components/openmw-mp/Packets/Actor/PacketActorPosition.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerPosition.hpp>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <thread>

namespace
{
    std::atomic<unsigned> measuredPort{0};
    std::atomic<unsigned> datagrams{0};
    std::atomic<unsigned> udpPayloadBytes{0};
    std::atomic<unsigned> udpPeakPayload{0};
}

extern "C" ssize_t __real_sendto(int, const void*, size_t, int, const sockaddr*, socklen_t);

extern "C" ssize_t __wrap_sendto(int fd, const void* buffer, size_t count, int flags,
                                 const sockaddr* destination, socklen_t length)
{
    const ssize_t sent = __real_sendto(fd, buffer, count, flags, destination, length);
    if (sent >= 0 && destination && destination->sa_family == AF_INET && length >= sizeof(sockaddr_in))
    {
        const unsigned port = ntohs(reinterpret_cast<const sockaddr_in*>(destination)->sin_port);
        if (port == measuredPort.load(std::memory_order_relaxed))
        {
            ++datagrams;
            udpPayloadBytes += static_cast<unsigned>(sent);
            unsigned peak = udpPeakPayload.load();
            while (peak < static_cast<unsigned>(sent) && !udpPeakPayload.compare_exchange_weak(peak, sent))
                ;
        }
    }
    return sent;
}

int main()
{
    using Clock = std::chrono::steady_clock;
    using namespace std::chrono;
    auto* server = RakNet::RakPeerInterface::GetInstance();
    auto* client = RakNet::RakPeerInterface::GetInstance();
    RakNet::SocketDescriptor endpoint(0, "127.0.0.1");
    assert(server->Startup(1, &endpoint, 1) == RakNet::CRABNET_STARTED);
    server->SetMaximumIncomingConnections(1);
    assert(client->Startup(1, &endpoint, 1) == RakNet::CRABNET_STARTED);
    const auto target = server->GetMyBoundAddress();
    const unsigned port = target.GetPort();
    assert(port && client->Connect("127.0.0.1", port, nullptr, 0) == RakNet::CONNECTION_ATTEMPT_STARTED);
    const auto deadline = Clock::now() + seconds(5);
    while (client->GetConnectionState(target) != RakNet::IS_CONNECTED && Clock::now() < deadline)
        std::this_thread::sleep_for(milliseconds(10));
    assert(client->GetConnectionState(target) == RakNet::IS_CONNECTED);

    mwmp::BasePlayer player(client->GetMyGUID());
    player.position = {};
    player.direction = {};
    mwmp::PacketPlayerPosition playerPosition(client);
    RakNet::BitStream playerStream;
    playerPosition.setPlayer(&player);
    playerPosition.SetSendStream(&playerStream);

    mwmp::BaseActorList actors;
    actors.guid = client->GetMyGUID();
    actors.cell.mName = "";
    actors.cell.mData = {};
    mwmp::PacketActorPosition actorPosition(client);
    RakNet::BitStream actorStream;
    actorPosition.setActorList(&actors);
    actorPosition.SetSendStream(&actorStream);

    auto drain = [](RakNet::RakPeerInterface* peer) {
        unsigned gameMessages = 0;
        for (auto* packet = peer->Receive(); packet; packet = peer->Receive())
        {
            if (packet->length && packet->data[0] >= ID_USER_PACKET_ENUM)
                ++gameMessages;
            peer->DeallocatePacket(packet);
        }
        return gameMessages;
    };

    std::this_thread::sleep_for(milliseconds(400));
    drain(server);
    drain(client);
    struct Scenario {const char* name; bool movement; int cells, actors;};
    for (const Scenario& scenario : {Scenario{"idle", false, 0, 0}, {"walking", true, 0, 0},
                                   {"authority_12", true, 1, 12}, {"authority_32", true, 1, 32},
                                   {"authority_4x32", true, 4, 32}})
    {
        actors.baseActors.resize(scenario.actors);
        for (int index = 0; index < scenario.actors; ++index)
        {
            auto& actor = actors.baseActors[index];
            actor.position = {};
            actor.direction = {};
            actor.refNum = 10000 + index;
            actor.mpNum = 0;
        }
        datagrams = udpPayloadBytes = udpPeakPayload = 0;
        unsigned playersSent = 0, actorBatches = 0, received = 0;
        measuredPort = port;
        const auto start = Clock::now();
        auto end = start;
        constexpr int frames = 360;
        constexpr float frameSeconds = 1.f / 60.f;
        float playerElapsed = 0, actorElapsed = 0;
        for (int frame = 0; frame < frames; ++frame)
        {
            end = start + microseconds((frame + 1) * 1000000 / 60);
            std::this_thread::sleep_until(end);
            if ((playerElapsed += frameSeconds) >= .015f)
            {
                playerElapsed = 0;
                if (scenario.movement)
                {
                    player.position.pos[1] += 5.f;
                    player.direction.pos[1] = 1.f;
                    assert(playerPosition.Send(RakNet::AddressOrGUID(target)));
                    ++playersSent;
                }
            }
            if ((actorElapsed += frameSeconds) >= .025f)
            {
                actorElapsed = 0;
                for (int cell = 0; cell < scenario.cells; ++cell)
                {
                    actors.cell.mData.mX = cell;
                    for (auto& actor : actors.baseActors)
                    {
                        actor.position.pos[0] += 2.f;
                        actor.direction.pos[0] = 1.f;
                    }
                    assert(actorPosition.Send(RakNet::AddressOrGUID(target)));
                    ++actorBatches;
                }
            }
            received += drain(server);
            drain(client);
        }
        const auto drainDeadline = Clock::now() + milliseconds(750);
        while (received < playersSent + actorBatches && Clock::now() < drainDeadline)
        {
            std::this_thread::sleep_for(milliseconds(10));
            received += drain(server);
        }
        measuredPort = 0;
        assert(received == playersSent + actorBatches);
        std::printf("%s,%.3f,%u,%u,%u,%u,%u\n", scenario.name, duration<double>(end-start).count(),
                    playersSent, actorBatches, datagrams.load(), udpPayloadBytes.load(), udpPeakPayload.load());
        std::fflush(stdout);
        std::this_thread::sleep_for(milliseconds(250));
    }
    client->Shutdown(100);
    server->Shutdown(100);
    RakNet::RakPeerInterface::DestroyInstance(client);
    RakNet::RakPeerInterface::DestroyInstance(server);
}
