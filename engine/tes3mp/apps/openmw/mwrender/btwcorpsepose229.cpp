/* BTW humanoid corpse pose, adapted to the TES3MP 0.8.1 OSG skeleton.
 * The native animation timeline, actor root and network ownership remain
 * intact. See incident201/brutal-morrowind for the upstream bone convention.
 */
#include "btwcorpsepose229.hpp"
#include "../mwphysics/btwcorpse229.hpp"
#include "../mwphysics/physicssystem.hpp"
#include "../mwbase/world.hpp"
#include "../mwbase/environment.hpp"
#include "../mwworld/class.hpp"
#include "../mwworld/ptr.hpp"
#include "../mwmechanics/actorutil.hpp"
#include <components/sceneutil/positionattitudetransform.hpp>
#include <osg/Transform>
#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <set>

namespace MWRender::Btw229
{
    namespace
    {
        using Physics=MWPhysics::Btw229::CorpseWorld;
        using Part=MWPhysics::Btw229::Part;
        using Triangle=MWPhysics::Btw229::Triangle;
        constexpr double units=Physics::unitsPerMetre;
        struct Spec
        {
            const char* bone;const char* end;int parent;
            double radius,mass,swing1,swing2,twist;
        };
        // Existing vanilla humanoid skeleton names; unsupported skeletons
        // keep their original death animation. Positions come from the pose,
        // not an assumed height, asset replacement or model-specific offset.
        constexpr std::array<Spec,11> rig{{
            {"bip01 pelvis","bip01 spine1",-1,.18,8,0,0,0},
            {"bip01 spine1","bip01 neck",0,.18,11,.45,.45,.30},
            {"bip01 head","",1,.13,4,.65,.65,.50},
            {"bip01 l upperarm","bip01 l forearm",1,.065,2.4,1.35,1.25,.65},
            {"bip01 l forearm","bip01 l hand",3,.055,1.5,1.30,.16,.28},
            {"bip01 r upperarm","bip01 r forearm",1,.065,2.4,1.35,1.25,.65},
            {"bip01 r forearm","bip01 r hand",5,.055,1.5,1.30,.16,.28},
            {"bip01 l thigh","bip01 l calf",0,.095,5,1.0,.62,.40},
            {"bip01 l calf","bip01 l foot",7,.072,3,1.40,.15,.22},
            {"bip01 r thigh","bip01 r calf",0,.095,5,1.0,.62,.40},
            {"bip01 r calf","bip01 r foot",9,.072,3,1.40,.15,.22}
        }};

        bool finite(const osg::Matrixd& m)
        {
            for(unsigned r=0;r<4;++r)for(unsigned c=0;c<4;++c)
                if(!std::isfinite(m(r,c)))return false;
            return true;
        }
        bool pathTo(osg::Node& node,osg::Group& root,osg::NodePath& result)
        {
            unsigned count=0;
            for(const auto& path:node.getParentalNodePaths())
                if(!path.empty()&&path.back()==&node&&std::find(path.begin(),path.end(),&root)!=path.end())
                {
                    if(++count>1)return false;
                    result=path;
                }
            return count==1;
        }
        btVector3 relative(const osg::Vec3d& point,const osg::Vec3d& origin)
        {
            return btVector3((point.x()-origin.x())/units,(point.y()-origin.y())/units,(point.z()-origin.z())/units);
        }
        osg::Matrixd bodyMatrix(const btTransform& transform,const osg::Vec3d& origin)
        {
            const auto q=transform.getRotation();
            const auto p=transform.getOrigin();
            auto result=osg::Matrixd::rotate(osg::Quat(q.x(),q.y(),q.z(),q.w()));
            result.setTrans(origin+osg::Vec3d(p.x()*units,p.y()*units,p.z()*units));
            return result;
        }
    }

    struct CorpsePose::Impl
    {
        struct Frozen
        {
            osg::ref_ptr<osg::MatrixTransform> node;
            osg::Matrixd local;
        };
        struct Driven
        {
            osg::ref_ptr<osg::MatrixTransform> node;
            osg::Matrixd boneToBody;
            unsigned depth=0;
        };
        osg::ref_ptr<osg::Group> root;
        osg::Vec3d origin;
        std::vector<Frozen> frozen;
        std::set<const osg::Node*> nodes;
        std::vector<Driven> driven;
        std::vector<unsigned> order;
        std::unique_ptr<Physics> world;
        bool living=false;
    };
    CorpsePose::CorpsePose(std::unique_ptr<Impl> impl):mImpl(std::move(impl)){}
    CorpsePose::~CorpsePose()=default;

    std::unique_ptr<CorpsePose> CorpsePose::create(const MWWorld::Ptr& actor,osg::Group& root,const Nodes& nodes,
        bool living,bool replicated)
    {
        if(!Physics::available()||actor.isEmpty()||!actor.isInCell()||!actor.getClass().isNpc()||
            actor==MWMechanics::getPlayer())return {};
        const auto& stats=actor.getClass().getCreatureStats(actor);
        if(living ? (stats.isDead()||(!replicated&&!stats.getKnockedDown())) :
                    (!stats.isDead()||stats.isDeathAnimationFinished()))return {};
        auto* world=MWBase::Environment::get().getWorld();
        if(!world->isOnGround(actor)||world->isSwimming(actor)||world->isFlying(actor))return {};
        const auto* physics=dynamic_cast<const MWPhysics::PhysicsSystem*>(world->getRayCasting());
        if(!physics)return {};
        auto impl=std::make_unique<Impl>();
        impl->living=living;
        impl->root=&root;
        impl->origin=actor.getRefData().getPosition().asVec3();
        for(const auto& entry:nodes)
            if(entry.first=="bip01"||entry.first.rfind("bip01 ",0)==0)
            {
                if(!entry.second||!finite(entry.second->getMatrix()))return {};
                impl->frozen.push_back({entry.second,entry.second->getMatrix()});
                impl->nodes.insert(entry.second.get());
            }
        const auto matrix=[&](const char* bone,osg::Matrixd& result,unsigned* depth=nullptr)
        {
            auto it=nodes.find(bone);osg::NodePath path;
            if(it==nodes.end()||!it->second||!pathTo(*it->second,root,path))return false;
            result=osg::computeLocalToWorld(path);
            if(depth)*depth=static_cast<unsigned>(path.size());
            return finite(result);
        };
        const auto scale=std::clamp<double>(actor.getCellRef().getScale(),.5,2.);
        std::vector<Part> parts;parts.reserve(rig.size());
        std::vector<osg::Matrixd> initial;initial.reserve(rig.size());
        double extent=0;
        for(const auto& spec:rig)
        {
            osg::Matrixd start,stop;unsigned depth=0;
            if(!matrix(spec.bone,start,&depth))return {};
            const auto a=start.getTrans();
            osg::Vec3d b;
            if(*spec.end)
            {
                if(!matrix(spec.end,stop))return {};
                b=stop.getTrans();
            }
            else
            {
                if(!matrix("bip01 neck",stop))return {};
                auto direction=a-stop.getTrans();
                if(direction.normalize()<1.)return {};
                b=a+direction*(.20*scale*units);
            }
            extent=std::max({extent,(a-impl->origin).length(),(b-impl->origin).length()});
            parts.push_back({relative(a,impl->origin),relative(b,impl->origin),
                spec.radius*scale,spec.mass,spec.parent,spec.swing1,spec.swing2,spec.twist});
            initial.push_back(start);
            impl->driven.push_back({nodes.at(spec.bone),{},depth});
        }
        if(extent<24.||extent>224.)return {};
        std::vector<std::array<osg::Vec3f,3>> snapshot;
        if(!physics->corpseSurfaceSnapshot(osg::Vec3f(impl->origin),
            static_cast<float>(std::clamp(extent+96.,128.,256.)),snapshot))return {};
        std::vector<Triangle> triangles;triangles.reserve(snapshot.size());
        for(const auto& surface:snapshot)
            triangles.push_back({btVector3(surface[0].x(),surface[0].y(),surface[0].z()),
                btVector3(surface[1].x(),surface[1].y(),surface[1].z()),
                btVector3(surface[2].x(),surface[2].y(),surface[2].z())});
        // Only a small starting drift of the cosmetic body, derived from
        // the actor's current orientation. No new damage or root impulse.
        const auto* base=actor.getRefData().getBaseNode();
        if(!base)return {};
        const osg::Vec3f v=base->getAttitude()*osg::Vec3f(0,-.28f,0);
        impl->world=Physics::create(parts,triangles,btVector3(v.x(),v.y(),0));
        if(!impl->world)return {};
        for(unsigned i=0;i<rig.size();++i)
        {
            osg::Matrixd inverse;
            if(!inverse.invert(bodyMatrix(impl->world->transform(i),impl->origin)))return {};
            impl->driven[i].boneToBody=initial[i]*inverse;
        }
        impl->order.resize(rig.size());std::iota(impl->order.begin(),impl->order.end(),0);
        std::stable_sort(impl->order.begin(),impl->order.end(),[&](unsigned a,unsigned b)
            {return impl->driven[a].depth<impl->driven[b].depth;});
        return std::unique_ptr<CorpsePose>(new CorpsePose(std::move(impl)));
    }
    bool CorpsePose::owns(const osg::Node* node) const{return mImpl->nodes.count(node)!=0;}
    bool CorpsePose::compatibleControllers() const
    {
        // The known engine callbacks have been detached by Animation.
        // Do not fight an unknown mod's own controller on the same bones.
        return std::none_of(mImpl->frozen.begin(),mImpl->frozen.end(),
            [](const Impl::Frozen& f){return f.node->getUpdateCallback()!=nullptr;});
    }
    bool CorpsePose::step(float dt,const osg::Vec3f& actorPosition)
    {
        if(!std::isfinite(actorPosition.x())||!std::isfinite(actorPosition.y())||!std::isfinite(actorPosition.z()))return false;
        if(mImpl->living&&(osg::Vec3d(actorPosition)-mImpl->origin).length2()>units*units)return false;
        if(!mImpl->world)return true; // settled: no simulation and no bone iteration
        if((osg::Vec3d(actorPosition)-mImpl->origin).length2()>units*units)
        {
            mImpl->world.reset(); // the native actor moved outside this collision snapshot
            return true;
        }
        if(dt==0)return true;
        const bool more=mImpl->world->step(dt);
        if(!mImpl->world->valid())return false;
        for(unsigned i:mImpl->order)
        {
            const auto& driven=mImpl->driven[i];
            osg::NodePath path;
            if(!pathTo(*driven.node,*mImpl->root,path))return false;
            path.pop_back();
            osg::Matrixd parentInverse;
            if(!parentInverse.invert(osg::computeLocalToWorld(path)))return false;
            const auto desired=driven.boneToBody*bodyMatrix(mImpl->world->transform(i),mImpl->origin)*parentInverse;
            if(!finite(desired))return false;
            driven.node->setMatrix(desired);
        }
        if(!more)mImpl->world.reset(); // retain final local matrices; release every rigid body
        return true;
    }
    void CorpsePose::restoreSkeleton()
    {
        for(const auto& f:mImpl->frozen)f.node->setMatrix(f.local);
        mImpl->world.reset();
    }
}
