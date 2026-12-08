#pragma once
#include "btw/crypto.hpp"

namespace app::protection {
// A context key, never a general-purpose accessor for the build master.
// Decode only on opening/sealing a capsule; not on resource reads.
btw::Key capsuleKey(const btw::Bytes &prefixDigest);
const char *buildId() noexcept;
const char *templateMarker() noexcept;
}
