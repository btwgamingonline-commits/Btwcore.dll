/* BTW isolated skeletal physics. Does not insert any body into TES3MP's
 * collision world, calculate hits, move actors or send new packets. */
#include "btwcorpse229.hpp"

#include <btBulletDynamicsCommon.h>
#include <BulletCollision/CollisionShapes/btTriangleMesh.h>
#include <BulletCollision/CollisionShapes/btBvhTriangleMeshShape.h>
#include <BulletDynamics/ConstraintSolver/btConeTwistConstraint.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <utility>

namespace MWPhysics::Btw229
{
    namespace
    {
        std::atomic_uint active{0};
        struct Slot
        {
            bool held;
            Slot():held(active.fetch_add(1,std::memory_order_relaxed)<CorpseWorld::maxActive)
            {
                if(!held)active.fetch_sub(1,std::memory_order_relaxed);
            }
            ~Slot(){if(held)active.fetch_sub(1,std::memory_order_relaxed);}
            Slot(const Slot&)=delete;
            Slot& operator=(const Slot&)=delete;
        };
        bool finite(btScalar x){return std::isfinite(x);}
        bool finite(const btVector3& x){return finite(x.x())&&finite(x.y())&&finite(x.z());}
        bool small(const btVector3& x){return finite(x)&&x.length2()<btScalar(100);}
        bool validPart(const Part& p,unsigned i)
        {
            const btScalar length=(p.end-p.begin).length();
            return small(p.begin)&&small(p.end)&&length>=btScalar(.04)&&length<=btScalar(2.5)&&
                p.radius>=btScalar(.025)&&p.radius<=btScalar(.65)&&p.mass>=btScalar(.1)&&p.mass<=btScalar(50)&&
                (i==0?p.parent==-1:p.parent>=0&&static_cast<unsigned>(p.parent)<i)&&
                p.swing1>=0&&p.swing1<=SIMD_PI&&p.swing2>=0&&p.swing2<=SIMD_PI&&p.twist>=0&&p.twist<=SIMD_PI;
        }
    }

    struct CorpseWorld::Impl
    {
        Slot slot;
        btDefaultCollisionConfiguration config;
        btCollisionDispatcher dispatcher{&config};
        btDbvtBroadphase broadphase;
        btSequentialImpulseConstraintSolver solver;
        btDiscreteDynamicsWorld world{&dispatcher,&broadphase,&solver,&config};
        btTriangleMesh mesh;
        std::unique_ptr<btBvhTriangleMeshShape> ground;
        std::unique_ptr<btRigidBody> staticBody;
        std::vector<std::unique_ptr<btCollisionShape>> shapes;
        std::vector<std::unique_ptr<btRigidBody>> bodies;
        std::vector<std::unique_ptr<btTypedConstraint>> joints;
        btScalar age=0;
        bool good=true;

        ~Impl()
        {
            for(auto& joint:joints)world.removeConstraint(joint.get());
            for(auto& body:bodies)world.removeRigidBody(body.get());
            if(staticBody)world.removeRigidBody(staticBody.get());
        }
        void initialize(const std::vector<Part>& parts,const std::vector<Triangle>& surfaces,const btVector3& velocity)
        {
            world.setGravity(btVector3(0,0,-9.81));
            world.getSolverInfo().m_numIterations=12;
            world.getSolverInfo().m_splitImpulse=true;
            for(const auto& t:surfaces)mesh.addTriangle(t[0],t[1],t[2],false);
            ground=std::make_unique<btBvhTriangleMeshShape>(&mesh,true);
            btRigidBody::btRigidBodyConstructionInfo base(0,nullptr,ground.get(),btVector3(0,0,0));
            staticBody=std::make_unique<btRigidBody>(base);
            staticBody->setWorldTransform(btTransform::getIdentity());
            staticBody->setFriction(btScalar(.85));
            world.addRigidBody(staticBody.get());
            shapes.reserve(parts.size());bodies.reserve(parts.size());joints.reserve(parts.size()-1);
            for(const auto& p:parts)
            {
                const btVector3 axis=p.end-p.begin;
                const btScalar length=axis.length();
                auto shape=std::make_unique<btCapsuleShape>(p.radius,std::max(btScalar(.015),length-2*p.radius));
                btVector3 inertia(0,0,0);
                shape->calculateLocalInertia(p.mass,inertia);
                btRigidBody::btRigidBodyConstructionInfo info(p.mass,nullptr,shape.get(),inertia);
                auto body=std::make_unique<btRigidBody>(info);
                body->setWorldTransform(btTransform(shortestArcQuat(btVector3(0,1,0),axis/length),
                    (p.begin+p.end)*btScalar(.5)));
                body->setLinearVelocity(velocity);
                body->setDamping(btScalar(.15),btScalar(.65));
                body->setFriction(btScalar(.7));
                body->setRestitution(btScalar(.02));
                body->setSleepingThresholds(btScalar(.07),btScalar(.12));
                body->setCcdMotionThreshold(p.radius*btScalar(.5));
                body->setCcdSweptSphereRadius(p.radius*btScalar(.6));
                shapes.push_back(std::move(shape));bodies.push_back(std::move(body));
                world.addRigidBody(bodies.back().get());
            }
            for(unsigned i=1;i<parts.size();++i)
            {
                const Part& p=parts[i];
                btRigidBody& parent=*bodies[p.parent];
                btRigidBody& child=*bodies[i];
                // Both constraint frames describe the same joint at the
                // captured starting pose. This avoids initial joint snapping.
                const btTransform joint(shortestArcQuat(btVector3(1,0,0),(p.end-p.begin).normalized()),p.begin);
                const btTransform a=parent.getWorldTransform().inverse()*joint;
                const btTransform b=child.getWorldTransform().inverse()*joint;
                auto cone=std::make_unique<btConeTwistConstraint>(parent,child,a,b);
                cone->setLimit(p.swing1,p.swing2,p.twist,btScalar(.9),btScalar(.3),btScalar(1));
                cone->setDamping(btScalar(.15));
                joints.push_back(std::move(cone));
                world.addConstraint(joints.back().get(),true);
            }
        }
    };

    CorpseWorld::CorpseWorld(std::unique_ptr<Impl> impl):mImpl(std::move(impl)){}
    CorpseWorld::~CorpseWorld()=default;
    bool CorpseWorld::available(){return active.load(std::memory_order_relaxed)<maxActive;}
    std::unique_ptr<CorpseWorld> CorpseWorld::create(const std::vector<Part>& parts,
        const std::vector<Triangle>& surfaces,const btVector3& velocity)
    {
        if(!available()||parts.size()<2||parts.size()>maxParts||surfaces.empty()||
            surfaces.size()>maxTriangles||!finite(velocity)||velocity.length2()>btScalar(4))return {};
        for(unsigned i=0;i<parts.size();++i)if(!validPart(parts[i],i))return {};
        for(const auto& t:surfaces)
            if(!finite(t[0])||!finite(t[1])||!finite(t[2])||
                t[0].length2()>btScalar(1.e8)||t[1].length2()>btScalar(1.e8)||t[2].length2()>btScalar(1.e8)||
                (t[1]-t[0]).cross(t[2]-t[0]).length2()<=btScalar(1.e-12))return {};
        auto impl=std::make_unique<Impl>();
        if(!impl->slot.held)return {};
        impl->initialize(parts,surfaces,velocity);
        return std::unique_ptr<CorpseWorld>(new CorpseWorld(std::move(impl)));
    }
    bool CorpseWorld::step(btScalar dt)
    {
        if(!mImpl->good||mImpl->age>=maxAge)return false;
        if(!finite(dt)||dt<0){mImpl->good=false;return false;}
        if(dt==0)return true;
        mImpl->age+=dt;
        mImpl->world.stepSimulation(std::min(dt,btScalar(4)/60),4,btScalar(1)/60);
        bool moving=false;
        for(const auto& b:mImpl->bodies)
        {
            const auto& t=b->getWorldTransform();
            const auto q=t.getRotation();
            if(!small(t.getOrigin())||!finite(q.x())||!finite(q.y())||!finite(q.z())||!finite(q.w()))
            {
                mImpl->good=false;return false;
            }
            moving=moving||b->isActive();
        }
        // Keep the visual corpse near its authoritative interaction position.
        const auto root=mImpl->bodies.front()->getWorldTransform().getOrigin();
        if(root.x()*root.x()+root.y()*root.y()>btScalar(2.25)||root.z()<-btScalar(2))
        {
            mImpl->good=false;return false;
        }
        return mImpl->age<maxAge&&(moving||mImpl->age<btScalar(.6));
    }
    bool CorpseWorld::valid() const{return mImpl->good;}
    btTransform CorpseWorld::transform(unsigned i) const{return mImpl->bodies.at(i)->getWorldTransform();}
    unsigned CorpseWorld::size() const{return static_cast<unsigned>(mImpl->bodies.size());}
}
