#include "combat_wire.hpp"

#include <algorithm>

#include <BitStream.h>
#include <components/openmw-mp/Base/BasePlayer.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerAttack.hpp>
#include <components/openmw-mp/Packets/Player/PacketPlayerCast.hpp>

namespace BTW::Online
{
    namespace
    {
        mwmp::Target packetTarget(const Target& source)
        {
            mwmp::Target target{};
            target.isPlayer = source.isPlayer;
            target.guid = RakNet::RakNetGUID(source.guid);
            target.refId = source.refId;
            target.refNum = source.refNum;
            target.mpNum = source.mpNum;
            return target;
        }

        void copyPosition(const Position& source, ESM::Position& target)
        {
            std::ranges::copy(source.point, target.pos);
            std::ranges::copy(source.rotation, target.rot);
        }

        void copyProjectile(const Projectile& source, mwmp::ProjectileOrigin& target)
        {
            std::ranges::copy(source.origin, target.origin);
            std::ranges::copy(source.orientation, target.orientation);
        }

        template <class Packet>
        Frame encode(mwmp::BasePlayer& player)
        {
            RakNet::BitStream stream;
            Packet packet(nullptr);
            packet.setPlayer(&player);
            packet.Packet(&stream, true);
            return { { stream.GetData(), stream.GetData() + stream.GetNumberOfBytesUsed() }, stream.GetNumberOfBitsUsed() };
        }
    }

    Frame encodeAttack(std::uint64_t character, const Attack& attack)
    {
        mwmp::BasePlayer player{ RakNet::RakNetGUID(character) };
        player.attack.target = packetTarget(attack.target);
        player.attack.type = attack.ranged ? mwmp::Attack::RANGED : mwmp::Attack::MELEE;
        player.attack.attackAnimation = attack.animation;
        player.attack.rangedWeaponId = attack.weapon;
        player.attack.rangedAmmoId = attack.ammo;
        copyPosition(attack.hit, player.attack.hitPosition);
        copyProjectile(attack.projectile, player.attack.projectileOrigin);
        player.attack.attackStrength = attack.strength;
        player.attack.damage = attack.damage;
        player.attack.pressed = attack.pressed;
        player.attack.success = attack.success;
        player.attack.isHit = attack.isHit;
        player.attack.block = attack.block;
        player.attack.knockdown = attack.knockdown;
        player.attack.applyWeaponEnchantment = attack.weaponEnchantment;
        player.attack.applyAmmoEnchantment = attack.ammoEnchantment;
        return encode<mwmp::PacketPlayerAttack>(player);
    }

    Frame encodeCast(std::uint64_t character, const Cast& cast)
    {
        mwmp::BasePlayer player{ RakNet::RakNetGUID(character) };
        player.cast.target = packetTarget(cast.target);
        player.cast.type = cast.item ? mwmp::Cast::ITEM : mwmp::Cast::REGULAR;
        if (cast.item)
            player.cast.itemId = cast.id;
        else
            player.cast.spellId = cast.id;
        player.cast.pressed = cast.pressed;
        player.cast.success = cast.success;
        player.cast.instant = cast.instant;
        player.cast.hasProjectile = cast.hasProjectile;
        copyProjectile(cast.projectile, player.cast.projectileOrigin);
        copyPosition(cast.position, player.position);
        copyPosition(cast.direction, player.direction);
        return encode<mwmp::PacketPlayerCast>(player);
    }
}
