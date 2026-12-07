#include "combat_wire.hpp"

#include <stdexcept>

#include <BitStream.h>
#include <components/openmw-mp/NetworkMessages.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerAttack.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerCast.hpp>

namespace BTW::Online::Test
{
    namespace
    {
        void require(bool result, const char* message)
        {
            if (!result)
                throw std::runtime_error(message);
        }

        template <class Packet>
        void read(const Frame& frame, std::uint8_t expectedId, mwmp::BasePlayer& player)
        {
            RakNet::BitStream stream(const_cast<unsigned char*>(frame.bytes.data()),
                static_cast<unsigned int>(frame.bytes.size()), true);
            stream.SetWriteOffset(frame.bitCount);
            std::uint8_t id = 0;
            RakNet::RakNetGUID guid;
            require(stream.Read(id) && stream.Read(guid) && id == expectedId, "legacy packet header");
            require(guid == player.guid, "legacy player GUID");
            Packet packet(nullptr);
            packet.setPlayer(&player);
            packet.Packet(&stream, false);
            require(stream.GetNumberOfUnreadBits() == 0, "legacy decoder must consume the entire frame");
        }
    }

    void readAttack(const Frame& frame, std::uint64_t guid, const Attack& expected)
    {
        mwmp::BasePlayer player{ RakNet::RakNetGUID(guid) };
        read<mwmp::PacketPlayerAttack>(frame, ID_PLAYER_ATTACK, player);
        const auto& attack = player.attack;
        require(attack.target.isPlayer == expected.target.isPlayer, "legacy attack target kind");
        require(!attack.target.isPlayer || attack.target.guid.g == expected.target.guid, "legacy attack target GUID");
        require(attack.type == (expected.ranged ? mwmp::Attack::RANGED : mwmp::Attack::MELEE), "legacy attack kind");
        require(attack.pressed == expected.pressed && attack.success == expected.success, "legacy attack phase");
        require(attack.isHit == expected.isHit && attack.damage == expected.damage, "legacy damage");
        require(attack.knockdown == expected.knockdown && attack.block == expected.block, "legacy hit reaction");
        require(attack.hitPosition.pos[2] == expected.hit.point[2], "legacy hit position");
        if (expected.ranged)
        {
            require(attack.attackStrength == expected.strength, "legacy attack strength");
            require(attack.rangedWeaponId == expected.weapon && attack.rangedAmmoId == expected.ammo, "legacy ammo ID");
            require(attack.projectileOrigin.orientation[3] == expected.projectile.orientation[3], "legacy orientation");
        }
        else
            require(attack.attackAnimation == expected.animation, "legacy animation cue");
    }

    void readCast(const Frame& frame, std::uint64_t guid, const Cast& expected)
    {
        mwmp::BasePlayer player{ RakNet::RakNetGUID(guid) };
        read<mwmp::PacketPlayerCast>(frame, ID_PLAYER_CAST, player);
        const auto& cast = player.cast;
        require(!cast.target.isPlayer && cast.target.refId == expected.target.refId, "legacy cast NPC ID");
        require(cast.target.refNum == expected.target.refNum && cast.target.mpNum == expected.target.mpNum,
            "legacy placed NPC identity");
        require(cast.spellId == expected.id && cast.instant == expected.instant && cast.success == expected.success,
            "legacy spell and phase");
        require(cast.hasProjectile && cast.projectileOrigin.origin[0] == expected.projectile.origin[0],
            "legacy spell projectile");
        require(player.position.pos[2] == expected.position.point[2] && player.direction.rot[2] == expected.direction.rotation[2],
            "legacy caster position and direction");
    }
}
