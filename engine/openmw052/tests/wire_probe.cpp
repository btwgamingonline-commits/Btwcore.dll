#include "combat_wire.hpp"

#include <iostream>
#include <stdexcept>

#include <components/esm/position.hpp>
#include <components/esm/refid.hpp>

namespace BTW::Online::Test
{
    void readAttack(const Frame& frame, std::uint64_t guid, const Attack& expected);
    void readCast(const Frame& frame, std::uint64_t guid, const Cast& expected);
}

int main()
{
    using namespace BTW::Online;

    ESM::Position point;
    point.pos[2] = 192.f;
    point.rot[2] = .25f;
    const auto location = legacyPosition(point);
    constexpr std::uint64_t guid = 1817;

    Attack attack;
    attack.target.isPlayer = true;
    attack.target.guid = 911;
    attack.hit = location;
    attack.animation = "btw_finish_strike231";
    attack.isHit = attack.success = attack.knockdown = true;
    attack.damage = 52.f;
    Test::readAttack(encodeAttack(guid, attack), guid, attack);

    attack.ranged = true;
    attack.strength = .75f;
    attack.weapon = legacyRecordId(ESM::RefId(ESM::StringRefId("steel crossbow")));
    attack.ammo = legacyRecordId(ESM::RefId(ESM::StringRefId("steel bolt")));
    attack.projectile.orientation[3] = 1.f;
    Test::readAttack(encodeAttack(guid, attack), guid, attack);

    Cast cast;
    cast.target.refId = legacyRecordId(ESM::RefId(ESM::StringRefId("btw_npc_target")));
    cast.target.refNum = 906;
    cast.target.mpNum = 121;
    cast.id = legacyRecordId(ESM::RefId(ESM::StringRefId("btw_test_lightning")));
    cast.instant = cast.success = cast.hasProjectile = true;
    cast.position = cast.direction = location;
    cast.projectile.origin[0] = 24.f;
    Test::readCast(encodeCast(guid, cast), guid, cast);

    try
    {
        legacyRecordId(ESM::RefId::generated(42));
    }
    catch (const std::invalid_argument&)
    {
        std::cout << "OpenMW 0.52 ESM fields passed the original TES3MP melee, ranged and cast packet readers\n";
        return 0;
    }
    std::cerr << "Expected a legacy-protocol error for a generated record ID\n";
    return 1;
}
