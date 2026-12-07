#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace ESM
{
    class RefId;
    struct Position;
}

namespace BTW::Online
{
    // The OpenMW 0.52 engine boundary carries identifiers and fixed-size values.
    // Legacy TES3MP packet classes and their ESM types stay in their own library.
    struct Target
    {
        bool isPlayer = false;
        std::uint64_t guid = 0;
        std::string refId;
        std::uint32_t refNum = 0;
        std::uint32_t mpNum = 0;
    };

    struct Position
    {
        std::array<float, 3> point{};
        std::array<float, 3> rotation{};
    };

    struct Projectile
    {
        std::array<float, 3> origin{};
        std::array<float, 4> orientation{};
    };

    struct Attack
    {
        Target target;
        Position hit;
        Projectile projectile;
        std::string animation;
        std::string weapon;
        std::string ammo;
        float strength = 0;
        float damage = 0;
        bool ranged = false;
        bool pressed = false;
        bool success = false;
        bool isHit = false;
        bool block = false;
        bool knockdown = false;
        bool weaponEnchantment = false;
        bool ammoEnchantment = false;
    };

    struct Cast
    {
        Target target;
        Position position;
        Position direction;
        Projectile projectile;
        std::string id;
        bool item = false;
        bool pressed = false;
        bool success = false;
        bool instant = false;
        bool hasProjectile = false;
    };

    struct Frame
    {
        std::vector<std::uint8_t> bytes;
        std::uint32_t bitCount = 0;
    };

    std::string legacyRecordId(const ESM::RefId& id);
    Position legacyPosition(const ESM::Position& position);
    Frame encodeAttack(std::uint64_t character, const Attack& attack);
    Frame encodeCast(std::uint64_t character, const Cast& cast);
}
