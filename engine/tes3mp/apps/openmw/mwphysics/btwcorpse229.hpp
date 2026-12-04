/* BTW corpse presentation, source-level TES3MP integration. GPL-3.0-or-later. */
#ifndef BTW_CORPSE229_HPP
#define BTW_CORPSE229_HPP

#include <LinearMath/btTransform.h>
#include <array>
#include <memory>
#include <vector>

namespace MWPhysics::Btw229
{
    using Triangle = std::array<btVector3,3>;
    // Positions are relative to the corpse's initial game position, in small
    // Bullet simulation units. No game Ref, inventory or network data here.
    struct Part
    {
        btVector3 begin,end;
        btScalar radius,mass;
        int parent;
        btScalar swing1,swing2,twist;
    };

    class CorpseWorld
    {
        struct Impl;
        std::unique_ptr<Impl> mImpl;
        explicit CorpseWorld(std::unique_ptr<Impl> impl);
    public:
        static constexpr unsigned maxActive=4;
        static constexpr unsigned maxParts=16;
        static constexpr unsigned maxTriangles=8192;
        static constexpr btScalar maxAge=3;
        static constexpr btScalar unitsPerMetre=64;
        static bool available();
        static std::unique_ptr<CorpseWorld> create(const std::vector<Part>& parts,
            const std::vector<Triangle>& surfaces,const btVector3& initialVelocity);
        ~CorpseWorld();
        CorpseWorld(const CorpseWorld&)=delete;
        CorpseWorld& operator=(const CorpseWorld&)=delete;
        // false means settled, expired or invalid. The caller retains the
        // last valid bone pose and destroys the dynamics world immediately.
        bool step(btScalar dt);
        bool valid() const;
        btTransform transform(unsigned part) const;
        unsigned size() const;
    };
}
#endif
