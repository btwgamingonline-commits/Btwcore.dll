/* Render binding for the isolated deceased-NPC ragdoll. GPL-3.0-or-later. */
#ifndef BTW_CORPSEPOSE229_HPP
#define BTW_CORPSEPOSE229_HPP
#include <osg/MatrixTransform>
#include <map>
#include <memory>
#include <string>

namespace MWWorld { class Ptr; }
namespace MWRender::Btw229
{
    class CorpsePose
    {
        struct Impl;
        std::unique_ptr<Impl> mImpl;
        explicit CorpsePose(std::unique_ptr<Impl> impl);
    public:
        using Nodes=std::map<std::string,osg::ref_ptr<osg::MatrixTransform>>;
        static std::unique_ptr<CorpsePose> create(const MWWorld::Ptr& actor,
            osg::Group& root,const Nodes& nodes,bool living=false,bool replicated=false);
        ~CorpsePose();
        bool owns(const osg::Node* node) const;
        bool compatibleControllers() const;
        bool step(float dt,const osg::Vec3f& actorPosition);
        void restoreSkeleton();
    };
}
#endif
