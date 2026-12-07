#include "combat_wire.hpp"

#include <algorithm>
#include <stdexcept>

#include <components/esm/position.hpp>
#include <components/esm/refid.hpp>

namespace BTW::Online
{
    std::string legacyRecordId(const ESM::RefId& id)
    {
        if (id.empty())
            return {};
        if (const auto* stringId = id.getIf<ESM::StringRefId>())
            return stringId->getValue();
        throw std::invalid_argument("TES3MP combat requires a string ESM3 record identifier");
    }

    Position legacyPosition(const ESM::Position& position)
    {
        Position result;
        std::ranges::copy(position.pos, result.point.begin());
        std::ranges::copy(position.rot, result.rotation.begin());
        return result;
    }
}
