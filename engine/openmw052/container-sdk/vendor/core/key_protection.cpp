#include "key_protection.hpp"
#include "common.hpp"
#include "secret_memory.hpp"
#include "key_fragments.hpp"
#include <cstring>

namespace app::protection {
namespace {
uint64_t rotate(uint64_t v, unsigned n) noexcept {
    n &= 63;
    return (v << n) | (v >> ((64 - n) & 63));
}
uint64_t mix(uint64_t x) noexcept {
    x ^= x >> 30; x *= 0xbf58476d1ce4e5b9ULL;
    x ^= x >> 27; x *= 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}
// Keep one out-of-line decode boundary. No master key accessor is exported.
#if defined(_MSC_VER)
__declspec(noinline)
#elif defined(__GNUC__)
__attribute__((noinline))
#endif
Key derive(const Bytes &context) {
    Bytes master;
    SecretScope<Bytes> wipeMaster(master);
    {
        struct Machine {
            std::array<uint64_t, 16> r{};
            uint64_t chain = 0, ctrl = 0, imm = 0, x = 0, y = 0, z = 0, v = 0;
        } machine;
        SecretValueScope<Machine> wipeMachine(machine);
        for (size_t i = 0; i < machine.r.size(); ++i) machine.r[i] = program::initialWord(i);
        machine.chain = program::chain;
        for (size_t i = 0; i < program::instructionCount; ++i) {
            machine.ctrl = program::instructionWord(i, 0) ^ mix(machine.chain + i * program::stride);
            machine.imm = program::instructionWord(i, 1) ^ rotate(machine.chain, 23);
            const auto dst = (machine.ctrl >> 8) & 15, a = (machine.ctrl >> 12) & 15, b = (machine.ctrl >> 16) & 15;
            const unsigned shift = unsigned((machine.ctrl >> 20) & 63) | 1;
            unsigned op = 0;
            for (; op < 8 && program::opcodes[op] != (machine.ctrl & 255); ++op) {}
            require(op < 8, "Invalid launcher protection data");
            machine.x = machine.r[a]; machine.y = machine.r[b]; machine.z = machine.r[dst];
            switch (op) {
            case 0: machine.v = rotate(machine.x + machine.imm, shift) ^ machine.y; break;
            case 1: machine.v = (machine.x ^ machine.imm) * (machine.y | 1); break;
            case 2: machine.v = mix(machine.x ^ rotate(machine.y, shift)) + machine.imm; break;
            case 3: machine.v = rotate(machine.x ^ machine.y ^ machine.imm, shift) + machine.z; break;
            case 4: machine.v = ((machine.x + machine.y) ^ rotate(machine.imm, shift)) + machine.chain; break;
            case 5: machine.v = mix(machine.x + machine.imm + machine.chain) ^ machine.y; break;
            case 6: machine.v = (rotate(machine.x, shift) ^ (machine.y + machine.imm)) * (machine.z | 1); break;
            default: machine.v = ((machine.y ^ machine.chain) & 1 ? mix(machine.x ^ machine.imm)
                                                                  : rotate(machine.x + machine.imm, shift)) ^ machine.z; break;
            }
            machine.r[dst] = machine.v;
            machine.chain = mix(machine.chain ^ machine.v ^ machine.imm);
        }
        Bytes state(17 * 8);
        SecretScope<Bytes> wipeState(state);
        for (size_t i = 0; i < 17; ++i) {
            machine.v = i < 16 ? machine.r[i] : machine.chain;
            for (unsigned j = 0; j < 8; ++j) state[i * 8 + j] = static_cast<unsigned char>(machine.v >> (8 * j));
        }
        master = btw::sha256(state);
    }
    // The VM scratch is gone before the HMAC object is created. The provider
    // owns its initialized HMAC state, so our input-key copy can be wiped now.
    Digest hmac(false, master);
    btw::erase(master.data(), master.size());
    hmac.add(context.data(), context.size());
    auto value = hmac.finish();
    SecretScope<Bytes> wipeValue(value);
    Key result{};
    std::copy(value.begin(), value.end(), result.begin());
    return result;
}
}
Key capsuleKey(const Bytes &prefixDigest) {
    require(prefixDigest.size() == 32, "Invalid executable digest");
    // Derivation depends on the exact unsigned executable, not its install path.
    auto context = bytes("BTW capsule / 2 / " + std::string(program::marker));
    context.insert(context.end(), prefixDigest.begin(), prefixDigest.end());
    return derive(context);
}
const char *buildId() noexcept { return program::identity; }
const char *templateMarker() noexcept { return program::marker; }
}
